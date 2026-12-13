// For every mission and several seeds: set the "answer" settings, run the Demo source and check that it passes;
// also check that leaving the tools neutral does NOT pass. Then render a few screens to PNG.
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

static void run (PanWidthProcessor& p, double sec)
{
    juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer midi;
    for (int b = 0; b < (int) (sec * 48000 / 512); ++b) { buf.clear(); p.processBlock (buf, midi); }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File dir (juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "shots"));
    dir.createDirectory();
    PanWidthProcessor p;
    p.setPlayConfigDetails (2, 2, 48000.0, 512);
    p.prepareToPlay (48000.0, 512);
    auto set = [&] (const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
    auto neutral = [&] { set (pid::pan, 0); set (pid::width, 100); set (pid::haasMs, 0); set (pid::haasSide, 1); set (pid::polR, 0); for (int i = 0; i < pw::kStems; ++i) set (pid::stemPan (i), 0); };
    set (pid::source, 1);
    p.setLevel (2);   // advanced tolerances
    int fails = 0;
    for (int mi = 0; mi < pw::numMissions(); ++mi)
    {
        if (pw::missionAt (mi).kind == pw::Goal::Free) continue;
        p.setMission (mi);
        for (int k = 0; k < 4; ++k)
        {
            p.newChallenge();
            const auto& c = p.getChallenge();
            neutral(); run (p, 5.0);
            const auto before = p.currentScore();
            neutral();
            switch (c.prob)
            {
                case pw::Prob::Offset:   set (pid::pan, -c.t.pan); break;
                case pw::Prob::Narrow:
                case pw::Prob::Wide:     set (pid::width, 100.0f / c.t.width); break;
                case pw::Prob::Polarity: set (pid::polR, 1); set (pid::width, 100.0f * c.t.width); break;
                case pw::Prob::Haas:     set (pid::haasMs, c.t.haasMs); set (pid::haasSide, 1 - c.t.haasSide); break;
                case pw::Prob::HaasWide: set (pid::haasMs, c.t2.haasMs); set (pid::haasSide, 1 - c.t2.haasSide); set (pid::width, 100.0f / c.t.width); break;
                case pw::Prob::StemPans: for (int i = 0; i < pw::kStems; ++i) set (pid::stemPan (i), (k == 3 ? -1.0f : 1.0f) * c.stemPan[(size_t) i]); break;
                default: break;
            }
            run (p, 15.0);   // 3 s scoring window: let the previous state decay (e^-5)
            const auto after = p.currentScore();
            const bool ok = after.passed && ! before.passed;
            if (! ok) ++fails;
            std::printf ("%s %-4s %-12s neutral: pass=%d %5.1f | answer: pass=%d %5.1f |", ok ? "OK" : "NG", pw::missionAt (mi).code,
                         pw::probName (c.prob, false).toRawUTF8(), (int) before.passed, before.score, (int) after.passed, after.score);
            for (const auto& it : after.items) std::printf (" %s %.2f/%.2f", it.name.en, it.reference, it.yours);
            std::printf ("\n");
        }
    }
    // screens
    auto shot = [&] (int mi, int hintsOpen, bool reveal, int level, const juce::String& name)
    {
        p.setLevel (level); p.setMission (mi); neutral();
        for (int i = 0; i < hintsOpen; ++i) p.hints.openNext();
        p.revealed = reveal;
        run (p, 4.0);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setSize (PanWidthView::kW, PanWidthView::kH);
        juce::Image img;
        for (int k = 0; k < 3; ++k) { run (p, 0.2); juce::MessageManager::getInstance()->runDispatchLoopUntil (120); img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); }
        juce::File f = dir.getChildFile (name + ".png"); f.deleteFile();
        juce::FileOutputStream os (f); juce::PNGImageFormat png; png.writeImageToStream (img, os);
    };
    shot (0, 2, false, 0, "m11_beginner_hints");
    shot (1, 1, false, 1, "m12_stems");
    shot (4, 0, false, 2, "m31_advanced_hidden");
    shot (4, 3, true, 2, "m31_advanced_reveal");
    std::printf ("fails=%d\n", fails);
    return fails == 0 ? 0 : 1;
}
