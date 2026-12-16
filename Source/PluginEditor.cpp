#include "PluginEditor.h"

using namespace ui;

namespace
{
juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }

void drawPanelSurface (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour fill = ui::kPanel, juce::Colour accent = ui::kAccent)
{
    if (r.isEmpty()) return;
    g.setColour (fill); g.fillRoundedRectangle (r, 9.0f);
    g.setColour (ui::kLine.brighter (0.12f)); g.drawRoundedRectangle (r.reduced (0.5f), 9.0f, 1.0f);
    g.setColour (accent.withAlpha (0.85f));
    g.fillRoundedRectangle (juce::Rectangle<float> (r.getX() + 1.0f, r.getY() + 10.0f, 3.0f, r.getHeight() - 20.0f), 1.5f);
}

void drawPill (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& text, juce::Colour colour, const juce::Font& font)
{
    if (r.isEmpty()) return;
    g.setColour (colour.withAlpha (0.14f)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (colour.withAlpha (0.75f)); g.drawRoundedRectangle (r.reduced (0.5f), r.getHeight() * 0.5f, 1.0f);
    g.setColour (colour); g.setFont (font);
    g.drawFittedText (text, r.toNearestInt().reduced (8, 1), juce::Justification::centred, 1);
}

void drawEyebrow (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& text)
{
    g.setColour (ui::kMuted); g.setFont (ui::uiFont (10.5f, true));
    g.drawText (text.toUpperCase(), r, juce::Justification::centredLeft);
}

juce::String fmt (float v, int dec, const juce::String& unit = {})
{
    if (v <= -59.9f) return u8 ("−∞") + (unit.isEmpty() ? "" : " " + unit);
    return juce::String (v, dec) + (unit.isEmpty() ? "" : " " + unit);
}
}

//==============================================================================
LabLookAndFeel::LabLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, ui::kText);
    setColour (juce::Slider::textBoxOutlineColourId, ui::kLine.brighter (0.3f));
    setColour (juce::Slider::textBoxBackgroundColourId, ui::kBg);
    setColour (juce::TextButton::textColourOffId, ui::kText);
    setColour (juce::TextButton::textColourOnId, ui::kAccent);
    setColour (juce::ComboBox::textColourId, ui::kText);
    setColour (juce::PopupMenu::backgroundColourId, ui::kPanel);
    setColour (juce::PopupMenu::textColourId, ui::kText);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, ui::kAccent.withAlpha (0.25f));
    setColour (juce::Label::textColourId, ui::kText);
}

juce::Label* LabLookAndFeel::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (ui::uiFont (11.0f, true));
    l->setJustificationType (juce::Justification::centred);
    return l;
}

void LabLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float pos, float start, float end, juce::Slider& s)
{
    const float side = (float) juce::jmin (width, height) - 17.0f;
    const float radius = juce::jmax (9.0f, side * 0.5f);
    const float cx = x + width * 0.5f, cy = y + height * 0.5f - 3.0f;
    const float angle = start + pos * (end - start);
    const bool bipolar = (bool) s.getProperties().getWithDefault ("bipolar", false);
    const float mid = 0.5f * (start + end);

    g.setColour (ui::kLine.brighter (0.25f)); g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
    g.setColour (ui::kBg); g.drawEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.2f);

    juce::Path track; track.addCentredArc (cx, cy, radius - 3.0f, radius - 3.0f, 0.0f, start, end, true);
    g.setColour (ui::kLine.brighter (0.45f));
    g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path value; value.addCentredArc (cx, cy, radius - 3.0f, radius - 3.0f, 0.0f, bipolar ? mid : start, angle, true);
    g.setColour (ui::kAccent);
    g.strokePath (value, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (bipolar)   // centre mark at 12 o'clock, outside the knob
    {
        const bool atCentre = std::abs (pos - 0.5f) < 0.006f;
        g.setColour (atCentre ? ui::kAccent : ui::kMuted);
        g.drawLine (cx, cy - radius - 7.0f, cx, cy - radius + 1.0f, 2.0f);
    }

    const float pointer = radius - 8.0f;
    juce::Path needle;
    needle.startNewSubPath (cx + std::sin (angle) * 4.0f, cy - std::cos (angle) * 4.0f);
    needle.lineTo (cx + std::sin (angle) * pointer, cy - std::cos (angle) * pointer);
    g.setColour (ui::kText);
    g.strokePath (needle, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (ui::kAccent); g.fillEllipse (cx - 2.5f, cy - 2.5f, 5.0f, 5.0f);
}

void LabLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool active = b.getToggleState();
    const auto fill = active ? ui::kAccent.withAlpha (0.19f) : (down ? ui::kLine.brighter (0.35f) : ui::kPanel.brighter (over ? 0.16f : 0.04f));
    g.setColour (fill); g.fillRoundedRectangle (r, 6.0f);
    g.setColour (active ? ui::kAccent.withAlpha (0.85f) : ui::kLine.brighter (0.3f));
    g.drawRoundedRectangle (r, 6.0f, active ? 1.3f : 0.9f);
}

void LabLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool down, int, int, int, int, juce::ComboBox&)
{
    auto r = juce::Rectangle<float> (0.5f, 0.5f, (float) width - 1.0f, (float) height - 1.0f);
    g.setColour (ui::kPanel.brighter (0.05f)); g.fillRoundedRectangle (r, 6.0f);
    g.setColour (down ? ui::kAccent : ui::kLine.brighter (0.35f)); g.drawRoundedRectangle (r, 6.0f, 1.0f);
    juce::Path arrow; const float cx = width - 15.0f, cy = height * 0.5f;
    arrow.startNewSubPath (cx - 4.0f, cy - 2.0f); arrow.lineTo (cx, cy + 2.5f); arrow.lineTo (cx + 4.0f, cy - 2.0f);
    g.setColour (ui::kMuted);
    g.strokePath (arrow, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void LabLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool down)
{
    auto box = juce::Rectangle<float> (2.0f, (float) b.getHeight() * 0.5f - 7.0f, 14.0f, 14.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? ui::kAccent : ui::kLine.brighter (0.35f)); g.fillRoundedRectangle (box, 3.0f);
    g.setColour (on ? ui::kAccent : ui::kMuted.withAlpha (0.65f)); g.drawRoundedRectangle (box, 3.0f, 1.0f);
    if (on)
    {
        juce::Path tick;
        tick.startNewSubPath (box.getX() + 3.0f, box.getCentreY()); tick.lineTo (box.getX() + 6.0f, box.getBottom() - 3.0f); tick.lineTo (box.getRight() - 2.5f, box.getY() + 3.0f);
        g.setColour (ui::kBg); g.strokePath (tick, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setColour (on ? ui::kAccent : ui::kText.withAlpha (over || down ? 1.0f : 0.82f));
    g.setFont (ui::uiFont (11.0f, on));
    g.drawText (b.getButtonText(), 22, 0, b.getWidth() - 24, b.getHeight(), juce::Justification::centredLeft);
}

//==============================================================================
void StereoFieldView::update() { proc.copyScope (m, s); repaint(); }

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
    g.setColour (kBg.brighter (0.03f)); g.fillRoundedRectangle (r, 6.0f);

    struct { bool parts; } mission { proc.partsActive() };
    const bool hide = ! proc.isMyMix() && jpk::lab::hideMetersUntilReveal (proc.getLevel()) && ! proc.revealed;
    auto strip = r.removeFromBottom (mission.parts ? 178.0f : 86.0f).reduced (24.0f, 10.0f);
    juce::Rectangle<float> memoStrip;
    if (mission.parts) memoStrip = strip.removeFromBottom (112.0f);
    auto scope = r.reduced (10.0f);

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
    g.setColour (kMuted); g.setFont (uiFont (10.5f, true));
    g.drawText ("L", juce::Rectangle<float> (o.x - rad * 0.7071f - 22.0f, o.y - rad * 0.7071f - 22.0f, 20.0f, 20.0f), juce::Justification::centred);
    g.drawText ("R", juce::Rectangle<float> (o.x + rad * 0.7071f + 2.0f, o.y - rad * 0.7071f - 22.0f, 20.0f, 20.0f), juce::Justification::centred);
    g.drawText ("M", juce::Rectangle<float> (o.x - 10.0f, o.y - rad - 20.0f, 20.0f, 18.0f), juce::Justification::centred);
    g.setFont (uiFont (9.5f));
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
        float peak = 1.0e-4f;
        for (int i = 0; i < PanWidthProcessor::kScopeSize; ++i) peak = std::max (peak, std::abs (m[(size_t) i]) + std::abs (s[(size_t) i]));
        const float k = rad * 0.85f / std::max (0.05f, peak);
        g.setColour (kAccent.withAlpha (0.55f));
        for (int i = 0; i < PanWidthProcessor::kScopeSize; ++i)
        {
            float mm = m[(size_t) i], ss = s[(size_t) i];
            if (mm < 0.0f) { mm = -mm; ss = -ss; }   // fold to the upper half (half-plane goniometer)
            g.fillRect (o.x - ss * k - 1.0f, o.y - mm * k - 1.0f, 2.0f, 2.0f);   // S = (L−R)/2 > 0 means left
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
        g.setColour (kMuted); g.setFont (uiFont (10.5f, true));
        g.drawText ("L100", juce::Rectangle<float> (st.getX() - 20.0f, yLine + 8.0f, 50.0f, 16.0f), juce::Justification::left);
        g.drawText ("C", juce::Rectangle<float> (st.getCentreX() - 10.0f, yLine + 8.0f, 20.0f, 16.0f), juce::Justification::centred);
        g.drawText ("R100", juce::Rectangle<float> (st.getRight() - 30.0f, yLine + 8.0f, 50.0f, 16.0f), juce::Justification::right);
        if (caption.isNotEmpty()) g.drawText (caption, juce::Rectangle<float> (st.getX() - 20.0f, yLine - 26.0f, 300.0f, 14.0f), juce::Justification::left);
    };
    const float y = strip.getBottom() - 26.0f;
    drawLine (strip, y, mission.parts ? u8 (ja ? "あなた（ノブの位置）" : "Yours (knob positions)") : juce::String());
    auto xOf = [&] (float p) { return strip.getCentreX() + strip.getWidth() * 0.5f * juce::jlimit (-1.0f, 1.0f, p); };
    g.setFont (uiFont (10.0f, true));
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
        g.setColour (kGold); g.setFont (uiFont (10.5f, true));
        g.drawText (u8 (ja ? "お手本メモ：聴こえた位置へパート名をドラッグ（ダブルクリックで戻す）" : "Reference memo: drag each name to where you hear it (double-click = back)"),
                    juce::Rectangle<float> (strip.getX() - 20.0f, memoStrip.getY(), 520.0f, 14.0f), juce::Justification::left);
        auto xm = [&] (float p) { return strip.getCentreX() + strip.getWidth() * 0.5f * juce::jlimit (-1.0f, 1.0f, p); };
        std::array<int, pw::kParts> order {}; for (int p = 0; p < pw::kParts; ++p) order[(size_t) p] = p;
        std::sort (order.begin(), order.end(), [&] (int a, int b) { return proc.memoPos[(size_t) a] < proc.memoPos[(size_t) b]; });
        std::array<float, pw::kParts> rowEnd; rowEnd.fill (-1.0e9f);
        const float trayW = strip.getWidth() / (float) pw::kParts;
        g.setFont (uiFont (9.5f, true));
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
            g.setColour (kGold.withAlpha (p == dragPart ? 0.55f : (placed ? 0.25f : 0.12f))); g.fillRoundedRectangle (tag, 4.0f);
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

    addAndMakeVisible (missionBox);
    missionBox.onChange = [this] { const int i = missionBox.getSelectedId() - 1; if (i >= 0 && i != proc.getMission()) { proc.setMission (i); refreshTexts(); } };
    addAndMakeVisible (levelBox);
    levelBox.onChange = [this] { proc.setLevel (levelBox.getSelectedId() - 1); refreshTexts(); };
    retryBtn.onClick = [this] { proc.retry(); };
    newBtn.onClick   = [this] { proc.newChallenge(); refreshTexts(); };
    prevBtn.onClick  = [this] { if (proc.getMission() > 0) { proc.setMission (proc.getMission() - 1); refreshTexts(); } };
    nextBtn.onClick  = [this] { proc.setMission ((proc.getMission() + 1) % pw::numMissions()); refreshTexts(); };
    revealBtn.setClickingTogglesState (true);
    revealBtn.onClick = [this] { proc.revealed = revealBtn.getToggleState(); refreshTexts(); };
    langBtn.onClick  = [this] { proc.setJapanese (! proc.isJapanese()); refreshTexts(); };
    hintBtn.onClick  = [this]
    {
        if (proc.hints.opened < 2) proc.getProgress().noteHints (pw::missionAt (proc.getMission()).code, proc.hints.openNext());
        refreshTexts();
    };
    for (auto* b : { &prevBtn, &retryBtn, &newBtn, &nextBtn, &revealBtn, &langBtn, &hintBtn }) { b->setWantsKeyboardFocus (false); addAndMakeVisible (b); }
    lastHash = toolsHash();
    judgeBtn.setWantsKeyboardFocus (false);
    judgeBtn.onClick = [this] { judge(); };
    addAndMakeVisible (judgeBtn);
    liveBtn.setWantsKeyboardFocus (false);
    liveBtn.setToggleState (proc.isLiveScore(), juce::dontSendNotification);
    liveBtn.onClick = [this] { proc.setLiveScore (liveBtn.getToggleState()); refreshTexts(); };
    addAndMakeVisible (liveBtn);
    for (int i = 0; i < pw::kParts; ++i)
    {
        auto& b = soloBtns[(size_t) i];
        b.setButtonText ("S"); b.setClickingTogglesState (true); b.setWantsKeyboardFocus (false);
        b.onClick = [this, i] { const int bit = 1 << i; proc.soloMask = soloBtns[(size_t) i].getToggleState() ? (proc.soloMask.load() | bit) : (proc.soloMask.load() & ~bit); };
        addChildComponent (b);
    }
    addAndMakeVisible (zoom);
    for (auto* b : { &modeMyBtn, &modeLessonBtn }) { b->setWantsKeyboardFocus (false); b->setClickingTogglesState (false); addAndMakeVisible (b); }
    modeMyBtn.onClick = [this] { proc.setMode (jpk::lab::Mode::MyMix); applyMode(); };
    modeLessonBtn.onClick = [this] { proc.setMode (jpk::lab::Mode::Lessons); applyMode(); };
    compareBtn.setWantsKeyboardFocus (false);
    compareBtn.onStateChange = [this] { proc.compareHeld = compareBtn.isDown(); };
    addAndMakeVisible (compareBtn);
    roleBox.setWantsKeyboardFocus (false);
    roleBox.onChange = [this] { proc.setRole (roleBox.getSelectedId() - 1); };
    addAndMakeVisible (roleBox);

    sourceBox.addItemList ({ "Input", "Demo", "Sample" }, 1);
    addAndMakeVisible (sourceBox);
    aSource = std::make_unique<CA> (s, pid::source, sourceBox);
    addChildComponent (sampleBox);
    sampleBox.onChange = [this]
    {
        const int i = sampleBox.getSelectedId() - 1;
        if (i >= 0 && i < sampleFiles.size()) proc.loadSample (sampleFiles[i]);
        else if (sampleBox.getSelectedId() == 1000) jpk::SampleSource::defaultFolder().createDirectory(), jpk::SampleSource::defaultFolder().startAsProcess();
    };
    addAndMakeVisible (playBtn);
    playBtn.setWantsKeyboardFocus (false);
    playBtn.onClick = [this] { proc.setPlaying (! proc.isPlaying()); };

    for (int i = 0; i < 4; ++i)
    {
        monBtns[(size_t) i].setWantsKeyboardFocus (false);
        addAndMakeVisible (monBtns[(size_t) i]);
    }
    for (int i = 0; i < 3; ++i) monBtns[(size_t) i].onClick = [this, i] { setMonitor (i); };
    monBtns[3].setClickingTogglesState (true);
    aMono = std::make_unique<BA> (s, pid::monoChk, monBtns[3]);
    matchBtn.setWantsKeyboardFocus (false);
    matchBtn.onClick = [this] { if (auto* pr = proc.apvts.getParameter (pid::matchLvl)) pr->setValueNotifyingHost (pr->getValue() > 0.5f ? 0.0f : 1.0f); };
    addAndMakeVisible (matchBtn);

    auto knob = [this] (juce::Slider& k, juce::Label& l, bool bipolar)
    {
        k.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 74, 22);
        k.getProperties().set ("bipolar", bipolar);
        k.setWantsKeyboardFocus (false);
        l.setFont (uiFont (11.0f, true)); l.setJustificationType (juce::Justification::centred);
        l.setColour (juce::Label::textColourId, kMuted);
        addAndMakeVisible (k); addAndMakeVisible (l);
    };
    knob (pan, panL, true); knob (width, widthL, true); knob (delayL, delayLL, false); knob (delayR, delayRL, false);
    aPan    = std::make_unique<SA> (s, pid::pan, pan);
    aWidth  = std::make_unique<SA> (s, pid::width, width);
    aDelayL = std::make_unique<SA> (s, pid::delayL, delayL);
    aDelayR = std::make_unique<SA> (s, pid::delayR, delayR);
    addAndMakeVisible (polBtn);
    aPol = std::make_unique<BA> (s, pid::polR, polBtn);
    for (int i = 0; i < pw::kParts; ++i)
    {
        knob (partKnobs[(size_t) i], partLabels[(size_t) i], true);
        aPart[i] = std::make_unique<SA> (s, pid::partPan (i), partKnobs[(size_t) i]);
    }
    // double-click = back to the start value (centre / 100 % / 0 ms)
    for (auto* k : { &pan, &width, &delayL, &delayR }) k->setDoubleClickReturnValue (true, k == &width ? 100.0 : 0.0);
    for (auto& k : partKnobs) k.setDoubleClickReturnValue (true, 0.0);

    refreshSampleList();
    refreshTexts();
    startTimerHz (30);
}

PanWidthView::~PanWidthView() { proc.compareHeld = false; stopTimer(); setLookAndFeel (nullptr); }

void PanWidthView::setMonitor (int m)
{
    if (auto* prm = proc.apvts.getParameter (pid::monitor))
    { prm->beginChangeGesture(); prm->setValueNotifyingHost (prm->convertTo0to1 ((float) m)); prm->endChangeGesture(); }
}

void PanWidthView::refreshMissionBox()
{
    missionBox.clear (juce::dontSendNotification);
    for (int i = 0; i < pw::numMissions(); ++i)
    {
        const auto& m = pw::missionAt (i);
        missionBox.addItem ((proc.getProgress().isPassed (m.code) ? u8 ("✓ ") : juce::String ("    ")) + m.code + "  " + m.title.get (ja()), i + 1);
    }
    missionBox.setSelectedId (proc.getMission() + 1, juce::dontSendNotification);
}

void PanWidthView::refreshSampleList()
{
    const auto files = jpk::SampleSource::listFiles();
    if (files == sampleFiles && sampleBox.getNumItems() > 0) return;
    sampleFiles = files;
    sampleBox.clear (juce::dontSendNotification);
    for (int i = 0; i < sampleFiles.size(); ++i) sampleBox.addItem (sampleFiles[i].getFileNameWithoutExtension(), i + 1);
    sampleBox.addItem (tr ("素材フォルダを開く…", "Open the sample folder…"), 1000);
    for (int i = 0; i < sampleFiles.size(); ++i)
        if (sampleFiles[i].getFileNameWithoutExtension() == proc.getSamples().name()) sampleBox.setSelectedId (i + 1, juce::dontSendNotification);
    sampleBox.setTextWhenNothingSelected (sampleFiles.isEmpty() ? tr ("素材フォルダが空です", "Sample folder is empty") : tr ("素材を選ぶ", "Choose material"));
}

void PanWidthView::refreshTexts()
{
    const bool j = ja();
    const auto& m = pw::missionAt (proc.getMission());
    refreshMissionBox();
    levelBox.clear (juce::dontSendNotification);
    for (int i = 0; i < 3; ++i) levelBox.addItem (u8 (jpk::lab::levelName (i, j)), i + 1);
    levelBox.setSelectedId (proc.getLevel() + 1, juce::dontSendNotification);
    retryBtn.setButtonText (tr ("やり直し", "Retry"));
    retryBtn.setTooltip (tr ("同じ課題のまま、道具を最初の値に戻す", "Same problem, tools back to their start values"));
    newBtn.setButtonText (tr ("別の課題", "New problem"));
    nextBtn.setButtonText (tr ("次へ ▶", "Next ▶"));
    prevBtn.setButtonText (tr ("◀ 戻る", "◀ Prev"));
    prevBtn.setTooltip (tr ("前のレッスンに戻る", "Back to the previous lesson"));
    prevBtn.setEnabled (proc.getMission() > 0);
    revealBtn.setButtonText (tr ("答え合わせ", "Reveal"));
    revealBtn.setToggleState (proc.revealed, juce::dontSendNotification);
    langBtn.setButtonText (j ? "EN" : u8 ("日本語"));
    hintBtn.setButtonText (tr ("ヒントを見る", "Show hint") + " (" + juce::String (std::min (2, proc.hints.opened)) + "/2)");
    hintBtn.setEnabled (proc.hints.opened < 2);
    static const char* monJa[4] { "お手本", "課題", "あなた", "モノで聴く" };
    static const char* monEn[4] { "Reference", "Problem", "Yours", "Mono" };
    for (int i = 0; i < 4; ++i) monBtns[(size_t) i].setButtonText (u8 (j ? monJa[i] : monEn[i]));
    matchBtn.setButtonText (tr ("音量をそろえる", "Match level"));
    panL.setText ("PAN", juce::dontSendNotification);
    widthL.setText ("WIDTH", juce::dontSendNotification);
    delayLL.setText (tr ("L ディレイ", "L DELAY"), juce::dontSendNotification);
    delayRL.setText (tr ("R ディレイ", "R DELAY"), juce::dontSendNotification);
    polBtn.setButtonText (tr ("Ø R（R の極性を反転）", "Ø R (flip R polarity)"));
    for (int i = 0; i < pw::kParts; ++i) partLabels[(size_t) i].setText (u8 (pw::partName (i, j)), juce::dontSendNotification);
    refreshSampleList();

    const bool parts = proc.partsActive();
    for (auto* c : std::initializer_list<juce::Component*> { &pan, &panL, &width, &widthL, &delayL, &delayLL, &delayR, &delayRL, &polBtn }) c->setVisible (! parts);
    for (int i = 0; i < pw::kParts; ++i)
    {
        partKnobs[(size_t) i].setVisible (parts); partLabels[(size_t) i].setVisible (parts); soloBtns[(size_t) i].setVisible (parts);
        soloBtns[(size_t) i].setToggleState ((proc.soloMask.load() >> i) & 1, juce::dontSendNotification);
        soloBtns[(size_t) i].setTooltip (tr ("ソロ：このパートだけを聴く（複数可・保存しない）", "Solo: hear only this part (several allowed, not saved)"));
    }
    liveBtn.setButtonText (tr ("点数を常に表示", "Always show score"));
    liveBtn.setToggleState (proc.isLiveScore(), juce::dontSendNotification);
    judgeBtn.setButtonText (tr ("判定する", "Judge"));
    sourceBox.setEnabled (! parts);
    lastSeed = proc.getChallenge().seed;
    modeMyBtn.setButtonText (u8 (jpk::lab::modeName (jpk::lab::Mode::MyMix, j)));
    modeLessonBtn.setButtonText (u8 (jpk::lab::modeName (jpk::lab::Mode::Lessons, j)));
    modeMyBtn.setTooltip (tr ("自分の曲：DAW の入力にそのままかかります。判定・点数はありません", "My Mix: runs on the DAW input as a real processor. No judging, no score"));
    modeLessonBtn.setTooltip (tr ("練習：ミッションと判定。自分の曲の設定は退避され、戻ると元に戻ります", "Lessons: missions and judging. Your settings are kept and come back with My Mix"));
    compareBtn.setButtonText (tr ("押して処理前を聴く", "Hold: hear input"));
    compareBtn.setTooltip (tr ("押している間だけ処理前の音を出します（音量は処理後にそろえます）", "While held you hear the input (level matched to the output)"));
    roleBox.clear (juce::dontSendNotification);
    for (int i = 0; i < jpk::lab::kNumRoles; ++i) roleBox.addItem (u8 (jpk::lab::roleName (i, j)), i + 1);
    roleBox.setSelectedId (proc.getRole() + 1, juce::dontSendNotification);
    roleBox.setTooltip (tr ("このトラックの役割。ガイドのランプに使います", "Role of this track, used by the guide lamps"));
    applyMode();
    resized();
    repaint();
}

// Visibility of everything that belongs to one mode only.
void PanWidthView::applyMode()
{
    const bool mm = proc.isMyMix();
    lastMode = mm ? 0 : 1;
    modeMyBtn.setToggleState (mm, juce::dontSendNotification);
    modeLessonBtn.setToggleState (! mm, juce::dontSendNotification);
    for (auto* c : std::initializer_list<juce::Component*> { &prevBtn, &missionBox, &levelBox, &retryBtn, &newBtn, &nextBtn, &revealBtn, &judgeBtn, &liveBtn, &hintBtn, &sourceBox, &playBtn,
                                                              &monBtns[0], &monBtns[1], &monBtns[2] })
        c->setVisible (! mm);
    judgeBtn.setVisible (! mm && ! proc.isLiveScore());
    compareBtn.setVisible (mm); roleBox.setVisible (mm);
    for (int i = 0; i < pw::kParts; ++i) { const bool p = proc.partsActive(); partKnobs[(size_t) i].setVisible (p); partLabels[(size_t) i].setVisible (p); soloBtns[(size_t) i].setVisible (p); }
    for (auto* c : std::initializer_list<juce::Component*> { &pan, &panL, &width, &widthL, &delayL, &delayLL, &delayR, &delayRL, &polBtn }) c->setVisible (! proc.partsActive());
    if (mm) sampleBox.setVisible (false);
    resized(); repaint();
}

void PanWidthView::timerCallback()
{
    if (lastMode != (proc.isMyMix() ? 0 : 1)) refreshTexts();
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
    if (passedNow && ! proc.getProgress().isPassed (pw::missionAt (mi).code))
    {
        proc.getProgress().markPassed (pw::missionAt (mi).code);
        refreshMissionBox();
    }
    judgeBtn.setEnabled (proc.judgePendingAt <= 0.0);
    if (mi != lastMission || proc.getChallenge().seed != lastSeed) { lastMission = mi; refreshTexts(); }
    const int mon = (int) proc.apvts.getRawParameterValue (pid::monitor)->load();
    for (int i = 0; i < 3; ++i) monBtns[(size_t) i].setToggleState (i == mon, juce::dontSendNotification);
    matchBtn.setToggleState (proc.apvts.getRawParameterValue (pid::matchLvl)->load() > 0.5f, juce::dontSendNotification);

    const int src = (int) proc.apvts.getRawParameterValue (pid::source)->load();
    const bool internal = ! proc.isMyMix() && (pw::missionAt (mi).parts || src != 0);
    playBtn.setVisible (internal);
    playBtn.setButtonText (proc.isPlaying() ? u8 ("■") : u8 ("▶"));
    playBtn.setToggleState (proc.isPlaying(), juce::dontSendNotification);
    playBtn.setTooltip (tr ("再生／停止", "Play / stop"));
    sampleBox.setVisible (src == 2 && ! proc.isMyMix() && ! pw::missionAt (mi).parts);
    if (++sampleTick % 60 == 0 && sampleBox.isVisible()) refreshSampleList();

    field.update();
    repaint (cardArea); repaint (meterArea); repaint (resultArea);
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
    juce::ColourGradient bg (juce::Colour (0xff1a1e24), 0.0f, 0.0f, kBg, 0.0f, (float) getHeight(), false);
    g.setGradientFill (bg); g.fillAll();
    paintHeader (g);
    if (proc.isMyMix()) paintMyMixCard (g, cardArea); else paintCard (g, cardArea);
    drawPanelSurface (g, fieldArea.toFloat().expanded (6.0f, 6.0f), kPanel, kAccent);
    paintToolsPanel (g, toolsArea);
    paintMeters (g, meterArea);
    if (proc.isMyMix()) paintGuide (g, resultArea); else paintResult (g, resultArea);
}

void PanWidthView::paintHeader (juce::Graphics& g)
{
    drawPanelSurface (g, headerArea.toFloat(), kPanel, kAccent);
    auto h = headerArea.reduced (10, 3);
    auto mark = h.removeFromLeft (28).reduced (3, 7).toFloat();
    g.setColour (kAccent.withAlpha (0.15f)); g.fillRoundedRectangle (mark, 5.0f);
    g.setColour (kAccent);   // L–C–R mark
    g.fillEllipse (mark.getX() + 3.0f, mark.getCentreY() - 2.0f, 4.0f, 4.0f);
    g.fillEllipse (mark.getCentreX() - 2.5f, mark.getCentreY() - 2.5f, 5.0f, 5.0f);
    g.fillEllipse (mark.getRight() - 7.0f, mark.getCentreY() - 2.0f, 4.0f, 4.0f);
    auto brand = h.removeFromLeft (kBrandW);
    g.setColour (kText); g.setFont (uiFont (14.0f, true));
    g.drawFittedText ("Mix Study Note 065 Pan & Width", brand.removeFromTop (21), juce::Justification::centredLeft, 1, 0.85f);
    g.setColour (kMuted); g.setFont (uiFont (9.5f));
    g.drawText ("by Johan Plus Kei   /   v" JucePlugin_VersionString, brand, juce::Justification::centredLeft);
}

juce::String PanWidthView::criteriaText() const
{
    const auto& m = pw::missionAt (proc.getMission());
    juce::String t = tr ("合格の基準（", "Pass (") + u8 (jpk::lab::levelName (proc.getLevel(), ja())) + tr ("）：", "): ");
    if (m.parts)
    {
        const float k = jpk::lab::toleranceScale (proc.getLevel());
        return t + tr ("真ん中のパートは C±", "centre parts C±") + juce::String (juce::roundToInt (8 * k))
                 + tr ("、振るパートはお手本との差 ±", ", panned parts within ±") + juce::String (juce::roundToInt (15 * k))
                 + tr ("（左右反転も可）", " of the reference (mirrored also OK)");
    }
    juce::StringArray s;
    for (const auto& it : score.items)
        s.add (it.name.get (ja()) + tr ("の差 ±", " within ±") + juce::String (it.tolerance, it.unit.isEmpty() ? 2 : 1) + (it.unit.isEmpty() ? "" : " " + it.unit));
    return t + (s.isEmpty() ? tr ("音を再生すると表示します", "shown when sound plays") : s.joinIntoString (tr ("、", ", ")));
}

juce::String PanWidthView::coachText (const jpk::lab::ScoreResult& score) const
{
    const auto& m = pw::missionAt (proc.getMission());
    if (! score.valid) return {};
    if (score.passed) return tr ("合格！ 解説：", "Passed! Why: ") + m.explain.get (ja());
    if (jpk::lab::hideMetersUntilReveal (proc.getLevel()) && ! proc.revealed)
        return tr ("［お手本］と［あなた］を何度か切り替えて、違いを耳で探しましょう。", "Switch Reference / Yours a few times and find the difference by ear.");
    // the criterion furthest outside its tolerance
    const jpk::lab::Criterion* worst = nullptr;
    for (const auto& it : score.items)
        if (! it.ok() && (worst == nullptr || std::abs (it.error()) / it.tolerance > std::abs (worst->error()) / worst->tolerance)) worst = &it;
    if (worst == nullptr) return {};
    const bool more = worst->error() > 0.0f;
    const juce::String name = worst->name.get (ja());
    if (m.parts)
        return name + tr (more ? " がお手本より右にあります。" : " がお手本より左にあります。", more ? " sits right of the reference." : " sits left of the reference.");
    const juce::String key (worst->name.en);
    if (key == "L/R balance") return tr (more ? "お手本より右に寄っています。" : "お手本より左に寄っています。", more ? "Leans right of the reference." : "Leans left of the reference.");
    if (key == "Width (S/M)") return tr (more ? "お手本より広すぎます。" : "お手本より狭いです。", more ? "Wider than the reference." : "Narrower than the reference.");
    if (key == "Correlation") return tr (more ? "お手本よりモノに近い（狭い）です。" : "左右がお手本よりばらばら（広い・逆相気味）です。［モノで聴く］で確かめて。",
                                         more ? "Closer to mono (narrower) than the reference." : "L and R are less alike than the reference (wide or out of phase). Check in Mono.");
    if (key == "Mono drop") return tr (more ? "モノにしたときの音量が、お手本より下がりにくい（狭すぎ）。" : "モノにすると、お手本より音量が下がります。［モノで聴く］で何が消えるか聴いて。",
                                       more ? "Holds up in mono better than the reference (too narrow)." : "Drops more in mono than the reference. Listen in Mono: what disappears?");
    return {};
}

void PanWidthView::paintCard (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawPanelSurface (g, area.toFloat(), kPanel, kGold);
    const auto& m = pw::missionAt (proc.getMission());
    const bool j = ja();
    auto r = area.reduced (14, 12);
    drawEyebrow (g, r.removeFromTop (16), "LEARNING PATH");
    auto titleRow = r.removeFromTop (26);
    drawPill (g, titleRow.removeFromLeft (48).reduced (0, 2).toFloat(), m.code, kGold, uiFont (10.5f, true));
    auto status = titleRow.removeFromRight (76);
    if (scoreVisible() && shownScore().valid) drawPill (g, status.reduced (1, 4).toFloat(), shownScore().passed ? tr ("合格", "PASS") : tr ("もう一度", "RETRY"), shownScore().passed ? kPass : kAccent, uiFont (9.5f, true));
    g.setColour (kText); g.setFont (uiFont (14.0f, true));
    g.drawFittedText (m.title.get (j), r.removeFromTop (42), juce::Justification::topLeft, 2);

    drawEyebrow (g, r.removeFromTop (16), "MISSION OBJECTIVE");
    auto goal = r.removeFromTop (66).reduced (0, 2);
    g.setColour (kAccent.withAlpha (0.10f)); g.fillRoundedRectangle (goal.toFloat(), 6.0f);
    g.setColour (kAccent); g.fillRoundedRectangle (juce::Rectangle<float> ((float) goal.getX(), (float) goal.getY() + 5.0f, 3.0f, (float) goal.getHeight() - 10.0f), 1.5f);
    g.setColour (kText); g.setFont (uiFont (11.0f, true));
    g.drawFittedText (m.goal.get (j), goal.reduced (10, 5), juce::Justification::topLeft, 4);

    drawEyebrow (g, r.removeFromTop (16), "PASS CRITERIA");
    auto crit = r.removeFromTop (54).reduced (0, 2);
    g.setColour (kGold.withAlpha (0.10f)); g.fillRoundedRectangle (crit.toFloat(), 6.0f);
    g.setColour (kGold); g.setFont (uiFont (10.5f));
    g.drawFittedText (criteriaText(), crit.reduced (9, 5), juce::Justification::topLeft, 4);

    drawEyebrow (g, r.removeFromTop (16), "FIRST MOVE");
    g.setColour (kText.withAlpha (0.88f)); g.setFont (uiFont (10.5f));
    g.drawFittedText (m.how.get (j), r.removeFromTop (78), juce::Justification::topLeft, 6);

    if (proc.hints.opened > 0)
    {
        const auto& c = proc.getChallenge();
        juce::String h;
        for (int i = 0; i < std::min (proc.hints.opened, (int) m.hints.size()); ++i)
        {
            juce::String t = m.hints[(size_t) i].get (j);
            t = t.replace ("{v}", m.kind == pw::Goal::Free ? pw::probName (c.prob, j) : pw::answerHint (c, j));
            h << tr ("ヒント", "HINT ") << juce::String (i + 1) << "  " << t << "\n";
        }
        auto hint = juce::Rectangle<int> (r.getX(), r.getY(), r.getWidth(), area.getBottom() - 300 - r.getY()).reduced (0, 2);
        g.setColour (kHint.withAlpha (0.10f)); g.fillRoundedRectangle (hint.toFloat(), 5.0f);
        g.setColour (kHint);
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (hint);
        juce::AttributedString as; as.append (h.trimEnd(), uiFont (9.5f), kHint); as.setWordWrap (juce::AttributedString::byWord);
        as.draw (g, hint.reduced (8, 4).toFloat());
    }

    const float controlsY = (float) area.getBottom() - 292.0f;
    g.setColour (kLine.brighter (0.25f)); g.drawHorizontalLine ((int) controlsY, (float) area.getX() + 12.0f, (float) area.getRight() - 12.0f);
    drawEyebrow (g, juce::Rectangle<int> (area.getX() + 14, (int) controlsY + 8, 200, 16), "AUDIO SOURCE");
    drawEyebrow (g, juce::Rectangle<int> (area.getX() + 14, (int) controlsY + 92, 200, 16), "MONITOR / A-B");

    const int total = pw::numMissions();
    int passed = 0;
    for (int i = 0; i < total; ++i) if (proc.getProgress().isPassed (pw::missionAt (i).code)) ++passed;
    auto label = juce::Rectangle<int> (area.getX() + 14, area.getBottom() - 34, area.getWidth() - 28, 12);
    g.setColour (kMuted); g.setFont (uiFont (9.5f, true));
    g.drawText ("COURSE PROGRESS", label.removeFromLeft (label.getWidth() - 42), juce::Justification::centredLeft);
    g.drawText (juce::String (passed) + " / " + juce::String (total), label, juce::Justification::centredRight);
    auto bar = juce::Rectangle<float> ((float) area.getX() + 14.0f, (float) area.getBottom() - 18.0f, (float) area.getWidth() - 28.0f, 6.0f);
    g.setColour (kLine); g.fillRoundedRectangle (bar, 2.0f);
    g.setColour (kPass); g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * (float) passed / (float) total), 2.0f);
}

