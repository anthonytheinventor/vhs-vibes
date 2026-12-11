// vv_vibes.h - GPU Vibes (experimental): what the GPU picture shows, worked out on the drawing thread.
//
// GPU Vibes draws the page sticker's picture with the MPC's GPU (vv_gpu.h, vv_screen.h). This file
// turns the plugin's settings (Controls) and what the audio thread published (Signals, and the newest
// half-rate output samples) into the uniforms of the shaders (SceneU, TapeU). It follows the approved
// WebGL mockup's simulate() and uniformsFor() (reports/vhs-vibes-gpu-vibes/mockup.html), with the
// mockup's stand-ins replaced by the plugin's own values:
//   - the level, the reel's scroll, the hiss and the head switch strength come from the meters the
//     audio thread already publishes for the film strips;
//   - dropouts and tracking losses come from the audio thread's event counters;
//   - the AGC's duck and the drift's fade come from the gains the sound really gets;
//   - the bands, the 16-band spectrum and the transients come from the output itself (Spectrum);
//   - crackle flashes at the click rate the noise stage uses (2 + 60 x Crackle per second).
// The wobble's bend and ripple are drawn from the wobble knobs, as in the mockup (the reel's scroll
// carries the sound's real speed error). Nothing here touches the sound. Plain C++: it builds and runs
// on every system, so the host tests can exercise it.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace gv {

constexpr int kW = 332, kH = 182;          // the picture (the canvas inside its two marker columns)
constexpr int kQW = 83, kQH = 46;          // the glow pass
constexpr int kLooks = 3;                  // Vibe Look: Sunset Drive, Neon City, Worn Tape
constexpr int kAudioN = 512;               // half-rate output samples the spectrum looks at

// The settings the picture follows, in the units the mockup's controls have (percent 0..100 unless noted).
struct Controls
{
    bool anim = true, vv = false, wobOn = true, noiseOn = true, satOn = true, chorus = false, mic = false, mono = false;
    bool deckOn = true, hifiTakeover = false;   // (Sat Type Hi-Fi with the Saturator on: the FM path makes the crackle)
    int sat = 0, nr = 0, look = 0;
    float warp = 0, flut = 0, wow = 0, flut2 = 0, rpm = 33, flutHz = 9, wowHz = 0.8f, shape = 0;
    float noise = 50, headBuzz = 0, hicut = 18000, drive = 0, tilt = 0, slew = 0, comp = 0, loSat = 0, hiSat = 0;
    float scrape = 0, azi = 0 /* arc-min 0..60 */, hum = 0, buzz = 0, crackle = 0, whistle = 0, agc = 0;
    float hicut2 = 18000, choMix = 0, mix = 100;
};

// What the audio thread published (see VHSVibes::publishGpu and the film strips' meters).
struct Signals
{
    float reel = 0;          // the reel's phase in grid steps (the film strips' Reel meter: one step = one line)
    float env = 0;           // the output level's envelope (the Level meter's)
    float hissPct = 0;       // the hiss as made, as the Hiss knob's percent at Noise 50 % would give it
    float head = 0;          // the head switch strength, 0..1 (1 at Head Buzz 100 %, Noise 50 %)
    float agcGain = 1;       // the gain the AGC gives the sound now
    float edgeGain = 1;      // the drift's gain now (1: on the head)
    float spin = 0;          // the reel's speed, 0..1
    bool spinOn = false;     // sound comes in or the song plays: the reel runs up (else it coasts down)
    uint32_t drops = 0;      // dropouts so far
    uint32_t lost = 0;       // the Hi-Fi track lost so far x 2, + 1 while it is lost
    float sr2 = 22050;       // the half-rate samples' rate
};

