#include "PluginEditor.h"

namespace
{
const juce::Colour kBg (0xff1e2126), kPanel (0xff2a2e35), kText (0xffeef0f3), kDim (0xffa7adb7),
                   kAccent (0xff4fb3ff), kOk (0xff5fd38a), kNg (0xffff7a6b);
constexpr float kBody = 17.0f, kHead = 22.0f;
}

PanWidthView::PanWidthView (PanWidthProcessor& p) : proc (p)
{
    auto& s = proc.apvts;
    title.setText ("Pan & Width Lab  by Johan Plus Kei", juce::dontSendNotification);
    title.setFont (juce::FontOptions (kHead, juce::Font::bold));
    addAndMakeVisible (title);

    for (int i = 0; i < 3; ++i) level.addItem (u8 (jpk::lab::levelName (i, true)), i + 1);
    level.setSelectedId (proc.getLevel() + 1, juce::dontSendNotification);
    level.onChange = [this] { proc.setLevel (level.getSelectedId() - 1); refreshTexts(); };
    addAndMakeVisible (level);

    langBtn.onClick = [this] { proc.setJapanese (! proc.isJapanese()); refreshTexts(); refreshMissionButtons(); };
    addAndMakeVisible (langBtn);
    addAndMakeVisible (zoom);

    for (int i = 0; i < pw::numMissions(); ++i)
    {
        auto* b = missionBtns.add (new juce::TextButton());
        b->setClickingTogglesState (false);
        b->onClick = [this, i] { proc.setMission (i); refreshTexts(); refreshMissionButtons(); };
        addAndMakeVisible (b);
    }

    mTitle.setFont (juce::FontOptions (kHead, juce::Font::bold));
    mGoal.setFont (juce::FontOptions (kBody));
    mGoal.setJustificationType (juce::Justification::topLeft);
    addAndMakeVisible (mTitle); addAndMakeVisible (mGoal);
    hintBox.setMultiLine (true); hintBox.setReadOnly (true); hintBox.setCaretVisible (false);
    hintBox.setFont (juce::FontOptions (kBody));
    hintBox.setColour (juce::TextEditor::backgroundColourId, kPanel.darker (0.2f));
    addAndMakeVisible (hintBox);

    hintBtn.onClick = [this] { const int n = proc.hints.openNext(); proc.getProgress().noteHints (pw::missionAt (proc.getMission()).code, n); refreshTexts(); };
    newBtn.onClick = [this] { proc.newChallenge(); refreshTexts(); };
    revealBtn.onClick = [this] { proc.revealed = true; refreshTexts(); };
    for (auto* b : { &hintBtn, &newBtn, &revealBtn }) addAndMakeVisible (b);

    for (int i = 0; i < 3; ++i)
    {
        monBtn[i].setRadioGroupId (101);
        monBtn[i].setClickingTogglesState (true);
        monBtn[i].onClick = [this, i] { setMonitor (i); };
        addAndMakeVisible (monBtn[i]);
    }
    monBtn[(int) s.getRawParameterValue (pid::monitor)->load()].setToggleState (true, juce::dontSendNotification);

    for (auto* t : { &matchBtn, &monoBtn, &polBtn }) addAndMakeVisible (t);
    aMatch = std::make_unique<BA> (s, pid::matchLvl, matchBtn);
    aMono  = std::make_unique<BA> (s, pid::monoChk, monoBtn);
    aPol   = std::make_unique<BA> (s, pid::polR, polBtn);

    source.addItemList ({ "Input", "Demo", "Sample" }, 1);
    for (int i = 0; i < StemSynth::kNumVariations; ++i) demoVar.addItem (StemSynth::variationShort (i), i + 1);
    haasSide.addItemList ({ "L", "R" }, 1);
    for (auto* c : { &source, &demoVar, &haasSide }) addAndMakeVisible (c);
    aSource = std::make_unique<CA> (s, pid::source, source);
    aDemo   = std::make_unique<CA> (s, pid::demoVar, demoVar);
    aSide   = std::make_unique<CA> (s, pid::haasSide, haasSide);

    loadBtn.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Sample", jpk::SampleSource::defaultFolder(), "*.wav;*.aif;*.aiff;*.flac");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc)
                              {
                                  if (fc.getResult().existsAsFile() && proc.loadSample (fc.getResult()))
                                      if (auto* prm = proc.apvts.getParameter (pid::source)) prm->setValueNotifyingHost (prm->convertTo0to1 (2.0f));
                              });
    };
    addAndMakeVisible (loadBtn);

    auto setupSlider = [this] (juce::Slider& sl, juce::Label& lb)
    {
        sl.setSliderStyle (juce::Slider::LinearHorizontal);
        sl.setTextBoxStyle (juce::Slider::TextBoxRight, false, 80, 26);
        lb.setFont (juce::FontOptions (kBody));
        addAndMakeVisible (sl); addAndMakeVisible (lb);
    };
    setupSlider (pan, panL); setupSlider (width, widthL); setupSlider (haas, haasL);
    aPan   = std::make_unique<SA> (s, pid::pan, pan);
    aWidth = std::make_unique<SA> (s, pid::width, width);
    aHaas  = std::make_unique<SA> (s, pid::haasMs, haas);
    pan.textFromValueFunction = [] (double v) { return pw::posText ((float) v); };
    pan.updateText();
    for (int i = 0; i < pw::kStems; ++i)
    {
        setupSlider (stemPan[i], stemL[i]);
        aStem[i] = std::make_unique<SA> (s, pid::stemPan (i), stemPan[i]);
        stemPan[i].textFromValueFunction = [] (double v) { return pw::posText ((float) v); };
        stemPan[i].updateText();
    }

    refreshTexts();
    refreshMissionButtons();
    startTimerHz (15);
}