void PanWidthView::paintToolsPanel (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawPanelSurface (g, area.toFloat(), kPanel, kAccent);
    const bool partsOn = proc.partsActive();
    auto r = area.reduced (16, 10);
    g.setColour (kText); g.setFont (uiFont (11.5f, true));
    g.drawText (partsOn ? tr ("パートごとのパン（ダブルクリックで C）", "Pan per part (double-click = C)")
                        : tr ("ステレオの道具（ダブルクリックで初期値）", "Stereo tools (double-click = start value)"), r.removeFromTop (20), juce::Justification::centredLeft);
    if (! partsOn)
    {
        // group frame around the two channel delays
        auto d = juce::Rectangle<int> (delayLL.getX() - 8, delayLL.getY() - 6, delayR.getRight() - delayLL.getX() + 16, delayR.getBottom() - delayLL.getY() + 10);
        g.setColour (kLine.brighter (0.2f)); g.drawRoundedRectangle (d.toFloat(), 6.0f, 1.0f);
        g.setColour (kMuted); g.setFont (uiFont (9.5f));
        g.drawText (tr ("チャンネルごとの遅れ（ms）", "per-channel delay (ms)"), d.withY (d.getBottom() + 2).withHeight (14), juce::Justification::centred);
    }
}

void PanWidthView::paintMeters (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawPanelSurface (g, area.toFloat(), kPanel, kAccent);
    auto r = area.reduced (14, 10);
    g.setColour (kGold); g.setFont (uiFont (12.0f, true));
    g.drawText (tr ("メーター", "METERS"), r.removeFromTop (22), juce::Justification::centredLeft);
    if (hideAnswers())
    {
        g.setColour (kMuted); g.setFont (uiFont (11.0f));
        g.drawFittedText (tr ("上級：耳で判断します。メーターは［答え合わせ］のあとに表示されます。", "Advanced: judge by ear. Meters appear after Reveal."), r, juce::Justification::centred, 3);
        return;
    }
    // correlation of what you hear
    g.setColour (kText); g.setFont (uiFont (10.5f, true));
    g.drawText (proc.isMyMix() ? tr ("相関（出力）", "Correlation (output)") : tr ("相関（いま聴いている音）", "Correlation (what you hear)"), r.removeFromTop (18), juce::Justification::centredLeft);
    auto bar = r.removeFromTop (22).reduced (0, 3).toFloat();
    g.setColour (kBg); g.fillRoundedRectangle (bar, 4.0f);
    auto xOf = [&] (float v) { return bar.getX() + bar.getWidth() * (juce::jlimit (-1.0f, 1.0f, v) + 1.0f) * 0.5f; };
    g.setColour (kDirty.withAlpha (0.25f)); g.fillRect (juce::Rectangle<float>::leftTopRightBottom (bar.getX(), bar.getY(), xOf (0.0f), bar.getBottom()));
    const float x = xOf (shown.correlation);
    g.setColour (shown.correlation < 0.0f ? kDirty : kAccent);
    g.fillRect (juce::Rectangle<float>::leftTopRightBottom (std::min (x, xOf (0.0f)), bar.getY() + 3.0f, std::max (x, xOf (0.0f)), bar.getBottom() - 3.0f));
    g.setColour (kText); g.drawLine (x, bar.getY() - 2.0f, x, bar.getBottom() + 2.0f, 2.0f);
    auto lab = r.removeFromTop (16);
    g.setColour (kMuted); g.setFont (uiFont (9.0f));
    g.drawText (u8 ("−1"), lab, juce::Justification::left); g.drawText ("0", lab, juce::Justification::centred); g.drawText ("+1", lab, juce::Justification::right);
    r.removeFromTop (8);

    // table: reference / problem / yours (3 s average); My Mix: input / output
    const bool mm = proc.isMyMix();
    const int ncol = mm ? 2 : 3;
    const int c0 = 112, cw = (r.getWidth() - c0) / ncol;
    auto head = r.removeFromTop (20);
    head.removeFromLeft (c0);
    g.setFont (uiFont (10.0f, true));
    if (mm)
    {
        g.setColour (kClean); g.drawText (tr ("入力", "In"), head.removeFromLeft (cw), juce::Justification::centred);
        g.setColour (kAccent); g.drawText (tr ("出力", "Out"), head.removeFromLeft (cw), juce::Justification::centred);
    }
    else
    {
        g.setColour (kClean); g.drawText (tr ("お手本", "Ref"), head.removeFromLeft (cw), juce::Justification::centred);
        g.setColour (kDirty); g.drawText (tr ("課題", "Problem"), head.removeFromLeft (cw), juce::Justification::centred);
        g.setColour (kAccent); g.drawText (tr ("あなた", "Yours"), head.removeFromLeft (cw), juce::Justification::centred);
    }
    struct Row { const char* ja; const char* en; float a, b, c; int dec; const char* unit; };
    const Row rows[] {
        { "相関", "Correlation", refR.correlation, probR.correlation, yourR.correlation, 2, "" },
        { "左右バランス", "L/R balance", refR.balanceDb, probR.balanceDb, yourR.balanceDb, 1, "dB" },
        { "広がり S/M", "Width S/M", refR.widthDb, probR.widthDb, yourR.widthDb, 1, "dB" },
        { "モノ化時の低下", "Mono drop", refR.monoDropDb, probR.monoDropDb, yourR.monoDropDb, 1, "dB" },
    };
    for (const auto& row : rows)
    {
        auto line = r.removeFromTop (26).reduced (0, 2);
        g.setColour (kText); g.setFont (uiFont (10.0f));
        g.drawText (tr (row.ja, row.en), line.removeFromLeft (c0), juce::Justification::centredLeft);
        const juce::Colour cols[3] { mm ? kClean : kClean, mm ? kAccent : kDirty, kAccent };
        const float vals[3] { row.a, mm ? row.c : row.b, row.c };
        for (int k = 0; k < ncol; ++k)
        {
            auto cell = line.removeFromLeft (cw).reduced (2, 0);
            g.setColour (cols[k].withAlpha (0.35f)); g.fillRoundedRectangle (cell.toFloat(), 3.0f);
            g.setColour (kText); g.setFont (uiFont (10.0f, true));
            g.drawText (refR.valid ? fmt (vals[k], row.dec) : u8 ("—"), cell, juce::Justification::centred);
        }
    }
    g.setColour (kMuted); g.setFont (uiFont (9.0f));
    g.drawFittedText (mm ? tr ("表は3秒平均。入力はこのプラグインに入ってくる音、出力は道具を通した音です。", "Table: 3 s average. In = what comes into the plugin, Out = after your tools.")
                         : tr ("表は3秒平均。音量をそろえる前の値で比べます。", "Table: 3 s average, before level matching."), r.removeFromTop (30), juce::Justification::topLeft, 2);
}

