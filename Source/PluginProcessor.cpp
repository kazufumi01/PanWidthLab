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
    modeA = (int) jpk::lab::ModePrefs::startMode (wrapperType == wrapperType_Standalone);
    uiState.setProperty ("mode", modeA.load(), nullptr);
}

APVTS::ParameterLayout PanWidthProcessor::createLayout()
{
    using namespace juce;
    APVTS::ParameterLayout l;
    auto posAttr = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return pw::posText (v); });
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { pid::monitor, 1 }, "Monitor", StringArray { "Reference", "Problem", "Yours" }, 2));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { pid::source, 1 }, "Source", StringArray { "Input", "Demo", "Sample" }, 1));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid::pan, 1 }, "Pan", NormalisableRange<float> (-1.0f, 1.0f, 0.01f), 0.0f, posAttr));
    NormalisableRange<float> widthRange (0.0f, 300.0f, 1.0f); widthRange.setSkewForCentre (100.0f);   // 100 % at 12 o'clock
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid::width, 1 }, "Width", widthRange, 100.0f,
                                                  AudioParameterFloatAttributes().withLabel ("%")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid::delayL, 1 }, "L Delay", NormalisableRange<float> (0.0f, pw::kMaxDelayMs, 0.1f), 0.0f,
                                                  AudioParameterFloatAttributes().withLabel ("ms")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid::delayR, 1 }, "R Delay", NormalisableRange<float> (0.0f, pw::kMaxDelayMs, 0.1f), 0.0f,
                                                  AudioParameterFloatAttributes().withLabel ("ms")));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { pid::polR, 1 }, "Polarity R", false));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { pid::monoChk, 1 }, "Mono Check", false));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { pid::matchLvl, 1 }, "Match Level", true));
    for (int i = 0; i < pw::kParts; ++i)
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid::partPan (i), 1 }, String ("Pan ") + pw::partName (i, false),
                                                      NormalisableRange<float> (-1.0f, 1.0f, 0.01f), 0.0f, posAttr));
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
    refMeter.prepare (sr, 3.0); probMeter.prepare (sr, 3.0); yourMeter.prepare (sr, 3.0);
    for (int i = 0; i < pw::kParts; ++i) { partRef[(size_t) i].prepare (sr, 3.0); partYours[(size_t) i].prepare (sr, 3.0); }
    lmProblem.prepare (sr); lmYours.prepare (sr);
    arrangement.prepare (sr);
    const int n = std::max (16, samplesPerBlock);
    refBuf.setSize (2, n); probBuf.setSize (2, n); yourBuf.setSize (2, n); partTmp.setSize (2, n);
    appliedVersion = -1;
    if (uiState.hasProperty ("sampleFile")) samples.load (juce::File (uiState.getProperty ("sampleFile").toString()), sr, nullptr, -18.0f);
}

//==============================================================================
void PanWidthProcessor::resetTools()
{
    for (auto* id : { pid::pan, pid::width, pid::delayL, pid::delayR, pid::polR })
        if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->getDefaultValue());
    for (int i = 0; i < pw::kParts; ++i)
        if (auto* p = apvts.getParameter (pid::partPan (i))) p->setValueNotifyingHost (p->getDefaultValue());
}

void PanWidthProcessor::publishChallenge()
{
    hints.reset(); revealed = false;
    hasJudged = judgedStale = false; judgePendingAt = 0.0;
    soloMask = 0; memoPos.fill (kUnplaced);
    resetTools();
    { const juce::SpinLock::ScopedLockType sl (challengeLock); audioChallenge = challenge; }
    ++challengeVersion;
}

void PanWidthProcessor::setMission (int idx)
{
    uiState.setProperty ("mission", idx, nullptr);
    challenge = pw::makeChallenge (idx, challenge.seed);
    publishChallenge();
}

void PanWidthProcessor::newChallenge()
{
    challenge = pw::makeChallenge (challenge.mission, challenge.seed * 1103515245u + 12345u);
    publishChallenge();
}

void PanWidthProcessor::retry()
{
    hasJudged = judgedStale = false; judgePendingAt = 0.0;
    resetTools();
    meterResetPending = true;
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
    s.delayL = apvts.getRawParameterValue (pid::delayL)->load();
    s.delayR = apvts.getRawParameterValue (pid::delayR)->load();
    s.polR = apvts.getRawParameterValue (pid::polR)->load() > 0.5f;
    return s;
}

