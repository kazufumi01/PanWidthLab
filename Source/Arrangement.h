#pragma once
// Pan & Width Lab — built-in demo arrangement (4 bars, 100 BPM, Am–F–C–G), pre-rendered in prepare().
// Eight mono parts. Following common mixing practice the first four (kick, snare, bass, melody) sit in the centre;
// hi-hat, guitar, keys and pad are the parts that get panned. The pad also has a stereo version (detuned L/R voices).
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <vector>
#include <cmath>
#include <functional>
#include "DemoLevel.h"

namespace pw
{
constexpr int kParts = 8;
enum Part { kKick, kSnare, kBass, kMelody, kHat, kGuitar, kKeys, kPad };
inline bool isCentrePart (int p) { return p < 4; }

inline const char* partName (int i, bool ja)
{
    static const char* j[kParts] { "キック", "スネア", "ベース", "メロディ", "ハイハット", "ギター", "鍵盤", "パッド" };
    static const char* e[kParts] { "Kick", "Snare", "Bass", "Melody", "Hi-hat", "Guitar", "Keys", "Pad" };
    return (ja ? j : e)[juce::jlimit (0, kParts - 1, i)];
}

/** Standard arrangement used as the reference for every mission except 1-2 (positions −1…+1). */
inline float standardPan (int p)
{
    static const float v[kParts] { 0.0f, 0.0f, 0.0f, 0.0f, 0.3f, -0.7f, 0.6f, 0.0f };   // pad: stereo version, see Arrangement
    return v[juce::jlimit (0, kParts - 1, p)];
}

class Arrangement
{
public:
    static constexpr double kBpm = 100.0;

    void prepare (double sampleRate)
    {
        if (std::abs (sampleRate - fs) < 1.0 && len > 0) return;
        fs = sampleRate;
        beat = 60.0 / kBpm;
        len = (int) std::round (16.0 * beat * fs);
        for (auto& p : parts) p.assign ((size_t) len, 0.0f);
        padL.assign ((size_t) len, 0.0f); padR.assign ((size_t) len, 0.0f);
        juce::Random rnd (20261213);
        renderKick(); renderSnare (rnd); renderHat (rnd); renderBass(); renderMelody(); renderGuitar (rnd); renderKeys(); renderPad();
        // level: every part to the same RMS, then a musical balance
        static const float mix[kParts] { 1.0f, 0.8f, 0.75f, 0.6f, 0.3f, 0.45f, 0.42f, 0.32f };
        for (int p = 0; p < kParts; ++p)
        {
            const float g = 0.12f / std::max (1.0e-6f, rms (parts[(size_t) p])) * mix[p];
            for (auto& v : parts[(size_t) p]) v *= g;
            if (p == kPad) { for (auto& v : padL) v *= g; for (auto& v : padR) v *= g; }
        }
        // Demo level (2026-12-17): the standard arrangement sits at average -18 dBFS at most and peak -6 dBFS at most
        {
            float gl[kParts], gr[kParts];
            for (int p = 0; p < kParts; ++p)   // same −3 dB law as PanDSP.h panGains (not included: it includes this file)
            {
                const double phi = (juce::jlimit (-1.0f, 1.0f, standardPan (p)) + 1.0) * 3.14159265358979323846 * 0.25;
                gl[p] = (float) std::cos (phi); gr[p] = (float) std::sin (phi);
            }
            jpk::lab::demolevel::Meter mt (fs);
            for (int i = 0; i < len; ++i)
            {
                float l = 0, r = 0;
                for (int p = 0; p < kPad; ++p) { const float x = parts[(size_t) p][(size_t) i]; l += x * gl[p]; r += x * gr[p]; }
                l += padL[(size_t) i] * 0.7071f; r += padR[(size_t) i] * 0.7071f;
                mt.push (l, r);
            }
            const float dg = mt.gain();
            for (auto& part : parts) for (auto& v : part) v *= dg;
            for (auto& v : padL) v *= dg; for (auto& v : padR) v *= dg;
        }
        pos = 0;
    }