void PanWidthView::paintMyMixCard (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawPanelSurface (g, area.toFloat(), kPanel, kAccent);
    const bool j = ja();
    auto r = area.reduced (14, 12);
    drawEyebrow (g, r.removeFromTop (16), "MY MIX");
    auto titleRow = r.removeFromTop (26);
    drawPill (g, titleRow.removeFromLeft (56).reduced (0, 2).toFloat(), "MSN065", kAccent, uiFont (10.5f, true));
    g.setColour (kText); g.setFont (uiFont (14.0f, true));
    g.drawText (tr ("自分の曲のパンと幅", "Pan & width of your track"), titleRow.withTrimmedLeft (6), juce::Justification::centredLeft);
    g.setColour (kText.withAlpha (0.88f)); g.setFont (uiFont (10.5f));
    g.drawFittedText (tr ("DAW の入力にそのままかかります。点数や判定はありません。Pan・Width・ディレイで整え、ランプとメーターで確認します。",
                          "Runs on the DAW input as a real processor. No score, no judging. Set Pan, Width and delays, and check the lamps and meters."),
                      r.removeFromTop (70), juce::Justification::topLeft, 5);
    drawEyebrow (g, r.removeFromTop (16), "TRACK ROLE");
    r.removeFromTop (28 + 8);   // roleBox
    drawEyebrow (g, r.removeFromTop (16), "CHECKPOINTS");
    for (const auto& it : guide)
    {
        auto row = r.removeFromTop (34);
        auto dot = row.removeFromLeft (22).withSizeKeepingCentre (12, 12).toFloat();
        g.setColour (jpk::lab::lampColour (it.lamp)); g.fillEllipse (dot);
        g.setColour (kText); g.setFont (uiFont (10.5f));
        auto vr = row.removeFromRight (80);
        g.drawText (it.name.get (j), row, juce::Justification::centredLeft);
        g.setColour (kMuted); g.drawText (it.value.isEmpty() ? u8 ("—") : it.value, vr, juce::Justification::centredRight);
    }
    const float controlsY = (float) area.getBottom() - 292.0f;
    g.setColour (kLine.brighter (0.25f)); g.drawHorizontalLine ((int) controlsY, (float) area.getX() + 12.0f, (float) area.getRight() - 12.0f);
    drawEyebrow (g, juce::Rectangle<int> (area.getX() + 14, (int) controlsY + 8, 200, 16), "LISTEN");
    g.setColour (kMuted); g.setFont (uiFont (9.5f));
    g.drawFittedText (tr ("入力は DAW のトラックに固定です。上の［押して処理前を聴く］で処理前と比べられます（音量は処理後にそろえます）。",
                          "The input is the DAW track. Hold \"Hold: hear input\" in the header to compare with the unprocessed sound (level matched)."),
                      juce::Rectangle<int> (area.getX() + 14, (int) controlsY + 100, area.getWidth() - 28, 90), juce::Justification::topLeft, 6);
}

