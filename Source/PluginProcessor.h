#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PanDSP.h"
#include "StereoMeter.h"
#include "LevelMatch.h"
#include "StemSynth.h"
#include "SampleSource.h"
#include "LabMission.h"

namespace pid
{
static const char* monitor  = "monitor";   // 0 Reference, 1 Problem, 2 Yours
static const char* source   = "source";    // 0 Input, 1 Demo, 2 Sample
static const char* demoVar  = "demoVar";
static const char* pan      = "pan";
static const char* width    = "width";     // %
static const char* haasMs   = "haasMs";
static const char* haasSide = "haasSide";  // 0 L, 1 R
static const char* polR     = "polR";
static const char* monoChk  = "monoChk";
static const char* matchLvl = "matchLvl";
inline juce::String stemPan (int i) { return "stemPan" + juce::String (i + 1); }
}

class PanWidthProcessor : public juce::AudioProcessor
{
public:
    PanWidthProcessor();
    ~PanWidthProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::ValueTree uiState { "UI" };

    // missions (message thread)
    int getMission() const { return challenge.mission; }
    void setMission (int idx);
    void newChallenge();
    const pw::Challenge& getChallenge() const { return challenge; }
    jpk::lab::ScoreResult currentScore() const;
    jpk::lab::Progress& getProgress() { return progress; }
    jpk::lab::HintLadder hints;
    bool revealed = false;

    // meters (message thread)
    jpk::StereoReading displayReading() const { return displayMeter.read(); }
    jpk::StereoReading refReading() const { return refMeter.read(); }
    jpk::StereoReading yourReading() const { return yourMeter.read(); }

    // settings
    bool isJapanese() const { return (bool) uiState.getProperty ("ja", true); }
    void setJapanese (bool ja) { uiState.setProperty ("ja", ja, nullptr); }
    int getLevel() const { return jpk::lab::clampLevel ((int) uiState.getProperty ("level", 0)); }
    void setLevel (int l) { uiState.setProperty ("level", jpk::lab::clampLevel (l), nullptr); }

    jpk::SampleSource& getSamples() { return samples; }
    bool loadSample (const juce::File& f);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void renderSource (juce::AudioBuffer<float>& in, int n);
    void renderStems (int n, bool stemMission);
    pw::StereoSettings userSettings() const;
    void resetMeters();

    double sr = 48000.0;
    pw::Challenge challenge;
    std::atomic<int> challengeVersion { 0 };
    int appliedVersion = -1;
    pw::Challenge audioChallenge;   // copy used on the audio thread (swapped under the lock)
    juce::SpinLock challengeLock;
    pw::Challenge liveChallenge;    // audio thread only

    pw::StereoTools problemTools, problemTools2, userTools;
    jpk::StereoMeter displayMeter, refMeter, yourMeter;
    std::array<jpk::StereoMeter, pw::kStems> stemRef, stemYours;   // 1-2
    jpk::LevelMatch lmProblem, lmYours;
    StemSynth stems;
    jpk::SampleSource samples;
    juce::AudioBuffer<float> refBuf, probBuf, yourBuf, stemTmp;
    jpk::lab::Progress progress { uiState, "PanWidthLab" };
    std::atomic<bool> meterResetPending { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PanWidthProcessor)
};