struct SceneU
{
    float time = 0, scroll = 0, level = 0, bend = 0, sway = 0, drive = 0, kick = 0, ring = 9, extra = 1, cx = 206.8f, stripe = 0, titleOn = 0;
    float bands[3] = {0, 0, 0};
    float spec[16] = {};
    float sunTop[3] = {0, 0, 0}, sunBot[3] = {0, 0, 0}, sunHot[3] = {0, 0, 0}, halo[3] = {0, 0, 0};
};
struct TapeU
{
    float time = 0, seed = 1, hor = 121, snow = 0, head = 0, haze = 0, drop = 0, dropSeed = 0, bandY = 0, bandAmt = 0;
    float warp[4] = {0, 1.2f, 0, 0};
    float flutPh = 0, jit = 0, off = 0, chroma = 0, sat = 1, soft = 0, ghost = 0, ghostDx = 8, azi = 0, mono = 0, mix = 1;
    float tint[3] = {1, 1, 1};
    float hum = 0, humY = 0, buzz = 0, crk = 0, crkSeed = 0, whistle = 0, gain = 1, bloomAmt = 0.3f, persist = 0;
    float pause = 0, pauseY = 0, cam = 0, scan = 0, vig = 0, field = 0;
};

inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float sqf(float x) { return x * x; }

// The output's bands, spectrum and transients, from the newest kAudioN half-rate samples: a Hann-windowed
// 512-point FFT each frame (on the drawing thread; about 0.1 ms on the MPC's CPU [est]).
class Spectrum
{
public:
    float low = 0, mid = 0, high = 0;   // smoothed, 0..1
    float spec[16] = {};                // 0..1
    bool kick = false, snare = false;   // a transient in the low / mid band this frame

    // x: kAudioN samples, oldest first (nullptr: silence); d: seconds of motion since the last frame
    void update(const float* x, float sr2, float d)
    {
        kick = snare = false;
        float rawB[3] = {0, 0, 0}, rawS[16] = {};
        if (x)
        {
            if (!ready_) setup();
            for (int i = 0; i < kAudioN; ++i) { re_[i] = x[i] * win_[i]; im_[i] = 0.0f; }
            fft();
            // power per bin, as dB re a full-scale sine (Hann: its peak bin has amplitude N / 4)
            const float norm = 1.0f / sqf(kAudioN * 0.25f);
            const float hz = sr2 / (float)kAudioN;
            auto band = [&](float f0, float f1) {
                int b0 = std::max(1, (int)std::floor(f0 / hz)), b1 = std::min(kAudioN / 2 - 1, (int)std::ceil(f1 / hz));
                if (b1 < b0) b1 = b0;
                float p = 0;
                for (int b = b0; b <= b1; ++b) p = std::max(p, (re_[b] * re_[b] + im_[b] * im_[b]) * norm);
                const float db = 10.0f * std::log10(p + 1e-12f);
                return clampf((db + 60.0f) / 48.0f, 0.0f, 1.0f);   // -60 .. -12 dBFS across 0 .. 1
            };
            rawB[0] = band(30.0f, 150.0f);
            rawB[1] = band(150.0f, 2000.0f);
            rawB[2] = band(2000.0f, 0.48f * sr2);
            const float f0 = 40.0f, f1 = std::min(11000.0f, 0.48f * sr2);
            for (int i = 0; i < 16; ++i)
                rawS[i] = band(f0 * std::pow(f1 / f0, i / 16.0f), f0 * std::pow(f1 / f0, (i + 1) / 16.0f));
        }
        if (d <= 0.0f) return;   // Animation off: nothing moves
        const float k = std::min(1.0f, d * 30.0f);
        low += (rawB[0] - low) * k; mid += (rawB[1] - mid) * k; high += (rawB[2] - high) * k;
        for (int i = 0; i < 16; ++i) spec[i] = rawS[i] > spec[i] ? rawS[i] : spec[i] + (rawS[i] - spec[i]) * std::min(1.0f, d * 9.0f);
        // a transient: the band jumps well above where it has sat lately (at most every 0.12 s)
        lowSlow_ += (rawB[0] - lowSlow_) * std::min(1.0f, d * 4.0f);
        midSlow_ += (rawB[1] - midSlow_) * std::min(1.0f, d * 4.0f);
        kickWait_ -= d; snareWait_ -= d;
        if (rawB[0] > 0.3f && rawB[0] - lowPrev_ > 0.08f && rawB[0] - lowSlow_ > 0.12f && kickWait_ <= 0) { kick = true; kickWait_ = 0.12f; }
        if (rawB[1] > 0.3f && rawB[1] - midPrev_ > 0.08f && rawB[1] - midSlow_ > 0.12f && snareWait_ <= 0) { snare = true; snareWait_ = 0.12f; }
        lowPrev_ = rawB[0]; midPrev_ = rawB[1];
    }
    bool quiet() const
    {
        if (low > 0.01f || mid > 0.01f || high > 0.01f) return false;
        for (float s : spec) if (s > 0.01f) return false;
        return true;
    }

private:
    bool ready_ = false;
    float win_[kAudioN], re_[kAudioN], im_[kAudioN];
    float cosT_[kAudioN / 2], sinT_[kAudioN / 2];
    float lowSlow_ = 0, midSlow_ = 0, lowPrev_ = 0, midPrev_ = 0, kickWait_ = 0, snareWait_ = 0;
    void setup()
    {
        for (int i = 0; i < kAudioN; ++i) win_[i] = 0.5f - 0.5f * std::cos(6.2831853f * (float)i / (float)kAudioN);
        for (int i = 0; i < kAudioN / 2; ++i) { cosT_[i] = std::cos(6.2831853f * (float)i / (float)kAudioN); sinT_[i] = -std::sin(6.2831853f * (float)i / (float)kAudioN); }
        ready_ = true;
    }
    void fft()
    {
        for (int i = 1, j = 0; i < kAudioN; ++i)
        {
            int bit = kAudioN >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) { std::swap(re_[i], re_[j]); std::swap(im_[i], im_[j]); }
        }
        for (int len = 2; len <= kAudioN; len <<= 1)
        {
            const int step = kAudioN / len;
            for (int i = 0; i < kAudioN; i += len)
                for (int k = 0; k < len / 2; ++k)
                {
                    const float wr = cosT_[k * step], wi = sinT_[k * step];
                    const int a = i + k, b = a + len / 2;
                    const float tr = re_[b] * wr - im_[b] * wi, ti = re_[b] * wi + im_[b] * wr;
                    re_[b] = re_[a] - tr; im_[b] = im_[a] - ti;
                    re_[a] += tr; im_[a] += ti;
                }
        }
    }
};