    int length() const { return len; }
    void restart() { pos = 0; }
    int position() const { return pos; }
    void advance (int n) { if (len > 0) pos = (pos + n) % len; }
    /** Mono sample of a part at (pos + offset). */
    float part (int p, int offset) const { return parts[(size_t) p][(size_t) ((pos + offset) % len)]; }
    float padStereo (int ch, int offset) const { return (ch == 0 ? padL : padR)[(size_t) ((pos + offset) % len)]; }

private:
    static float rms (const std::vector<float>& v)
    {
        double e = 0; for (float x : v) e += (double) x * x;
        return (float) std::sqrt (e / std::max<size_t> (1, v.size()));
    }
    void add (int p, double t0, const std::function<float (double)>& f, double dur)
    {
        const int s0 = (int) std::round (t0 * fs), n = (int) (dur * fs);
        for (int i = 0; i < n; ++i) parts[(size_t) p][(size_t) ((s0 + i) % len)] += f (i / fs);
    }
    static double midiHz (double m) { return 440.0 * std::pow (2.0, (m - 69.0) / 12.0); }
    static constexpr double twoPi = 6.283185307179586;
    // chords per bar: Am F C G (MIDI roots and triads)
    static const int* chord (int bar)
    {
        static const int c[4][3] { { 57, 60, 64 }, { 53, 57, 60 }, { 48, 52, 55 }, { 55, 59, 62 } };
        return c[bar & 3];
    }
    static int bassRoot (int bar) { static const int r[4] { 33, 29, 36, 31 }; return r[bar & 3]; }

