#pragma once
// Pan & Width Lab — stereo tools (Haas → polarity → width → pan), hidden problems and the mission table.
// Formulas: see SPEC.md "DSP 式".
#include <juce_audio_basics/juce_audio_basics.h>
#include "LabMission.h"
#include <array>
#include <vector>
#include <cmath>

namespace pw
{
constexpr double kPi = 3.14159265358979323846;
constexpr int kStems = 4;
constexpr float kMaxHaasMs = 30.0f;

struct StereoSettings
{
    float pan = 0.0f;      // −1 … +1 (balance on a stereo signal)
    float width = 1.0f;    // 0 … 2 (S gain)
    float haasMs = 0.0f;   // 0 … 30 ms
    int haasSide = 1;      // 0: delay L, 1: delay R
    bool polR = false;     // invert R
};

/** Balance law for a stereo signal: centre = unity on both sides. */
inline void balanceGains (float p, float& gl, float& gr)
{
    const double phi = (juce::jlimit (-1.0f, 1.0f, p) + 1.0) * kPi * 0.25;
    gl = (float) std::min (1.0, std::sqrt (2.0) * std::cos (phi));
    gr = (float) std::min (1.0, std::sqrt (2.0) * std::sin (phi));
}
/** −3 dB constant-power pan law for a mono signal. */
inline void panGains (float p, float& gl, float& gr)
{
    const double phi = (juce::jlimit (-1.0f, 1.0f, p) + 1.0) * kPi * 0.25;
    gl = (float) std::cos (phi); gr = (float) std::sin (phi);
}

class StereoTools
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate;
        const int len = (int) std::ceil (kMaxHaasMs * 0.001 * fs) + 4;
        dl.assign ((size_t) len, 0.0f); dr.assign ((size_t) len, 0.0f);
        reset();
    }
    void reset()
    {
        std::fill (dl.begin(), dl.end(), 0.0f); std::fill (dr.begin(), dr.end(), 0.0f);
        wpos = 0; curDelL = curDelR = 0.0f; first = true;
    }

    void process (juce::AudioBuffer<float>& b, int n, const StereoSettings& s)
    {
        float* L = b.getWritePointer (0); float* R = b.getWritePointer (1);
        const float targetD = juce::jlimit (0.0f, kMaxHaasMs, s.haasMs) * 0.001f * (float) fs;
        const float tL = s.haasSide == 0 ? targetD : 0.0f, tR = s.haasSide == 1 ? targetD : 0.0f;
        float gl, gr; balanceGains (s.pan, gl, gr);
        const float w = juce::jlimit (0.0f, 2.0f, s.width), pol = s.polR ? -1.0f : 1.0f;
        if (first) { curW = w; curGl = gl; curGr = gr; curPol = pol; curDelL = tL; curDelR = tR; first = false; }
        const float inv = 1.0f / (float) std::max (1, n);
        const float dW = (w - curW) * inv, dGl = (gl - curGl) * inv, dGr = (gr - curGr) * inv, dPol = (pol - curPol) * inv;
        const int len = (int) dl.size();
        const float slew = 2.0f; // samples of delay change per sample would click; 0.002 samples/sample ≈ inaudible glide
        for (int i = 0; i < n; ++i)
        {
            curDelL += juce::jlimit (-0.002f * slew, 0.002f * slew, tL - curDelL);
            curDelR += juce::jlimit (-0.002f * slew, 0.002f * slew, tR - curDelR);
            if (std::abs (tL - curDelL) > 64.0f) curDelL = tL;   // big jumps (new problem): no slow glide
            if (std::abs (tR - curDelR) > 64.0f) curDelR = tR;
            dl[(size_t) wpos] = L[i]; dr[(size_t) wpos] = R[i];
            float l = read (dl, curDelL, len), r = read (dr, curDelR, len);
            if (++wpos >= len) wpos = 0;
            curPol += dPol; r *= curPol;
            curW += dW;
            const float m = 0.5f * (l + r), sd = 0.5f * (l - r) * curW;
            curGl += dGl; curGr += dGr;
            L[i] = (m + sd) * curGl; R[i] = (m - sd) * curGr;
        }
        curW = w; curGl = gl; curGr = gr; curPol = pol;
    }

