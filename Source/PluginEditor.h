#pragma once
// Pan & Width Lab — UI in the Lab series layout (same colours, panels, knobs and placement as Cleanup Lab):
//   header / left: mission card + source + monitor / centre: stereo field + tools / right: meters + result.
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "ScalingEditor.h"

namespace ui
{
const juce::Colour kBg      (0xff15171b);
const juce::Colour kPanel   (0xff1d2026);
const juce::Colour kLine    (0xff2c3038);
const juce::Colour kText    (0xffe6e8ec);
const juce::Colour kMuted   (0xff8b919c);
const juce::Colour kAccent  (0xff5fd1c4);   // yours
const juce::Colour kDirty   (0xffe5785a);   // problem
const juce::Colour kClean   (0xff9aa3b5);   // reference
const juce::Colour kWarn    (0xff6fa0ff);
const juce::Colour kPass    (0xff7bd88f);
const juce::Colour kGold    (0xffe8c15a);
const juce::Colour kHint    (0xff9fd8ff);

constexpr float kTextScale = 1.20f;   // same as Cleanup Lab
constexpr int kBrandW = 330;          // header title "Mix Study Note 065 ..." + byline (same as Cleanup)
inline juce::Font uiFont (float s, bool bold = false)
{
   #if JUCE_MAC
    return juce::Font (juce::FontOptions ("Hiragino Sans", s * kTextScale, bold ? juce::Font::bold : juce::Font::plain));
   #else
    return juce::Font (juce::FontOptions (s * kTextScale, bold ? juce::Font::bold : juce::Font::plain));
   #endif
}
}

/** Lab series control styling (from Cleanup Lab). Knobs with the "bipolar" property draw from 12 o'clock and show a centre mark. */
class LabLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    LabLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return ui::uiFont (11.0f, true); }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return ui::uiFont (11.0f); }
    juce::Font getPopupMenuFont() override { return ui::uiFont (11.5f); }
    juce::Label* createSliderTextBox (juce::Slider&) override;
};

/** Stereo field: what you hear as a goniometer (M up, L upper-left, R upper-right) + positions on an L–C–R line.
    1-2 adds a "reference memo" row: part tags you drag to where you hear them in the reference (double-click = C). */
class StereoFieldView : public juce::Component
{
public:
    explicit StereoFieldView (PanWidthProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void update();
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { dragPart = -1; }
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
private:
    int hitMemo (juce::Point<float>) const;
    float posForX (float x) const;
    PanWidthProcessor& proc;
    std::array<float, PanWidthProcessor::kScopeSize> m {}, s {};
    std::array<juce::Rectangle<float>, pw::kParts> memoRects {};
    juce::Rectangle<float> memoLine;
    int dragPart = -1;
};

class PanWidthView : public juce::Component, private juce::Timer
{
public:
    explicit PanWidthView (PanWidthProcessor&);
    ~PanWidthView() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void tickForSnapshot() { timerCallback(); }

    ZoomButton zoom;
    std::function<void (int, int)> onBaseSizeChanged;
    static constexpr int kW = 1400, kH = 800;

private:
    void timerCallback() override;
    void refreshTexts();
    void refreshMissionBox();
    void refreshSampleList();
    void setMonitor (int m);
    bool ja() const { return proc.isJapanese(); }
    juce::String tr (const char* j, const char* e) const { return juce::String::fromUTF8 (ja() ? j : e); }
    bool hideAnswers() const { return ! proc.isMyMix() && jpk::lab::hideMetersUntilReveal (proc.getLevel()) && ! proc.revealed; }
    void paintHeader (juce::Graphics&);
    void paintCard (juce::Graphics&, juce::Rectangle<int>);
    void paintMeters (juce::Graphics&, juce::Rectangle<int>);
    void paintResult (juce::Graphics&, juce::Rectangle<int>);
    void paintMyMixCard (juce::Graphics&, juce::Rectangle<int>);
    void paintGuide (juce::Graphics&, juce::Rectangle<int>);
    void applyMode();
    void paintToolsPanel (juce::Graphics&, juce::Rectangle<int>);
    juce::String criteriaText() const;
    juce::String coachText (const jpk::lab::ScoreResult&) const;
    const jpk::lab::ScoreResult& shownScore() const { return proc.isLiveScore() ? score : proc.judged; }
    bool scoreVisible() const { return proc.isLiveScore() || proc.hasJudged; }
    void judge();
    float toolsHash() const;
    float lastHash = 0.0f;

    PanWidthProcessor& proc;
    LabLookAndFeel lnf;   // before the child components so it outlives them
    StereoFieldView field;

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    juce::ComboBox missionBox, levelBox, sourceBox, sampleBox;
    juce::TextButton prevBtn, retryBtn, newBtn, nextBtn, revealBtn, langBtn, hintBtn, playBtn, matchBtn, judgeBtn;
    juce::ToggleButton liveBtn;
    juce::TextButton modeMyBtn, modeLessonBtn, compareBtn;   // header: My Mix | Lessons, hold to hear the input
    juce::ComboBox roleBox;
    std::vector<jpk::lab::GuideItem> guide;
    int lastMode = -1;
    std::array<juce::TextButton, pw::kParts> soloBtns;
    std::array<juce::TextButton, 4> monBtns;   // Reference, Problem, Yours, Mono
    juce::Array<juce::File> sampleFiles;

    juce::Slider pan, width, delayL, delayR;
    juce::Label panL, widthL, delayLL, delayRL;
    juce::ToggleButton polBtn;
    std::array<juce::Slider, pw::kParts> partKnobs;
    std::array<juce::Label, pw::kParts> partLabels;
    std::unique_ptr<SA> aPan, aWidth, aDelayL, aDelayR, aPart[pw::kParts];
    std::unique_ptr<BA> aPol, aMono;
    std::unique_ptr<CA> aSource;

    juce::Rectangle<int> headerArea, cardArea, fieldArea, toolsArea, meterArea, resultArea;
    jpk::StereoReading shown, refR, probR, yourR;
    jpk::lab::ScoreResult score;
    int lastMission = -1, sampleTick = 0;
    uint32_t lastSeed = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PanWidthView)
};

class PanWidthEditor : public ScalingEditor<PanWidthView, PanWidthProcessor>
{
public:
    explicit PanWidthEditor (PanWidthProcessor& p) : ScalingEditor (p, PanWidthView::kW, PanWidthView::kH, "PanWidthLab") {}
};
