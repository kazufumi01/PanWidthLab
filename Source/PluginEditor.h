#pragma once
// Pan & Width Lab — functional prototype UI (large text, hints). The final visual design is done separately.
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "ScalingEditor.h"

class PanWidthView : public juce::Component, private juce::Timer
{
public:
    explicit PanWidthView (PanWidthProcessor&);
    ~PanWidthView() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    ZoomButton zoom;
    std::function<void (int, int)> onBaseSizeChanged;
    static constexpr int kW = 1120, kH = 780;

private:
    void timerCallback() override;
    void refreshTexts();
    void refreshMissionButtons();
    void setMonitor (int m);
    bool ja() const { return proc.isJapanese(); }
    juce::String u8 (const char* s) const { return juce::String::fromUTF8 (s); }
    void drawMeters (juce::Graphics&, juce::Rectangle<int>);
    void drawResult (juce::Graphics&, juce::Rectangle<int>);

    PanWidthProcessor& proc;
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    juce::Label title;
    juce::ComboBox level;
    juce::TextButton langBtn;
    juce::OwnedArray<juce::TextButton> missionBtns;
    juce::Label mTitle, mGoal;
    juce::TextEditor hintBox;
    juce::TextButton hintBtn, newBtn, revealBtn;
    juce::TextButton monBtn[3];
    juce::ToggleButton matchBtn, monoBtn, polBtn;
    juce::ComboBox source, demoVar, haasSide;
    juce::TextButton loadBtn;
    juce::Slider pan, width, haas;
    juce::Label panL, widthL, haasL;
    juce::Slider stemPan[pw::kStems];
    juce::Label stemL[pw::kStems];
    std::unique_ptr<SA> aPan, aWidth, aHaas, aStem[pw::kStems];
    std::unique_ptr<BA> aMatch, aMono, aPol;
    std::unique_ptr<CA> aSource, aDemo, aSide;
    std::unique_ptr<juce::FileChooser> chooser;

    juce::Rectangle<int> meterArea, resultArea;
    jpk::StereoReading shown;
    jpk::lab::ScoreResult score;
    int lastMission = -1;
};

class PanWidthEditor : public ScalingEditor<PanWidthView, PanWidthProcessor>
{
public:
    explicit PanWidthEditor (PanWidthProcessor& p) : ScalingEditor (p, PanWidthView::kW, PanWidthView::kH, "PanWidthLab.zoom") {}
};