static const std::initializer_list<const char*> kToolIds { pid::pan, pid::width, pid::delayL, pid::delayR, pid::polR };

void PanWidthProcessor::setMode (jpk::lab::Mode m)
{
    if (m == getMode()) return;
    compareHeld = false;
    if (m == jpk::lab::Mode::Lessons)
    {
        jpk::lab::MyMixSnapshot::save (apvts, uiState, kToolIds);
        modeA = 1; uiState.setProperty ("mode", 1, nullptr);
        publishChallenge();
    }
    else
    {
        modeA = 0; uiState.setProperty ("mode", 0, nullptr);
        playing = false; soloMask = 0; hasJudged = judgedStale = false; judgePendingAt = 0.0; revealed = false;
        if (! jpk::lab::MyMixSnapshot::restore (apvts, uiState)) resetTools();
        meterResetPending = true;
    }
}

bool PanWidthProcessor::toolsNeutral() const
{
    auto v = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    // tolerant: a skewed range returns its default only to within rounding
    return std::abs (v (pid::pan)) < 0.0005f && std::abs (v (pid::width) - 100.0f) < 0.005f && v (pid::delayL) < 0.005f && v (pid::delayR) < 0.005f && v (pid::polR) < 0.5f;
}

// My Mix: the input through your tools. At the start values the output is the input, bit for bit.
void PanWidthProcessor::renderMyMix (juce::AudioBuffer<float>& io, int n)
{
    refBuf.copyFrom (0, 0, io, 0, 0, n);
    refBuf.copyFrom (1, 0, io, io.getNumChannels() > 1 ? 1 : 0, 0, n);
    for (int c = 0; c < 2; ++c) yourBuf.copyFrom (c, 0, refBuf, c, 0, n);
    userTools.process (yourBuf, n, userSettings());
    if (toolsNeutral()) for (int c = 0; c < 2; ++c) yourBuf.copyFrom (c, 0, refBuf, c, 0, n);
    refMeter.process (refBuf.getReadPointer (0), refBuf.getReadPointer (1), n);       // what comes in
    yourMeter.process (yourBuf.getReadPointer (0), yourBuf.getReadPointer (1), n);    // what goes out
    const bool cmp = compareHeld.load();
    if (cmp)   // the input, brought to the loudness of the output so that "louder" does not win
    {
        lmYours.measure (yourBuf, refBuf, 2, n);
        lmYours.apply (refBuf, 2, n, apvts.getRawParameterValue (pid::matchLvl)->load() > 0.5f);
    }
    const auto& sel = cmp ? refBuf : yourBuf;
    for (int c = 0; c < io.getNumChannels(); ++c) io.copyFrom (c, 0, sel, std::min (c, 1), 0, n);
}

std::vector<jpk::lab::GuideItem> PanWidthProcessor::guideItems() const
{
    using jpk::lab::GuideItem; using jpk::lab::Lamp; using T = jpk::lab::Text;
    std::vector<GuideItem> g;
    const auto r = yourMeter.read();
    auto num = [] (float v, int d, const char* u) { return juce::String (v, d) + (u[0] ? juce::String (" ") + u : juce::String()); };
    const bool ok = r.valid;
    {   // correlation: negative = cancels in mono
        GuideItem it { T { "相関", "Correlation" }, ok ? num (r.correlation, 2, "") : juce::String(), Lamp::Off, {} };
        if (ok) {
            if (r.correlation < 0.0f)       { it.lamp = Lamp::Red;    it.reason = T { "逆相に近く、モノで消えます。Ø R や Haas を確認", "Near out of phase: it cancels in mono. Check Ø R and Haas" }; }
            else if (r.correlation < 0.2f)  { it.lamp = Lamp::Yellow; it.reason = T { "ほぼ無相関。モノで痩せやすい広さです", "Almost uncorrelated: thin in mono" }; }
            else                            { it.lamp = Lamp::Green; }
        }
        g.push_back (it);
    }
    {   // mono drop
        GuideItem it { T { "モノ化時の低下", "Mono drop" }, ok ? num (r.monoDropDb, 1, "dB") : juce::String(), Lamp::Off, {} };
        if (ok) {
            if (r.monoDropDb < -6.0f)       { it.lamp = Lamp::Red;    it.reason = T { "モノにすると6 dB以上痩せます。Width を下げる", "Folding to mono loses over 6 dB: lower Width" }; }
            else if (r.monoDropDb < -3.5f)  { it.lamp = Lamp::Yellow; it.reason = T { "モノで3.5 dB以上痩せます。広げすぎかも", "Mono loses over 3.5 dB: maybe too wide" }; }
            else                            { it.lamp = Lamp::Green; }
        }
        g.push_back (it);
    }
    {   // balance
        GuideItem it { T { "左右バランス", "L/R balance" }, ok ? num (r.balanceDb, 1, "dB") : juce::String(), Lamp::Off, {} };
        if (ok) {
            const float a = std::abs (r.balanceDb);
            if (a > 3.0f)       { it.lamp = Lamp::Red;    it.reason = T { "左右の差が3 dBを超えています", "L and R differ by more than 3 dB" }; }
            else if (a > 1.5f)  { it.lamp = Lamp::Yellow; it.reason = T { "左右の差が1.5 dBを超えています", "L and R differ by more than 1.5 dB" }; }
            else                { it.lamp = Lamp::Green; }
        }
        g.push_back (it);
    }
    g.push_back ({ T { "広がり S/M", "Width S/M" }, ok ? num (r.widthDb, 1, "dB") : juce::String(), Lamp::Off, {} });   // value only
    if (jpk::lab::isCentreRole (getRole()))   // by convention these sit in the centre
    {
        const float p = apvts.getRawParameterValue (pid::pan)->load();
        GuideItem it { T { "中央が定石", "Centre is the norm" }, num (p * 100.0f, 0, ""), Lamp::Green, {} };
        if (std::abs (p) >= 0.15f) { it.lamp = Lamp::Yellow; it.reason = T { "このパートは中央が定石。Pan が15以上離れています", "This part usually sits in the centre; Pan is 15 or more off" }; }
        g.push_back (it);
    }
    return g;
}