PanWidthView::~PanWidthView() { stopTimer(); }

void PanWidthView::setMonitor (int m)
{
    if (auto* prm = proc.apvts.getParameter (pid::monitor))
    {
        prm->beginChangeGesture(); prm->setValueNotifyingHost (prm->convertTo0to1 ((float) m)); prm->endChangeGesture();
    }
}

void PanWidthView::refreshMissionButtons()
{
    const bool j = ja();
    for (int i = 0; i < missionBtns.size(); ++i)
    {
        const auto& m = pw::missionAt (i);
        const bool passed = proc.getProgress().isPassed (m.code);
        missionBtns[i]->setButtonText ((passed ? juce::String::fromUTF8 ("✓ ") : juce::String ("   ")) + m.code + "  " + m.title.get (j));
        missionBtns[i]->setColour (juce::TextButton::buttonColourId, i == proc.getMission() ? kAccent.withAlpha (0.45f) : kPanel);
    }
}

void PanWidthView::refreshTexts()
{
    const bool j = ja();
    const auto& m = pw::missionAt (proc.getMission());
    const auto& c = proc.getChallenge();
    langBtn.setButtonText (j ? "English" : juce::String::fromUTF8 ("日本語"));
    for (int i = 0; i < 3; ++i) level.changeItemText (i + 1, u8 (jpk::lab::levelName (i, j)));
    mTitle.setText (juce::String (m.code) + "  " + m.title.get (j), juce::dontSendNotification);
    mGoal.setText (m.goal.get (j), juce::dontSendNotification);

    juce::String h;
    for (int i = 0; i < proc.hints.opened; ++i)
    {
        juce::String t = m.hints[(size_t) i].get (j);
        if (i == 2) t = t.replace ("{v}", m.kind == pw::Goal::Free ? pw::probName (c.prob, j) : pw::answerHint (c, j));
        h << u8 (j ? "ヒント" : "Hint ") << (i + 1) << ": " << t << "\n\n";
    }
    if (proc.revealed)
        h << u8 (j ? "【答え合わせ】隠れていた問題：" : "[Reveal] Hidden problem: ") << pw::probName (c.prob, j)
          << u8 (j ? "\n戻すための設定の例：" : "\nA setting that undoes it: ") << pw::answerHint (c, j)
          << u8 (j ? "\n（結果が合っていれば、別の直し方でも正解です）" : "\n(Any other way that reaches the result also passes.)");
    if (h.isEmpty())
        h = u8 (j ? "まず［お手本］と［課題］を切り替えて聴き比べましょう。分からなければ［ヒント］を押してください（3段階）。"
                  : "Start by switching between Reference and Problem. Press Hint if you are stuck (3 steps).");
    hintBox.setText (h, false);

    hintBtn.setButtonText (u8 (j ? "ヒント" : "Hint") + " (" + juce::String (proc.hints.opened) + "/3)");
    hintBtn.setEnabled (proc.hints.canOpenMore());
    newBtn.setButtonText (u8 (j ? "新しい課題" : "New problem"));
    revealBtn.setButtonText (u8 (j ? "答え合わせ" : "Reveal"));
    static const char* monJa[3] { "お手本", "課題", "あなた" };
    static const char* monEn[3] { "Reference", "Problem", "Yours" };
    for (int i = 0; i < 3; ++i) monBtn[i].setButtonText (u8 (j ? monJa[i] : monEn[i]));
    matchBtn.setButtonText (u8 (j ? "音量をそろえる" : "Match level"));
    monoBtn.setButtonText (u8 (j ? "モノで聴く" : "Mono"));
    polBtn.setButtonText (u8 (j ? "Ø R（極性反転）" : "Ø R (polarity)"));
    loadBtn.setButtonText (u8 (j ? "素材を開く" : "Open sample"));
    panL.setText ("Pan", juce::dontSendNotification);
    widthL.setText ("Width", juce::dontSendNotification);
    haasL.setText (u8 (j ? "Haas（遅らせる側）" : "Haas (delayed side)"), juce::dontSendNotification);
    for (int i = 0; i < pw::kStems; ++i) stemL[i].setText (u8 (pw::stemName (i, j)), juce::dontSendNotification);

    const bool stems = m.stems;
    for (auto* comp : std::initializer_list<juce::Component*> { &pan, &panL, &width, &widthL, &haas, &haasL, &haasSide, &polBtn }) comp->setVisible (! stems);
    for (int i = 0; i < pw::kStems; ++i) { stemPan[i].setVisible (stems); stemL[i].setVisible (stems); }
    repaint();
}