    void renderKick()
    {
        for (int bar = 0; bar < 4; ++bar)
            for (double b : { 0.0, 1.5, 2.0 })
                add (kKick, (bar * 4 + b) * beat, [] (double t) {
                    const double ph = twoPi * (50.0 * t + 70.0 * 0.03 * (1.0 - std::exp (-t / 0.03)));
                    return (float) (std::sin (ph) * std::exp (-t / 0.22) * std::min (1.0, t / 0.001)); }, 0.6);
    }
    void renderSnare (juce::Random& rnd)
    {
        std::vector<float> noise ((size_t) (0.4 * fs)); float lp = 0;
        for (auto& v : noise) { const float x = rnd.nextFloat() * 2 - 1; lp += 0.5f * (x - lp); v = x - lp; }   // brighter noise
        for (int bar = 0; bar < 4; ++bar)
            for (double b : { 1.0, 3.0 })
                add (kSnare, (bar * 4 + b) * beat, [&] (double t) {
                    const size_t i = std::min (noise.size() - 1, (size_t) (t * fs));
                    return (float) (0.7 * noise[i] * std::exp (-t / 0.12) + 0.5 * std::sin (twoPi * 185.0 * t) * std::exp (-t / 0.06)); }, 0.4);
    }
    void renderHat (juce::Random& rnd)
    {
        std::vector<float> noise ((size_t) (0.1 * fs)); float a = 0, b = 0;
        for (auto& v : noise) { const float x = rnd.nextFloat() * 2 - 1; const float d = x - a; a = x; v = d - b; b = d; }   // 2nd difference = bright
        for (int k = 0; k < 32; ++k)
            add (kHat, k * 0.5 * beat, [&, k] (double t) {
                const size_t i = std::min (noise.size() - 1, (size_t) (t * fs));
                return (float) ((k % 2 ? 1.0 : 0.6) * noise[i] * std::exp (-t / 0.035)); }, 0.1);
    }
    void renderBass()
    {
        for (int bar = 0; bar < 4; ++bar)
            for (int e = 0; e < 8; ++e)
            {
                const double f = midiHz (bassRoot (bar) + (e == 7 ? 7 : 0) + 12);
                add (kBass, (bar * 4 + e * 0.5) * beat, [f, this] (double t) {
                    const double env = std::min (1.0, t / 0.004) * std::exp (-t / 0.35) * (t < 0.5 * beat - 0.01 ? 1.0 : 0.0);
                    return (float) (env * (std::sin (twoPi * f * t) + 0.35 * std::sin (2 * twoPi * f * t) + 0.12 * std::sin (3 * twoPi * f * t))); }, 0.5 * beat);
            }
    }
    void renderMelody()
    {
        // A minor pentatonic phrase, one note per beat with a few eighths
        static const int notes[16] { 76, 74, 72, 69, 72, 74, 72, 67, 67, 69, 72, 74, 76, 79, 76, 74 };
        for (int k = 0; k < 16; ++k)
        {
            const double f = midiHz (notes[k]);
            add (kMelody, k * beat, [f, this] (double t) {
                const double vib = 1.0 + 0.004 * std::sin (twoPi * 5.5 * t) * std::min (1.0, t / 0.2);
                const double env = std::min (1.0, t / 0.02) * (t < beat * 0.9 ? 1.0 : std::exp (-(t - beat * 0.9) / 0.03));
                const double ph = twoPi * f * vib * t;
                return (float) (env * (std::sin (ph) + 0.3 * std::sin (2 * ph) + 0.15 * std::sin (3 * ph))); }, beat * 1.05);
        }
    }
    void renderGuitar (juce::Random& rnd)
    {
        // Karplus–Strong strums on the off-beats, chord notes staggered 12 ms
        for (int bar = 0; bar < 4; ++bar)
            for (double b : { 0.5, 1.5, 2.5, 3.5 })
            {
                const int* c = chord (bar);
                for (int n = 0; n < 3; ++n)
                {
                    const double f = midiHz (c[n]);
                    const int period = std::max (2, (int) std::round (fs / f));
                    std::vector<float> line ((size_t) period);
                    for (auto& v : line) v = rnd.nextFloat() * 2 - 1;
                    const int s0 = (int) std::round (((bar * 4 + b) * beat + n * 0.012) * fs), dur = (int) (0.45 * fs);
                    int idx = 0;
                    for (int i = 0; i < dur; ++i)
                    {
                        const int nx = (idx + 1) % period;
                        const float y = line[(size_t) idx];
                        line[(size_t) idx] = 0.496f * (y + line[(size_t) nx]);
                        idx = nx;
                        parts[kGuitar][(size_t) ((s0 + i) % len)] += y * (float) std::exp (-(double) i / (0.25 * fs));
                    }
                }
            }
    }
    void renderKeys()
    {
        // electric-piano-like chords on beats 1 and 3
        for (int bar = 0; bar < 4; ++bar)
            for (double b : { 0.0, 2.0 })
                for (int n = 0; n < 3; ++n)
                {
                    const double f = midiHz (chord (bar)[n] + 12);
                    add (kKeys, (bar * 4 + b) * beat, [f] (double t) {
                        const double env = std::min (1.0, t / 0.003) * std::exp (-t / 0.7);
                        return (float) (env * (std::sin (twoPi * f * t) + 0.25 * std::exp (-t / 0.08) * std::sin (twoPi * 4.0 * f * t))); }, 1.2);
                }
    }
    void renderPad()
    {
        for (int bar = 0; bar < 4; ++bar)
            for (int n = 0; n < 3; ++n)
            {
                const double f = midiHz (chord (bar)[n]);
                const int s0 = (int) std::round (bar * 4 * beat * fs), dur = (int) (4 * beat * fs);
                for (int i = 0; i < dur; ++i)
                {
                    const double t = i / fs, T = 4 * beat;
                    const double env = std::min (1.0, t / 0.6) * std::min (1.0, (T - t) / 0.3);
                    auto saw = [] (double ph) { double s = 0; for (int h = 1; h <= 5; ++h) s += std::sin (h * ph) / h; return s; };
                    const double l = env * saw (twoPi * f * 1.003 * t), r = env * saw (twoPi * f * 0.997 * t + 1.3);
                    const size_t k = (size_t) ((s0 + i) % len);
                    padL[k] += (float) l; padR[k] += (float) r; parts[kPad][k] += (float) (0.5 * (l + r));
                }
            }
    }

    double fs = 0.0, beat = 0.6;
    int len = 0, pos = 0;
    std::array<std::vector<float>, kParts> parts;
    std::vector<float> padL, padR;
};
} // namespace pw