void PanWidthView::paintGuide (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawPanelSurface (g, area.toFloat(), kPanel, kGold);
    auto r = area.reduced (14, 10);
    g.setColour (kGold); g.setFont (uiFont (12.0f, true));
    g.drawText (tr ("ガイド", "GUIDE"), r.removeFromTop (24), juce::Justification::centredLeft);
    g.setColour (kMuted); g.setFont (uiFont (9.5f));
    g.drawFittedText (tr ("目安です。点数ではありません。", "A rule of thumb, not a score."), r.removeFromTop (18), juce::Justification::topLeft, 1);
    r.removeFromTop (6);
    bool any = false, haveSignal = refR.valid;
    for (const auto& it : guide)
    {
        if (it.lamp != jpk::lab::Lamp::Yellow && it.lamp != jpk::lab::Lamp::Red) continue;
        any = true;
        auto row = r.removeFromTop (58);
        auto dot = row.removeFromLeft (22).removeFromTop (22).withSizeKeepingCentre (12, 12).toFloat();
        g.setColour (jpk::lab::lampColour (it.lamp)); g.fillEllipse (dot);
        g.setColour (kText); g.setFont (uiFont (10.5f, true));
        g.drawText (it.name.get (ja()) + "  " + it.value, row.removeFromTop (20), juce::Justification::centredLeft);
        g.setColour (kText.withAlpha (0.88f)); g.setFont (uiFont (10.0f));
        g.drawFittedText (it.reason.get (ja()), row, juce::Justification::topLeft, 2);
    }
    if (! any)
    {
        g.setColour (haveSignal ? kPass : kMuted); g.setFont (uiFont (11.0f));
        g.drawFittedText (haveSignal ? tr ("気になる点はありません。", "Nothing stands out.") : tr ("再生すると表示されます（約3秒で安定）。", "Play to see the guide (settles in ~3 s)."), r.removeFromTop (40), juce::Justification::topLeft, 2);
    }
}

