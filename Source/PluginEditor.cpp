// Copyright (c) Johan Plus Kei, Kazufumi Nishida
#include "PluginEditor.h"

using namespace ui;
using namespace jpk::flat;

namespace
{
juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }
juce::String fmt (float v, int dec, const juce::String& unit = {})
{
    if (v <= -59.9f) return u8 ("\xe2\x88\x92\xe2\x88\x9e") + (unit.isEmpty() ? "" : " " + unit);
    return juce::String (v, dec) + (unit.isEmpty() ? "" : " " + unit);
}
}

//==============================================================================
//==============================================================================
void StereoFieldView::update()
{
    for (int a = kTrails - 1; a > 0; --a) { trailM[(size_t) a] = trailM[(size_t) a - 1]; trailS[(size_t) a] = trailS[(size_t) a - 1]; }
    proc.copyScope (m, s);
    // the ring stands still when the host stops calling us: let the picture fade out
    if (m == trailM[0] && s == trailS[0]) ++staleTicks; else staleTicks = 0;
    trailM[0] = m; trailS[0] = s;
    if (staleTicks > 8) { m.fill (0.0f); s.fill (0.0f); for (auto& t : trailM) t.fill (0.0f); for (auto& t : trailS) t.fill (0.0f); }
    repaint();
}

int StereoFieldView::hitMemo (juce::Point<float> pt) const
{
    if (! proc.partsActive()) return -1;
    for (int p = pw::kParts - 1; p >= 0; --p) if (memoRects[(size_t) p].expanded (2.0f).contains (pt)) return p;
    return -1;
}
float StereoFieldView::posForX (float x) const
{
    return juce::jlimit (-1.0f, 1.0f, (x - memoLine.getCentreX()) / (memoLine.getWidth() * 0.5f));
}
void StereoFieldView::mouseMove (const juce::MouseEvent& e) { setMouseCursor (hitMemo (e.position) >= 0 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor); }
void StereoFieldView::mouseDown (const juce::MouseEvent& e) { dragPart = hitMemo (e.position); }
void StereoFieldView::mouseDrag (const juce::MouseEvent& e)
{
    if (dragPart < 0) return;
    float p = posForX (e.position.x);
    if (std::abs (p) < 0.04f) p = 0.0f;   // snaps to C
    proc.memoPos[(size_t) dragPart] = std::round (p * 20.0f) / 20.0f;   // steps of 5 (L5, L10 …)
    repaint();
}
void StereoFieldView::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int p = hitMemo (e.position);
    if (p >= 0) { proc.memoPos[(size_t) p] = PanWidthProcessor::kUnplaced; repaint(); }
}