private:
    float read (const std::vector<float>& d, float delay, int len) const
    {
        float rp = (float) wpos - delay; while (rp < 0.0f) rp += (float) len;
        const int i0 = (int) rp; const float fr = rp - (float) i0;
        const int i1 = i0 + 1 >= len ? 0 : i0 + 1;
        return d[(size_t) i0] + fr * (d[(size_t) i1] - d[(size_t) i0]);
    }
    double fs = 48000.0;
    std::vector<float> dl, dr;
    int wpos = 0;
    float curDelL = 0, curDelR = 0, curW = 1, curGl = 1, curGr = 1, curPol = 1;
    bool first = true;
};

//==============================================================================
enum class Goal { Balance, Width, WidthMono, MonoFix, MonoKeepWidth, StemPan, Free };
enum class Prob { Offset, Narrow, Wide, Haas, Polarity, HaasWide, StemPans, Free };

struct Mission
{
    const char* code;
    jpk::lab::Text title, goal;
    std::array<jpk::lab::Text, 3> hints;   // 1 how, 2 where, 3 values (3 may contain {v}: replaced with a value from the problem)
    Goal kind;
    Prob prob;
    bool stems = false;    // 1-2: per-stem pans on the Demo stems
};

inline const std::vector<Mission>& missions()
{
    using T = jpk::lab::Text;
    static const std::vector<Mission> m {
        { "1-1", T { "片寄った音を元の位置へ", "Bring a shifted sound back" },
          T { "左右どちらかに寄ってしまった音を、お手本と同じ位置に戻す", "The sound has drifted to one side: put it back where the reference has it" },
          { T { "［お手本］と［課題］を切り替えて、音の中心がどちらへ動いたか聴きます。Pan を反対へ回します。", "Switch Reference / Problem and listen which way the centre moved. Turn Pan the other way." },
            T { "ずれは L/R 25〜60 の範囲です。ヘッドホンなら頭の中の位置、スピーカーなら正面からのずれで判断。", "The shift is 25–60 (L/R). On headphones judge the position inside your head; on speakers, the offset from the centre." },
            T { "Pan をおよそ {v} にすると近づきます。", "Pan near {v} gets close." } },
          Goal::Balance, Prob::Offset },
        { "1-2", T { "お手本のパンを聴いて再現", "Copy the reference panning" },
          T { "4つのパート（キック・ベース・スネア/ハット・リード）の位置を、お手本と同じに置く。左右反転でも正解", "Place the four parts (kick, bass, snare/hats, lead) where the reference has them. A mirrored image also passes" },
          { T { "まず［お手本］だけを聴き、パートごとに「左・やや左・中央・やや右・右」をメモ。次に［あなた］で同じ所へ。", "Listen to Reference only and note each part: left / half-left / centre / half-right / right. Then set Yours the same." },
            T { "低音（キック・ベース）は中央付近が基本。高い音ほど左右に振られやすい。", "Low parts (kick, bass) usually sit near the centre; higher parts are panned wider." },
            T { "お手本の位置：{v}", "Reference positions: {v}" } },
          Goal::StemPan, Prob::StemPans, true },
        { "2-1", T { "狭くなった音を元の広さへ", "Restore a narrowed image" },
          T { "幅が狭くなった音を、お手本と同じ広がりに戻す", "The image got narrower: make it as wide as the reference" },
          { T { "Width は M/S の S（左右の差）の量です。100% が元のまま。上げると広がり、0% でモノ。", "Width is the amount of S (the L–R difference). 100% = unchanged; up = wider; 0% = mono." },
            T { "［モノで聴く］で音量がほとんど変わらないなら、もともと狭い音です。お手本との広がりの差を聴いて。", "If Mono barely changes the level, the sound is narrow. Compare the spread with the reference." },
            T { "Width をおよそ {v} にすると近づきます。", "Width near {v} gets close." } },
          Goal::Width, Prob::Narrow },
        { "2-2", T { "広げすぎを戻す", "Undo over-widening" },
          T { "広げすぎた音を、お手本の広がりとモノ互換に戻す", "The image was widened too much: bring back the reference width and mono compatibility" },
          { T { "広げすぎると、真ん中が薄くなり、モノにした時に音量が下がります。［モノで聴く］で確かめて。", "Over-widening hollows out the centre and drops the level in mono. Check with Mono." },
            T { "相関メーターが 0 に近づくほど広い（モノで薄くなる）。お手本の相関に近づけます。", "The closer the correlation is to 0, the wider (and thinner in mono). Match the reference correlation." },
            T { "Width をおよそ {v} にすると近づきます。", "Width near {v} gets close." } },
          Goal::WidthMono, Prob::Wide },
        { "3-1", T { "Haas で崩れたモノ互換を直す", "Fix a Haas widening that breaks in mono" },
          T { "片側を少し遅らせて広げた音（Haas）を、モノでも崩れないように戻す", "One side was delayed a little to widen it (Haas): make it work in mono again" },
          { T { "［モノで聴く］にすると、櫛形フィルター（シュワシュワ、こもり）が聞こえます。遅れている側の反対を、同じだけ遅らせると揃います。", "In Mono you hear comb filtering (phasey, hollow). Delay the other side by the same amount to line them up." },
            T { "遅れは 6〜20 ms。早く聞こえる側（定位が寄る側）が遅れていない側です。", "The delay is 6–20 ms. The side you hear first (the image leans to it) is the one not delayed." },
            T { "Haas を {v} にすると揃います。", "Haas at {v} lines them up." } },
          Goal::MonoFix, Prob::Haas },
        { "3-2", T { "逆相を見つけて直す", "Find and fix a polarity problem" },
          T { "モノにすると消えてしまう音を、お手本どおりに戻す", "Something vanishes in mono: restore it to the reference" },
          { T { "［モノで聴く］で、真ん中の音（キック・ベース）が消えたら逆相です。Ø R で片側の極性を反転。", "If the centre (kick, bass) disappears in Mono, one side is out of polarity. Flip it with Ø R." },
            T { "相関メーターがマイナスを指していたら逆相の疑い。反転のあと、残った幅の違いも合わせます。", "A negative correlation hints at a polarity flip. After flipping, match any remaining width difference." },
            T { "Ø R をオンにし、Width を {v} 前後に。", "Ø R on, Width around {v}." } },
          Goal::MonoFix, Prob::Polarity },
        { "3-3", T { "広がりを残してモノでも崩れない", "Keep the width, survive mono" },
          T { "Haas と広げすぎが重なった音を、お手本の広がりとモノ互換に近づける。直し方は1つではない", "Haas and over-widening together: get close to the reference width and mono behaviour. More than one way works" },
          { T { "原因が2つあります。まず Haas の遅れを補正し、次に Width で広がりを合わせます。", "Two causes. First correct the Haas delay, then match the spread with Width." },
            T { "Width を下げるだけでもモノ互換は良くなりますが、広がりが足りなくなります。両方の基準を見て。", "Lowering Width alone improves mono, but the spread falls short. Watch both criteria." },
            T { "Haas {v}。", "Haas {v}." } },
          Goal::MonoKeepWidth, Prob::HaasWide },
        { "9-1", T { "自由練習", "Free practice" },
          T { "どの問題かを耳で当てて、どの道具で直してもよい", "Tell by ear what is wrong, then fix it with any tool" },
          { T { "［お手本］→［課題］→［モノで聴く］の順で聴き比べ。位置・広さ・モノで消えるか、のどれが違う？", "Compare Reference → Problem → Mono. Is it the position, the width, or something vanishing in mono?" },
            T { "メーター（相関・バランス・幅・モノ低下）のどれがお手本と一番違うかを見ます。", "See which meter (correlation, balance, width, mono drop) differs most from the reference." },
            T { "問題：{v}", "Problem: {v}" } },
          Goal::Free, Prob::Free },
    };
    return m;
}