void PanWidthProcessor::resetMeters()
{
    refMeter.reset(); probMeter.reset(); yourMeter.reset(); displayMeter.reset();
    for (auto& m : partRef) m.reset();
    for (auto& m : partYours) m.reset();
    lmProblem.reset(); lmYours.reset();
}

void PanWidthProcessor::copyScope (std::array<float, kScopeSize>& m, std::array<float, kScopeSize>& s) const
{
    const int p = scopePos.load();
    for (int i = 0; i < kScopeSize; ++i) { const int k = (p + i) % kScopeSize; m[(size_t) i] = scopeM[(size_t) k]; s[(size_t) i] = scopeS[(size_t) k]; }
}

//==============================================================================
// Reference for every mission except 1-2: the input, a sample, or the Demo arrangement in its standard positions.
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
    float gl[pw::kParts], gr[pw::kParts];
    for (int p = 0; p < pw::kParts; ++p) pw::panGains (pw::standardPan (p), gl[p], gr[p]);
    float* L = refBuf.getWritePointer (0); float* R = refBuf.getWritePointer (1);
    for (int i = 0; i < n; ++i)
    {
        float l = 0, r = 0;
        for (int p = 0; p < pw::kPad; ++p) { const float x = arrangement.part (p, i); l += x * gl[p]; r += x * gr[p]; }
        l += arrangement.padStereo (0, i) * 0.7071f; r += arrangement.padStereo (1, i) * 0.7071f;   // pad: wide stereo
        L[i] = l; R[i] = r;
    }
    arrangement.advance (n);
}

// 1-2: each part panned (−3 dB law). Reference = hidden positions, Problem = everything centre, Yours = your knobs.
void PanWidthProcessor::renderParts (int n)
{
    float rgl[pw::kParts], rgr[pw::kParts], ugl[pw::kParts], ugr[pw::kParts], cg, cg2;
    pw::panGains (0.0f, cg, cg2);
    for (int p = 0; p < pw::kParts; ++p)
    {
        pw::panGains (liveChallenge.partPan[(size_t) p], rgl[p], rgr[p]);
        pw::panGains (apvts.getRawParameterValue (pid::partPan (p))->load(), ugl[p], ugr[p]);
    }
    refBuf.clear(); probBuf.clear(); yourBuf.clear();
    float* tl = partTmp.getWritePointer (0); float* tr = partTmp.getWritePointer (1);
    const int solo = soloMask.load();
    for (int p = 0; p < pw::kParts; ++p)
    {
        const float hear = (solo == 0 || (solo & (1 << p)) != 0) ? 1.0f : 0.0f;   // solo: what you hear only, the scoring meters below see every part
        for (int i = 0; i < n; ++i) { const float x = arrangement.part (p, i); tl[i] = x * rgl[p]; tr[i] = x * rgr[p]; }
        partRef[(size_t) p].process (tl, tr, n);
        refBuf.addFrom (0, 0, partTmp, 0, 0, n, hear); refBuf.addFrom (1, 0, partTmp, 1, 0, n, hear);
        for (int i = 0; i < n; ++i) { const float x = arrangement.part (p, i); probBuf.addSample (0, i, x * cg * hear); probBuf.addSample (1, i, x * cg * hear);
                                      tl[i] = x * ugl[p]; tr[i] = x * ugr[p]; }
        partYours[(size_t) p].process (tl, tr, n);
        yourBuf.addFrom (0, 0, partTmp, 0, 0, n, hear); yourBuf.addFrom (1, 0, partTmp, 1, 0, n, hear);
    }
    arrangement.advance (n);
}

void PanWidthProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    if (n > refBuf.getNumSamples()) { refBuf.setSize (2, n, false, false, true); probBuf.setSize (2, n, false, false, true); yourBuf.setSize (2, n, false, false, true); partTmp.setSize (2, n, false, false, true); }

    const int v = challengeVersion.load();
    if (v != appliedVersion)
    {
        const juce::SpinLock::ScopedTryLockType sl (challengeLock);
        if (sl.isLocked()) { liveChallenge = audioChallenge; appliedVersion = v; problemTools.reset(); problemTools2.reset(); userTools.reset(); resetMeters(); }
    }
    if (meterResetPending.exchange (false)) resetMeters();

    {   // host transport (AUTO)
        bool hp = false;
        if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) hp = pos->getIsPlaying();
        hostPlaying = hp;
        if (hp && ! hostWasPlaying.load() && autoSrc.load()) autoSwitchPending = true;
        hostWasPlaying = hp;
    }
    const bool myMix = modeA.load() == 0;
    const int src = (int) apvts.getRawParameterValue (pid::source)->load();
    const bool partMission = ! myMix && pw::missionAt (liveChallenge.mission).parts;
    const bool internal = ! myMix && (partMission || src != 0);   // Demo / Sample: follows the play button
    if (restartSource.exchange (false)) { arrangement.restart(); samples.restart(); }
    const bool play = playing.load();
    if (internal && ! play && fade <= 0.0f)
    {
        buffer.clear();   // stopped: silence, the material and the meters wait
        return;
    }

    if (myMix) renderMyMix (buffer, n);
    else
    {
    if (partMission) renderParts (n);
    else
    {
        renderSource (buffer, n);
        for (int c = 0; c < 2; ++c) probBuf.copyFrom (c, 0, refBuf, c, 0, n);
        problemTools.process (probBuf, n, liveChallenge.t);
        if (liveChallenge.twoStage) problemTools2.process (probBuf, n, liveChallenge.t2);
        for (int c = 0; c < 2; ++c) yourBuf.copyFrom (c, 0, probBuf, c, 0, n);
        userTools.process (yourBuf, n, userSettings());
    }

    refMeter.process (refBuf.getReadPointer (0), refBuf.getReadPointer (1), n);
    probMeter.process (probBuf.getReadPointer (0), probBuf.getReadPointer (1), n);
    yourMeter.process (yourBuf.getReadPointer (0), yourBuf.getReadPointer (1), n);
    lmProblem.measure (refBuf, probBuf, 2, n);
    lmYours.measure (refBuf, yourBuf, 2, n);
    const bool match = apvts.getRawParameterValue (pid::matchLvl)->load() > 0.5f;
    lmProblem.apply (probBuf, 2, n, match);
    lmYours.apply (yourBuf, 2, n, match);

    const int mon = (int) apvts.getRawParameterValue (pid::monitor)->load();
    const auto& sel = mon == 0 ? refBuf : (mon == 1 ? probBuf : yourBuf);
    for (int c = 0; c < buffer.getNumChannels(); ++c) buffer.copyFrom (c, 0, sel, std::min (c, 1), 0, n);
    }   // Lessons
    if (buffer.getNumChannels() < 2) return;

    float* L = buffer.getWritePointer (0); float* R = buffer.getWritePointer (1);
    if (internal)   // 20 ms fade in / out
    {
        const float step = 1.0f / (float) (0.02 * sr), target = play ? 1.0f : 0.0f;
        for (int i = 0; i < n; ++i) { fade = fade < target ? std::min (target, fade + step) : std::max (target, fade - step); L[i] *= fade; R[i] *= fade; }
    }
    displayMeter.process (L, R, n);
    if (apvts.getRawParameterValue (pid::monoChk)->load() > 0.5f)
        for (int i = 0; i < n; ++i) { const float m = 0.5f * (L[i] + R[i]); L[i] = R[i] = m; }

    int sp = scopePos.load();
    for (int i = 0; i < n; i += 2) { scopeM[(size_t) sp] = 0.5f * (L[i] + R[i]); scopeS[(size_t) sp] = 0.5f * (L[i] - R[i]); sp = (sp + 1) % kScopeSize; }
    scopePos.store (sp);
}