void StereoFieldView::paint (juce::Graphics& g)
{
    const bool ja = proc.isJapanese();
    auto r = getLocalBounds().toFloat();
    g.setColour (kBg); g.fillRect (r);
    jpk::flat::drawCaps (g, "STEREO FIELD", { 16, 16, 200, 14 });

    struct { bool parts; } mission { proc.partsActive() };
    const bool hide = ! proc.isMyMix() && jpk::lab::hideMetersUntilReveal (proc.getLevel()) && ! proc.revealed;
    auto strip = r.removeFromBottom (mission.parts ? 178.0f : 86.0f).reduced (24.0f, 10.0f);
    juce::Rectangle<float> memoStrip;
    if (mission.parts) memoStrip = strip.removeFromBottom (112.0f);
    auto scope = r.reduced (10.0f); scope.removeFromTop (26.0f);

    // goniometer: x = −S so that L is upper-left and R upper-right, y = M (up); 45° guides = hard L / hard R
    const float rad = std::min (scope.getWidth() * 0.5f, scope.getHeight()) - 16.0f;
    const juce::Point<float> o (scope.getCentreX(), scope.getBottom() - 6.0f);
    g.setColour (kLine.brighter (0.2f));
    g.drawLine (o.x, o.y, o.x, o.y - rad, 1.0f);
    g.drawLine (o.x, o.y, o.x - rad * 0.7071f, o.y - rad * 0.7071f, 1.0f);
    g.drawLine (o.x, o.y, o.x + rad * 0.7071f, o.y - rad * 0.7071f, 1.0f);
    g.drawLine (o.x - rad, o.y, o.x + rad, o.y, 1.0f);
    juce::Path arc; arc.addCentredArc (o.x, o.y, rad, rad, 0.0f, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, true);
    g.strokePath (arc, juce::PathStrokeType (1.0f));
    g.setColour (kMuted); g.setFont (uiFont (11.0f, true));
    g.drawText ("L", juce::Rectangle<float> (o.x - rad * 0.7071f - 22.0f, o.y - rad * 0.7071f - 22.0f, 20.0f, 20.0f), juce::Justification::centred);
    g.drawText ("R", juce::Rectangle<float> (o.x + rad * 0.7071f + 2.0f, o.y - rad * 0.7071f - 22.0f, 20.0f, 20.0f), juce::Justification::centred);
    g.drawText ("M", juce::Rectangle<float> (o.x - 10.0f, o.y - rad - 20.0f, 20.0f, 18.0f), juce::Justification::centred);
    g.setFont (uiFont (11.0f));
    g.drawText (u8 (ja ? "逆相" : "out of phase"), juce::Rectangle<float> (o.x - rad, o.y - 18.0f, 90.0f, 16.0f), juce::Justification::left);
    g.drawText (u8 (ja ? "逆相" : "out of phase"), juce::Rectangle<float> (o.x + rad - 90.0f, o.y - 18.0f, 90.0f, 16.0f), juce::Justification::right);

    if (hide)
    {
        g.setColour (kMuted); g.setFont (uiFont (12.0f));
        g.drawFittedText (u8 (ja ? "上級：耳で判断します。表示は［答え合わせ］のあとに出ます。" : "Advanced: judge by ear. The display appears after Reveal."),
                          scope.toNearestInt(), juce::Justification::centred, 2);
    }
    else
    {
        float peak = 0.0f;
        for (int i = 0; i < PanWidthProcessor::kScopeSize; ++i) peak = std::max (peak, std::abs (m[(size_t) i]) + std::abs (s[(size_t) i]));
        if (peak < 0.001f)   // -60 dB: say so, instead of an empty half circle
        {
            g.setColour (kMuted); g.setFont (uiFont (12.0f, true));
            g.drawText (u8 (ja ? "信号がありません" : "No signal"), juce::Rectangle<float> (o.x - 120.0f, o.y - rad * 0.5f - 10.0f, 240.0f, 20.0f), juce::Justification::centred);
        }
        else
        {
            // fixed scale, so the size follows the level: a −6 dBFS peak reaches the rim, louder samples stay on it
            const float k = rad * 2.0f;
            auto pointOf = [&] (float mm, float ss)
            {
                if (mm < 0.0f) { mm = -mm; ss = -ss; }   // fold to the upper half (half-plane goniometer)
                const float len = std::sqrt (mm * mm + ss * ss) * k, lim = len > rad ? rad / len : 1.0f;
                return juce::Point<float> (o.x - ss * k * lim, o.y - mm * k * lim);   // S = (L−R)/2 > 0 means left
            };
            // afterglow: older frames first, fainter
            for (int age = kTrails - 1; age > 0; --age)
            {
                g.setColour (kAccent.withAlpha (0.20f / (float) age));
                for (int i = 0; i < PanWidthProcessor::kScopeSize; i += 2)
                {
                    const auto pt = pointOf (trailM[(size_t) age][(size_t) i], trailS[(size_t) age][(size_t) i]);
                    g.fillRect (pt.x - 1.5f, pt.y - 1.5f, 3.0f, 3.0f);
                }
            }
            // trace of the current frame: lines join neighbouring samples (also visible for a mono signal, which lies on the M axis)
            juce::Path trace;
            for (int i = 0; i < PanWidthProcessor::kScopeSize; ++i)
            {
                const auto pt = pointOf (m[(size_t) i], s[(size_t) i]);
                if (i == 0 || (m[(size_t) i] < 0.0f) != (m[(size_t) i - 1] < 0.0f)) trace.startNewSubPath (pt); else trace.lineTo (pt);
            }
            g.setColour (kAccent.withAlpha (0.35f));
            g.strokePath (trace, juce::PathStrokeType (1.2f));
            g.setColour (kAccent.withAlpha (0.95f));
            for (int i = 0; i < PanWidthProcessor::kScopeSize; ++i)
            {
                const auto pt = pointOf (m[(size_t) i], s[(size_t) i]);
                g.fillRect (pt.x - 1.25f, pt.y - 1.25f, 2.5f, 2.5f);
            }
        }
    }

    // position strip(s): L … C … R
    auto drawLine = [&] (juce::Rectangle<float> st, float yLine, const juce::String& caption)
    {
        g.setColour (kLine.brighter (0.35f)); g.drawLine (st.getX(), yLine, st.getRight(), yLine, 2.0f);
        for (int t = -4; t <= 4; ++t)
        {
            const float x = st.getCentreX() + st.getWidth() * 0.5f * t / 4.0f;
            g.drawLine (x, yLine - (t == 0 ? 9.0f : 4.0f), x, yLine + (t == 0 ? 9.0f : 4.0f), t == 0 ? 2.0f : 1.0f);
        }
        g.setColour (kMuted); g.setFont (uiFont (11.0f, true));
        g.drawText ("L100", juce::Rectangle<float> (st.getX() - 20.0f, yLine + 8.0f, 50.0f, 16.0f), juce::Justification::left);
        g.drawText ("C", juce::Rectangle<float> (st.getCentreX() - 10.0f, yLine + 8.0f, 20.0f, 16.0f), juce::Justification::centred);
        g.drawText ("R100", juce::Rectangle<float> (st.getRight() - 30.0f, yLine + 8.0f, 50.0f, 16.0f), juce::Justification::right);
        if (caption.isNotEmpty()) g.drawText (caption, juce::Rectangle<float> (st.getX() - 20.0f, yLine - 26.0f, 300.0f, 14.0f), juce::Justification::left);
    };
    const float y = strip.getBottom() - 26.0f;
    drawLine (strip, y, mission.parts ? u8 (ja ? "あなた（ノブの位置）" : "Yours (knob positions)") : juce::String());
    auto xOf = [&] (float p) { return strip.getCentreX() + strip.getWidth() * 0.5f * juce::jlimit (-1.0f, 1.0f, p); };
    g.setFont (uiFont (11.0f, true));
    if (mission.parts)
    {
        // your part positions (knob values); reference positions only after Reveal
        // labels stacked so that they don't overlap: each goes on the lowest row with room
        std::array<float, pw::kParts> rowEnd; rowEnd.fill (-1.0e9f);
        std::array<int, pw::kParts> order {}; for (int p = 0; p < pw::kParts; ++p) order[(size_t) p] = p;
        auto posOf = [&] (int p) { return proc.apvts.getRawParameterValue (pid::partPan (p))->load(); };
        std::sort (order.begin(), order.end(), [&] (int a, int b) { return posOf (a) < posOf (b); });
        for (int p : order)
        {
            const float x = xOf (posOf (p));
            int row = 0; while (row < 3 && rowEnd[(size_t) row] > x - 74.0f) ++row;
            rowEnd[(size_t) row] = x;
            const float yy = y - 16.0f - (float) row * 15.0f;
            g.setColour (kAccent); g.fillEllipse (x - 5.0f, y - 5.0f, 10.0f, 10.0f);
            g.drawLine (x, y - 5.0f, x, yy + 6.0f, 0.8f);
            g.setColour (kBg.withAlpha (0.8f)); g.fillRect (juce::Rectangle<float> (x - 36.0f, yy - 7.0f, 72.0f, 13.0f));
            g.setColour (kAccent);
            g.drawText (u8 (pw::partName (p, ja)), juce::Rectangle<float> (x - 40.0f, yy - 8.0f, 80.0f, 14.0f), juce::Justification::centred);
            if (proc.revealed)
            {
                const float rx = xOf (proc.getChallenge().partPan[(size_t) p]);
                g.setColour (kClean); g.drawEllipse (rx - 6.0f, y - 6.0f, 12.0f, 12.0f, 1.5f);
            }
        }
    }
    if (mission.parts)
    {
        // reference memo: tags start in a tray below the line; drag them up to where you hear each part in the reference
        const float ym = memoStrip.getY() + 76.0f;
        memoLine = juce::Rectangle<float> (strip.getX(), ym - 12.0f, strip.getWidth(), 24.0f);
        drawLine (juce::Rectangle<float> (strip.getX(), memoStrip.getY(), strip.getWidth(), memoStrip.getHeight()), ym, juce::String());
        g.setColour (kGold); g.setFont (uiFont (11.0f, true));
        g.drawText (u8 (ja ? "お手本メモ：聴こえた位置へパート名をドラッグ（ダブルクリックで戻す）" : "Reference memo: drag each name to where you hear it (double-click = back)"),
                    juce::Rectangle<float> (strip.getX() - 20.0f, memoStrip.getY(), 520.0f, 14.0f), juce::Justification::left);
        auto xm = [&] (float p) { return strip.getCentreX() + strip.getWidth() * 0.5f * juce::jlimit (-1.0f, 1.0f, p); };
        std::array<int, pw::kParts> order {}; for (int p = 0; p < pw::kParts; ++p) order[(size_t) p] = p;
        std::sort (order.begin(), order.end(), [&] (int a, int b) { return proc.memoPos[(size_t) a] < proc.memoPos[(size_t) b]; });
        std::array<float, pw::kParts> rowEnd; rowEnd.fill (-1.0e9f);
        const float trayW = strip.getWidth() / (float) pw::kParts;
        g.setFont (uiFont (11.0f, true));
        for (int p : order)
        {
            const bool placed = proc.memoPos[(size_t) p] < PanWidthProcessor::kUnplaced;
            juce::Rectangle<float> tag;
            if (placed)
            {
                const float x = xm (proc.memoPos[(size_t) p]);
                int row = 0; while (row < 3 && rowEnd[(size_t) row] > x - 64.0f) ++row;
                rowEnd[(size_t) row] = x;
                tag = { x - 30.0f, ym - 22.0f - row * 15.0f - 7.0f, 60.0f, 14.0f };
                g.setColour (kGold); g.drawLine (x, ym, x, tag.getBottom(), 0.8f); g.fillEllipse (x - 3.0f, ym - 3.0f, 6.0f, 6.0f);
            }
            else
                tag = { strip.getX() + trayW * (float) p + trayW * 0.5f - 30.0f, ym + 28.0f, 60.0f, 15.0f };
            memoRects[(size_t) p] = tag;
            g.setColour (kGold.withAlpha (p == dragPart ? 0.55f : (placed ? 0.25f : 0.12f))); g.fillRect (tag);
            g.setColour (placed ? kGold : kGold.withAlpha (0.75f));
            g.drawText (u8 (pw::partName (p, ja)), tag, juce::Justification::centred);
        }
    }
    else if (! hide)
    {
        g.setColour (kAccent);
        const float x = xOf (proc.displayReading().position);
        g.fillEllipse (x - 6.0f, y - 6.0f, 12.0f, 12.0f);
        g.drawText (u8 (ja ? "いま聴いている音の重心" : "balance of what you hear"), juce::Rectangle<float> (x - 90.0f, y - 26.0f, 180.0f, 14.0f), juce::Justification::centred);
    }
}

