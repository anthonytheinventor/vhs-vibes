// VHS Vibes: two things a stereo input must not do.
// 1. With nothing shared between the channels switched on (no Mono, deck, noise, chorus or mic),
//    a quiet channel comes out the same sample for sample whether the other channel is silent or
//    clips. Hi-Fi's limiter with HQ on took the mean of its path in both channels when either one
//    reached the limit, which changed the quiet one (about -47 dBFS at 11 kHz).
// 2. A block the host fills with nonsense (a NaN, an infinity, samples of 1e37) comes out silent
//    and the sound is back on the next blocks, also where the samples cancel: +1e37 in one channel
//    and -1e37 in the other, or one after the other in one channel. The check summed the samples
//    themselves, so those passed and the filters overflowed: NaNs for ever.
// Ends with PASS or FAIL.
#include <atomic>
#include <chrono>
#include <cmath>
#include <complex>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <initializer_list>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>
#include "../src/VHSVibes.cpp"

static VstIntPtr hostCb(AEffect*, VstInt32 opcode, VstInt32, VstIntPtr, void*, float) { return opcode == audioMasterVersion ? 2400 : 0; }
static double dB(double x) { return 20.0 * std::log10(x > 1e-30 ? x : 1e-30); }
static const double kTwoPiD = 6.283185307179586;
static const int kInit = 20, kBlock = 32;
static const char* kTypes[] = { "Simple", "VHS", "Hi-Fi" };
static int fails = 0;
static void check(bool ok, const char* what) { std::printf("   %s  %s\n", ok ? "ok  " : "FAIL", what); if (!ok) ++fails; }

struct Fx
{
    AEffect* e;
    Fx(int hq, int satType)
    {
        e = VSTPluginMain(hostCb);
        e->dispatcher(e, effSetSampleRate, 0, 0, nullptr, 44100.0f);
        e->dispatcher(e, effSetBlockSize, 0, kBlock, nullptr, 0.0f);
        set(kHq, (float)hq);
        e->dispatcher(e, effMainsChanged, 0, 1, nullptr, 0.0f);
        e->dispatcher(e, effSetProgram, 0, kInit, nullptr, 0.0f);
        set(kHq, (float)hq); set(kSatOn, 1); set(kSatType, (float)satType);
        set(kLoSat, 100); set(kHiSat, 0); set(kDrive, 0); set(kLows, 0); set(kHighs, 0); set(kMix, 100);
        for (int p : { kNoiseOn, kChorusOn, kMicOn, kMono, kDeckOn, kComp, kWear, kNr, kTracking, kBreathing, kHeadBuzz, kCrackle, kHiss }) set(p, 0);
    }
    ~Fx() { e->dispatcher(e, effMainsChanged, 0, 0, nullptr, 0.0f); e->dispatcher(e, effClose, 0, 0, nullptr, 0.0f); }
    void set(int i, float plain) { static_cast<mpc::Plugin*>(e->object)->set(i, plain); }
    void run(float* L, float* R, int n) { float* io[2] = { L, R }; e->processReplacing(e, io, io, n); }
};

// The channel `quiet` (0 = left) carries a tone under the limit in two instances; the other channel
// is silent in one and loud in the other. Returns the largest difference between the two quiet
// outputs after the first half second; *loud: the loud channel's peak.
static double quietDiff(int hq, int satType, bool automate, int quiet, double quietHz, double* loud)
{
    Fx A(hq, satType), B(hq, satType);
    double peak = 0; *loud = 0;
    for (int k = 0; k < 1800; ++k)
    {
        const long start = (long)k * kBlock; const double tb = start / 44100.0;
        if (automate) for (Fx* f : { &A, &B }) { f->set(kLoSat, (float)(84 + 15 * std::cos(17 * tb))); f->set(kHiSat, (float)(35 + 30 * std::sin(12 * tb))); }
        float a[2][kBlock], b[2][kBlock];
        for (int i = 0; i < kBlock; ++i)
        {
            const double t = (start + i) / 44100.0;
            a[quiet][i] = b[quiet][i] = (float)(0.07 * std::sin(kTwoPiD * quietHz * t));
            a[1 - quiet][i] = 0.0f;
            b[1 - quiet][i] = (float)(0.67 * std::sin(kTwoPiD * 2933 * t) + 0.33 * std::sin(kTwoPiD * 7823 * t));
        }
        A.run(a[0], a[1], kBlock); B.run(b[0], b[1], kBlock);
        if (start > 22050) for (int i = 0; i < kBlock; ++i)
        {
            peak = std::max(peak, std::fabs((double)a[quiet][i] - (double)b[quiet][i]));
            *loud = std::max(*loud, (double)std::fabs(b[1 - quiet][i]));
        }
    }
    return peak;
}

