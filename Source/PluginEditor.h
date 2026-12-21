#pragma once
// Pan & Width Lab — UI in the Lab series layout (same colours, panels, knobs and placement as Cleanup Lab):
//   header / left: mission card + source + monitor / centre: stereo field + tools / right: meters + result.
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "JpkFlat.h"
#include "ScalingEditor.h"

namespace ui
{
// remapped to the flat tokens (jpk::flat::col); only the stereo field view still uses these names
inline const juce::Colour& kBg = jpk::flat::col::panel;
inline const juce::Colour& kPanel = jpk::flat::col::panel;
inline const juce::Colour& kLine = jpk::flat::col::line;
inline const juce::Colour& kText = jpk::flat::col::text;
inline const juce::Colour& kMuted = jpk::flat::col::sub;
inline const juce::Colour& kAccent = jpk::flat::col::data;     // yours
inline const juce::Colour& kClean = jpk::flat::col::sub;      // reference
inline const juce::Colour& kGold = jpk::flat::col::target;
inline juce::Font uiFont (float s, bool bold = false) { return jpk::flat::sans (s * 1.12f, bold); }
}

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
    static constexpr int kTrails = 4;                    // current frame + 3 frames of afterglow
    std::array<float, PanWidthProcessor::kScopeSize> m {}, s {};
    std::array<std::array<float, PanWidthProcessor::kScopeSize>, kTrails> trailM {}, trailS {};
    int staleTicks = 0;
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
    void previewHelp (int i) { juce::Component* t[] { &stopBtn, &judgeBtn, knobs[0].get(), &monBtns[0] }; help.previewFor (*t[juce::jlimit (0, 3, i)]); }

    ZoomButton zoom;
    std::function<void (int, int)> onBaseSizeChanged;
    static constexpr int kW = 1560, kH = 880;

private:
    using FB = jpk::flat::FlatButton;
    using AK = jpk::flat::ArcKnob;
    void timerCallback() override;
    void refreshTexts();
    void refreshPicker();
    void refreshSampleList();
    void applyMode();
    void setMonitor (int m);
    void setSource (int s);
    bool ja() const { return proc.isJapanese(); }
    juce::String tr (const char* j, const char* e) const { return juce::String::fromUTF8 (ja() ? j : e); }
    bool hideAnswers() const { return ! proc.isMyMix() && jpk::lab::hideMetersUntilReveal (proc.getLevel()) && ! proc.revealed; }
    void paintLeftLesson (juce::Graphics&);
    void paintLeftMyMix (juce::Graphics&);
    void paintReadout (juce::Graphics&);
    void paintJudge (juce::Graphics&);
    void paintGuide (juce::Graphics&);
    void paintTools (juce::Graphics&);
    void setupHelp();
    juce::String criteriaText() const;
    juce::String coachText (const jpk::lab::ScoreResult&) const;
    const jpk::lab::ScoreResult& shownScore() const { return proc.isLiveScore() ? score : proc.judged; }
    bool scoreVisible() const { return proc.isLiveScore() || proc.hasJudged; }
    void judge();
    float toolsHash() const;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    float lastHash = 0.0f;

    PanWidthProcessor& proc;
    jpk::flat::FlatLookAndFeel lnf;   // before the child components so it outlives them
    StereoFieldView field;

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    juce::ComboBox sourceBox;   // hidden: carries the "source" parameter attachment
    jpk::flat::LessonPicker picker;
    FB modeMyBtn { "MY MIX", FB::Skin::Bar }, modeLessonBtn { "LESSON", FB::Skin::Bar }, compareBtn { "HOLD: HEAR INPUT", FB::Skin::Bar };
    FB prevBtn { "", FB::Skin::Bar }, nextBtn { "", FB::Skin::Bar }, retryBtn { "RETRY", FB::Skin::Bar }, newBtn { "NEW PROBLEM", FB::Skin::Bar }, langBtn { "EN", FB::Skin::Bar }, helpBtn { "HELP", FB::Skin::Bar };
    FB levelBtn[3] { { "BEG", FB::Skin::Bar }, { "INT", FB::Skin::Bar }, { "ADV", FB::Skin::Bar } };
    FB stopBtn { "", FB::Skin::Hot }, srcBtn[3] { { "DEMO" }, { "TRACK" }, { "SAMPLE" } }, sampleBtn { "" };
    std::array<FB, 4> monBtns { FB ("REFERENCE"), FB ("PROBLEM"), FB ("YOURS"), FB ("MONO") };
    FB matchBtn { "LEVEL MATCH" }, hintBtn { "HINT" }, roleBtn { "" };
    FB judgeBtn { "JUDGE" }, revealBtn { "ANSWER", FB::Skin::Outline }, liveBtn { "LIVE SCORE" }, polBtn { "FLIP POLARITY R" };
    std::array<FB, pw::kParts> soloBtns;
    jpk::flat::StepList stepList;
    std::array<std::unique_ptr<AK>, 4 + pw::kParts> knobs;   // 0 pan, 1 width, 2 delay L, 3 delay R, 4.. parts
    std::array<std::unique_ptr<SA>, 4 + pw::kParts> knobAtt;
    jpk::flat::CreditLabel credit;
    jpk::flat::HelpBubble help;
    std::unique_ptr<BA> aPol, aMono;
    std::unique_ptr<CA> aSource;
    bool helpOn = true;
    std::vector<std::pair<juce::Rectangle<int>, juce::String>> helpCells;

    juce::Array<juce::File> sampleFiles;
    std::vector<jpk::lab::GuideItem> guide;
    int lastMode = -1;
    int sepX[4] {};
    juce::Rectangle<int> barArea, cardArea, fieldArea, toolsArea, readoutArea, judgeArea;
    juce::Rectangle<int> codeR, titleR, missionLabelR, goalR, critR, howLabelR, howR, sourceLabelR, autoR, listenLabelR, hintTextR, progLabelR, progBarR, roleLabelR, noteR, checkR, descR;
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
    void tickForSnapshot() { getView().tickForSnapshot(); }
    void previewHelp (int i) { getView().previewHelp (i); }
};