//==============================================================================
PanWidthView::PanWidthView (PanWidthProcessor& p) : proc (p), field (p)
{
    setLookAndFeel (&lnf);
    auto& s = proc.apvts;
    addAndMakeVisible (field);
    for (auto* c : std::initializer_list<juce::Component*> { &picker, &modeMyBtn, &modeLessonBtn, &compareBtn, &prevBtn, &nextBtn, &retryBtn, &newBtn, &langBtn, &helpBtn,
                                                              &levelBtn[0], &levelBtn[1], &levelBtn[2], &stopBtn, &srcBtn[0], &srcBtn[1], &srcBtn[2], &sampleBtn,
                                                              &monBtns[0], &monBtns[1], &monBtns[2], &monBtns[3], &matchBtn, &hintBtn, &roleBtn, &judgeBtn, &revealBtn, &liveBtn, &polBtn, &zoom, &credit })
        addAndMakeVisible (c);
    for (auto& b : soloBtns) addChildComponent (b);

    helpBtn.setClickingTogglesState (true); helpBtn.setToggleState (true, juce::dontSendNotification);
    helpBtn.onClick = [this] { helpOn = helpBtn.getToggleState(); help.hide(); repaint(); };
    prevBtn.setIcon (FB::Icon::Prev); nextBtn.setIcon (FB::Icon::Next); retryBtn.setIcon (FB::Icon::Retry);
    picker.onSelect = [this] (int i) { if (i != proc.getMission()) { proc.setMission (i); refreshTexts(); } };
    for (int i = 0; i < 3; ++i) levelBtn[i].onClick = [this, i] { proc.setLevel (i); refreshTexts(); };
    retryBtn.onClick = [this] { proc.retry(); };
    newBtn.onClick   = [this] { proc.newChallenge(); refreshTexts(); };
    prevBtn.onClick  = [this] { if (proc.getMission() > 0) { proc.setMission (proc.getMission() - 1); refreshTexts(); } };
    nextBtn.onClick  = [this] { proc.setMission ((proc.getMission() + 1) % pw::numMissions()); refreshTexts(); };
    revealBtn.setClickingTogglesState (true);
    revealBtn.onClick = [this] { proc.revealed = revealBtn.getToggleState(); refreshTexts(); };
    langBtn.onClick  = [this] { proc.setJapanese (! proc.isJapanese()); refreshTexts(); };
    hintBtn.onClick  = [this] { if (proc.hints.opened < 2) proc.getProgress().noteHints (pw::missionAt (proc.getMission()).code, proc.hints.openNext()); refreshTexts(); };
    lastHash = toolsHash();
    judgeBtn.setToggleState (true, juce::dontSendNotification); judgeBtn.onClick = [this] { judge(); };
    liveBtn.setClickingTogglesState (true);
    liveBtn.onClick = [this] { proc.setLiveScore (liveBtn.getToggleState()); refreshTexts(); };
    for (int i = 0; i < pw::kParts; ++i)
    {
        auto& b = soloBtns[(size_t) i];
        b.setButtonText ("SOLO"); b.setClickingTogglesState (true); b.setTracking (0.04f);
        b.onClick = [this, i] { const int bit = 1 << i; proc.soloMask = soloBtns[(size_t) i].getToggleState() ? (proc.soloMask.load() | bit) : (proc.soloMask.load() & ~bit); };
    }
    modeMyBtn.onClick = [this] { proc.setMode (jpk::lab::Mode::MyMix); applyMode(); };
    modeLessonBtn.onClick = [this] { proc.setMode (jpk::lab::Mode::Lessons); applyMode(); };
    compareBtn.onStateChange = [this] { proc.compareHeld = compareBtn.isDown(); };
    roleBtn.onClick = [this]
    {
        juce::PopupMenu m;
        for (int i = 0; i < jpk::lab::kNumRoles; ++i) m.addItem (i + 1, u8 (jpk::lab::roleName (i, false)), true, i == proc.getRole());
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&roleBtn), [this] (int r) { if (r > 0) { proc.setRole (r - 1); refreshTexts(); } });
    };

    addChildComponent (sourceBox);
    sourceBox.addItemList ({ "Input", "Demo", "Sample" }, 1);
    aSource = std::make_unique<CA> (s, pid::source, sourceBox);
    stopBtn.onClick = [this] { proc.setPlaying (! proc.isPlaying()); };
    srcBtn[0].onClick = [this] { setSource (1); };
    srcBtn[1].onClick = [this] { setSource (0); };
    srcBtn[2].onClick = [this] { setSource (2); };
    sampleBtn.setTracking (0.02f);
    for (auto& b : srcBtn) { b.setTracking (0.02f); b.setShowDot (false); }
    for (auto& b : soloBtns) b.setShowDot (false);
    sampleBtn.onClick = [this]
    {
        refreshSampleList();
        juce::PopupMenu m;
        for (int i = 0; i < sampleFiles.size(); ++i) m.addItem (i + 1, sampleFiles[i].getFileNameWithoutExtension(), true, sampleFiles[i].getFileNameWithoutExtension() == proc.getSamples().name());
        m.addSeparator();
        m.addItem (1000, tr ("素材フォルダを開く…", "Open the sample folder..."));
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&sampleBtn), [this] (int r)
        {
            if (r >= 1 && r <= sampleFiles.size()) proc.loadSample (sampleFiles[r - 1]);
            else if (r == 1000) { jpk::SampleSource::defaultFolder().createDirectory(); jpk::SampleSource::defaultFolder().startAsProcess(); }
        });
    };
    for (int i = 0; i < 3; ++i) monBtns[(size_t) i].onClick = [this, i] { setMonitor (i); };
    monBtns[3].setClickingTogglesState (true);
    aMono = std::make_unique<BA> (s, pid::monoChk, monBtns[3]);
    for (auto& b : monBtns) b.setTracking (0.04f);
    matchBtn.setTracking (0.04f); polBtn.setTracking (0.04f);
    matchBtn.onClick = [this] { if (auto* pr = proc.apvts.getParameter (pid::matchLvl)) pr->setValueNotifyingHost (pr->getValue() > 0.5f ? 0.0f : 1.0f); };
    polBtn.setClickingTogglesState (true);
    aPol = std::make_unique<BA> (s, pid::polR, polBtn);

    const char* ids[4] { pid::pan, pid::width, pid::delayL, pid::delayR };
    const char* names[4] { "PAN", "WIDTH", "L DELAY", "R DELAY" };
    const char* units[4] { "", "%", "ms", "ms" };
    for (int i = 0; i < 4 + pw::kParts; ++i)
    {
        const bool part = i >= 4;
        knobs[(size_t) i] = std::make_unique<AK> (part ? AK::Size::Medium : (i < 2 ? AK::Size::Large : AK::Size::Small));
        auto& k = *knobs[(size_t) i];
        k.setBipolar (part || i < 2);
        if (! part) k.setCaption (names[i], units[i]);
        addAndMakeVisible (k);
        knobAtt[(size_t) i] = std::make_unique<SA> (s, part ? pid::partPan (i - 4) : ids[i], k);
        k.setDoubleClickReturnValue (true, i == 1 ? 100.0 : 0.0);   // start value: centre / 100 % / 0 ms
    }
    addAndMakeVisible (help);
    setupHelp();
    help.toFront (false);
    refreshSampleList();
    refreshTexts();
    startTimerHz (30);
}

PanWidthView::~PanWidthView() { proc.compareHeld = false; stopTimer(); setLookAndFeel (nullptr); }

void PanWidthView::setMonitor (int m)
{
    if (auto* prm = proc.apvts.getParameter (pid::monitor)) { prm->beginChangeGesture(); prm->setValueNotifyingHost (prm->convertTo0to1 ((float) m)); prm->endChangeGesture(); }
}
void PanWidthView::setSource (int sv)
{
    if (auto* prm = proc.apvts.getParameter (pid::source)) { prm->beginChangeGesture(); prm->setValueNotifyingHost (prm->convertTo0to1 ((float) sv)); prm->endChangeGesture(); }
    refreshTexts();
}

void PanWidthView::refreshPicker()
{
    std::vector<LessonPicker::Item> items;
    for (int i = 0; i < pw::numMissions(); ++i)
    {
        const auto& m = pw::missionAt (i);
        items.push_back ({ m.code, m.title.get (ja()), proc.getProgress().isPassed (m.code) });
    }
    picker.set (std::move (items), proc.getMission());
}

void PanWidthView::refreshSampleList()
{
    const auto files = jpk::SampleSource::listFiles();
    if (files == sampleFiles) return;
    sampleFiles = files;
}

void PanWidthView::refreshTexts()
{
    if (! proc.isMyMix())
    {   // MISSION: goal + first move + JUDGE as up to 4 numbered steps, control names in bold
        const bool j = ja(); const auto& m = pw::missionAt (proc.getMission());
        const juce::StringArray terms { "JUDGE", "Pan", "Width", "WIDTH", "MONO", "L DELAY", "R DELAY", "Haas", juce::String::fromUTF8 ("［お手本］"), juce::String::fromUTF8 ("［課題］"), juce::String::fromUTF8 ("［あなた］"), "Reference", "Problem", "Yours", "Polarity", juce::String::fromUTF8 ("逆相") };
        std::vector<juce::String> v { m.goal.get (j) };
        for (auto& s : jpk::flat::splitSteps (m.how.get (j), 2)) v.push_back (s);
        if (m.kind != pw::Goal::Free) v.push_back (j ? juce::String::fromUTF8 ("**JUDGE** を押す") : juce::String ("Press **JUDGE**"));
        while (v.size() > 4) { v[v.size() - 2] += " " + v.back(); v.pop_back(); }
        for (auto& s : v) s = jpk::flat::boldTerms (s, terms);
        stepList.setSteps (v);
    }
    const bool parts = proc.partsActive();
    refreshPicker();
    for (int i = 0; i < 3; ++i) levelBtn[i].setToggleState (i == proc.getLevel(), juce::dontSendNotification);
    prevBtn.setEnabled (proc.getMission() > 0);
    revealBtn.setToggleState (proc.revealed, juce::dontSendNotification);
    langBtn.setButtonText (ja() ? "JA" : "EN");
    hintBtn.setButtonText ("HINT " + juce::String (std::min (2, proc.hints.opened)) + " / 2");
    hintBtn.setEnabled (proc.hints.opened < 2);
    liveBtn.setToggleState (proc.isLiveScore(), juce::dontSendNotification);
    roleBtn.setButtonText (u8 (jpk::lab::roleName (proc.getRole(), false)));
    for (int i = 0; i < pw::kParts; ++i)
    {
        knobs[(size_t) (4 + i)]->setCaption (u8 (pw::partName (i, false)));
        soloBtns[(size_t) i].setToggleState ((proc.soloMask.load() >> i) & 1, juce::dontSendNotification);
    }
    srcBtn[0].setEnabled (! parts); srcBtn[1].setEnabled (! parts); srcBtn[2].setEnabled (! parts);
    lastSeed = proc.getChallenge().seed;
    applyMode();
    resized();
    repaint();
    juce::ignoreUnused (parts);
}

