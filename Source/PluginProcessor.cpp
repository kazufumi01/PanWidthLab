#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

PanWidthProcessor::PanWidthProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    challenge = pw::makeChallenge (0, 1);
    audioChallenge = liveChallenge = challenge;
    challengeVersion = 1;
}

APVTS::ParameterLayout PanWidthProcessor::createLayout()
{
    using namespace juce;
    APVTS::ParameterLayout l;
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { pid::monitor, 1 }, "Monitor", StringArray { "Reference", "Problem", "Yours" }, 2));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { pid::source, 1 }, "Source", StringArray { "Input", "Demo", "Sample" }, 1));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { pid::demoVar, 1 }, "Demo Pattern", 0, StemSynth::kNumVariations - 1, 0));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid::pan, 1 }, "Pan", NormalisableRange<float> (-1.0f, 1.0f, 0.01f), 0.0f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid::width, 1 }, "Width", NormalisableRange<float> (0.0f, 200.0f, 1.0f), 100.0f,
                                                  AudioParameterFloatAttributes().withLabel ("%")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid::haasMs, 1 }, "Haas", NormalisableRange<float> (0.0f, pw::kMaxHaasMs, 0.1f), 0.0f,
                                                  AudioParameterFloatAttributes().withLabel ("ms")));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { pid::haasSide, 1 }, "Haas Side", StringArray { "L", "R" }, 1));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { pid::polR, 1 }, "Polarity R", false));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { pid::monoChk, 1 }, "Mono Check", false));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { pid::matchLvl, 1 }, "Match Level", true));
    for (int i = 0; i < pw::kStems; ++i)
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid::stemPan (i), 1 }, "Stem Pan " + String (i + 1), NormalisableRange<float> (-1.0f, 1.0f, 0.01f), 0.0f));
    return l;
}

bool PanWidthProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && (l.getMainInputChannelSet() == juce::AudioChannelSet::stereo() || l.getMainInputChannelSet() == juce::AudioChannelSet::mono());
}

void PanWidthProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    problemTools.prepare (sr); problemTools2.prepare (sr); userTools.prepare (sr);
    displayMeter.prepare (sr, 0.3);
    refMeter.prepare (sr, 3.0); yourMeter.prepare (sr, 3.0);
    for (int i = 0; i < pw::kStems; ++i) { stemRef[(size_t) i].prepare (sr, 3.0); stemYours[(size_t) i].prepare (sr, 3.0); }
    lmProblem.prepare (sr); lmYours.prepare (sr);
    stems.prepare (sr);
    const int n = std::max (16, samplesPerBlock);
    refBuf.setSize (2, n); probBuf.setSize (2, n); yourBuf.setSize (2, n); stemTmp.setSize (2, n);
    appliedVersion = -1;
    if (uiState.hasProperty ("sampleFile")) samples.load (juce::File (uiState.getProperty ("sampleFile").toString()), sr, nullptr, -18.0f);
}

void PanWidthProcessor::setMission (int idx)
{
    uiState.setProperty ("mission", idx, nullptr);
    challenge = pw::makeChallenge (idx, challenge.seed);
    hints.reset(); revealed = false;
    { const juce::SpinLock::ScopedLockType sl (challengeLock); audioChallenge = challenge; }
    ++challengeVersion;
}

void PanWidthProcessor::newChallenge()
{
    challenge = pw::makeChallenge (challenge.mission, challenge.seed * 1103515245u + 12345u);
    hints.reset(); revealed = false;
    { const juce::SpinLock::ScopedLockType sl (challengeLock); audioChallenge = challenge; }
    ++challengeVersion;
}

bool PanWidthProcessor::loadSample (const juce::File& f)
{
    if (! samples.load (f, sr, nullptr, -18.0f)) return false;
    uiState.setProperty ("sampleFile", f.getFullPathName(), nullptr);
    meterResetPending = true;
    return true;
}

pw::StereoSettings PanWidthProcessor::userSettings() const
{
    pw::StereoSettings s;
    s.pan = apvts.getRawParameterValue (pid::pan)->load();
    s.width = apvts.getRawParameterValue (pid::width)->load() * 0.01f;
    s.haasMs = apvts.getRawParameterValue (pid::haasMs)->load();
    s.haasSide = (int) apvts.getRawParameterValue (pid::haasSide)->load();
    s.polR = apvts.getRawParameterValue (pid::polR)->load() > 0.5f;
    return s;
}

void PanWidthProcessor::resetMeters()
{
    refMeter.reset(); yourMeter.reset(); displayMeter.reset();
    for (auto& m : stemRef) m.reset();
    for (auto& m : stemYours) m.reset();
    lmProblem.reset(); lmYours.reset();
}