// A tone in the left channel for two seconds; the block at 4096 is silent but for its first two
// frames. Counts the frames that are not finite from that block on and looks for the tone in the
// second half.
static void badBlock(int hq, int satType, float l0, float r0, float l1, float r1, const char* what)
{
    Fx A(hq, satType);
    long bad = 0; double blockPeak = 0, latePeak = 0;
    for (long start = 0; start < 2 * 44100; start += kBlock)
    {
        float L[kBlock], R[kBlock];
        for (int i = 0; i < kBlock; ++i) { L[i] = 0.25f * std::sin(0.13f * (float)(start + i)); R[i] = 0.0f; }
        if (start == 4096) { std::memset(L, 0, sizeof L); std::memset(R, 0, sizeof R); L[0] = l0; R[0] = r0; L[1] = l1; R[1] = r1; }
        A.run(L, R, kBlock);
        if (start >= 4096) for (int i = 0; i < kBlock; ++i)
        {
            const bool nf = !std::isfinite(L[i]) || !std::isfinite(R[i]);
            bad += nf;
            if (start == 4096) blockPeak = std::max(blockPeak, nf ? 1.0 : (double)std::max(std::fabs(L[i]), std::fabs(R[i])));
            if (start >= 44100 && !nf) latePeak = std::max(latePeak, (double)std::fabs(L[i]));
        }
    }
    char line[200];
    std::snprintf(line, sizeof line, "%-6s HQ %s %-24s the block silent, nothing but numbers after it, the tone back (%ld bad, late peak %.3f)",
                  kTypes[satType], hq ? "on " : "off", what, bad, latePeak);
    check(bad == 0 && blockPeak == 0.0 && latePeak > 0.1 && latePeak < 1.0, line);
}

int main()
{
    std::printf("1. A quiet channel beside one that clips\n");
    char line[200]; double loud;
    for (int hq : { 1, 0 }) for (bool au : { false, true }) for (int quiet : { 0, 1 })
    {
        const double d = quietDiff(hq, 2, au, quiet, 11000, &loud);
        std::snprintf(line, sizeof line, "Hi-Fi  HQ %s %s controls, quiet %s: the same samples (difference %.1f dBFS)", hq ? "on " : "off", au ? "moving" : "still ", quiet ? "right" : "left ", dB(d));
        check(d == 0.0, line);
    }
    for (double hz : { 1000.0, 5000.0, 14000.0 })
    {
        const double d = quietDiff(1, 2, false, 0, hz, &loud);
        std::snprintf(line, sizeof line, "Hi-Fi  HQ on  quiet tone at %5.0f Hz: the same samples (difference %.1f dBFS)", hz, dB(d));
        check(d == 0.0, line);
    }
    {
        quietDiff(1, 2, true, 0, 11000, &loud);
        std::snprintf(line, sizeof line, "the loud channel does reach Hi-Fi's limiter in this test (its peak %.2f)", loud);
        check(loud > 0.5, line);
    }
    // Simple and VHS share nothing either, but their four-lane arithmetic may round differently
    for (int st : { 0, 1 })
    {
        const double d = quietDiff(1, st, false, 0, 11000, &loud);
        std::snprintf(line, sizeof line, "%-6s HQ on  difference %.1f dBFS (under -100)", kTypes[st], dB(d));
        check(dB(d) < -100.0, line);
    }

    std::printf("2. A block of nonsense from the host\n");
    for (int st : { 2, 1, 0 }) for (int hq : { 1, 0 })
    {
        badBlock(hq, st, 1e37f, -1e37f, 0, 0, "+1e37 left, -1e37 right");
        badBlock(hq, st, 1e37f, 0, -1e37f, 0, "+1e37 then -1e37 left");
        badBlock(hq, st, 1e37f, 0, 0, 0, "+1e37 left");
        badBlock(hq, st, NAN, 0, 0, 0, "a NaN left");
        badBlock(hq, st, INFINITY, -INFINITY, 0, 0, "+inf left, -inf right");
        badBlock(hq, st, INFINITY, 0, -INFINITY, 0, "+inf then -inf left");
    }

    std::printf(fails == 0 ? "PASS\n" : "FAIL (%d)\n", fails);
    return fails == 0 ? 0 : 1;
}
