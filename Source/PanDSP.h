#pragma once
// Pan & Width Lab — stereo tools (channel delay → polarity → width → pan), hidden problems and the mission table.
// Formulas: see SPEC.md "DSP 式".
#include <juce_audio_basics/juce_audio_basics.h>
#include "LabMission.h"
#include "Arrangement.h"
#include <array>
#include <vector>
#include <cmath>

namespace pw
{
constexpr double kPi = 3.14159265358979323846;
constexpr float kMaxDelayMs = 30.0f;

struct StereoSettings
{
    float pan = 0.0f;      // −1 … +1 (balance on a stereo signal)
    float width = 1.0f;    // 0 … 3 (S gain)
    float delayL = 0.0f;   // ms, like a channel delay / sample delay plug-in on each side
    float delayR = 0.0f;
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
        const int len = (int) std::ceil (kMaxDelayMs * 0.001 * fs) + 4;
        dl.assign ((size_t) len, 0.0f); dr.assign ((size_t) len, 0.0f);
        reset();
    }
    void reset()
    {
        std::fill (dl.begin(), dl.end(), 0.0f); std::fill (dr.begin(), dr.end(), 0.0f);
        wpos = 0; first = true;
    }

    void process (juce::AudioBuffer<float>& b, int n, const StereoSettings& s)
    {
        float* L = b.getWritePointer (0); float* R = b.getWritePointer (1);
        const float tL = juce::jlimit (0.0f, kMaxDelayMs, s.delayL) * 0.001f * (float) fs;
        const float tR = juce::jlimit (0.0f, kMaxDelayMs, s.delayR) * 0.001f * (float) fs;
        float gl, gr; balanceGains (s.pan, gl, gr);
        const float w = juce::jlimit (0.0f, 3.0f, s.width), pol = s.polR ? -1.0f : 1.0f;
        if (first) { curW = w; curGl = gl; curGr = gr; curPol = pol; curDelL = tL; curDelR = tR; first = false; }
        const float inv = 1.0f / (float) std::max (1, n);
        const float dW = (w - curW) * inv, dGl = (gl - curGl) * inv, dGr = (gr - curGr) * inv, dPol = (pol - curPol) * inv;
        // delay time glides over the block (pitch bend while turning, like an analogue-style delay knob; no clicks)
        const float dDl = (tL - curDelL) * inv, dDr = (tR - curDelR) * inv;
        const int len = (int) dl.size();
        for (int i = 0; i < n; ++i)
        {
            curDelL += dDl; curDelR += dDr;
            dl[(size_t) wpos] = L[i]; dr[(size_t) wpos] = R[i];
            float l = read (dl, curDelL, len), r = read (dr, curDelR, len);
            if (++wpos >= len) wpos = 0;
            curPol += dPol; r *= curPol;
            curW += dW;
            const float m = 0.5f * (l + r), sd = 0.5f * (l - r) * curW;
            curGl += dGl; curGr += dGr;
            L[i] = (m + sd) * curGl; R[i] = (m - sd) * curGr;
        }
        curW = w; curGl = gl; curGr = gr; curPol = pol; curDelL = tL; curDelR = tR;
    }

private:
    float read (const std::vector<float>& d, float delay, int len) const
    {
        float rp = (float) wpos - delay; while (rp < 0.0f) rp += (float) len;
        const int i0 = (int) rp % len; const float fr = rp - std::floor (rp);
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
enum class Goal { Balance, Width, WidthMono, MonoFix, MonoKeepWidth, PartPan, Free };
enum class Prob { Offset, Narrow, Wide, Haas, Polarity, HaasWide, PartPans, Free };

struct Mission
{
    const char* code;
    jpk::lab::Text title, goal, how;      // how = "first move", always shown
    std::array<jpk::lab::Text, 2> hints;  // on request: 1 where to look, 2 values ({v} = from the problem)
    jpk::lab::Text explain;               // shown after passing
    Goal kind;
    Prob prob;
    bool parts = false;                   // 1-2: one pan knob per part
};

inline const std::vector<Mission>& missions()
{
    using T = jpk::lab::Text;
    static const std::vector<Mission> m {
        { "1-1", T { "片寄った音を元の位置へ", "Bring a shifted mix back" },
          T { "左右どちらかに寄ってしまったミックスを、お手本と同じ位置に戻す", "The mix has drifted to one side: put it back where the reference has it" },
          T { "［お手本］と［課題］を切り替え、キックやボーカルなど真ん中の音がどちらへ動いたか聴きます。Pan を反対へ回します。",
              "Switch Reference / Problem and hear which way the centre (kick, melody) moved. Turn Pan the other way." },
          { T { "ずれは L/R 25〜60 の範囲。ヘッドホンなら頭の中の位置、スピーカーなら正面からのずれで判断。", "The shift is 25–60 (L/R). On headphones judge the position inside your head; on speakers, the offset from the centre." },
            T { "Pan をおよそ {v} にすると近づきます。", "Pan near {v} gets close." } },
          T { "ステレオ素材の Pan は「バランス」として働き、片側を下げます。キック・スネア・ベース・メロディが真ん中に聞こえるかが基準です。",
              "On a stereo source Pan works as a balance control and turns one side down. The test is whether kick, snare, bass and melody sound centred." },
          Goal::Balance, Prob::Offset },
        { "1-2", T { "パンの定石：何を真ん中に、何を振るか", "Panning basics: what stays centre, what moves" },
          T { "8つのパートを、お手本と同じ位置に置く。左右反転（ドラマー視点／客席視点）も正解", "Place the eight parts where the reference has them. A mirrored image also passes (drummer's or audience's view)" },
          T { "まず［お手本］だけを聴き、パートごとに「左・やや左・真ん中・やや右・右」をメモ。次に［あなた］で同じ所へ。",
              "Listen to Reference only and note each part: left / half-left / centre / half-right / right. Then set Yours the same." },
          { T { "定石：キック・スネア・ベース・メロディ（歌）は真ん中。左右に振るのはハイハット・ギター・鍵盤・パッドなど。振る音どうしは左右に分けてバランスを取る。",
                "Rule of thumb: kick, snare, bass and melody (vocal) stay in the centre. Hi-hat, guitar, keys and pad are the ones to pan, split left and right to balance each other." },
            T { "お手本の位置：{v}", "Reference positions: {v}" } },
          T { "低音（キック・ベース）は真ん中に置くと左右のスピーカーで均等に鳴り、エネルギーが安定します。スネアとメロディは曲の主役なので真ん中。その周りを、ハットやギター・鍵盤が左右から支えます。",
              "Low end (kick, bass) in the centre plays equally from both speakers and keeps the energy stable. Snare and melody are the lead elements, so they stay centred; hats, guitar and keys support them from the sides." },
          Goal::PartPan, Prob::PartPans, true },
        { "2-1", T { "狭くなった音を元の広さへ", "Restore a narrowed image" },
          T { "左右の広がりが狭くなったミックスを、お手本と同じ広がりに戻す", "The stereo image got narrower: make it as wide as the reference" },
          T { "［お手本］と［課題］で、ギター（左）と鍵盤（右）が端からどれだけ内側に寄ったかを聴きます。Width は 100% が元のまま、上げると広がります。",
              "Compare Reference and Problem: how far have the guitar (left) and keys (right) moved in from the sides? Width 100% = unchanged; higher = wider." },
          { T { "狭くなった量は 35〜60%。真ん中の音は変わらず、左右に振った音だけが内側に寄っています。", "It was narrowed to 35–60%. The centre is unchanged; only the panned parts moved inwards." },
            T { "Width をおよそ {v} にすると近づきます。", "Width near {v} gets close." } },
          T { "Width は M/S の S（左右の差）の量を変えます。真ん中の音（M）は変わらず、左右に振った音だけが広がったり狭まったりします。",
              "Width changes the amount of S (the L–R difference). The centre (M) stays, only the panned parts spread or close in." },
          Goal::Width, Prob::Narrow },
        { "2-2", T { "広げすぎを戻す", "Undo over-widening" },
          T { "広げすぎたミックスを、お手本の広がりとモノ互換に戻す", "The image was widened too much: bring back the reference width and mono compatibility" },
          T { "広げすぎると、真ん中（キック・ベース・メロディ）が薄く遠くなります。［モノで聴く］にすると音量も下がります。Width を下げます。",
              "Over-widening hollows out the centre (kick, bass, melody) and drops the level in mono. Turn Width down." },
          { T { "相関メーターが 0 に近づくほど広い（モノで薄くなる）。お手本の相関に近づけます。", "The closer the correlation is to 0, the wider (and thinner in mono). Match the reference correlation." },
            T { "Width をおよそ {v} にすると近づきます。", "Width near {v} gets close." } },
          T { "S を増やしすぎると、モノで再生したとき（スマホ・店内放送など）に左右に振った音が弱くなります。広さは「モノでも崩れない範囲」で決めます。",
              "Too much S makes the panned parts weaker in mono playback (phones, PA). Choose the width that still holds up in mono." },
          Goal::WidthMono, Prob::Wide },
        { "3-1", T { "Haas で崩れたモノ互換を直す", "Fix a Haas widening that breaks in mono" },
          T { "片側を少し遅らせて広げた音（Haas）を、モノでも崩れないように戻す", "One side was delayed a little to widen it (Haas): make it work in mono again" },
          T { "［モノで聴く］にすると、シュワシュワした櫛形フィルターの音（こもり）が聞こえます。遅れていない側の L／R ディレイを、同じだけ遅らせると揃います。",
              "In Mono you hear comb filtering (phasey, hollow). Delay the other side (L or R delay) by the same amount to line them up." },
          { T { "遅れは 6〜20 ms。先に聞こえる側（定位が寄る側）が遅れていない側です。その側のディレイを上げます。", "The delay is 6–20 ms. The side you hear first (the image leans to it) is the one not delayed: raise that side's delay." },
            T { "{v} にすると揃います。", "{v} lines them up." } },
          T { "片側だけを 1〜30 ms 遅らせると、耳は先に届いた側に定位を感じ（先行音効果、Haas 効果）、広く聞こえます。でも L＋R を足すと、遅れの分だけ特定の周波数が打ち消し合います。",
              "Delaying one side by 1–30 ms makes the ear localise to the earlier side (precedence / Haas effect) and sound wide — but summing L+R cancels certain frequencies." },
          Goal::MonoFix, Prob::Haas },
        { "3-2", T { "逆相を見つけて直す", "Find and fix a polarity problem" },
          T { "モノにすると真ん中の音が消えてしまうミックスを、お手本どおりに戻す", "The centre vanishes in mono: restore the reference" },
          T { "［モノで聴く］で、キック・ベース・メロディが消えたら逆相です。Ø R で片側の極性を反転します。", "If kick, bass and melody disappear in Mono, one side is out of polarity. Flip it with Ø R." },
          { T { "相関メーターがマイナスなら逆相の疑い。反転のあと、残った広がりの違いも Width で合わせます。", "A negative correlation hints at a polarity flip. After flipping, match any remaining width difference with Width." },
            T { "Ø R をオンにし、Width を {v} 前後に。", "Ø R on, Width around {v}." } },
          T { "片側の極性が逆だと、L＋R で真ん中の音が打ち消し合います。配線ミスやマイクの向きで起きやすい事故です。",
              "With one side's polarity flipped, L+R cancels the centre. It happens with wiring mistakes or mic orientation." },
          Goal::MonoFix, Prob::Polarity },
        { "3-3", T { "広がりを残してモノでも崩れない", "Keep the width, survive mono" },
          T { "広げすぎた上に片側を遅らせたミックスを、お手本の広がりとモノ互換に近づける。直し方は1つではない", "Over-widened and then one side delayed: get close to the reference width and mono behaviour. More than one way works" },
          T { "原因が2つあります。まずディレイの遅れを揃え（3-1 と同じ）、次に Width で広がりを合わせます。", "Two causes. First line up the delay (as in 3-1), then match the spread with Width." },
          { T { "Width を下げるだけでもモノ互換は良くなりますが、広がりが足りなくなります。両方の基準を見て。", "Lowering Width alone improves mono, but the spread falls short. Watch both criteria." },
            T { "{v}。", "{v}." } },
          T { "広さとモノ互換は引っ張り合いの関係です。どちらか片方だけでなく、両方の基準を満たす点を探すのが実際のミックスです。",
              "Width and mono compatibility pull against each other. Real mixing is finding the point that satisfies both." },
          Goal::MonoKeepWidth, Prob::HaasWide },
        { "9-1", T { "自由練習", "Free practice" },
          T { "どの問題かを耳で当てて、どの道具で直してもよい", "Tell by ear what is wrong, then fix it with any tool" },
          T { "［お手本］→［課題］→［モノで聴く］の順で聴き比べ。位置・広さ・モノで消えるか、のどれが違う？", "Compare Reference → Problem → Mono. Is it the position, the width, or something vanishing in mono?" },
          { T { "メーター（相関・バランス・幅・モノ低下）のどれがお手本と一番違うかを見ます。", "See which meter (correlation, balance, width, mono drop) differs most from the reference." },
            T { "問題：{v}", "Problem: {v}" } },
          T { "どの問題も「聴く → 原因を当てる → 道具を選ぶ → 結果を確かめる」の順でした。", "Every problem followed: listen → find the cause → choose the tool → check the result." },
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
    std::array<float, kParts> partPan {};   // 1-2: reference positions
};

inline Challenge makeChallenge (int missionIdx, uint32_t seed)
{
    const auto& m = missionAt (missionIdx);
    juce::Random r ((juce::int64) seed * 2654435761LL + 777);
    r.nextInt();
    auto uni = [&] (float lo, float hi) { return lo + (hi - lo) * r.nextFloat(); };
    auto sign = [&] { return r.nextBool() ? 1.0f : -1.0f; };
    // delays on the knob's 0.1 ms grid, so the exact fix can be dialled in
    auto oneSide = [&] (StereoSettings& s, float ms) { ms = std::round (ms * 10.0f) * 0.1f; if (r.nextBool()) s.delayL = ms; else s.delayR = ms; };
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
        case Prob::Narrow:   c.t.width = uni (0.35f, 0.6f); break;   // undo needs 167–286 % (Width tops out at 300 %)
        case Prob::Wide:     c.t.width = uni (1.5f, 2.0f); break;
        case Prob::Haas:     oneSide (c.t, uni (6.0f, 20.0f)); break;
        case Prob::Polarity: c.t.polR = true; c.t.width = uni (1.0f, 1.3f); break;
        case Prob::HaasWide: c.t.width = uni (1.5f, 1.9f); c.twoStage = true; oneSide (c.t2, uni (8.0f, 18.0f)); break;
        case Prob::PartPans:
        {
            // centre parts stay centre (the lesson); the others: hats one side, guitar and keys split, pad beside the hats
            const float s = sign();
            c.partPan[kHat]    = s * uni (0.35f, 0.65f);
            c.partPan[kGuitar] = -s * uni (0.65f, 1.0f);
            c.partPan[kKeys]   = s * uni (0.6f, 1.0f);
            c.partPan[kPad]    = -s * uni (0.35f, 0.65f);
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
    if (std::abs (v) <= 2) return "C";
    return (v < 0 ? "L" : "R") + juce::String (std::abs (v));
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
        case Prob::HaasWide: return juce::String::fromUTF8 (ja ? "広げすぎ＋片側の遅れ" : "too wide + one side delayed");
        case Prob::PartPans: return juce::String::fromUTF8 (ja ? "パートの位置" : "part positions");
        case Prob::Free:     return {};
    }
    return {};
}

/** "L ディレイ 9.1 ms": the setting that lines up a one-sided delay. */
inline juce::String delayFix (const StereoSettings& s, bool ja)
{
    const bool lDelayed = s.delayL > 0.0f;
    return juce::String (lDelayed ? "R" : "L") + juce::String::fromUTF8 (ja ? " ディレイ " : " delay ") + juce::String (lDelayed ? s.delayL : s.delayR, 1) + " ms";
}

/** Value inserted into the second hint: the user setting that undoes the hidden problem. */
inline juce::String answerHint (const Challenge& c, bool ja)
{
    switch (c.prob)
    {
        case Prob::Offset:   return posText (-c.t.pan);
        case Prob::Narrow:
        case Prob::Wide:     return juce::String (juce::roundToInt (100.0f / c.t.width)) + "%";
        case Prob::Polarity: return juce::String (juce::roundToInt (100.0f * c.t.width)) + "%";   // after the flip M and S swap roles
        case Prob::Haas:     return delayFix (c.t, ja);
        case Prob::HaasWide: return delayFix (c.t2, ja) + juce::String::fromUTF8 (ja ? "、Width " : ", Width ") + juce::String (juce::roundToInt (100.0f / c.t.width)) + "%";
        case Prob::PartPans:
        {
            juce::StringArray s;
            for (int i = 0; i < kParts; ++i) s.add (juce::String::fromUTF8 (partName (i, ja)) + " " + posText (c.partPan[(size_t) i]));
            return s.joinIntoString (" / ");
        }
        case Prob::Free: return {};
    }
    return {};
}
} // namespace pw