void PanWidthView::timerCallback()
{
    shown = proc.displayReading();
    score = proc.currentScore();
    const int mi = proc.getMission();
    if (score.valid && score.passed && ! proc.getProgress().isPassed (pw::missionAt (mi).code))
    {
        proc.getProgress().markPassed (pw::missionAt (mi).code);
        refreshMissionButtons();
    }
    if (mi != lastMission) { lastMission = mi; refreshTexts(); refreshMissionButtons(); }
    const int mon = (int) proc.apvts.getRawParameterValue (pid::monitor)->load();
    if (! monBtn[mon].getToggleState()) monBtn[mon].setToggleState (true, juce::dontSendNotification);
    repaint (meterArea); repaint (resultArea);
}

void PanWidthView::paint (juce::Graphics& g)
{
    g.fillAll (kBg);
    g.setColour (kPanel);
    for (auto r : { meterArea, resultArea }) g.fillRoundedRectangle (r.toFloat(), 8.0f);
    drawMeters (g, meterArea.reduced (14));
    drawResult (g, resultArea.reduced (14));
}

void PanWidthView::drawMeters (juce::Graphics& g, juce::Rectangle<int> r)
{
    const bool j = ja();
    g.setColour (kText); g.setFont (juce::FontOptions (kHead, juce::Font::bold));
    g.drawText (u8 (j ? "メーター（いま聴いている音）" : "Meters (what you hear)"), r.removeFromTop (30), juce::Justification::left);
    if (jpk::lab::hideMetersUntilReveal (proc.getLevel()) && ! proc.revealed)
    {
        g.setColour (kDim); g.setFont (juce::FontOptions (kBody));
        g.drawFittedText (u8 (j ? "上級：耳で判断します。メーターは［答え合わせ］を押すと表示されます。"
                                : "Advanced: judge by ear. The meters appear after Reveal."), r, juce::Justification::centred, 3);
        return;
    }
    struct Row { const char* ja; const char* en; float v, lo, hi, centre; juce::String txt; };
    const Row rows[] {
        { "相関", "Correlation", shown.correlation, -1.0f, 1.0f, 0.0f, juce::String (shown.correlation, 2) },
        { "左右バランス", "L/R balance", shown.balanceDb, -12.0f, 12.0f, 0.0f, juce::String (shown.balanceDb, 1) + " dB" },
        { "幅 S/M", "Width S/M", shown.widthDb, -30.0f, 6.0f, -30.0f, juce::String (shown.widthDb, 1) + " dB" },
        { "モノ化時の低下", "Mono drop", shown.monoDropDb, -12.0f, 0.0f, 0.0f, juce::String (shown.monoDropDb, 1) + " dB" },
    };
    const int rh = r.getHeight() / 4;
    for (const auto& row : rows)
    {
        auto line = r.removeFromTop (rh).reduced (0, 6);
        g.setColour (kText); g.setFont (juce::FontOptions (kBody));
        g.drawText (u8 (j ? row.ja : row.en), line.removeFromLeft (150), juce::Justification::centredLeft);
        g.drawText (row.txt, line.removeFromRight (90), juce::Justification::centredRight);
        auto bar = line.reduced (8, 8).toFloat();
        g.setColour (kBg); g.fillRoundedRectangle (bar, 4.0f);
        auto xOf = [&] (float v) { return bar.getX() + bar.getWidth() * (juce::jlimit (row.lo, row.hi, v) - row.lo) / (row.hi - row.lo); };
        const float x0 = xOf (row.centre), x1 = xOf (row.v);
        g.setColour (row.v < 0.0f && row.lo < 0.0f && row.ja == rows[0].ja ? kNg : kAccent);
        g.fillRect (juce::Rectangle<float>::leftTopRightBottom (std::min (x0, x1), bar.getY(), std::max (x0, x1) + 1.0f, bar.getBottom()));
        g.setColour (kDim); g.drawVerticalLine ((int) x0, bar.getY() - 3, bar.getBottom() + 3);
    }
}

