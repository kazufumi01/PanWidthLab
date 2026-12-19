#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PanDSP.h"
#include "StereoMeter.h"
#include "LevelMatch.h"
#include "SampleSource.h"
#include "LabMission.h"
#include "MyMix.h"

namespace pid
{
static const char* monitor  = "monitor";   // 0 Reference, 1 Problem, 2 Yours
static const char* source   = "source";    // 0 Input, 1 Demo, 2 Sample
static const char* pan      = "pan";
static const char* width    = "width";     // %
static const char* delayL   = "delayL";    // ms
static const char* delayR   = "delayR";    // ms
static const char* polR     = "polR";
static const char* monoChk  = "monoChk";
static const char* matchLvl = "matchLvl";
inline juce::String partPan (int i) { return "partPan" + juce::String (i + 1); }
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

    // ---- My Mix / Lessons (see jpk-lab-core MyMix.h). My Mix = a real processor on your own track: no problem, no judging.
    jpk::lab::Mode getMode() const { return modeA.load() == 0 ? jpk::lab::Mode::MyMix : jpk::lab::Mode::Lessons; }
    bool isMyMix() const { return modeA.load() == 0; }
    bool partsActive() const { return ! isMyMix() && pw::missionAt (challenge.mission).parts; }   // 1-2 only exists in Lessons
    void setMode (jpk::lab::Mode m);                 // Lessons: your tool values are kept and come back with My Mix
    int getRole() const { return (int) uiState.getProperty ("role", 0); }
    void setRole (int r) { uiState.setProperty ("role", juce::jlimit (0, jpk::lab::kNumRoles - 1, r), nullptr); }
    std::vector<jpk::lab::GuideItem> guideItems() const;   // message thread
    std::atomic<bool> compareHeld { false };          // My Mix: hold = hear the input (level matched)
    jpk::StereoReading myInReading() const { return refMeter.read(); }

    // missions (message thread). Changing the mission or the problem puts your tools back to their start values.
    int getMission() const { return challenge.mission; }
    void setMission (int idx);
    void newChallenge();
    void retry();                         // same problem, tools back to the start
    const pw::Challenge& getChallenge() const { return challenge; }
    jpk::lab::ScoreResult currentScore() const;
    jpk::lab::Progress& getProgress() { return progress; }
    jpk::lab::HintLadder hints;           // here: 2 steps on request (the first move is always shown)
    bool revealed = false;

    // judging: "game" = the result appears only after Judge (default), "live" = the score is always shown
    bool isLiveScore() const { return (bool) uiState.getProperty ("liveScore", false); }
    void setLiveScore (bool b) { uiState.setProperty ("liveScore", b, nullptr); }
    jpk::lab::ScoreResult judged;         // snapshot taken by Judge
    bool hasJudged = false, judgedStale = false;
    double judgePendingAt = 0.0;          // ms (Time::getMillisecondCounterHiRes) when a requested judgement is taken
    double lastToolChange = 0.0;

    // 1-2: listening aids (never saved: solo would otherwise end up in a bounce)
    std::atomic<int> soloMask { 0 };      // bit p = part p soloed
    static constexpr float kUnplaced = 9.0f;   // memo tag still in the tray
    std::array<float, pw::kParts> memoPos { kUnplaced, kUnplaced, kUnplaced, kUnplaced, kUnplaced, kUnplaced, kUnplaced, kUnplaced };   // "reference memo" row (your notes)

    // meters (message thread)
    jpk::StereoReading displayReading() const { return displayMeter.read(); }
    jpk::StereoReading refReading() const { return refMeter.read(); }
    jpk::StereoReading problemReading() const { return probMeter.read(); }
    jpk::StereoReading yourReading() const { return yourMeter.read(); }
    float partPosition (int part, bool reference) const { return (reference ? partRef : partYours)[(size_t) part].read().position; }
    /** Recent (M, S) points of what you hear, for the stereo field display. */
    static constexpr int kScopeSize = 1024;
    void copyScope (std::array<float, kScopeSize>& m, std::array<float, kScopeSize>& s) const;

    // transport for Demo / Sample: starts stopped; play/stop fade in and out over 20 ms
    bool isPlaying() const { return playing.load(); }
    void setPlaying (bool p) { if (p && ! playing.load()) restartSource = true; playing = p; }
    // AUTO (flat UI): when the DAW starts playing in Lessons, the Demo/Sample stops and the source becomes Input (TRACK). The editor applies it (message thread).
    bool isAutoSource() const { return autoSrc.load(); }
    void setAutoSource (bool a) { autoSrc = a; uiState.setProperty ("autoSrc", a, nullptr); }
    bool isHostPlaying() const { return hostPlaying.load(); }
    void applyAutoSwitch();

    bool isJapanese() const { return (bool) uiState.getProperty ("ja", true); }
    void setJapanese (bool ja) { uiState.setProperty ("ja", ja, nullptr); }
    int getLevel() const { return jpk::lab::clampLevel ((int) uiState.getProperty ("level", 0)); }
    void setLevel (int l) { uiState.setProperty ("level", jpk::lab::clampLevel (l), nullptr); }

    jpk::SampleSource& getSamples() { return samples; }
    bool loadSample (const juce::File& f);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void resetTools();
    void publishChallenge();
    void renderSource (juce::AudioBuffer<float>& in, int n);
    void renderParts (int n);
    pw::StereoSettings userSettings() const;
    void resetMeters();
    void renderMyMix (juce::AudioBuffer<float>& io, int n);
    bool toolsNeutral() const;
    std::atomic<int> modeA { 0 };

    double sr = 48000.0;
    pw::Challenge challenge;
    std::atomic<int> challengeVersion { 0 };
    int appliedVersion = -1;
    pw::Challenge audioChallenge;   // handed to the audio thread under the lock
    juce::SpinLock challengeLock;
    pw::Challenge liveChallenge;    // audio thread only

    pw::StereoTools problemTools, problemTools2, userTools;
    jpk::StereoMeter displayMeter, refMeter, probMeter, yourMeter;
    std::array<jpk::StereoMeter, pw::kParts> partRef, partYours;   // 1-2
    jpk::LevelMatch lmProblem, lmYours;
    pw::Arrangement arrangement;
    jpk::SampleSource samples;
    juce::AudioBuffer<float> refBuf, probBuf, yourBuf, partTmp;
    jpk::lab::Progress progress { uiState, "PanWidthLab" };
    std::atomic<bool> meterResetPending { false }, playing { false }, restartSource { false };
    std::atomic<bool> autoSrc { true }, hostPlaying { false }, hostWasPlaying { false }, autoSwitchPending { false };
    float fade = 0.0f;

    std::array<float, kScopeSize> scopeM {}, scopeS {};
    std::atomic<int> scopePos { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PanWidthProcessor)
};