// The moving state behind the picture (the mockup's S) and its uniforms (the mockup's uniformsFor,
// GPU Vibes on). One instance lives on the drawing thread.
class Vibes
{
public:
    // dt: seconds since the last frame; audio: the newest kAudioN half-rate output samples, or nullptr
    void step(const Controls& V, const Signals& G, const float* audio, double dt)
    {
        dt = std::min(0.1, std::max(0.0, dt));
        const bool anim = V.anim;
        anim_ = anim;
        // nothing moves with Animation off, nor once the picture has rested for 2 s (no sound, no snow or
        // head strip, the reel stopped, no event fading): it then stops changing and no frames are drawn
        float d = anim ? (float)dt : 0.0f;
        if (anim && rest_ > 2.0) d = 0.0f;
        spectrum.update(audio, G.sr2, d);
        t_ += d;
        if (d > 0) ++frame_;
        // ---- the level: the Level meter's -42 .. 0 dB, with Animation on (as the sun strip)
        if (anim) level_ = clampf((20.0f * std::log10(std::max(G.env, 1e-6f)) + 42.0f) / 42.0f, 0.0f, 1.0f);
        // ---- the wobble (the mockup's four swings, from the knobs): the bend's and the ripple's shapes
        const float on = V.wobOn ? 1.0f : 0.0f;
        const float a[4] = {0.05f * sqf(V.warp / 100) * on, 0.012f * sqf(V.flut / 100) * on, 0.03f * sqf(V.wow / 100) * on, 0.010f * sqf(V.flut2 / 100) * on};
        const float hz[4] = {V.rpm / 60.0f, V.flutHz, V.wowHz, 14.0f};
        for (int i = 0; i < 4; ++i) { ph_[i] += hz[i] * d; ph_[i] -= std::floor(ph_[i]); }
        const float sh = V.shape / 100;
        auto lump = [sh](float x) { const float s1 = std::sin(6.2832f * x); return (1 - 0.5f * sh) * s1 + 0.5f * sh * std::sin(12.566f * x + 1.0f) * std::fabs(s1) + 0.3f * sh * std::sin(18.85f * x); };
        const float e0 = a[0] * lump(ph_[0]), e1 = a[1] * std::sin(6.2832f * ph_[1]), e2 = a[2] * std::sin(6.2832f * ph_[2]), e3 = a[3] * std::sin(6.2832f * ph_[3]);
        slow_ = e0 + e2; fast_ = e1 + e3;
        dev_ = a[0] + a[1] + a[2] + a[3];
        // ---- the reel: the sound's own (its phase carries the real speed error)
        if (anim) { scroll_ = G.reel - std::floor(G.reel); spin_ = G.spin; spinOn_ = G.spinOn; }
        // ---- events: dropouts, tracking lost, crackle (from the audio thread's counters and rates)
        dropAge_ += d; crkAge_ += d; kickAge_ += d; snareAge_ += d;
        if (G.drops != seenDrops_) { if (d > 0) { dropAge_ = 0; dropSeed_ = rnd() * 90.0f; } seenDrops_ = G.drops; }
        if ((G.lost >> 1) != (seenLost_ >> 1) || (G.lost & 1u)) { if (bandHold_ <= 0) bandPos_ = 0; if (d > 0) bandHold_ = 0.15f; }
        seenLost_ = G.lost;
        const float master = V.noiseOn ? V.noise / 50 : 0.0f;
        const float clicks = V.noiseOn && V.noise > 0 && V.crackle > 0 && !V.hifiTakeover ? 2.0f + 60.0f * V.crackle / 100 : 0.0f;
        if (d > 0 && clicks > 0 && rnd() < 1.0f - std::exp(-clicks * d)) { crkAge_ = 0; crkSeed_ = rnd() * 90.0f; }
        if (bandHold_ > 0) { bandHold_ -= d; bandPos_ += d / 0.4f; bandPos_ -= std::floor(bandPos_); }
        bandOn_ += ((bandHold_ > 0 ? 1.0f : 0.0f) - bandOn_) * std::min(1.0f, d * 30.0f);
        humY_ += 0.11f * d; humY_ -= std::floor(humY_);
        if (spectrum.kick) kickAge_ = 0;
        if (spectrum.snare) snareAge_ = 0;
        // ---- the AGC's duck (its real gain against where it has sat lately) and the drift's fade
        const float g = V.deckOn ? std::max(G.agcGain, 1e-4f) : 1.0f;
        if (d > 0) { gPeak_ = std::max(g, gPeak_ + (g - gPeak_) * std::min(1.0f, d * 0.4f)); duck_ = clampf((gPeak_ - g) / gPeak_ * 2.5f, 0.0f, 1.0f); }
        drift_ = V.deckOn ? clampf((1.0f - G.edgeGain) / 0.65f, 0.0f, 1.0f) : 0.0f;
        snowNow_ = G.hissPct; head_ = G.head * (master > 0 ? 1.0f : 0.0f);
        // ---- rest: nothing left that moves
        const bool busy = G.env > 0.002f || G.hissPct >= 1.0f || head_ >= 0.04f || spin_ > 0.01f || G.spinOn || !spectrum.quiet()
                          || dropAge_ < 0.2f || crkAge_ < 0.1f || bandHold_ > 0 || bandOn_ > 0.01f || kickAge_ < 2.0f || duck_ > 0.01f;
        rest_ = busy ? 0.0 : rest_ + dt;
    }
    // Resting: no frames need drawing until something moves again (with Animation off, at once: one
    // clean still frame). Quiet: nothing has moved for half a second (frames come slower).
    bool resting() const { return !anim_ || rest_ > 2.0; }
    bool quiet() const { return rest_ > 0.5; }