void PanWidthView::drawResult (juce::Graphics& g, juce::Rectangle<int> r)
{
    const bool j = ja();
    const bool hideNums = jpk::lab::hideMetersUntilReveal (proc.getLevel()) && ! proc.revealed;
    g.setColour (kText); g.setFont (juce::FontOptions (kHead, juce::Font::bold));
    auto head = r.removeFromTop (30);
    g.drawText (u8 (j ? "結果（お手本との比較）" : "Result (vs reference)"), head, juce::Justification::left);
    g.setFont (juce::FontOptions (kBody));
    if (! score.valid)
    {
        g.setColour (kDim);
        g.drawFittedText (u8 (j ? "音が流れると採点が始まります（約3秒で安定）。" : "Scoring starts when sound plays (settles in ~3 s)."), r, juce::Justification::centred, 2);
        return;
    }
    g.setColour (score.passed ? kOk : kNg);
    g.drawText (u8 (score.passed ? (j ? "合格" : "PASS") : (j ? "まだ" : "Not yet")) + "  " + juce::String (juce::roundToInt (score.score)) + u8 (j ? " 点" : " pts"),
                head, juce::Justification::right);
    auto hdr = r.removeFromTop (26);
    g.setColour (kDim);
    const int c1 = 120, c2 = 62, c3 = 70;
    g.drawText (u8 (j ? "基準" : "Criterion"), hdr.removeFromLeft (c1), juce::Justification::left);
    g.drawText (u8 (j ? "お手本" : "Reference"), hdr.removeFromLeft (c2), juce::Justification::right);
    g.drawText (u8 (j ? "あなた" : "Yours"), hdr.removeFromLeft (c2), juce::Justification::right);
    g.drawText (u8 (j ? "許容" : "Tol."), hdr.removeFromLeft (c3), juce::Justification::right);
    for (const auto& it : score.items)
    {
        auto line = r.removeFromTop (26);
        g.setColour (kText);
        g.drawText (it.name.get (j) + (it.unit.isNotEmpty() ? " (" + it.unit + ")" : juce::String()), line.removeFromLeft (c1), juce::Justification::left);
        const int dec = it.unit.isEmpty() ? 2 : 1;
        g.drawText (hideNums ? juce::String::fromUTF8 ("—") : juce::String (it.reference, dec), line.removeFromLeft (c2), juce::Justification::right);
        g.drawText (hideNums ? juce::String::fromUTF8 ("—") : juce::String (it.yours, dec), line.removeFromLeft (c2), juce::Justification::right);
        g.drawText (juce::String::fromUTF8 ("±") + juce::String (it.tolerance, dec), line.removeFromLeft (c3), juce::Justification::right);
        g.setColour (it.ok() ? kOk : kNg);
        g.drawText (it.ok() ? juce::String::fromUTF8 ("○") : juce::String::fromUTF8 ("×"), line, juce::Justification::centred);
    }
}