// Visibility of everything that belongs to one mode only.
void PanWidthView::applyMode()
{
    const bool mm = proc.isMyMix(), parts = proc.partsActive();
    lastMode = mm ? 0 : 1;
    modeMyBtn.setToggleState (mm, juce::dontSendNotification);
    modeLessonBtn.setToggleState (! mm, juce::dontSendNotification);
    for (auto* c : std::initializer_list<juce::Component*> { &prevBtn, &picker, &nextBtn, &levelBtn[0], &levelBtn[1], &levelBtn[2], &retryBtn, &newBtn, &revealBtn, &judgeBtn, &liveBtn, &hintBtn,
                                                              &stopBtn, &srcBtn[0], &srcBtn[1], &srcBtn[2], &sampleBtn, &monBtns[0], &monBtns[1], &monBtns[2] })
        c->setVisible (! mm);
    judgeBtn.setVisible (! mm && ! proc.isLiveScore());
    compareBtn.setVisible (mm); roleBtn.setVisible (mm);
    for (int i = 0; i < pw::kParts; ++i) { soloBtns[(size_t) i].setVisible (parts); knobs[(size_t) (4 + i)]->setVisible (parts); }
    for (int i = 0; i < 4; ++i) knobs[(size_t) i]->setVisible (! parts);
    polBtn.setVisible (! parts);
    resized(); repaint();
}

void PanWidthView::timerCallback()
{
    if (lastMode != (proc.isMyMix() ? 0 : 1)) refreshTexts();
    proc.applyAutoSwitch();
    if (proc.isMyMix()) guide = proc.guideItems();
    shown = proc.displayReading();
    refR = proc.refReading(); probR = proc.problemReading(); yourR = proc.yourReading();   // My Mix: refR = input, yourR = output
    score = proc.currentScore();
    const int mi = proc.getMission();
    const double now = juce::Time::getMillisecondCounterHiRes();
    const float h = toolsHash();
    if (h != lastHash) { lastHash = h; proc.lastToolChange = now; if (proc.hasJudged) proc.judgedStale = true; }
    if (proc.judgePendingAt > 0.0 && now >= proc.judgePendingAt) judge();
    const bool passedNow = ! proc.isMyMix() && proc.isLiveScore() ? (score.valid && score.passed) : (proc.hasJudged && ! proc.judgedStale && proc.judged.passed);
    if (passedNow && ! proc.getProgress().isPassed (pw::missionAt (mi).code)) { proc.getProgress().markPassed (pw::missionAt (mi).code); refreshPicker(); }
    judgeBtn.setEnabled (proc.judgePendingAt <= 0.0);
    if (mi != lastMission || proc.getChallenge().seed != lastSeed) { lastMission = mi; refreshTexts(); }
    const int mon = (int) proc.apvts.getRawParameterValue (pid::monitor)->load();
    for (int i = 0; i < 3; ++i) monBtns[(size_t) i].setToggleState (i == mon, juce::dontSendNotification);
    matchBtn.setToggleState (proc.apvts.getRawParameterValue (pid::matchLvl)->load() > 0.5f, juce::dontSendNotification);

    const int src = (int) proc.apvts.getRawParameterValue (pid::source)->load();
    const bool parts = proc.partsActive();
    const bool internal = ! proc.isMyMix() && (parts || src != 0);
    srcBtn[0].setSkin (src == 1 && ! parts ? FB::Skin::Hot : FB::Skin::Panel); srcBtn[1].setSkin (src == 0 && ! parts ? FB::Skin::Hot : FB::Skin::Panel); srcBtn[2].setSkin (src == 2 && ! parts ? FB::Skin::Hot : FB::Skin::Panel);
    srcBtn[0].setToggleState (src == 1 && ! parts, juce::dontSendNotification); srcBtn[1].setToggleState (src == 0 && ! parts, juce::dontSendNotification); srcBtn[2].setToggleState (src == 2 && ! parts, juce::dontSendNotification);
    const bool pl = proc.isPlaying() && internal;
    stopBtn.setIcon (pl ? FB::Icon::Stop : FB::Icon::Play); stopBtn.setSmallCaption (pl ? "STOP" : "PLAY"); stopBtn.setEnabled (internal);
    sampleBtn.setVisible (! proc.isMyMix() && src == 2 && ! parts);
    sampleBtn.setButtonText (proc.getSamples().name().isEmpty() ? juce::String ("CHOOSE MATERIAL") : proc.getSamples().name());
    if (++sampleTick % 60 == 0) refreshSampleList();
    field.update();
    repaint (cardArea); repaint (readoutArea); repaint (judgeArea);
}

float PanWidthView::toolsHash() const
{
    float h = 0.0f, k = 1.0f;
    for (auto* id : { pid::pan, pid::width, pid::delayL, pid::delayR, pid::polR }) { h += k * proc.apvts.getRawParameterValue (id)->load(); k *= 1.37f; }
    for (int i = 0; i < pw::kParts; ++i) { h += k * proc.apvts.getRawParameterValue (pid::partPan (i))->load(); k *= 1.37f; }
    return h;
}

// Judge: the result is taken once the 3 s measuring window has settled after your last change.
void PanWidthView::judge()
{
    const double now = juce::Time::getMillisecondCounterHiRes(), ready = proc.lastToolChange + 3200.0;
    if (now < ready) { proc.judgePendingAt = ready; repaint(); return; }
    proc.judgePendingAt = 0.0;
    const auto sc = proc.currentScore();
    if (! sc.valid) { proc.hasJudged = false; repaint(); return; }
    proc.judged = sc; proc.hasJudged = true; proc.judgedStale = false;
    repaint();
}

//==============================================================================
void PanWidthView::paint (juce::Graphics& g)
{
    g.fillAll (col::bg);
    drawTopBar (g, barArea);
    {   // brand
        auto b = barArea.reduced (12, 0).withWidth (224);
        g.setColour (col::text); g.setFont (caps (14.0f, 0.08f));
        g.drawText ("MSN065 PAN & WIDTH", b.removeFromTop (barArea.getHeight() / 2 + 4).withTrimmedTop (4), juce::Justification::bottomLeft, false);
        g.setColour (col::sub); g.setFont (sans (11.0f));
        g.drawText (u8 ("Mix Study Note \xc2\xb7 Stereo \xc2\xb7 v" JucePlugin_VersionString), b, juce::Justification::topLeft, false);
    }
    for (int i = 0; i < 4; ++i) if (sepX[i] > 0) drawBarSeparator (g, sepX[i], barArea);
    drawPanel (g, cardArea);
    if (proc.isMyMix()) paintLeftMyMix (g); else paintLeftLesson (g);
    drawPanel (g, fieldArea);
    paintTools (g);
    paintReadout (g);
    if (proc.isMyMix()) paintGuide (g); else paintJudge (g);
}

juce::String PanWidthView::criteriaText() const
{
    const auto& m = pw::missionAt (proc.getMission());
    if (m.parts)
    {
        const float k = jpk::lab::toleranceScale (proc.getLevel());
        return tr ("真ん中のパートは C±", "centre parts C±") + juce::String (juce::roundToInt (8 * k))
             + tr ("、振るパートはお手本との差 ±", ", panned parts within ±") + juce::String (juce::roundToInt (15 * k))
             + tr ("（左右反転も可）", " of the reference (mirrored also OK)");
    }
    juce::StringArray s;
    for (const auto& it : score.items)
        s.add (it.name.get (ja()) + tr ("の差 ±", " within ±") + juce::String (it.tolerance, it.unit.isEmpty() ? 2 : 1) + (it.unit.isEmpty() ? "" : " " + it.unit));
    return s.isEmpty() ? tr ("音を再生すると表示します", "shown when sound plays") : s.joinIntoString (tr ("、", ", "));
}