//==============================================================================
jpk::lab::ScoreResult PanWidthProcessor::currentScore() const
{
    using jpk::lab::Criterion; using T = jpk::lab::Text;
    const float k = jpk::lab::toleranceScale (getLevel());
    std::vector<Criterion> c;
    const auto ref = refMeter.read(), you = yourMeter.read();
    auto add = [&] (T name, const char* unit, float r, float y, float tol) { c.push_back ({ name, unit, r, y, tol * k }); };
    const T nBal { "左右バランス", "L/R balance" }, nWid { "広がり（S/M）", "Width (S/M)" }, nCor { "相関", "Correlation" }, nDrop { "モノ化時の低下", "Mono drop" };
    switch (challenge.goal)
    {
        case pw::Goal::Balance:   add (nBal, "dB", ref.balanceDb, you.balanceDb, 1.0f); break;
        case pw::Goal::Width:     add (nWid, "dB", ref.widthDb, you.widthDb, 1.5f); add (nCor, "", ref.correlation, you.correlation, 0.10f); break;
        case pw::Goal::WidthMono: add (nWid, "dB", ref.widthDb, you.widthDb, 1.5f); add (nCor, "", ref.correlation, you.correlation, 0.10f); add (nDrop, "dB", ref.monoDropDb, you.monoDropDb, 1.0f); break;
        case pw::Goal::MonoFix:   add (nCor, "", ref.correlation, you.correlation, 0.10f); add (nDrop, "dB", ref.monoDropDb, you.monoDropDb, 1.0f); break;
        case pw::Goal::MonoKeepWidth: add (nDrop, "dB", ref.monoDropDb, you.monoDropDb, 1.0f); add (nWid, "dB", ref.widthDb, you.widthDb, 2.0f); break;
        case pw::Goal::PartPan:
        {
            // compare as is and mirrored (drummer's vs audience view); keep the better.
            // Centre parts: tolerance 0.08 (they should be centre); panned parts 0.15 (× level).
            std::vector<Criterion> direct, mirror;
            for (int p = 0; p < pw::kParts; ++p)
            {
                const T nm { pw::partName (p, true), pw::partName (p, false) };
                const float r = partRef[(size_t) p].read().position, y = partYours[(size_t) p].read().position;
                const float tol = (pw::isCentrePart (p) ? 0.08f : 0.15f) * k;
                direct.push_back ({ nm, "", r, y, tol });
                mirror.push_back ({ nm, "", -r, y, tol });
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
    // My Mix is what a DAW session opens in (also when it was saved in Lessons: your tool values come back from the snapshot).
    const auto startMode = jpk::lab::ModePrefs::startMode (wrapperType == wrapperType_Standalone);
    modeA = (int) startMode; uiState.setProperty ("mode", (int) startMode, nullptr);
    compareHeld = false; playing = false;
    autoSrc = (bool) uiState.getProperty ("autoSrc", true);
    if (startMode == jpk::lab::Mode::MyMix) jpk::lab::MyMixSnapshot::restore (apvts, uiState);
    else if (! jpk::lab::MyMixSnapshot::has (uiState)) jpk::lab::MyMixSnapshot::save (apvts, uiState, kToolIds);
    challenge = pw::makeChallenge ((int) uiState.getProperty ("mission", 0), (uint32_t) (int) uiState.getProperty ("seed", 1));
    { const juce::SpinLock::ScopedLockType sl (challengeLock); audioChallenge = challenge; }
    ++challengeVersion;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PanWidthProcessor(); }

void PanWidthProcessor::applyAutoSwitch()
{
    if (! autoSwitchPending.exchange (false) || isMyMix() || ! autoSrc.load() || partsActive()) return;
    if ((int) apvts.getRawParameterValue (pid::source)->load() == 0) return;
    playing = false;
    if (auto* p = apvts.getParameter (pid::source)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (0.0f)); p->endChangeGesture(); }
}