void PanWidthView::paintResult (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawPanelSurface (g, area.toFloat(), kPanel, kGold);
    auto r = area.reduced (14, 10);
    auto head = r.removeFromTop (24);
    g.setColour (kGold); g.setFont (uiFont (12.0f, true));
    g.drawText (tr ("判定", "RESULT"), head, juce::Justification::centredLeft);
    const bool live = proc.isLiveScore();
    r.removeFromTop (44);   // the Judge / Reveal buttons
    if (! live && proc.judgePendingAt > 0.0)
    {
        g.setColour (kGold); g.setFont (uiFont (11.0f, true));
        g.drawFittedText (tr ("判定中…（音が落ち着くまで数秒お待ちください）", "Judging… (a few seconds while the sound settles)"), r.removeFromTop (40), juce::Justification::topLeft, 2);
        return;
    }
    if (! score.valid)
    {
        g.setColour (kMuted); g.setFont (uiFont (11.0f));
        g.drawFittedText (tr ("▶ で再生すると判定できます（約3秒で安定）。", "Press ▶: judging needs sound (settles in ~3 s)."), r, juce::Justification::centredTop, 3);
        return;
    }
    if (! live && ! proc.hasJudged)
    {
        g.setColour (kText.withAlpha (0.9f)); g.setFont (uiFont (11.0f));
        g.drawFittedText (tr ("耳で聴いて設定できたら［判定する］を押してください。合格かどうかと点数は、判定のあとに表示されます。\n\n（いつも点数を見ながら練習したいときは「点数を常に表示」をオンに）",
                              "When you have set it by ear, press Judge. Pass or fail and the score appear after judging.\n\n(To practise with the score always visible, switch on \"Always show score\".)"),
                          r, juce::Justification::topLeft, 8);
        return;
    }
    const auto& score = shownScore();
    if (! live && proc.judgedStale)
    {
        g.setColour (kGold); g.setFont (uiFont (10.5f, true));
        g.drawFittedText (tr ("設定を変えました。もう一度［判定する］を押してください（下は前回の判定）。", "Settings changed. Press Judge again (below: the last judgement)."), r.removeFromTop (34), juce::Justification::topLeft, 2);
    }
    g.setColour (score.passed ? kPass : kAccent); g.setFont (uiFont (13.0f, true));
    g.drawText ((score.passed ? tr ("合格 ✓  ", "PASS ✓  ") : (live ? tr ("まだ  ", "Not yet  ") : tr ("不合格  ", "Fail  "))) + juce::String (juce::roundToInt (score.score)) + tr (" 点", " pts"),
                head.withTrimmedRight (158), juce::Justification::centredRight);
    const bool hide = hideAnswers();
    const bool compact = score.items.size() > 4;
    for (const auto& it : score.items)
    {
        auto row = r.removeFromTop (compact ? 26 : 44);
        g.setColour (kText); g.setFont (uiFont (10.0f));
        auto top = compact ? row.removeFromLeft (92) : row.removeFromTop (18);
        g.drawText (it.name.get (ja()), top, juce::Justification::centredLeft);
        // bar: centre = same as the reference, marks = tolerance
        auto bar = row.removeFromTop (compact ? 26 : 14).reduced (0, compact ? 8 : 3).toFloat();
        if (compact) bar.removeFromRight (26.0f);
        g.setColour (kLine); g.fillRoundedRectangle (bar, 2.0f);
        const float cx = bar.getCentreX(), half = bar.getWidth() * 0.5f;
        const float e = juce::jlimit (-2.5f, 2.5f, it.error() / it.tolerance);
        g.setColour (it.ok() ? kPass : kWarn);
        if (hide) g.fillRoundedRectangle (bar, 2.0f);   // advanced: in / out only, no direction
        else g.fillRect (juce::Rectangle<float>::leftTopRightBottom (std::min (cx, cx + e / 2.5f * half), bar.getY(), std::max (cx, cx + e / 2.5f * half) + 1.0f, bar.getBottom()));
        g.setColour (kGold);
        g.drawVerticalLine ((int) (cx - half / 2.5f), bar.getY() - 2.0f, bar.getBottom() + 2.0f);
        g.drawVerticalLine ((int) (cx + half / 2.5f), bar.getY() - 2.0f, bar.getBottom() + 2.0f);
        g.setColour (kText); g.drawVerticalLine ((int) cx, bar.getY() - 3.0f, bar.getBottom() + 3.0f);
        if (compact)
        {
            g.setColour (it.ok() ? kPass : kWarn); g.setFont (uiFont (11.0f, true));
            g.drawText (it.ok() ? u8 ("○") : u8 ("×"), juce::Rectangle<int> ((int) bar.getRight() + 4, row.getY() - 26, 22, 26), juce::Justification::centred);
        }
        else
        {
            g.setColour (kMuted); g.setFont (uiFont (9.5f));
            const int dec = it.unit.isEmpty() ? 2 : 1;
            g.drawText (hide ? tr ("お手本との差：", "Difference: ") + (it.ok() ? tr ("許容内", "within tolerance") : tr ("許容外", "outside tolerance"))
                             : tr ("お手本 ", "Ref ") + fmt (it.reference, dec, it.unit) + tr ("  あなた ", "  Yours ") + fmt (it.yours, dec, it.unit)
                               + tr ("  許容 ±", "  Tol ±") + juce::String (it.tolerance, dec),
                        row, juce::Justification::centredLeft);
        }
    }
    r.removeFromTop (8);
    g.setColour (score.passed ? kPass : kText.withAlpha (0.9f)); g.setFont (uiFont (10.5f));
    g.drawFittedText (coachText (score), r.removeFromTop (110), juce::Justification::topLeft, 6);
    if (proc.revealed)
    {
        const auto& c = proc.getChallenge();
        auto box = r.removeFromTop (96).reduced (0, 4);
        g.setColour (kHint.withAlpha (0.10f)); g.fillRoundedRectangle (box.toFloat(), 5.0f);
        g.setColour (kHint); g.setFont (uiFont (10.5f));
        g.drawFittedText (tr ("答え合わせ：隠れていた問題は「", "Reveal: the hidden problem was \"") + pw::probName (c.prob, ja()) + tr ("」。\n戻す設定の例：", "\".\nA setting that undoes it: ")
                          + pw::answerHint (c, ja()) + tr ("\n結果が合えば、別の直し方でも正解です。", "\nAny other way that reaches the result also passes."),
                          box.reduced (8, 5), juce::Justification::topLeft, 6);
    }
}