juce::String PanWidthView::coachText (const jpk::lab::ScoreResult& sc) const
{
    const auto& m = pw::missionAt (proc.getMission());
    if (! sc.valid) return {};
    if (sc.passed) return tr ("合格！ 解説：", "Passed! Why: ") + m.explain.get (ja());
    if (jpk::lab::hideMetersUntilReveal (proc.getLevel()) && ! proc.revealed)
        return tr ("［REFERENCE］と［YOURS］を何度か切り替えて、違いを耳で探しましょう。", "Switch REFERENCE / YOURS a few times and find the difference by ear.");
    const jpk::lab::Criterion* worst = nullptr;
    for (const auto& it : sc.items)
        if (! it.ok() && (worst == nullptr || std::abs (it.error()) / it.tolerance > std::abs (worst->error()) / worst->tolerance)) worst = &it;
    if (worst == nullptr) return {};
    const bool more = worst->error() > 0.0f;
    const juce::String name = worst->name.get (ja());
    if (m.parts)
        return name + tr (more ? " がお手本より右にあります。" : " がお手本より左にあります。", more ? " sits right of the reference." : " sits left of the reference.");
    const juce::String key (worst->name.en);
    if (key == "L/R balance") return tr (more ? "お手本より右に寄っています。" : "お手本より左に寄っています。", more ? "Leans right of the reference." : "Leans left of the reference.");
    if (key == "Width (S/M)") return tr (more ? "お手本より広すぎます。" : "お手本より狭いです。", more ? "Wider than the reference." : "Narrower than the reference.");
    if (key == "Correlation") return tr (more ? "お手本よりモノに近い（狭い）です。" : "左右がお手本よりばらばら（広い・逆相気味）です。［MONO］で確かめて。",
                                         more ? "Closer to mono (narrower) than the reference." : "L and R are less alike than the reference (wide or out of phase). Check in MONO.");
    if (key == "Mono drop") return tr (more ? "モノにしたときの音量が、お手本より下がりにくい（狭すぎ）。" : "モノにすると、お手本より音量が下がります。［MONO］で何が消えるか聴いて。",
                                       more ? "Holds up in mono better than the reference (too narrow)." : "Drops more in mono than the reference. Listen in MONO: what disappears?");
    return {};
}

void PanWidthView::paintLeftLesson (juce::Graphics& g)
{
    const auto& m = pw::missionAt (proc.getMission());
    const bool j = ja();
    g.setColour (col::target); g.setFont (mono (13.0f, true));
    static const char* const kLv[] = { "BEG", "INT", "ADV" };
    g.drawText (juce::String (m.code) + u8 (" \xc2\xb7 ") + kLv[proc.getLevel()], codeR, juce::Justification::centredLeft, false);
    drawLines (g, m.title.get (j), titleR, sans (18.0f, true), col::text, 2, 1.4f);
    drawCaps (g, "MISSION", missionLabelR);
    stepList.paint (g, goalR);
    {
        g.setColour (col::target); g.fillRect (critR.getX(), critR.getY(), 3, critR.getHeight());
        auto c = critR.withTrimmedLeft (13);
        drawCaps (g, "PASS CRITERIA", c.removeFromTop (18), col::target);
        drawLines (g, criteriaText(), c, sans (12.0f), col::target, 3, 1.3f);
    }
    drawCaps (g, "SOURCE", sourceLabelR);
    if (proc.partsActive()) { g.setColour (col::target); g.setFont (sans (11.0f)); g.drawText (tr ("この課題は内蔵の編成", "This mission uses the built-in band"), sourceLabelR.withTrimmedLeft (60), juce::Justification::centredRight, false); }
    {
        auto a = autoR; auto box = a.removeFromLeft (14).withSizeKeepingCentre (11, 11).toFloat();
        if (proc.isAutoSource()) { g.setColour (col::text); g.fillRect (box); } else { g.setColour (col::sub); g.drawRect (box, 1.0f); }
        g.setColour (col::sub); g.setFont (sans (11.0f));
        g.drawText (u8 ("AUTO \xc2\xb7 DAW PLAY \xe2\x86\x92 TRACK"), a.withTrimmedLeft (6), juce::Justification::centredLeft, false);
    }
    drawCaps (g, "MONITOR", listenLabelR);
    if (proc.hints.opened > 0)
    {
        const auto& c = proc.getChallenge();
        juce::String h;
        for (int i = 0; i < std::min (proc.hints.opened, (int) m.hints.size()); ++i)
            h << m.hints[(size_t) i].get (j).replace ("{v}", m.kind == pw::Goal::Free ? pw::probName (c.prob, j) : pw::answerHint (c, j)) << "\n";
        auto r = hintTextR;
        drawCaps (g, "HINT " + juce::String (std::min (2, proc.hints.opened)), r.removeFromTop (14), col::target);
        drawLines (g, h.trimEnd(), r, sans (12.0f), col::text, 5, 1.3f);
    }
    {
        const int total = pw::numMissions();
        int passed = 0;
        for (int i = 0; i < total; ++i) if (proc.getProgress().isPassed (pw::missionAt (i).code)) ++passed;
        g.setColour (col::ring); g.fillRect (progBarR);
        g.setColour (col::sub); g.fillRect (progBarR.withWidth (progBarR.getWidth() * passed / juce::jmax (1, total)));
        g.setFont (sans (11.0f)); g.drawText ("COURSE " + juce::String (passed) + " / " + juce::String (total), progLabelR, juce::Justification::centredLeft, false);
    }
}

void PanWidthView::paintLeftMyMix (juce::Graphics& g)
{
    const bool j = ja();
    g.setColour (col::target); g.setFont (mono (13.0f, true)); g.drawText ("MY MIX", codeR, juce::Justification::centredLeft, false);
    drawLines (g, tr ("自分の曲のパンと幅", "Pan & width of your track"), titleR, sans (18.0f, true), col::text, 2, 1.4f);
    drawLines (g, tr ("DAW の入力にそのままかかります。点数や判定はありません。PAN・WIDTH・DELAY で整え、ランプとメーターで確認します。",
                      "Runs on the DAW input as a real processor. No score, no judging. Set PAN, WIDTH and DELAY, and check the lamps and meters."),
               descR, sans (13.0f), col::sub, 5, 1.3f);
    drawCaps (g, "TRACK ROLE", roleLabelR);
    drawCaps (g, "CHECKPOINTS", checkR.withHeight (14));
    auto r = checkR.withTrimmedTop (22);
    for (const auto& it : guide)
    {
        auto row = r.removeFromTop (28);
        if (row.getHeight() < 28) break;
        const auto dot = row.removeFromLeft (20).toFloat();
        drawDot (g, dot.getCentreX(), dot.getCentreY(), 10.0f, jpk::lab::lampColour (it.lamp));
        auto vr = row.removeFromRight (84);
        g.setColour (col::text); g.setFont (sans (13.0f)); g.drawText (it.name.get (j), row, juce::Justification::centredLeft, false);
        g.setColour (col::sub); g.setFont (mono (12.0f)); g.drawText (it.value.isEmpty() ? u8 ("\xe2\x80\x94") : it.value, vr, juce::Justification::centredRight, false);
    }
    drawCaps (g, "LISTEN", listenLabelR);
    drawLines (g, tr ("入力は DAW のトラックに固定です。上の［HOLD: HEAR INPUT］で処理前と比べられます（音量は処理後にそろえます）。",
                      "The input is the DAW track. Hold HOLD: HEAR INPUT in the top bar to compare with the unprocessed sound (level matched)."),
               noteR, sans (11.0f), col::sub, 4, 1.3f);
}

void PanWidthView::paintGuide (juce::Graphics& g)
{
    drawPanel (g, judgeArea);
    drawCaps (g, "GUIDE", { judgeArea.getX() + 16, judgeArea.getY() + 16, 100, 14 });
    auto r = judgeArea.reduced (16, 0).withTrimmedTop (48).withTrimmedBottom (16);
    g.setColour (col::sub); g.setFont (sans (12.0f));
    g.drawFittedText (tr ("目安です。点数ではありません。", "A rule of thumb, not a score."), r.removeFromTop (18), juce::Justification::topLeft, 1);
    r.removeFromTop (8);
    bool any = false;
    for (const auto& it : guide)
    {
        if (it.lamp != jpk::lab::Lamp::Yellow && it.lamp != jpk::lab::Lamp::Red) continue;
        any = true;
        auto row = r.removeFromTop (66);
        const auto dot = row.removeFromLeft (22).removeFromTop (22).toFloat();
        drawDot (g, dot.getCentreX(), dot.getCentreY(), 10.0f, jpk::lab::lampColour (it.lamp));
        g.setColour (col::text); g.setFont (sans (13.0f, true));
        g.drawText (it.name.get (ja()) + "  " + it.value, row.removeFromTop (20), juce::Justification::centredLeft, false);
        drawLines (g, it.reason.get (ja()), row, sans (12.0f), col::sub, 2, 1.3f);
    }
    if (! any)
    {
        g.setColour (refR.valid ? col::text : col::sub); g.setFont (sans (14.0f));
        g.drawFittedText (refR.valid ? tr ("気になる点はありません。", "Nothing stands out.") : tr ("再生すると表示されます（約3秒で安定）。", "Play to see the guide (settles in ~3 s)."), r.removeFromTop (44), juce::Justification::topLeft, 2);
    }
}