void PanWidthView::resized()
{
    auto r = getLocalBounds().reduced (12);
    auto top = r.removeFromTop (40);
    title.setBounds (top.removeFromLeft (400));
    zoom.setBounds (top.removeFromRight (70).reduced (2));
    langBtn.setBounds (top.removeFromRight (100).reduced (2));
    level.setBounds (top.removeFromRight (110).reduced (2));
    top.removeFromRight (16);
    loadBtn.setBounds (top.removeFromRight (120).reduced (2));
    demoVar.setBounds (top.removeFromRight (130).reduced (2));
    source.setBounds (top.removeFromRight (100).reduced (2));
    r.removeFromTop (6);

    auto left = r.removeFromLeft (330);
    for (auto* b : missionBtns) { b->setBounds (left.removeFromTop (40).reduced (0, 3)); }

    r.removeFromLeft (12);
    auto card = r.removeFromTop (250);
    mTitle.setBounds (card.removeFromTop (32));
    mGoal.setBounds (card.removeFromTop (48));
    auto btns = card.removeFromBottom (36);
    hintBtn.setBounds (btns.removeFromLeft (150).reduced (2));
    newBtn.setBounds (btns.removeFromLeft (150).reduced (2));
    revealBtn.setBounds (btns.removeFromLeft (150).reduced (2));
    hintBox.setBounds (card.reduced (0, 4));

    r.removeFromTop (6);
    auto listen = r.removeFromTop (36);
    for (auto& b : monBtn) b.setBounds (listen.removeFromLeft (100).reduced (2));
    listen.removeFromLeft (8);
    matchBtn.setBounds (listen.removeFromLeft (170));
    monoBtn.setBounds (listen.removeFromLeft (140));

    r.removeFromTop (6);
    auto tools = r.removeFromTop (140);
    auto toolRow = [&] (juce::Label& l, juce::Slider& s, juce::Component* extra)
    {
        auto row = tools.removeFromTop (34);
        l.setBounds (row.removeFromLeft (170));
        if (extra != nullptr) extra->setBounds (row.removeFromRight (70).reduced (2));
        s.setBounds (row);
    };
    auto keep = tools;
    toolRow (panL, pan, nullptr);
    toolRow (widthL, width, nullptr);
    toolRow (haasL, haas, &haasSide);
    polBtn.setBounds (tools.removeFromTop (34).removeFromLeft (220));
    tools = keep;
    for (int i = 0; i < pw::kStems; ++i) toolRow (stemL[i], stemPan[i], nullptr);

    r.removeFromTop (6);
    meterArea = r.removeFromLeft (r.getWidth() / 2 - 6);
    r.removeFromLeft (12);
    resultArea = r;
}