// Reference for the non-stem missions: Input, Sample, or the Demo stems in a fixed stereo arrangement.
void PanWidthProcessor::renderSource (juce::AudioBuffer<float>& in, int n)
{
    const int src = (int) apvts.getRawParameterValue (pid::source)->load();
    if (src == 0)
    {
        refBuf.copyFrom (0, 0, in, 0, 0, n);
        refBuf.copyFrom (1, 0, in, in.getNumChannels() > 1 ? 1 : 0, 0, n);
        return;
    }
    if (src == 2) { samples.render (refBuf, 2, n); return; }
    stems.setVariation ((int) apvts.getRawParameterValue (pid::demoVar)->load());
    static const float bal[pw::kStems] { 0.0f, 0.0f, -0.35f, 0.35f };
    float gl[pw::kStems], gr[pw::kStems];
    for (int s = 0; s < pw::kStems; ++s) pw::balanceGains (bal[s], gl[s], gr[s]);
    float* L = refBuf.getWritePointer (0); float* R = refBuf.getWritePointer (1);
    for (int i = 0; i < n; ++i)
    {
        float sl[4], srr[4]; stems.getSampleFrame (i, sl, srr);
        float l = 0, r = 0;
        for (int s = 0; s < pw::kStems; ++s) { l += sl[s] * gl[s]; r += srr[s] * gr[s]; }
        L[i] = 0.5f * l; R[i] = 0.5f * r;
    }
    stems.advance (n);
}

// 1-2: each Demo stem summed to mono and panned (−3 dB law). Reference = hidden pans, Problem = all centre, Yours = your pans.
void PanWidthProcessor::renderStems (int n, bool)
{
    stems.setVariation ((int) apvts.getRawParameterValue (pid::demoVar)->load());
    float rgl[pw::kStems], rgr[pw::kStems], ugl[pw::kStems], ugr[pw::kStems], cg, cg2;
    pw::panGains (0.0f, cg, cg2);
    for (int s = 0; s < pw::kStems; ++s)
    {
        pw::panGains (liveChallenge.stemPan[(size_t) s], rgl[s], rgr[s]);
        pw::panGains (apvts.getRawParameterValue (pid::stemPan (s))->load(), ugl[s], ugr[s]);
    }
    refBuf.clear(); probBuf.clear(); yourBuf.clear();
    for (int s = 0; s < pw::kStems; ++s)
    {
        float* tl = stemTmp.getWritePointer (0); float* tr = stemTmp.getWritePointer (1);
        // reference stem
        for (int i = 0; i < n; ++i) { float sl[4], srr[4]; stems.getSampleFrame (i, sl, srr); const float x = 0.5f * (sl[s] + srr[s]) * 0.7f; tl[i] = x * rgl[s]; tr[i] = x * rgr[s]; }
        stemRef[(size_t) s].process (tl, tr, n);
        refBuf.addFrom (0, 0, stemTmp, 0, 0, n); refBuf.addFrom (1, 0, stemTmp, 1, 0, n);
        // problem (centre) and yours
        for (int i = 0; i < n; ++i) { float sl[4], srr[4]; stems.getSampleFrame (i, sl, srr); const float x = 0.5f * (sl[s] + srr[s]) * 0.7f;
                                      probBuf.addSample (0, i, x * cg); probBuf.addSample (1, i, x * cg);
                                      tl[i] = x * ugl[s]; tr[i] = x * ugr[s]; }
        stemYours[(size_t) s].process (tl, tr, n);
        yourBuf.addFrom (0, 0, stemTmp, 0, 0, n); yourBuf.addFrom (1, 0, stemTmp, 1, 0, n);
    }
    stems.advance (n);
}

void PanWidthProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    if (n > refBuf.getNumSamples()) { refBuf.setSize (2, n, false, false, true); probBuf.setSize (2, n, false, false, true); yourBuf.setSize (2, n, false, false, true); stemTmp.setSize (2, n, false, false, true); }

    const int v = challengeVersion.load();
    if (v != appliedVersion)
    {
        const juce::SpinLock::ScopedTryLockType sl (challengeLock);
        if (sl.isLocked()) { liveChallenge = audioChallenge; appliedVersion = v; problemTools.reset(); problemTools2.reset(); userTools.reset(); resetMeters(); }
    }
    if (meterResetPending.exchange (false)) resetMeters();

    const bool stemMission = pw::missionAt (liveChallenge.mission).stems;
    if (stemMission) renderStems (n, true);
    else
    {
        renderSource (buffer, n);
        for (int c = 0; c < 2; ++c) { probBuf.copyFrom (c, 0, refBuf, c, 0, n); }
        problemTools.process (probBuf, n, liveChallenge.t);
        if (liveChallenge.twoStage) problemTools2.process (probBuf, n, liveChallenge.t2);
        for (int c = 0; c < 2; ++c) { yourBuf.copyFrom (c, 0, probBuf, c, 0, n); }
        userTools.process (yourBuf, n, userSettings());
    }

    refMeter.process (refBuf.getReadPointer (0), refBuf.getReadPointer (1), n);
    yourMeter.process (yourBuf.getReadPointer (0), yourBuf.getReadPointer (1), n);
    lmProblem.measure (refBuf, probBuf, 2, n);
    lmYours.measure (refBuf, yourBuf, 2, n);
    const bool match = apvts.getRawParameterValue (pid::matchLvl)->load() > 0.5f;
    lmProblem.apply (probBuf, 2, n, match);
    lmYours.apply (yourBuf, 2, n, match);

    const int mon = (int) apvts.getRawParameterValue (pid::monitor)->load();
    const auto& sel = mon == 0 ? refBuf : (mon == 1 ? probBuf : yourBuf);
    for (int c = 0; c < buffer.getNumChannels(); ++c) buffer.copyFrom (c, 0, sel, std::min (c, 1), 0, n);
    if (buffer.getNumChannels() >= 2)
    {
        displayMeter.process (buffer.getReadPointer (0), buffer.getReadPointer (1), n);
        if (apvts.getRawParameterValue (pid::monoChk)->load() > 0.5f)
        {
            float* L = buffer.getWritePointer (0); float* R = buffer.getWritePointer (1);
            for (int i = 0; i < n; ++i) { const float m = 0.5f * (L[i] + R[i]); L[i] = R[i] = m; }
        }
    }
}