void PanWidthView::paintTools (juce::Graphics& g)
{
    drawPanel (g, toolsArea);
    const bool partsOn = proc.partsActive();
    drawCaps (g, partsOn ? "PAN PER PART" : "STEREO TOOLS", { toolsArea.getX() + 16, toolsArea.getY() + 16, 300, 14 });
    drawCaps (g, partsOn ? "DOUBLE-CLICK = CENTRE" : "DOUBLE-CLICK = START VALUE", { toolsArea.getRight() - 316, toolsArea.getY() + 16, 300, 14 }, col::sub, juce::Justification::centredRight, 10.0f);
    if (! partsOn)
    {
        const auto a = knobs[2]->getBounds(), b = knobs[3]->getBounds();
        drawCaps (g, "PER-CHANNEL DELAY", { a.getX(), toolsArea.getY() + 44, b.getRight() - a.getX(), 14 });
        g.setColour (col::selected.withAlpha (0.6f));
        g.fillRect (a.getX() - 20, toolsArea.getY() + 44, 1, toolsArea.getHeight() - 60);
        g.fillRect (polBtn.getX() - 20, toolsArea.getY() + 44, 1, toolsArea.getHeight() - 60);
        drawCaps (g, "POLARITY", { polBtn.getX(), toolsArea.getY() + 44, 200, 14 });
    }
}

void PanWidthView::paintReadout (juce::Graphics& g)
{
    drawPanel (g, readoutArea);
    drawCaps (g, "READOUT", { readoutArea.getX() + 16, readoutArea.getY() + 16, 100, 14 });
    helpCells.clear();
    auto r = readoutArea.reduced (16, 0).withTrimmedTop (44);
    if (hideAnswers())
    {
        drawLines (g, tr ("上級：耳で判断します。メーターは［ANSWER］のあとに表示されます。", "Advanced: judge by ear. Meters appear after ANSWER."), r, sans (13.0f), col::sub, 4, 1.4f);
        return;
    }
    helpCells.push_back ({ r.withHeight (60), "Correlation" });
    g.setColour (col::sub); g.setFont (sans (11.0f));
    g.drawText (proc.isMyMix() ? "Correlation (output)" : "Correlation (what you hear)", r.removeFromTop (16), juce::Justification::centredLeft, false);
    auto bar = r.removeFromTop (14).toFloat();
    g.setColour (col::ring); g.fillRect (bar);
    auto xOf = [&] (float v) { return bar.getX() + bar.getWidth() * (juce::jlimit (-1.0f, 1.0f, v) + 1.0f) * 0.5f; };
    g.setColour (col::gr.withAlpha (0.22f)); g.fillRect (juce::Rectangle<float>::leftTopRightBottom (bar.getX(), bar.getY(), xOf (0.0f), bar.getBottom()));
    const float x = xOf (shown.correlation);
    g.setColour (shown.correlation < 0.0f ? col::gr : col::data);
    g.fillRect (juce::Rectangle<float>::leftTopRightBottom (std::min (x, xOf (0.0f)), bar.getY() + 3.0f, std::max (x, xOf (0.0f)), bar.getBottom() - 3.0f));
    g.setColour (col::text); g.fillRect (x - 1.0f, bar.getY() - 2.0f, 2.0f, bar.getHeight() + 4.0f);
    auto lab = r.removeFromTop (16);
    g.setColour (col::sub); g.setFont (mono (11.0f));
    g.drawText (u8 ("\xe2\x88\x92" "1"), lab, juce::Justification::left, false); g.drawText ("0", lab, juce::Justification::centred, false); g.drawText ("+1", lab, juce::Justification::right, false);
    r.removeFromTop (10);

    const bool mm = proc.isMyMix();
    const int ncol = mm ? 2 : 3;
    const int c0 = 80, cw = (r.getWidth() - c0) / ncol;
    auto head = r.removeFromTop (18); head.removeFromLeft (c0);
    const char* hn[3] { mm ? "In" : "Ref", mm ? "Out" : "Problem", "Yours" };
    const juce::Colour hc[3] { col::sub, mm ? col::data : col::gr, col::data };
    for (int k = 0; k < ncol; ++k) { g.setColour (hc[k]); g.setFont (sans (11.0f)); g.drawText (hn[k], head.removeFromLeft (cw), juce::Justification::centred, false); }
    struct Row { const char* name; float a, b, c; int dec; };
    const Row rows[] {
        { "Correlation", refR.correlation, probR.correlation, yourR.correlation, 2 },
        { "L/R", refR.balanceDb, probR.balanceDb, yourR.balanceDb, 1 },
        { "Width S/M", refR.widthDb, probR.widthDb, yourR.widthDb, 1 },
        { "Mono drop", refR.monoDropDb, probR.monoDropDb, yourR.monoDropDb, 1 },
    };
    for (const auto& row : rows)
    {
        auto line = r.removeFromTop (30).reduced (0, 2);
        helpCells.push_back ({ line, row.name });
        g.setColour (col::text); g.setFont (sans (12.0f)); g.drawText (row.name, line.removeFromLeft (c0), juce::Justification::centredLeft, false);
        const float vals[3] { row.a, mm ? row.c : row.b, row.c };
        for (int k = 0; k < ncol; ++k)
        {
            auto cell = line.removeFromLeft (cw).reduced (2, 0);
            g.setColour (k == ncol - 1 ? col::selected : col::ring); g.fillRect (cell);
            g.setColour (k == ncol - 1 ? col::data : col::text); g.setFont (mono (12.5f, k == ncol - 1));
            g.drawText (refR.valid ? fmt (vals[k], row.dec) : u8 ("\xe2\x80\x94"), cell, juce::Justification::centred, false);
        }
    }
    r.removeFromTop (6);
    g.setColour (col::sub); g.setFont (sans (11.0f));
    g.drawText (mm ? "3 s average (dB)" : "3 s average (dB), before level match", r.removeFromTop (14), juce::Justification::centredLeft, false);
}