inline int numMissions() { return (int) missions().size(); }
inline const Mission& missionAt (int i) { return missions()[(size_t) juce::jlimit (0, numMissions() - 1, i)]; }

//==============================================================================
struct Challenge
{
    int mission = 0;
    uint32_t seed = 1;
    Prob prob = Prob::Offset;      // resolved (Free → a concrete one)
    Goal goal = Goal::Balance;     // resolved
    StereoSettings t;              // hidden transform: Reference → Problem
    StereoSettings t2;             // second stage after t (HaasWide: widen first, then delay one side)
    bool twoStage = false;
    std::array<float, kStems> stemPan { 0, 0, 0, 0 };   // 1-2: reference positions
};

inline Challenge makeChallenge (int missionIdx, uint32_t seed)
{
    const auto& m = missionAt (missionIdx);
    juce::Random r ((juce::int64) seed * 2654435761LL + 777);
    r.nextInt();
    auto uni = [&] (float lo, float hi) { return lo + (hi - lo) * r.nextFloat(); };
    auto sign = [&] { return r.nextBool() ? 1.0f : -1.0f; };
    Challenge c; c.mission = missionIdx; c.seed = seed; c.prob = m.prob; c.goal = m.kind;
    if (c.prob == Prob::Free)
    {
        static const Prob ps[] { Prob::Offset, Prob::Narrow, Prob::Wide, Prob::Haas, Prob::Polarity };
        static const Goal gs[] { Goal::Balance, Goal::Width, Goal::WidthMono, Goal::MonoFix, Goal::MonoFix };
        const int k = r.nextInt (5); c.prob = ps[k]; c.goal = gs[k];
    }
    switch (c.prob)
    {
        case Prob::Offset:   c.t.pan = sign() * uni (0.25f, 0.6f); break;
        case Prob::Narrow:   c.t.width = uni (0.55f, 0.8f); break;   // undo needs 125–182 % (Width tops out at 200 %)
        case Prob::Wide:     c.t.width = uni (1.5f, 2.0f); break;
        case Prob::Haas:     c.t.haasMs = uni (6.0f, 20.0f); c.t.haasSide = r.nextInt (2); break;
        case Prob::Polarity: c.t.polR = true; c.t.width = uni (1.0f, 1.3f); break;
        case Prob::HaasWide: c.t.width = uni (1.5f, 1.9f); c.twoStage = true; c.t2.haasMs = uni (8.0f, 18.0f); c.t2.haasSide = r.nextInt (2); break;
        case Prob::StemPans:
        {
            c.stemPan[0] = uni (-0.1f, 0.1f);                 // kick
            c.stemPan[1] = uni (-0.15f, 0.15f);               // bass
            const float s = sign();
            c.stemPan[2] = s * uni (0.3f, 0.8f);              // snare / hats
            c.stemPan[3] = -s * uni (0.2f, 0.9f);             // lead on the other side
            break;
        }
        case Prob::Free: break;
    }
    return c;
}