jpk::lab::ScoreResult PanWidthProcessor::currentScore() const
{
    using jpk::lab::Criterion; using T = jpk::lab::Text;
    const float k = jpk::lab::toleranceScale (getLevel());
    std::vector<Criterion> c;
    const auto ref = refMeter.read(), you = yourMeter.read();
    auto add = [&] (T name, const char* unit, float r, float y, float tol) { c.push_back ({ name, unit, r, y, tol * k }); };
    const T nBal { "左右バランス", "L/R balance" }, nWid { "幅 S/M", "Width S/M" }, nCor { "相関", "Correlation" }, nDrop { "モノ化時の低下", "Mono drop" };
    switch (challenge.goal)
    {
        case pw::Goal::Balance:   add (nBal, "dB", ref.balanceDb, you.balanceDb, 1.0f); break;
        case pw::Goal::Width:     add (nWid, "dB", ref.widthDb, you.widthDb, 1.5f); add (nCor, "", ref.correlation, you.correlation, 0.10f); break;
        case pw::Goal::WidthMono: add (nWid, "dB", ref.widthDb, you.widthDb, 1.5f); add (nCor, "", ref.correlation, you.correlation, 0.10f); add (nDrop, "dB", ref.monoDropDb, you.monoDropDb, 1.0f); break;
        case pw::Goal::MonoFix:   add (nCor, "", ref.correlation, you.correlation, 0.10f); add (nDrop, "dB", ref.monoDropDb, you.monoDropDb, 1.0f); break;
        case pw::Goal::MonoKeepWidth: add (nDrop, "dB", ref.monoDropDb, you.monoDropDb, 1.0f); add (nWid, "dB", ref.widthDb, you.widthDb, 2.0f); break;
        case pw::Goal::StemPan:
        {
            // compare as is and mirrored (drummer's vs audience view); keep the better
            std::vector<Criterion> direct, mirror;
            for (int s = 0; s < pw::kStems; ++s)
            {
                const T nm { pw::stemName (s, true), pw::stemName (s, false) };
                const float r = stemRef[(size_t) s].read().position, y = stemYours[(size_t) s].read().position;
                direct.push_back ({ nm, "", r, y, 0.15f * k });
                mirror.push_back ({ nm, "", -r, y, 0.15f * k });
            }
            auto a = jpk::lab::ScoreResult::from (direct, ref.valid), b = jpk::lab::ScoreResult::from (mirror, ref.valid);
            return b.score > a.score ? b : a;
        }
        case pw::Goal::Free: break;
    }
    return jpk::lab::ScoreResult::from (c, ref.valid && you.valid);
}

void PanWidthProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    juce::ValueTree root ("PanWidthLab");
    root.appendChild (apvts.copyState(), nullptr);
    auto ui = uiState.createCopy(); ui.setProperty ("seed", (int) challenge.seed, nullptr); ui.setProperty ("mission", challenge.mission, nullptr);
    root.appendChild (ui, nullptr);
    if (auto xml = root.createXml()) copyXmlToBinary (*xml, dest);
}

void PanWidthProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr) return;
    auto root = juce::ValueTree::fromXml (*xml);
    auto p = root.getChildWithName (apvts.state.getType());
    if (p.isValid()) apvts.replaceState (p);
    auto ui = root.getChildWithName ("UI");
    if (ui.isValid()) uiState.copyPropertiesFrom (ui, nullptr);
    if (auto* mono = apvts.getParameter (pid::monoChk)) mono->setValueNotifyingHost (0.0f);   // listening aid: never restored on
    challenge = pw::makeChallenge ((int) uiState.getProperty ("mission", 0), (uint32_t) (int) uiState.getProperty ("seed", 1));
    { const juce::SpinLock::ScopedLockType sl (challengeLock); audioChallenge = challenge; }
    ++challengeVersion;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PanWidthProcessor(); }

juce::AudioProcessorEditor* PanWidthProcessor::createEditor() { return new PanWidthEditor (*this); }