void PanWidthView::paintJudge (juce::Graphics& g)
{
    drawPanel (g, judgeArea);
    drawCaps (g, "JUDGE", { judgeArea.getX() + 16, judgeArea.getY() + 16, 100, 14 });
    auto r = judgeArea.reduced (16, 0).withTrimmedTop (48).withTrimmedBottom (16 + dim::btnH + 12);
    const bool live = proc.isLiveScore();
    auto note = [&] (const juce::String& t, juce::Colour c = col::text) { drawLines (g, t, r, sans (14.0f), c, 7, 1.4f); };
    if (! live && proc.judgePendingAt > 0.0) { note (tr ("判定中…（音が落ち着くまで数秒お待ちください）", "Judging... (a few seconds while the sound settles)"), col::target); return; }
    if (! score.valid) { note (tr ("PLAY で再生すると判定できます（約3秒で安定）。", "Press PLAY: judging needs sound (settles in ~3 s)."), col::sub); return; }
    if (! live && ! proc.hasJudged) { note (tr ("耳で聴いて設定できたら［JUDGE］を押してください。合否と点数は判定のあとに出ます。\n\n（いつも点数を見ながら練習したいときは LIVE SCORE をオンに）", "When you have set it by ear, press JUDGE. Pass or retry and the score appear after judging.\n\n(To practise with the score always visible, switch on LIVE SCORE.)")); return; }
    const auto& sc = shownScore();
    if (! live && proc.judgedStale)
    {
        g.setColour (col::target); g.setFont (sans (12.0f));
        g.drawFittedText (tr ("設定を変えました。もう一度［JUDGE］を押してください（下は前回）。", "Settings changed. Press JUDGE again (below: the last one)."), r.removeFromTop (34), juce::Justification::topLeft, 2);
    }
    g.setColour (sc.passed ? col::text : col::target); g.setFont (mono (26.0f, true));
    g.drawText ((sc.passed ? u8 ("\xe2\x9c\x93 PASS ") : juce::String ("RETRY ")) + juce::String (juce::roundToInt (sc.score)) + " / 100", r.removeFromTop (34), juce::Justification::centredLeft, false);
    const bool hide = hideAnswers();
    const bool compact = sc.items.size() > 4;
    for (const auto& it : sc.items)
    {
        auto row = r.removeFromTop (compact ? 26 : 46);
        auto top = compact ? row.removeFromLeft (92) : row.removeFromTop (16);
        g.setColour (col::text); g.setFont (sans (12.0f)); g.drawFittedText (it.name.get (ja()), top, juce::Justification::centredLeft, 1, 0.9f);
        auto bar = row.removeFromTop (compact ? 26 : 8).reduced (0, compact ? 9 : 0).toFloat();
        if (compact) bar.removeFromRight (26.0f);
        g.setColour (col::ring); g.fillRect (bar);
        const float cx = bar.getCentreX(), half = bar.getWidth() * 0.5f;
        const float e = juce::jlimit (-2.5f, 2.5f, it.error() / it.tolerance);
        g.setColour (it.ok() ? col::data : col::target);
        if (hide) g.fillRect (bar);
        else g.fillRect (juce::Rectangle<float>::leftTopRightBottom (std::min (cx, cx + e / 2.5f * half), bar.getY(), std::max (cx, cx + e / 2.5f * half) + 1.0f, bar.getBottom()));
        g.setColour (col::target); g.fillRect (cx - half / 2.5f, bar.getY() - 2.0f, 1.0f, bar.getHeight() + 4.0f); g.fillRect (cx + half / 2.5f, bar.getY() - 2.0f, 1.0f, bar.getHeight() + 4.0f);
        g.setColour (col::text); g.fillRect (cx - 0.5f, bar.getY() - 3.0f, 1.0f, bar.getHeight() + 6.0f);
        if (compact)
        {
            g.setColour (it.ok() ? col::text : col::target); g.setFont (mono (12.0f, true));
            g.drawText (it.ok() ? juce::String ("OK") : juce::String ("NG"), juce::Rectangle<int> ((int) bar.getRight() + 2, (int) bar.getY() - 9, 26, 26), juce::Justification::centred, false);
        }
        else
        {
            g.setColour (col::sub); g.setFont (mono (11.0f));
            const int dec = it.unit.isEmpty() ? 2 : 1;
            g.drawText (hide ? tr ("お手本との差：", "Difference: ") + (it.ok() ? tr ("許容内", "within tolerance") : tr ("許容外", "outside tolerance"))
                             : juce::String ("REF ") + fmt (it.reference, dec) + "  YOURS " + fmt (it.yours, dec) + u8 ("  TOL \xc2\xb1") + juce::String (it.tolerance, dec), row, juce::Justification::centredLeft, false);
        }
    }
    r.removeFromTop (6);
    drawLines (g, coachText (sc), r.removeFromTop (proc.revealed ? 56 : 100), sans (12.0f), sc.passed ? col::text : col::sub, proc.revealed ? 3 : 6, 1.3f);
    if (proc.revealed)
    {
        const auto& c = proc.getChallenge();
        drawLines (g, tr ("答え合わせ：隠れていた問題は「", "ANSWER: the hidden problem was \"") + pw::probName (c.prob, ja()) + tr ("」。\n戻す設定の例：", "\".\nA setting that undoes it: ")
                      + pw::answerHint (c, ja()) + tr ("\n結果が合えば、別の直し方でも正解です。", "\nAny other way that reaches the result also passes."), r, sans (11.5f), col::sub, 7, 1.3f);
    }
}

//==============================================================================
void PanWidthView::mouseMove (const juce::MouseEvent& e)
{
    const auto p = e.getEventRelativeTo (this).getPosition();
    if (! proc.isMyMix() && autoR.contains (p))
    {
        help.showAt (autoR, "AUTO", tr ("オンにすると、DAW が再生を始めたとき DEMO／SAMPLE を自動で止めて TRACK に切り替えます。", "On: when the DAW starts playing, DEMO / SAMPLE stops and the source switches to TRACK."));
        return;
    }
    for (const auto& hc : helpCells)
        if (hc.first.contains (p))
        {
            const auto& k = hc.second;
            help.showAt (hc.first, k, k == "Correlation" ? tr ("左右の似かた。+1 = 同じ（モノ）、0 = 無関係（広い）、−1 = 逆相（モノで消える）。", "How alike L and R are. +1 = identical (mono), 0 = unrelated (wide), −1 = out of phase (vanishes in mono).")
                                    : k == "L/R" ? tr ("左右の音量バランス（dB）。0 が中央。", "Level balance between L and R (dB). 0 = centre.")
                                    : k == "Width S/M" ? tr ("広がり。サイド(S)がミッド(M)よりどれだけ大きいか（dB）。", "Width: how much the side (S) is above the mid (M), in dB.")
                                    : tr ("モノにしたとき何 dB 下がるか。大きいほど、モノで消える成分が多い。", "How many dB it drops when summed to mono. Bigger = more content cancels in mono."));
            return;
        }
    help.hide();
}
void PanWidthView::mouseExit (const juce::MouseEvent&) { help.hide(); }
void PanWidthView::mouseDown (const juce::MouseEvent& e)
{
    if (! proc.isMyMix() && autoR.contains (e.getPosition())) { proc.setAutoSource (! proc.isAutoSource()); repaint (autoR); }
}

void PanWidthView::setupHelp()
{
    help.isOn = [this] { return helpOn; };
    help.isJa = [this] { return ja(); };
    CommonControls c;
    c.help = &helpBtn; c.live = &liveBtn; c.stop = &stopBtn; c.demo = &srcBtn[0]; c.track = &srcBtn[1]; c.match = &matchBtn;
    c.judge = &judgeBtn; c.answer = &revealBtn; c.retry = &retryBtn; c.lang = &langBtn; c.lesson = &modeLessonBtn; c.myMix = &modeMyBtn; c.prev = &prevBtn; c.next = &nextBtn;
    c.hint = &hintBtn; c.compare = &compareBtn; c.role = &roleBtn; c.picker = &picker; c.zoom = &zoom;
    for (int i = 0; i < 3; ++i) c.level[i] = &levelBtn[i];
    c.stopTitle = [this] { return proc.isPlaying() ? juce::String ("STOP") : juce::String ("PLAY"); };
    c.hintTitle = [this] { return "HINT " + juce::String (std::min (2, proc.hints.opened)) + " / 2"; };
    c.langTitle = [this] { return ja() ? juce::String ("JA") : juce::String ("EN"); };
    attachCommonHelp (help, c);
    auto U = [] (const char* s) { return juce::String::fromUTF8 (s); };
    help.attach (srcBtn[2], "SAMPLE", U ("自分の音源（素材フォルダ）を入力にします。"), U ("Use your own audio (from the sample folder) as the input."));
    help.attach (sampleBtn, "MATERIAL", U ("素材を選びます。素材フォルダを開くこともできます。"), U ("Choose the material, or open the sample folder."));
    help.attach (newBtn, "NEW PROBLEM", U ("別の課題（別のずれ）にします。"), U ("Another problem (a different error)."));
    help.attach (monBtns[0], "REFERENCE", U ("お手本のステレオ像で聴きます。"), U ("Hear the reference stereo image."));
    help.attach (monBtns[1], "PROBLEM", U ("課題（直す前）のステレオ像で聴きます。"), U ("Hear the problem (before fixing)."));
    help.attach (monBtns[2], "YOURS", U ("いまの設定で聴きます。"), U ("Hear your current settings."));
    help.attach (monBtns[3], "MONO", U ("左右を足してモノで聴きます。逆相や広がりすぎで消える音が分かります。"), U ("Sum L and R to mono. Out-of-phase or over-wide content disappears."));
    help.attach (polBtn, "FLIP POLARITY R", U ("R チャンネルの極性（プラスとマイナス）を反転します。"), U ("Flip the polarity of the R channel."));
    help.attach (*knobs[0], "PAN", U ("左右の位置。ダブルクリックで中央。"), U ("Left / right position. Double-click = centre."));
    help.attach (*knobs[1], "WIDTH", U ("広がり。100% が元のまま、0% でモノ、それ以上は広がります。"), U ("Stereo width. 100% = as is, 0% = mono, above = wider."));
    help.attach (*knobs[2], "L DELAY", U ("L チャンネルだけを遅らせます（ms）。左右の時間差で広がりを作ります。"), U ("Delay the L channel only (ms). A time difference between L and R widens the image."));
    help.attach (*knobs[3], "R DELAY", U ("R チャンネルだけを遅らせます（ms）。"), U ("Delay the R channel only (ms)."));
    for (int i = 0; i < pw::kParts; ++i)
    {
        help.attach (*knobs[(size_t) (4 + i)], "PART PAN", U ("このパートの左右の位置。ダブルクリックで中央。"), U ("Left / right position of this part. Double-click = centre."));
        help.attach (soloBtns[(size_t) i], "SOLO", U ("このパートだけを聴きます（複数可・保存されません）。"), U ("Hear only this part (several allowed, not saved)."));
    }
}

