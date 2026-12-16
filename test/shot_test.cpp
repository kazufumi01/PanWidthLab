#include <functional>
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
    // the test must not touch the real progress in the shared JPK settings file
    auto& prefs = ZoomPrefs::file();
    const auto savedPassed = prefs.getValue ("PanWidthLab.passed"), savedHints = prefs.getValue ("PanWidthLab.hints");
    PanWidthProcessor p;
    p.setPlayConfigDetails (2, 2, 48000.0, 512);
    p.prepareToPlay (48000.0, 512);
    p.setMode (jpk::lab::Mode::Lessons);   // a new processor starts in My Mix; these tests are the Lessons ones
    auto set = [&] (const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
    auto neutral = [&] { set (pid::pan, 0); set (pid::width, 100); set (pid::delayL, 0); set (pid::delayR, 0); set (pid::polR, 0); for (int i = 0; i < pw::kParts; ++i) set (pid::partPan (i), 0); };
    set (pid::source, 1);
    p.setLevel (2);   // advanced tolerances
    p.setPlaying (true);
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
                case pw::Prob::Haas:     set (pid::delayL, c.t.delayR); set (pid::delayR, c.t.delayL); break;
                case pw::Prob::HaasWide: set (pid::delayL, c.t2.delayR); set (pid::delayR, c.t2.delayL); set (pid::width, 100.0f / c.t.width); break;
                case pw::Prob::PartPans: for (int i = 0; i < pw::kParts; ++i) set (pid::partPan (i), (k == 3 ? -1.0f : 1.0f) * c.partPan[(size_t) i]); break;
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
    // ---- My Mix
    {
        PanWidthProcessor q; q.setPlayConfigDetails (2, 2, 48000.0, 512); q.prepareToPlay (48000.0, 512);
        auto qset = [&] (const juce::String& id, float v) { auto* x = q.apvts.getParameter (id); x->setValueNotifyingHost (x->convertTo0to1 (v)); };
        auto qget = [&] (PanWidthProcessor& pr, const char* id) { return pr.apvts.getRawParameterValue (id)->load(); };
        juce::Random rnd (7);
        juce::MidiBuffer midi;
        auto feed = [&] (juce::AudioBuffer<float>& b, bool mono) { for (int i = 0; i < b.getNumSamples(); ++i) { const float l = rnd.nextFloat() * 0.5f - 0.25f, r = mono ? l : rnd.nextFloat() * 0.5f - 0.25f; b.setSample (0, i, l); b.setSample (1, i, r); } };
        auto check = [&] (bool ok, const char* what) { std::printf ("%s My Mix: %s\n", ok ? "OK" : "NG", what); if (! ok) ++fails; };
        check (q.isMyMix(), "a new instance starts in My Mix (DAW)");
        juce::AudioBuffer<float> in (2, 512), out;
        bool exact = true;
        for (int k = 0; k < 20; ++k) { feed (in, false); out.makeCopyOf (in); q.processBlock (out, midi);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) if (out.getSample (c, i) != in.getSample (c, i)) exact = false; }
        check (exact, "start values = input, bit for bit");
        qset (pid::pan, 0.6f); qset (pid::width, 150.0f);
        float diff = 0.0f;
        for (int k = 0; k < 20; ++k) { feed (in, false); out.makeCopyOf (in); q.processBlock (out, midi); diff = 0.0f;
            for (int i = 0; i < 512; ++i) diff = std::max (diff, std::abs (out.getSample (0, i) - in.getSample (0, i))); }
        check (diff > 0.01f, "Pan and Width act on the input");
        // compare: input scaled by one gain
        q.compareHeld = true;
        float rmin = 1e9f, rmax = -1e9f;
        for (int k = 0; k < 40; ++k) { feed (in, false); out.makeCopyOf (in); q.processBlock (out, midi);
            if (k == 39) for (int i = 8; i < 512; ++i) { const float a = in.getSample (0, i); if (std::abs (a) < 0.02f) continue; const float rr = out.getSample (0, i) / a; rmin = std::min (rmin, rr); rmax = std::max (rmax, rr); } }
        q.compareHeld = false;
        check (rmax - rmin < 1e-3f && rmax > 0.0f, "hold-to-compare gives the input (one gain)");
        // Lessons borrow the tools; My Mix gets them back
        q.setMode (jpk::lab::Mode::Lessons);
        const bool lessonsClean = std::abs (qget (q, pid::pan)) < 1e-4f && std::abs (qget (q, pid::width) - 100.0f) < 0.01f;
        check (lessonsClean, "Lessons start with the tools at their start values");
        juce::MemoryBlock mb; q.getStateInformation (mb);   // saved while in Lessons
        q.setMode (jpk::lab::Mode::MyMix);
        check (std::abs (qget (q, pid::pan) - 0.6f) < 0.01f && std::abs (qget (q, pid::width) - 150.0f) < 0.6f, "back to My Mix: your Pan and Width are back");
        PanWidthProcessor r; r.setPlayConfigDetails (2, 2, 48000.0, 512); r.prepareToPlay (48000.0, 512);
        r.setStateInformation (mb.getData(), (int) mb.getSize());
        check (r.isMyMix() && std::abs (qget (r, pid::pan) - 0.6f) < 0.01f && std::abs (qget (r, pid::width) - 150.0f) < 0.6f, "a session saved in Lessons reopens in My Mix with your values");
        // guide
        PanWidthProcessor g; g.setPlayConfigDetails (2, 2, 48000.0, 512); g.prepareToPlay (48000.0, 512);
        { auto* x = g.apvts.getParameter (pid::polR); x->setValueNotifyingHost (1.0f); }
        for (int k = 0; k < 500; ++k) { feed (in, true); out.makeCopyOf (in); g.processBlock (out, midi); }
        auto gi = g.guideItems();
        check (gi.size() >= 4 && gi[0].lamp == jpk::lab::Lamp::Red && gi[1].lamp == jpk::lab::Lamp::Red, "guide: inverted polarity is red (correlation, mono drop)");
        g.apvts.getParameter (pid::polR)->setValueNotifyingHost (0.0f);
        { auto* x = g.apvts.getParameter (pid::pan); x->setValueNotifyingHost (x->convertTo0to1 (0.5f)); }
        g.setRole ((int) jpk::lab::Role::Vocal);
        gi = g.guideItems();
        check (gi.size() == 5 && gi.back().lamp == jpk::lab::Lamp::Yellow, "guide: Vocal panned off centre is yellow");
        g.setRole ((int) jpk::lab::Role::None);
        check (g.guideItems().size() == 4, "guide: no role, no centre lamp");
        // screen
        PanWidthProcessor e; e.setPlayConfigDetails (2, 2, 48000.0, 512); e.prepareToPlay (48000.0, 512);
        { auto* x = e.apvts.getParameter (pid::pan); x->setValueNotifyingHost (x->convertTo0to1 (0.4f)); auto* w = e.apvts.getParameter (pid::width); w->setValueNotifyingHost (w->convertTo0to1 (170.0f)); }
        e.setRole ((int) jpk::lab::Role::Inst);
        std::unique_ptr<juce::AudioProcessorEditor> ed (e.createEditor());
        ed->setSize (PanWidthView::kW, PanWidthView::kH);
        juce::Image img;
        for (int k = 0; k < 3; ++k)
        {
            for (int b = 0; b < 100; ++b)
            { for (int i = 0; i < 512; ++i) { const float l = rnd.nextFloat() * 0.5f - 0.25f; in.setSample (0, i, l); in.setSample (1, i, 0.5f * l + 0.5f * (rnd.nextFloat() * 0.5f - 0.25f)); } out.makeCopyOf (in); e.processBlock (out, midi); }
            if (auto* pe = dynamic_cast<PanWidthEditor*> (ed.get())) pe->getView().tickForSnapshot();
            img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        }
        juce::File f = dir.getChildFile ("mymix.png"); f.deleteFile();
        juce::FileOutputStream os (f); juce::PNGImageFormat png; png.writeImageToStream (img, os);
    }
    // screens
    std::function<void()> pre;
    auto shot = [&] (int mi, int hintsOpen, bool reveal, int level, const juce::String& name)
    {
        p.setLevel (level); p.setMission (mi); neutral();
        if (pre) { pre(); pre = nullptr; }
        for (int i = 0; i < hintsOpen; ++i) p.hints.openNext();
        p.revealed = reveal;
        run (p, 4.0);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setSize (PanWidthView::kW, PanWidthView::kH);
        juce::Image img;
        for (int k = 0; k < 3; ++k) { run (p, 0.2); if (auto* pe = dynamic_cast<PanWidthEditor*> (ed.get())) pe->getView().tickForSnapshot(); img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); }
        juce::File f = dir.getChildFile (name + ".png"); f.deleteFile();
        juce::FileOutputStream os (f); juce::PNGImageFormat png; png.writeImageToStream (img, os);
    };
    // stopped at start: silence
    {
        PanWidthProcessor q; q.setPlayConfigDetails (2, 2, 48000.0, 512); q.prepareToPlay (48000.0, 512); q.setMode (jpk::lab::Mode::Lessons);
        juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer midi; buf.clear(); q.processBlock (buf, midi);
        const bool silent = buf.getMagnitude (0, 512) == 0.0f;
        std::printf ("%s starts stopped (silent): %d\n", silent ? "OK" : "NG", (int) silent); if (! silent) ++fails;
    }
    // tools go back to the start when the problem changes
    {
        p.setMission (2); set (pid::width, 170); set (pid::delayR, 12); p.newChallenge();
        const bool back = std::abs (p.apvts.getRawParameterValue (pid::width)->load() - 100.0f) < 0.01f && p.apvts.getRawParameterValue (pid::delayR)->load() < 0.01f;
        std::printf ("%s tools reset on new problem: %d\n", back ? "OK" : "NG", (int) back); if (! back) ++fails;
    }
    p.setLiveScore (true);
    shot (0, 1, false, 0, "m11_beginner_hints");
    p.setLiveScore (false);
    pre = [&] { p.soloMask = (1 << pw::kGuitar) | (1 << pw::kKeys);
                p.memoPos[(size_t) pw::kKick] = 0.0f; p.memoPos[(size_t) pw::kGuitar] = -0.8f; p.memoPos[(size_t) pw::kKeys] = 0.7f; p.memoPos[(size_t) pw::kHat] = 0.45f; };
    shot (1, 1, false, 1, "m12_parts_game");
    pre = [&] { run (p, 4.0); p.judged = p.currentScore(); p.hasJudged = true; };
    shot (2, 0, false, 0, "m21_game_judged");
    p.setLiveScore (true);
    shot (2, 0, false, 0, "m21_beginner");
    shot (4, 0, false, 2, "m31_advanced_hidden");
    shot (4, 2, true, 2, "m31_advanced_reveal");
    prefs.setValue ("PanWidthLab.passed", savedPassed); prefs.setValue ("PanWidthLab.hints", savedHints);
    if (savedPassed.isEmpty()) prefs.removeValue ("PanWidthLab.passed");
    if (savedHints.isEmpty()) prefs.removeValue ("PanWidthLab.hints");
    prefs.saveIfNeeded();
    std::printf ("fails=%d\n", fails);
    return fails == 0 ? 0 : 1;
}