/** Display a position −1…+1 as L50 / C / R30. */
inline juce::String posText (float p)
{
    const int v = juce::roundToInt (p * 100.0f);
    if (std::abs (v) <= 3) return "C";
    return (v < 0 ? "L" : "R") + juce::String (std::abs (v));
}

inline const char* stemName (int i, bool ja)
{
    static const char* j[kStems] { "キック", "ベース", "スネア/ハット", "リード" };
    static const char* e[kStems] { "Kick", "Bass", "Snare/Hats", "Lead" };
    return (ja ? j : e)[juce::jlimit (0, kStems - 1, i)];
}

inline juce::String probName (Prob p, bool ja)
{
    switch (p)
    {
        case Prob::Offset:   return juce::String::fromUTF8 (ja ? "片寄り" : "shifted");
        case Prob::Narrow:   return juce::String::fromUTF8 (ja ? "狭すぎ" : "too narrow");
        case Prob::Wide:     return juce::String::fromUTF8 (ja ? "広げすぎ" : "too wide");
        case Prob::Haas:     return juce::String::fromUTF8 (ja ? "Haas（片側の遅れ）" : "Haas (one side delayed)");
        case Prob::Polarity: return juce::String::fromUTF8 (ja ? "逆相" : "polarity flip");
        case Prob::HaasWide: return juce::String::fromUTF8 (ja ? "Haas＋広げすぎ" : "Haas + too wide");
        case Prob::StemPans: return juce::String::fromUTF8 (ja ? "パートの位置" : "part positions");
        case Prob::Free:     return {};
    }
}

/** Value inserted into hint 3: the user setting that undoes the hidden problem. */
inline juce::String answerHint (const Challenge& c, bool ja)
{
    switch (c.prob)
    {
        case Prob::Offset:   return posText (-c.t.pan);
        case Prob::Narrow:
        case Prob::Wide:     return juce::String (juce::roundToInt (100.0f / c.t.width)) + "%";
        case Prob::Polarity: return juce::String (juce::roundToInt (100.0f * c.t.width)) + "%";   // after the flip M and S swap roles
        case Prob::Haas:     return juce::String (c.t.haasMs, 1) + " ms " + (c.t.haasSide == 0 ? "R" : "L");
        case Prob::HaasWide: return juce::String (c.t2.haasMs, 1) + " ms " + (c.t2.haasSide == 0 ? "R" : "L")
                                    + juce::String::fromUTF8 (ja ? "、Width " : ", Width ") + juce::String (juce::roundToInt (100.0f / c.t.width)) + "%";
        case Prob::StemPans:
        {
            juce::StringArray s;
            for (int i = 0; i < kStems; ++i) s.add (juce::String::fromUTF8 (stemName (i, ja)) + " " + posText (c.stemPan[(size_t) i]));
            return s.joinIntoString (" / ");
        }
        case Prob::Free: return {};
    }
}
} // namespace pw