//==============================================================================
void PanWidthView::resized()
{
    const int W = getWidth(), H = getHeight();
    const bool mm = proc.isMyMix(), parts = proc.partsActive();
    barArea = { dim::outerX, dim::outerTop, W - 2 * dim::outerX, dim::barH };
    const int top = barArea.getBottom() + dim::panelGap, bottom = H - 24;
    cardArea = { dim::outerX, top, dim::leftW, bottom - top };
    const int rx = W - dim::outerX - dim::rightW;
    readoutArea = { rx, top, dim::rightW, 300 };
    judgeArea = { rx, readoutArea.getBottom() + dim::panelGap, dim::rightW, bottom - (readoutArea.getBottom() + dim::panelGap) };
    const int cx = cardArea.getRight() + dim::panelGap, cw = rx - dim::panelGap - cx;
    toolsArea = { cx, bottom - 232, cw, 232 };
    fieldArea = { cx, top, cw, toolsArea.getY() - dim::panelGap - top };
    field.setBounds (fieldArea);
    credit.setBounds (W - dim::outerX - 240, H - 22, 240, 16);
    help.setBounds (getLocalBounds()); help.toFront (false);

    for (auto& s : sepX) s = 0;
    {
        auto h = barArea.reduced (12, 6);
        h.removeFromLeft (224); sepX[0] = h.getX(); h.removeFromLeft (13);
        modeLessonBtn.setBounds (h.removeFromLeft (84)); h.removeFromLeft (dim::btnGap); modeMyBtn.setBounds (h.removeFromLeft (84));
        langBtn.setBounds (h.removeFromRight (44)); h.removeFromRight (dim::btnGap);
        zoom.setBounds (h.removeFromRight (62)); h.removeFromRight (dim::btnGap);
        helpBtn.setBounds (h.removeFromRight (62)); h.removeFromRight (dim::groupGap);
        if (! mm)
        {
            retryBtn.setBounds (h.removeFromRight (96)); h.removeFromRight (dim::btnGap);
            newBtn.setBounds (h.removeFromRight (130)); h.removeFromRight (dim::groupGap);
            sepX[3] = h.getRight() + 6;
            h.removeFromLeft (dim::groupGap); sepX[1] = h.getX(); h.removeFromLeft (13);
            prevBtn.setBounds (h.removeFromLeft (32)); h.removeFromLeft (dim::btnGap);
            picker.setBounds (h.removeFromLeft (440)); h.removeFromLeft (dim::btnGap);
            nextBtn.setBounds (h.removeFromLeft (32));
            h.removeFromLeft (dim::groupGap); sepX[2] = h.getX(); h.removeFromLeft (13);
            for (int i = 0; i < 3; ++i) { levelBtn[i].setBounds (h.removeFromLeft (52)); h.removeFromLeft (dim::btnGap); }
        }
        else { compareBtn.setBounds (h.removeFromRight (200)); h.removeFromRight (dim::groupGap); }
    }
    liveBtn.setBounds (judgeArea.getRight() - 16 - 120, judgeArea.getY() + 11, 120, 24);
    {
        auto row = juce::Rectangle<int> (judgeArea.getX() + 16, judgeArea.getBottom() - 16 - dim::btnH, judgeArea.getWidth() - 32, dim::btnH);
        const int hw = (row.getWidth() - dim::btnGap) / 2;
        judgeBtn.setBounds (row.removeFromLeft (hw)); row.removeFromLeft (dim::btnGap); revealBtn.setBounds (row);
    }

    // ---- tools
    {
        const int ky = toolsArea.getY() + 64;
        if (parts)
        {
            const int w = (toolsArea.getWidth() - 32) / pw::kParts;
            for (int i = 0; i < pw::kParts; ++i)
            {
                const int x = toolsArea.getX() + 16 + i * w;
                soloBtns[(size_t) i].setBounds (x + (w - 52) / 2, toolsArea.getY() + 40, 52, 22);
                knobs[(size_t) (4 + i)]->setBounds (x, ky, w, AK::kHeight);
            }
        }
        else
        {
            int x = toolsArea.getX() + 16 + 40;
            knobs[0]->setBounds (x, ky, 120, AK::kHeight); x += 130;
            knobs[1]->setBounds (x, ky, 120, AK::kHeight); x += 120 + 60;
            knobs[2]->setBounds (x, ky, 100, AK::kHeight); x += 100;
            knobs[3]->setBounds (x, ky, 100, AK::kHeight); x += 100 + 60;
            polBtn.setBounds (x, toolsArea.getY() + 70, 190, dim::btnH);
        }
    }
    // ---- left card
    auto r = cardArea.reduced (dim::panelPad);
    for (auto* rr : { &codeR, &titleR, &missionLabelR, &goalR, &critR, &howLabelR, &howR, &sourceLabelR, &autoR, &listenLabelR, &hintTextR, &progLabelR, &progBarR, &roleLabelR, &noteR, &checkR, &descR }) *rr = {};
    if (mm)
    {
        matchBtn.setBounds (r.removeFromBottom (dim::btnH)); r.removeFromBottom (dim::btnGap);
        monBtns[3].setBounds (r.removeFromBottom (dim::btnH)); r.removeFromBottom (8);
        noteR = r.removeFromBottom (64); r.removeFromBottom (8);
        listenLabelR = r.removeFromBottom (14); r.removeFromBottom (12);
        codeR = r.removeFromTop (16); r.removeFromTop (4); titleR = r.removeFromTop (52); r.removeFromTop (4);
        descR = r.removeFromTop (110); r.removeFromTop (12);
        roleLabelR = r.removeFromTop (14); r.removeFromTop (8); roleBtn.setBounds (r.removeFromTop (dim::btnH)); r.removeFromTop (14);
        checkR = r;
    }
    else
    {
        codeR = r.removeFromTop (16); r.removeFromTop (4);
        titleR = r.removeFromTop (52); r.removeFromTop (10);
        missionLabelR = r.removeFromTop (14); r.removeFromTop (6);
        goalR = r.removeFromTop (stepList.height (r.getWidth())); r.removeFromTop (12);
        critR = r.removeFromTop (18 + 3 * 16 + 8); r.removeFromTop (10);
        sourceLabelR = r.removeFromTop (14); r.removeFromTop (8);
        {
            auto src = r.removeFromTop (dim::hotBox);
            stopBtn.setBounds (src.removeFromLeft (dim::hotBox)); src.removeFromLeft (8);
            auto seg = src.removeFromTop (28);
            srcBtn[0].setBounds (seg.removeFromLeft (58)); seg.removeFromLeft (dim::btnGap);
            srcBtn[1].setBounds (seg.removeFromLeft (58)); seg.removeFromLeft (dim::btnGap);
            srcBtn[2].setBounds (seg);
            src.removeFromTop (dim::btnGap); sampleBtn.setBounds (src.removeFromTop (22));
        }
        r.removeFromTop (6); autoR = r.removeFromTop (16); r.removeFromTop (12);
        listenLabelR = r.removeFromTop (14); r.removeFromTop (8);
        {
            auto m1 = r.removeFromTop (dim::btnH); r.removeFromTop (dim::btnGap);
            auto m2 = r.removeFromTop (dim::btnH); r.removeFromTop (dim::btnGap);
            const int hw = (m1.getWidth() - dim::btnGap) / 2;
            monBtns[0].setBounds (m1.removeFromLeft (hw)); m1.removeFromLeft (dim::btnGap); monBtns[1].setBounds (m1);
            monBtns[2].setBounds (m2.removeFromLeft (hw)); m2.removeFromLeft (dim::btnGap); monBtns[3].setBounds (m2);
            matchBtn.setBounds (r.removeFromTop (dim::btnH));
        }
        progLabelR = r.removeFromBottom (14); r.removeFromBottom (6);
        progBarR = r.removeFromBottom (3); r.removeFromBottom (10);
        hintBtn.setBounds (r.removeFromBottom (dim::btnH)); r.removeFromBottom (6);
        r.removeFromTop (8);
        hintTextR = r;
    }
}

juce::AudioProcessorEditor* PanWidthProcessor::createEditor() { return new PanWidthEditor (*this); }