//==============================================================================
void PanWidthView::resized()
{
    auto all = getLocalBounds().reduced (12, 10);
    headerArea = all.removeFromTop (50);
    {
        auto h = headerArea.reduced (10, 9);
        h.removeFromLeft (28 + kBrandW + 10);   // mark + title / byline + version
        modeMyBtn.setBounds (h.removeFromLeft (70)); modeLessonBtn.setBounds (h.removeFromLeft (70)); h.removeFromLeft (12);   // My Mix | Lessons
        langBtn.setBounds (h.removeFromRight (44));
        h.removeFromRight (6);
        zoom.setBounds (h.removeFromRight (62));
        h.removeFromRight (12);
        compareBtn.setBounds (h.removeFromRight (170));
        nextBtn.setBounds (h.removeFromRight (82)); h.removeFromRight (6);
        newBtn.setBounds (h.removeFromRight (96)); h.removeFromRight (6);
        retryBtn.setBounds (h.removeFromRight (90)); h.removeFromRight (6);
        levelBox.setBounds (h.removeFromRight (96)); h.removeFromRight (6);
        prevBtn.setBounds (h.removeFromLeft (78)); h.removeFromLeft (6);   // left of the lesson selector (same as Cleanup)
        missionBox.setBounds (h.removeFromLeft (std::min (h.getWidth(), 420)));
    }
    all.removeFromTop (10);
    cardArea = all.removeFromLeft (270);
    all.removeFromLeft (12);
    auto right = all.removeFromRight (330);
    all.removeFromRight (12);
    meterArea = right.removeFromTop (300);
    right.removeFromTop (10);
    resultArea = right;
    {
        auto rr = resultArea.reduced (14, 10);
        auto head = rr.removeFromTop (24);
        liveBtn.setBounds (head.removeFromRight (150));
        auto row = rr.removeFromTop (40).reduced (0, 4);   // [判定する] [答え合わせ] side by side
        judgeBtn.setBounds (row.removeFromLeft ((row.getWidth() - 8) / 2));
        row.removeFromLeft (8);
        revealBtn.setBounds (row);
    }
    toolsArea = all.removeFromBottom (210);
    all.removeFromBottom (12);
    fieldArea = all.reduced (6);
    field.setBounds (fieldArea);

    // left card controls (same places as Cleanup Lab)
    {
        const int y0 = cardArea.getBottom() - 292;
        auto c = juce::Rectangle<int> (cardArea.getX() + 14, y0 + 26, cardArea.getWidth() - 28, 260);
        if (proc.isMyMix())
        {
            monBtns[3].setBounds (c.removeFromTop (28).reduced (1)); c.removeFromTop (4);
            matchBtn.setBounds (c.removeFromTop (28).reduced (1));
            // role selector sits under the explanation (see paintMyMixCard)
            roleBox.setBounds (cardArea.getX() + 14, cardArea.getY() + 12 + 16 + 26 + 70 + 16, cardArea.getWidth() - 28, 28);
            goto toolsLayout;
        }
        auto srcRow = c.removeFromTop (28);
        playBtn.setBounds (srcRow.removeFromRight (60).reduced (1));
        srcRow.removeFromRight (4);
        sourceBox.setBounds (srcRow);
        c.removeFromTop (4);
        sampleBox.setBounds (c.removeFromTop (28));
        c.removeFromTop (30);   // MONITOR eyebrow
        auto m1 = c.removeFromTop (28), m2 = c.removeFromTop (28);
        monBtns[0].setBounds (m1.removeFromLeft (m1.getWidth() / 2).reduced (1));
        monBtns[1].setBounds (m1.reduced (1));
        monBtns[2].setBounds (m2.removeFromLeft (m2.getWidth() / 2).reduced (1));
        monBtns[3].setBounds (m2.reduced (1));
        c.removeFromTop (4);
        matchBtn.setBounds (c.removeFromTop (28).reduced (1));
        c.removeFromTop (3);
        hintBtn.setBounds (c.removeFromTop (28).reduced (1));
    }

    toolsLayout:
    // tools
    auto t = toolsArea.reduced (16, 10);
    t.removeFromTop (26);
    if (proc.partsActive())
    {
        const int w = t.getWidth() / pw::kParts;
        for (int i = 0; i < pw::kParts; ++i)
        {
            auto col = t.removeFromLeft (w).reduced (4, 0);
            auto top = col.removeFromTop (20);
            soloBtns[(size_t) i].setBounds (top.removeFromRight (22));
            partLabels[(size_t) i].setBounds (top);
            partKnobs[(size_t) i].setBounds (col.removeFromTop (130));
        }
    }
    else
    {
        const int w = 120;
        auto place = [&] (juce::Slider& k, juce::Label& l) { auto col = t.removeFromLeft (w).reduced (6, 0); l.setBounds (col.removeFromTop (20)); k.setBounds (col.removeFromTop (124)); };
        place (pan, panL); place (width, widthL);
        t.removeFromLeft (30);
        place (delayL, delayLL); place (delayR, delayRL);
        t.removeFromLeft (30);
        polBtn.setBounds (t.removeFromLeft (240).withSizeKeepingCentre (240, 30).withY (t.getY() + 60));
    }
}