    void uniforms(const Controls& V, SceneU& U, TapeU& T) const
    {
        static const float kSuns[3][4][3] = {
            {{255, 249, 91}, {255, 46, 151}, {255, 120, 200}, {255, 200, 230}},
            {{176, 255, 216}, {5, 255, 161}, {5, 255, 161}, {176, 255, 216}},
            {{255, 249, 91}, {255, 98, 36}, {255, 164, 48}, {255, 240, 150}}};
        struct Look { float jit, chroma, off, persist, scan, vig, snow; };
        static const Look kLooks_[3] = {{0.0f, 0.10f, 0.0f, 0.22f, 0.08f, 0.20f, 0.0f},
                                        {0.0f, 0.15f, 0.3f, 0.35f, 0.10f, 0.40f, 0.0f},
                                        {0.8f, 0.55f, 1.6f, 0.55f, 0.22f, 0.50f, 0.12f}};
        const int look = std::max(0, std::min(kLooks - 1, V.look));
        const Look& lk = kLooks_[look];
        const float vv = V.anim && V.vv ? 1.0f : 0.0f, n = vv;
        const float master = (V.noiseOn ? 1.0f : 0.0f) * V.noise / 50;
        const float H = (float)kH;
        const float tt = (float)std::fmod(t_, 3600.0);   // (the shaders' time, in float: wrapped every hour)
        // -- the current inputs
        const float hissPct = snowNow_;
        const float snow = hissPct < 10 ? 0.15f * hissPct / 10 : clampf(0.15f + (hissPct - 10) / 75 * 0.8f, 0, 1);
        const float hb = head_;
        const float head = hb < 0.04f ? 0.0f : clampf(0.25f + 0.7f * (hb - 0.04f) / 0.56f, 0, 1);
        const float dev = dev_;
        const float bend = dev < 0.003f ? 3.25f * dev / 0.003f : dev < 0.012f ? 3.25f + 2.1f * (dev - 0.003f) / 0.009f
                         : dev < 0.03f ? 5.35f + 2.8f * (dev - 0.012f) / 0.018f : 8.15f + 5.0f * (dev - 0.03f) / 0.072f;
        const float cut = std::log(7000.0f / V.hicut) / std::log(7.0f);
        const float haze = cut > 0 ? std::min(1.0f, cut / 0.05f) * (0.17f + 0.28f * clampf(cut, 0, 1)) : 0.0f;
        const float (*sun)[3] = kSuns[vv > 0 ? std::max(0, std::min(2, V.sat)) : 0];
        const float drop = clampf(1 - dropAge_ / 0.16f, 0, 1);
        // -- the new inputs (with Visual Vibes off: none)
        const float satOn = V.satOn ? 1.0f : 0.0f;
        const float cut2 = clampf(std::log(11000.0f / V.hicut2) / std::log(11.0f), 0, 1);
        const float nrSoft = V.nr == 1 ? -0.9f : V.nr == 2 ? 0.45f : 0.0f;
        const float tilt = V.tilt / 100, comp = V.comp / 100, agc = V.deckOn ? V.agc / 100 : 0.0f;
        const float drift = drift_;
        const float levelC = std::pow(level_, 1 - 0.6f * comp * n);
        const float cutC = cut > 0 ? clampf(cut, 0, 1) : 0.0f;
        // scene
        U.time = tt; U.scroll = scroll_; U.level = levelC; U.bend = vv > 0 ? bend : 0.0f; U.sway = n * slow_ * 110;
        U.drive = n * V.drive / 100; U.kick = std::exp(-kickAge_ / 0.3f) * (V.anim ? 1.0f : 0.0f); U.ring = kickAge_ / 0.55f;
        U.extra = 1; U.cx = 206.8f; U.stripe = tt * 0.22f; U.titleOn = 1;
        U.bands[0] = spectrum.low; U.bands[1] = spectrum.mid; U.bands[2] = spectrum.high;
        for (int i = 0; i < 16; ++i) U.spec[i] = spectrum.spec[i];
        for (int k = 0; k < 3; ++k)
        {
            U.sunTop[k] = sun[0][k] / 255; U.sunBot[k] = sun[1][k] / 255; U.halo[k] = sun[2][k] / 255; U.sunHot[k] = sun[3][k] / 255;
        }
        // tape
        T.time = tt; T.seed = (float)(frame_ % 997 + 1); T.hor = std::floor(H * 0.665f);
        T.snow = vv * clampf(snow + lk.snow + agc * 0.3f * (1 - level_), 0, 1); T.head = vv * head; T.haze = vv * haze;
        T.drop = vv * drop; T.dropSeed = dropSeed_; T.bandY = (H - 3) - bandPos_ * (H - 6); T.bandAmt = vv * bandOn_;
        T.warp[0] = n * slow_ * 70; T.warp[1] = 1.2f; T.warp[2] = tt * 0.31f; T.warp[3] = n * fast_ * 130;
        T.flutPh = ph_[1];
        T.jit = n * (lk.jit + 3.5f * sqf(V.scrape / 100) + 1.5f * std::exp(-snareAge_ / 0.08f) * (look == 2 ? 1.0f : 0.0f));
        T.off = n * (1.0f + lk.off + 3.0f * satOn * V.hiSat / 100 + 2.0f * V.azi / 60 + 1.5f * V.slew / 100 + 2.0f * cutC + 2.0f * cut2);
        T.chroma = n * clampf(lk.chroma + satOn * 0.8f * V.hiSat / 100, 0, 1);
        T.sat = 1 + n * (satOn * 0.7f * V.loSat / 100 + 0.2f * V.drive / 100 - 0.6f * drift);
        T.soft = n * clampf(0.8f * V.slew / 100 + 0.6f * cut2 + nrSoft + 0.5f * cutC, -1, 1);
        T.ghost = n * (V.chorus ? V.choMix / 100 : 0.0f); T.ghostDx = 8 + 5 * std::sin(tt * 3.8f);
        T.azi = n * V.azi / 60; T.mono = n * (V.mono ? 1.0f : 0.0f); T.mix = vv > 0 ? V.mix / 100 : 1.0f;
        T.tint[0] = 1 - 0.14f * tilt * n + 0.04f * tilt * n; T.tint[1] = 1 + 0.03f * tilt * n; T.tint[2] = 1 + 0.16f * tilt * n;
        T.gain = 1 - n * (0.45f * duck_ + 0.55f * drift);
        T.hum = n * V.hum / 100 * master; T.humY = humY_; T.buzz = n * V.buzz / 100 * master;
        T.crk = n * clampf(1 - crkAge_ / 0.06f, 0, 1); T.crkSeed = crkSeed_; T.whistle = n * V.whistle / 100 * master;
        T.bloomAmt = 0.30f + n * 1.1f * V.drive / 100; T.persist = n * lk.persist;
        // the pause bar: while the reel coasts down after the sound and the song stopped, fading as it stops
        T.pause = n * (spinOn_ ? 0.0f : clampf(spin_ * 4.0f, 0, 1)); T.pauseY = H * (0.72f + 0.03f * std::sin(tt * 5));
        T.cam = n * (V.mic ? 1.0f : 0.0f); T.scan = n * lk.scan; T.vig = lk.vig * (0.5f + 0.5f * n); T.field = (float)(frame_ % 2);
    }

    Spectrum spectrum;

private:
    double t_ = 0, rest_ = 0;
    uint32_t frame_ = 0, rng_ = 0x2545f491u;
    float level_ = 0, scroll_ = 0, spin_ = 0, slow_ = 0, fast_ = 0, dev_ = 0;
    bool spinOn_ = false, anim_ = true;
    float ph_[4] = {0, 0, 0, 0};
    float dropAge_ = 9, dropSeed_ = 0, crkAge_ = 9, crkSeed_ = 0, kickAge_ = 9, snareAge_ = 9;
    float bandHold_ = 0, bandPos_ = 0, bandOn_ = 0, humY_ = 0;
    float gPeak_ = 1, duck_ = 0, drift_ = 0, snowNow_ = 0, head_ = 0;
    uint32_t seenDrops_ = 0, seenLost_ = 0;
    float rnd() { rng_ ^= rng_ << 13; rng_ ^= rng_ >> 17; rng_ ^= rng_ << 5; return (float)(rng_ >> 8) * (1.0f / 16777216.0f); }
};

} // namespace gv
