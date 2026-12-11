// vv_screen.h - GPU Vibes (experimental): puts the GPU picture (vv_gpu.h) on the MPC's screen, in the
// page sticker.
//
// The method is the one in the mpc-plugin-gpu guide (as CHIMERA MPC's GPU Face and French 36's GPU
// Visuals use it). It is unofficial: it uses no inMusic interface, only Linux DRM/KMS and the MPC's own
// Mesa, loaded at run time, so a firmware update can break it. When anything here fails, it gives up:
// the plugin turns GPU Vibes off and the skin's film strips come back, as if it had been switched off.
//   * While GPU Vibes is on, the skin shows a black canvas over the sticker's picture on every page
//     (334 x 182 at screen 883,135; the GPU draws the 332 columns inside), with a marker column on each
//     side whose near-black colors alternate row by row (this plugin's own colors: neither CHIMERA nor
//     French 36 can take this canvas for theirs). Two pixels in its top left corner say which page is
//     up (for the page words) and which instance's page it is (its screen tag).
//   * A drawing thread opens the display without becoming its master, follows MPC's framebuffer through
//     its page flips (read only), and finds the canvas by its markers where the skin puts it.
//   * It draws the picture on the GPU onto a spare hardware overlay plane over the canvas, through MPC's
//     own display handle. No-flip zero copy where the driver takes the plane's buffer as a dma-buf: the
//     GPU copies each finished picture into the plane's one buffer right after the vertical blank.
//     Otherwise the copy path: the pixels that changed are read back and copied. The plane is shown
//     while at least half the canvas rows show their left marker (rows a notice covers become
//     see-through), cut short under the Q-Link panel, and left see-through where a popup covers it.
//   * Instances: each one that switches GPU Vibes on takes a screen tag (1..7), which the skin shows;
//     the instance whose tag is on the screen draws. Other plugins on the same plane: the hardware says
//     whose picture the plane shows (the guide's hand-over rule).
//   * Files in the plugin folder: "vhs_vibes_gpu.off" keeps GPU Vibes off (it gives up at once),
//     "vhs_vibes_gpu_zc.off" turns zero copy off (the copy path).
// Nothing here runs on the audio thread. The log ("<plugin folder>/vhs_vibes_gpu.log") is compiled in
// only when VV_GPU_LOG is defined, and stops at 1 MB.

#pragma once

#include "vv_gpu.h"

#include <algorithm>
#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#if defined(__linux__)
#include "mpc_resources.h"   // (Linux only: on Windows it brings in windows.h and its macros)
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <sched.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#endif

namespace gv {

// What the plugin gives the drawing thread. Every call must be safe from any thread: atomics only.
struct Source
{
    virtual ~Source() = default;
    virtual void controls(Controls& c) const = 0;   // the settings (c comes zeroed)
    virtual void signals(Signals& s) const = 0;     // what the audio thread published
    virtual bool audio(float* out, int n) const = 0;   // the newest n half-rate samples, oldest first (false: none)
};

// The ring of half-rate output samples the audio thread fills while GPU Vibes is on (relaxed stores, the
// head with a release store: no wait, no lock).
struct Ring
{
    static constexpr int kSize = 2048;   // a power of two; 93 ms at 22.05 kHz
    std::atomic<float> v[kSize];
    std::atomic<uint32_t> head{0};
    Ring() { for (auto& x : v) x.store(0.0f, std::memory_order_relaxed); }
    // the newest n (n <= kSize - 256: room for the samples written meanwhile)
    void read(float* out, int n) const
    {
        const uint32_t h = head.load(std::memory_order_acquire);
        for (int i = 0; i < n; ++i) out[i] = v[(h - (uint32_t)n + (uint32_t)i) & (kSize - 1)].load(std::memory_order_relaxed);
    }
};
static_assert(std::atomic<float>::is_always_lock_free, "GPU Vibes: atomic floats must be lock-free (the audio thread stores them)");
static_assert(std::atomic<uint32_t>::is_always_lock_free, "GPU Vibes: atomic words must be lock-free");
static_assert(std::atomic<bool>::is_always_lock_free, "GPU Vibes: atomic flags must be lock-free");

// The canvas, where the skin puts it (tools/make_skin.py GPU_CANVAS): landscape screen pixels of the
// picture inside the two marker columns, and the marker colors (tools/make_skin.py GPU_MARK_*).
constexpr int kCanvasX = 884, kCanvasY = 135;
constexpr uint32_t kMarkLA = 0x100704, kMarkLB = 0x001007, kMarkRA = 0x060803, kMarkRB = 0x060008;
constexpr int kQlinkX = 1020;            // the Q-Link panel's left edge (One+, MPC OS 3.10.1)
constexpr int kPages = 5;
constexpr double kFps = 30.0, kQuietFps = 5.0;
constexpr int kStillFrames = 12;         // calm frames drawn before frames stop (the picture keeps the last)

// The page words: one premultiplied RGBA picture per page, kW x kH, rows top first (tools/make_skin.py
// writes Content/gpu_titles.bin: "VVGT", u16 version 1, u16 pages, u16 width, u16 height; then per page
// u16 x, y, w, h and w x h x 4 bytes: the part of the picture the words cover).
struct Titles
{
    std::vector<uint8_t> page[kPages];
    bool load(const std::string& path, std::string& why)
    {
        FILE* f = std::fopen(path.c_str(), "rb");
        if (!f) { why = "no " + path; return false; }
        std::vector<uint8_t> b;
        uint8_t buf[16384]; size_t n;
        while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) b.insert(b.end(), buf, buf + n);
        std::fclose(f);
        size_t at = 0;
        auto u16 = [&](uint16_t& v) { if (at + 2 > b.size()) return false; v = (uint16_t)(b[at] | b[at + 1] << 8); at += 2; return true; };
        uint16_t ver = 0, pages = 0, w = 0, h = 0;
        if (b.size() < 4 || std::memcmp(b.data(), "VVGT", 4) != 0) { why = "not a title file"; return false; }
        at = 4;
        if (!u16(ver) || !u16(pages) || !u16(w) || !u16(h) || ver != 1 || w != kW || h != kH) { why = "unknown title file"; return false; }
        for (int p = 0; p < pages && p < kPages; ++p)
        {
            uint16_t x, y, tw, th;
            if (!u16(x) || !u16(y) || !u16(tw) || !u16(th) || x + tw > kW || y + th > kH || at + (size_t)tw * th * 4 > b.size())
            { why = "title file cut short"; return false; }
            page[p].assign((size_t)kW * kH * 4, 0);
            for (int r = 0; r < th; ++r)
                std::memcpy(&page[p][((size_t)(y + r) * kW + x) * 4], &b[at + (size_t)r * tw * 4], (size_t)tw * 4);
            at += (size_t)tw * th * 4;
        }
        return true;
    }
};

// A page or tag pixel: each channel 8..24 a 1 bit, 0..6 a 0 bit (red bit 0, green bit 1, blue bit 2);
// -1 for anything else (a reading taken mid-change, or covered).
inline int pixelCode(uint32_t px)
{
    int code = 0;
    for (int k = 0; k < 3; ++k)
    {
        const int c = (int)(px >> (16 - 8 * k) & 255);
        if (c >= 8 && c <= 24) code |= 1 << k;
        else if (c > 6) return -1;
    }
    return code;
}

// Instances of this plugin in this process (function-local statics: shared by them, and only them)
inline std::atomic<const void*>& owner() { static std::atomic<const void*> o{nullptr}; return o; }   // who draws
inline std::atomic<const void*>* tags() { static std::atomic<const void*> t[8]; return t; }          // tag 1..7 -> instance
inline std::atomic<bool>& everFound() { static std::atomic<bool> f{false}; return f; }              // the canvas was seen once
inline int claimTag(const void* me)
{
    for (int k = 1; k < 8; ++k) { const void* none = nullptr; if (tags()[k].compare_exchange_strong(none, me)) return k; }
    return 0;
}
inline void releaseTag(int k, const void* me) { if (k > 0 && k < 8) { const void* m = me; tags()[k].compare_exchange_strong(m, nullptr); } }

#if defined(__linux__)

#ifdef VV_GPU_LOG
inline void vlog(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
inline void vlog(const char* fmt, ...)
{
    static std::mutex mu;
    static FILE* f = nullptr;
    static long written = 0;
    std::lock_guard<std::mutex> lock(mu);
    if (written > (1L << 20)) return;
    if (!f)
    {
        const std::string& d = mpc::pluginFolder();
        if (!d.empty()) f = std::fopen((d + "/vhs_vibes_gpu.log").c_str(), "a");
        if (!f) f = std::fopen("/tmp/vhs_vibes_gpu.log", "a");
        if (!f) return;
    }
    timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
    written += std::fprintf(f, "%10.3f ", (double)t.tv_sec + t.tv_nsec * 1e-9);
    va_list ap; va_start(ap, fmt); written += std::vfprintf(f, fmt, ap); va_end(ap);
    std::fputc('\n', f);
    std::fflush(f);
}
#else
inline void vlog(const char*, ...) {}
#endif

// ---- the display (libdrm's types, xf86drmMode.h layout; the functions are looked up at run time) ------
namespace drm {
struct ModeInfo { uint32_t clock; uint16_t hdisplay, hsync_start, hsync_end, htotal, hskew; uint16_t vdisplay, vsync_start, vsync_end, vtotal, vscan; uint32_t vrefresh, flags, type; char name[32]; };
struct ModeRes { int count_fbs; uint32_t* fbs; int count_crtcs; uint32_t* crtcs; int count_connectors; uint32_t* connectors; int count_encoders; uint32_t* encoders; uint32_t min_width, max_width, min_height, max_height; };
struct ModeCrtc { uint32_t crtc_id, buffer_id, x, y, width, height; int mode_valid; ModeInfo mode; int gamma_size; };
struct ModeFB2 { uint32_t fb_id, width, height, pixel_format; uint64_t modifier; uint32_t flags; uint32_t handles[4], pitches[4], offsets[4]; };
struct MapDumb { uint32_t handle, pad; uint64_t offset; };
struct GemClose { uint32_t handle, pad; };
struct PlaneRes { uint32_t count_planes; uint32_t* planes; };
struct ModePlane { uint32_t count_formats; uint32_t* formats; uint32_t plane_id, crtc_id, fb_id, crtc_x, crtc_y, x, y, possible_crtcs, gamma_size; };
struct ObjProps { uint32_t count_props; uint32_t* props; uint64_t* prop_values; };
struct PropRes { uint32_t prop_id, flags; char name[32]; };
struct CreateDumb { uint32_t height, width, bpp, flags, handle, pitch; uint64_t size; };
struct DestroyDumb { uint32_t handle; };
struct PrimeHandle { uint32_t handle, flags; int32_t fd; };
struct PropBlob { uint32_t id, length; void* data; };

// A plane's IN_FORMATS blob (drm_format_modifier_blob): whether it takes `fourcc` as a plain linear buffer.
// 1 yes, 0 no (only with other modifiers, e.g. AFBC), -1 the blob can't be read.
inline int takesLinear(const void* data, size_t len, uint32_t fourcc)
{
    struct Head { uint32_t version, flags, count_formats, formats_offset, count_modifiers, modifiers_offset; };
    struct Mod { uint64_t formats; uint32_t offset, pad; uint64_t modifier; };
    if (!data || len < sizeof(Head)) return -1;
    Head h; std::memcpy(&h, data, sizeof h);
    const uint8_t* b = static_cast<const uint8_t*>(data);
    if ((uint64_t)h.formats_offset + (uint64_t)h.count_formats * 4 > len) return -1;
    if ((uint64_t)h.modifiers_offset + (uint64_t)h.count_modifiers * sizeof(Mod) > len) return -1;
    int idx = -1;
    for (uint32_t i = 0; i < h.count_formats; ++i)
    {
        uint32_t f; std::memcpy(&f, b + h.formats_offset + i * 4, 4);
        if (f == fourcc) { idx = (int)i; break; }
    }
    if (idx < 0) return 0;
    for (uint32_t k = 0; k < h.count_modifiers; ++k)
    {
        Mod m; std::memcpy(&m, b + h.modifiers_offset + k * sizeof(Mod), sizeof m);
        if (m.modifier != 0 /* DRM_FORMAT_MOD_LINEAR */) continue;
        if ((uint32_t)idx >= m.offset && (uint32_t)idx < m.offset + 64 && (m.formats >> (idx - m.offset) & 1u)) return 1;
    }
    return 0;
}
union VBlank
{
    struct { uint32_t type, sequence; unsigned long signal; } request;
    struct { uint32_t type, sequence; long tval_sec, tval_usec; } reply;
};
} // namespace drm
#define VV_IOCTL_MAP_DUMB     _IOWR('d', 0xB3, gv::drm::MapDumb)
#define VV_IOCTL_GEM_CLOSE    _IOW('d', 0x09, gv::drm::GemClose)
#define VV_IOCTL_DROP_MASTER  _IO('d', 0x1f)
#define VV_IOCTL_CREATE_DUMB  _IOWR('d', 0xB2, gv::drm::CreateDumb)
#define VV_IOCTL_DESTROY_DUMB _IOWR('d', 0xB4, gv::drm::DestroyDumb)
#define VV_IOCTL_WAIT_VBLANK  _IOWR('d', 0x3a, gv::drm::VBlank)
#define VV_IOCTL_PRIME_HANDLE_TO_FD _IOWR('d', 0x2d, gv::drm::PrimeHandle)

struct Drm
{
    drm::ModeRes* (*getResources)(int) = nullptr;
    void (*freeResources)(drm::ModeRes*) = nullptr;
    drm::ModeCrtc* (*getCrtc)(int, uint32_t) = nullptr;
    void (*freeCrtc)(drm::ModeCrtc*) = nullptr;
    drm::ModeFB2* (*getFB2)(int, uint32_t) = nullptr;
    void (*freeFB2)(drm::ModeFB2*) = nullptr;
    drm::PlaneRes* (*getPlaneRes)(int) = nullptr;
    void (*freePlaneRes)(drm::PlaneRes*) = nullptr;
    drm::ModePlane* (*getPlane)(int, uint32_t) = nullptr;
    void (*freePlane)(drm::ModePlane*) = nullptr;
    drm::ObjProps* (*objProps)(int, uint32_t, uint32_t) = nullptr;
    void (*freeObjProps)(drm::ObjProps*) = nullptr;
    drm::PropRes* (*getProperty)(int, uint32_t) = nullptr;
    void (*freeProperty)(drm::PropRes*) = nullptr;
    int (*setPlane)(int, uint32_t, uint32_t, uint32_t, uint32_t, int32_t, int32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t) = nullptr;
    int (*addFB2)(int, uint32_t, uint32_t, uint32_t, const uint32_t*, const uint32_t*, const uint32_t*, uint32_t*, uint32_t) = nullptr;
    int (*rmFB)(int, uint32_t) = nullptr;
    int (*setClientCap)(int, uint64_t, uint64_t) = nullptr;
    drm::PropBlob* (*getBlob)(int, uint32_t) = nullptr;        // (optional)
    void (*freeBlob)(drm::PropBlob*) = nullptr;
    template <class F> static void sym(F& fn, const char* name) { fn = reinterpret_cast<F>(dlsym(RTLD_DEFAULT, name)); }
    bool load()
    {
        sym(getResources, "drmModeGetResources"); sym(freeResources, "drmModeFreeResources");
        sym(getCrtc, "drmModeGetCrtc"); sym(freeCrtc, "drmModeFreeCrtc");
        sym(getFB2, "drmModeGetFB2"); sym(freeFB2, "drmModeFreeFB2");
        return getResources && freeResources && getCrtc && freeCrtc && getFB2 && freeFB2;
    }
    bool loadPlanes()
    {
        sym(getPlaneRes, "drmModeGetPlaneResources"); sym(freePlaneRes, "drmModeFreePlaneResources");
        sym(getPlane, "drmModeGetPlane"); sym(freePlane, "drmModeFreePlane");
        sym(objProps, "drmModeObjectGetProperties"); sym(freeObjProps, "drmModeFreeObjectProperties");
        sym(getProperty, "drmModeGetProperty"); sym(freeProperty, "drmModeFreeProperty");
        sym(setPlane, "drmModeSetPlane"); sym(addFB2, "drmModeAddFB2"); sym(rmFB, "drmModeRmFB");
        sym(setClientCap, "drmSetClientCap");
        sym(getBlob, "drmModeGetPropertyBlob"); sym(freeBlob, "drmModeFreePropertyBlob");
        return getPlaneRes && freePlaneRes && getPlane && freePlane && objProps && freeObjProps && getProperty && freeProperty &&
               setPlane && addFB2 && rmFB && setClientCap;
    }
};

// A 32-bit buffer seen in landscape (lw x lh). A portrait buffer is turned a quarter: turn 1 (rotation
// 270, most panels) has landscape x running up the buffer's rows; turn 2 (rotation 90) down them.
struct Surf
{
    uint8_t* base = nullptr; size_t len = 0; uint32_t pitch = 0; int turn = 0, lw = 0, lh = 0;
    uint32_t* at(int x, int y) const
    {
        if (turn == 1) return (uint32_t*)(base + (size_t)(lw - 1 - x) * pitch) + y;
        if (turn == 2) return (uint32_t*)(base + (size_t)x * pitch) + (lh - 1 - y);
        return (uint32_t*)(base + (size_t)y * pitch) + x;
    }
};
struct FbMap
{
    uint32_t fbId = 0; Surf s;
    std::vector<uint8_t> vis, right;   // canvas rows whose left (right) marker this buffer shows
    double visAt = -1;
};

inline bool near(uint32_t px, uint32_t want)
{
    for (int s = 0; s < 24; s += 8) { const int d = (int)(px >> s & 255) - (int)(want >> s & 255); if (d < -6 || d > 6) return false; }
    return true;
}

// The drawing thread starts the first time GPU Vibes goes on and stays (with its GPU context) until the
// plugin closes: going off only pauses it.
class Screen
{
public:
    // GPU Vibes went on (or this instance should draw again). byHand: the user switched it on just now
    // (not a project or a program): only then may a canvas that never shows end in a give-up.
    void start(const Source* src, bool byHand)
    {
        std::lock_guard<std::mutex> lock(mu_);
        if (tag_.load() == 0)
        {
            const int t = claimTag(this);
            if (t == 0) { vlog("give up: every screen tag is taken"); failed_.store(true); return; }
            tag_.store(t);
        }
        owner().store(this);
        paused_.store(false);
        failed_.store(false);
        if (byHand) byHand_.store(true);
        if (running_.load() && done_.load())
        {
            // the thread gave up before it could draw at all: a fresh one tries again
            if (th_.joinable()) th_.join();
            running_.store(false);
        }
        if (running_.load()) return;
        src_ = src;
        quit_.store(false);
        done_.store(false);
        running_.store(true);
        try { th_ = std::thread([this] { run(); done_.store(true); }); }
        catch (...) { running_.store(false); failed_.store(true); }
    }
    void pause()
    {
        std::lock_guard<std::mutex> lock(mu_);
        releaseTag(tag_.exchange(0), this);
        const void* me = this;
        owner().compare_exchange_strong(me, nullptr);
        paused_.store(true);
        failed_.store(false);   // handled (the switch went off): switching on again tries once more
    }
    void stop()
    {
        std::lock_guard<std::mutex> lock(mu_);
        releaseTag(tag_.exchange(0), this);
        const void* me = this;
        owner().compare_exchange_strong(me, nullptr);
        if (!running_.load()) return;
        quit_.store(true);
        if (th_.joinable()) th_.join();
        running_.store(false);
    }
    bool on() const { return running_.load() && !paused_.load(); }
    bool failed() const { return failed_.load(); }
    bool unowned() const { return owner().load() == nullptr; }   // nobody draws (the one that did closed)
    int tag() const { return tag_.load(); }
    ~Screen() { stop(); }

private:
    std::mutex mu_;
    std::thread th_;
    std::atomic<bool> running_{false}, quit_{false}, paused_{true}, failed_{false}, done_{false}, byHand_{false};
    std::atomic<int> tag_{0};
    const Source* src_ = nullptr;
    Drm drm_;
    int fd_ = -1;
    uint32_t crtc_ = 0, lastFb_ = 0;
    int crtcIndex_ = 0;
    FbMap maps_[4]; int nmaps_ = 0;
    bool found_ = false;
    int cx_ = 0, cy_ = 0, cw_ = 0, ch_ = 0, phase_ = 0, turn_ = 0;
    double hiddenSince_ = 0;
    // give-up counts (method 6.11)
    int openFails_ = 0, mapFails_ = 0;
    double handAt_ = 0;            // when GPU Vibes was switched on by hand and the canvas not yet seen
    bool fullSearched_ = false;
    // the page and tag pixels: the last clean reading, and the one taken when two agreed
    int pageRead_ = -1, page_ = 0, tagRead_ = -1, tagSeen_ = -1;
    // the hardware layer
    bool planeTried_ = false, planeOn_ = false, planeNoVblank_ = false, planeFull_ = true;
    int planeFd_ = -1, planeW_ = 0, planeLw_ = 0, planeLh_ = 0;
    uint32_t planeId_ = 0, planeFb_ = 0, planeHandle_ = 0;
    size_t planeLen_ = 0;
    Surf planeS_;
    std::vector<uint32_t> planeSh_;          // what the layer's buffer has (copy path)
    std::vector<uint8_t> rowHidden_;         // canvas rows left see-through (a notice over them)
    static constexpr int kHoleStep = 16;     // canvas pixels between the points looked at for a popup
    Rect hole_;
    double holeAt_ = -1;
    static constexpr int kPlaneTile = 8;
    std::vector<uint8_t> planeTiles_;
    int ptw_ = 0, pth_ = 0;
    int planeShows_ = 0, planeHides_ = 0, planeFails_ = 0, planeShowFails_ = 0;
    static constexpr int kBusyTries = 8, kRetakes = 3;
    static constexpr double kRetakeWindow = 5.0;
    bool planeBusy_ = false, planePending_ = false;
    int planeBusyTries_ = 0, planeRetakes_ = 0;
    double planeRetryAt_ = 0, planeCheckAt_ = 0, planeRetakeFrom_ = 0;
    // zero copy without a flip (the guide's A2): the plane's one buffer, imported as a render target
    bool zc_ = false, zcDrawn_ = false;
    // the drawing
    Gpu gpu_;
    Vibes vibes_;
    Titles titles_;
    bool titlesOk_ = false;
    int look_ = -1, titlePage_ = -1;
    Controls lastCtl_;
    Signals lastSig_;
    double lastDraw_ = 0;
    float audio_[kAudioN];
    int stillFrames_ = 0;
    bool still_ = false;
    // statistics (the log)
    int frames_ = 0, blits_ = 0, flips_ = 0;
    long pixels_ = 0;
    double blitCpu_ = 0, drawCpu_ = 0, crtcMax_ = 0;

    static double now() { timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec + t.tv_nsec * 1e-9; }
    static double cpu() { timespec t; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t); return (double)t.tv_sec + t.tv_nsec * 1e-9; }
    static bool fileThere(const char* name)
    {
        const std::string& d = mpc::pluginFolder();
        return !d.empty() && access((d + "/" + name).c_str(), F_OK) == 0;
    }

    void planeMark(const Rect& r0)
    {
        const Rect r = r0.clip(cw_, ch_);
        if (r.empty() || planeTiles_.empty()) return;
        for (int ty = r.y0 / kPlaneTile; ty <= (r.y1 - 1) / kPlaneTile; ++ty)
            std::memset(&planeTiles_[(size_t)ty * ptw_ + r.x0 / kPlaneTile], 1, (size_t)((r.x1 - 1) / kPlaneTile - r.x0 / kPlaneTile + 1));
        planePending_ = true;
    }
    void unmapAll() { for (int i = 0; i < nmaps_; ++i) munmap(maps_[i].s.base, maps_[i].s.len); nmaps_ = 0; }
    void closeDisplay()
    {
        planeShutdown(); unmapAll();
        if (fd_ >= 0) close(fd_);
        fd_ = -1; found_ = false;
        planeTried_ = planeOn_ = false;
        planeShowFails_ = 0;
        planeBusy_ = false; planeBusyTries_ = 0; planeRetryAt_ = 0; planeRetakes_ = 0;
    }
    void giveUp(const char* why)
    {
        vlog("give up: %s: back to the film strips", why);
        closeDisplay();
        failed_.store(true);
    }

    // ---- the hardware layer -------------------------------------------------------------------------
    // MPC's display handle (the one that may change planes) and the first overlay plane on its CRTC that
    // takes plain ARGB buffers, with a buffer the canvas's size (turned like the screen).
    bool planeSetup(const Surf& front)
    {
        if (!drm_.loadPlanes()) { vlog("layer: libdrm's plane functions not found"); return false; }
        std::vector<int> cards;
        if (DIR* d = opendir("/proc/self/fd"))
        {
            const int own = dirfd(d);
            while (dirent* e = readdir(d))
            {
                if (e->d_name[0] < '0' || e->d_name[0] > '9') continue;
                const int fd = std::atoi(e->d_name);
                if (fd == own || fd == fd_ || fd < 3) continue;
                char path[64], link[256];
                std::snprintf(path, sizeof path, "/proc/self/fd/%d", fd);
                const ssize_t n = readlink(path, link, sizeof link - 1);
                if (n <= 0) continue;
                link[n] = 0;
                if (std::strncmp(link, "/dev/dri/card", 13) == 0) cards.push_back(fd);
            }
            closedir(d);
        }
        if (cards.empty()) { vlog("layer: MPC has no display handle open in this process"); return false; }
        planeBusy_ = false;
        // The planes as our own handle lists them (their ids and state are the device's): the first that
        // fits, in the kernel's order, is the one every plugin that draws this way takes. If it still shows
        // a picture (another plugin's, whose page just went), wait for it (kBusyTries x 0.25 s); only on the
        // last try take a later free one.
        drm_.setClientCap(fd_, 2 /* DRM_CLIENT_CAP_UNIVERSAL_PLANES */, 1);
        drm::PlaneRes* pr = drm_.getPlaneRes(fd_);
        if (!pr) { vlog("layer: no plane list"); return false; }
        uint32_t best = 0, first = 0, laterFree = 0;
        const bool lastTry = planeBusyTries_ >= kBusyTries - 1;
        bool firstBusy = false;
        for (uint32_t i = 0; i < pr->count_planes; ++i)
        {
            drm::ModePlane* pl = drm_.getPlane(fd_, pr->planes[i]);
            if (!pl) continue;
            int type = -1;   // 0 overlay, 1 primary, 2 cursor
            int linear = -1; // takes a plain ARGB buffer (IN_FORMATS); -1 unknown: taken as yes
            if (drm::ObjProps* op = drm_.objProps(fd_, pl->plane_id, 0xeeeeeeeeu /* DRM_MODE_OBJECT_PLANE */))
            {
                for (uint32_t k = 0; k < op->count_props; ++k)
                    if (drm::PropRes* pp = drm_.getProperty(fd_, op->props[k]))
                    {
                        if (std::strcmp(pp->name, "type") == 0) type = (int)op->prop_values[k];
                        if (std::strcmp(pp->name, "IN_FORMATS") == 0 && drm_.getBlob && drm_.freeBlob)
                            if (drm::PropBlob* bl = drm_.getBlob(fd_, (uint32_t)op->prop_values[k]))
                            {
                                linear = drm::takesLinear(bl->data, bl->length, 0x34325241u);
                                drm_.freeBlob(bl);
                            }
                        drm_.freeProperty(pp);
                    }
                drm_.freeObjProps(op);
            }
            bool argb = false;
            for (uint32_t k = 0; k < pl->count_formats; ++k) argb |= pl->formats[k] == 0x34325241u;   // AR24
            if (linear == 0) argb = false;
            vlog("layer: plane %u: %s, crtcs 0x%x, in use by crtc %u fb %u, %u formats%s%s", pl->plane_id,
                 type == 0 ? "overlay" : type == 1 ? "primary" : type == 2 ? "cursor" : "?", pl->possible_crtcs, pl->crtc_id,
                 pl->fb_id, pl->count_formats, argb ? ", ARGB" : "", linear == 1 ? " (plain buffers)" : linear == 0 ? " (compressed only)" : "");
            const bool fits = type == 0 && argb && (pl->possible_crtcs & (1u << crtcIndex_));
            if (fits && !first) { first = pl->plane_id; if (!pl->fb_id) best = first; else firstBusy = true; }
            else if (fits && !pl->fb_id && !laterFree) laterFree = pl->plane_id;
            drm_.freePlane(pl);
        }
        drm_.freePlaneRes(pr);
        if (firstBusy && !lastTry) { vlog("layer: plane %u is in use: waiting for it", first); planeBusy_ = true; return false; }
        if (firstBusy && !laterFree) { planeBusy_ = true; return false; }
        if (firstBusy) { vlog("layer: plane %u stayed in use: taking plane %u", first, laterFree); best = laterFree; }
        if (!best) { vlog("layer: no overlay plane with plain ARGB on crtc %u", crtc_); return false; }
        if (drm::ModePlane* pl = drm_.getPlane(fd_, best))
        {
            const bool taken = pl->fb_id != 0;
            drm_.freePlane(pl);
            if (taken) { vlog("layer: plane %u was just taken: waiting for it", best); planeBusy_ = true; return false; }
        }
        for (int fd : cards)
        {
            // only the display's master may set planes: switching off our own unused plane tells
            if (drm_.setPlane(fd, best, crtc_, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0) != 0)
            {
                vlog("layer: fd %d can't set plane %u (%s): not MPC's master handle", fd, best, std::strerror(errno));
                continue;
            }
            const uint32_t bw = (uint32_t)(front.turn ? ch_ : cw_), bh = (uint32_t)(front.turn ? cw_ : ch_);
            drm::CreateDumb cd{}; cd.width = bw; cd.height = bh; cd.bpp = 32;
            if (ioctl(fd, VV_IOCTL_CREATE_DUMB, &cd) != 0) { vlog("layer: CREATE_DUMB %ux%u: %s", bw, bh, std::strerror(errno)); return false; }
            const uint32_t handles[4] = {cd.handle, 0, 0, 0}, pitches[4] = {cd.pitch, 0, 0, 0}, offsets[4] = {0, 0, 0, 0};
            uint32_t fb = 0;
            if (drm_.addFB2(fd, bw, bh, 0x34325241u, handles, pitches, offsets, &fb, 0) != 0)
            {
                vlog("layer: ADDFB2: %s", std::strerror(errno));
                drm::DestroyDumb dd{cd.handle}; ioctl(fd, VV_IOCTL_DESTROY_DUMB, &dd);
                return false;
            }
            drm::MapDumb md{cd.handle, 0, 0};
            void* map = MAP_FAILED;
            if (ioctl(fd, VV_IOCTL_MAP_DUMB, &md) == 0) map = mmap(nullptr, (size_t)cd.size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, (off_t)md.offset);
            if (map == MAP_FAILED)
            {
                vlog("layer: can't map the buffer: %s", std::strerror(errno));
                drm_.rmFB(fd, fb);
                drm::DestroyDumb dd{cd.handle}; ioctl(fd, VV_IOCTL_DESTROY_DUMB, &dd);
                return false;
            }
            std::memset(map, 0, (size_t)cd.size);
            planeFd_ = fd; planeId_ = best; planeFb_ = fb; planeHandle_ = cd.handle; planeLen_ = (size_t)cd.size;
            planeS_ = Surf(); planeS_.base = (uint8_t*)map; planeS_.len = planeLen_; planeS_.pitch = cd.pitch;
            planeS_.turn = front.turn; planeS_.lw = cw_; planeS_.lh = ch_;
            planeLw_ = front.lw; planeLh_ = front.lh;
            planeSh_.assign((size_t)cw_ * ch_, 0);
            rowHidden_.assign((size_t)ch_, 0);
            ptw_ = (cw_ + kPlaneTile - 1) / kPlaneTile; pth_ = (ch_ + kPlaneTile - 1) / kPlaneTile;
            planeTiles_.assign((size_t)ptw_ * pth_, 0);
            planeFull_ = true; planeW_ = 0; planePending_ = false;
            vlog("layer: plane %u on crtc %u through MPC's handle %d, buffer %ux%u pitch %u (fb %u)", best, crtc_, fd, bw, bh, cd.pitch, fb);
            zeroCopySetup(bw, bh, cd.pitch);
            return true;
        }
        return false;
    }

    // No-flip zero copy: the plane's buffer handed to the GPU as a dma-buf. On any failure, the copy path.
    void zeroCopySetup(uint32_t bw, uint32_t bh, uint32_t pitch)
    {
        zc_ = false;
        if (fileThere("vhs_vibes_gpu_zc.off")) { vlog("layer: zero copy off (vhs_vibes_gpu_zc.off): copying"); return; }
        int fd0 = -1;
        drm::PrimeHandle ph{planeHandle_, 02000000u /* O_CLOEXEC */ | 2u /* O_RDWR */, -1};
        if (ioctl(planeFd_, VV_IOCTL_PRIME_HANDLE_TO_FD, &ph) == 0) fd0 = ph.fd;
        std::string why;
        const bool ok = fd0 >= 0 && gpu_.outInit(fd0, (int)bw, (int)bh, (int)pitch, planeS_.turn, why);
        if (fd0 >= 0) close(fd0);   // (the EGL image keeps its own reference)
        if (!ok) { vlog("layer: zero copy: %s: copying", fd0 < 0 ? "no dma-buf export" : why.c_str()); return; }
        zc_ = true;
        vlog("layer: zero copy (no flip): the GPU copies its picture into the plane's buffer after each vertical blank");
    }

    // whether the plane shows our picture (the hardware's word; if it can't be read, as if it did)
    bool planeShowsOurs()
    {
        drm::ModePlane* pl = drm_.getPlane(planeFd_, planeId_);
        if (!pl) return true;
        const bool ours = pl->fb_id == planeFb_;
        drm_.freePlane(pl);
        return ours;
    }

    // shows the layer over the canvas (w = how much of its width: less under the Q-Link panel) or hides it (0)
    void planeSet(int w, bool force = false)
    {
        if (planeFd_ < 0 || (w == planeW_ && !force)) return;
        // hidden only if it is still ours: another plugin's page may have the plane by now
        if (w <= 0 && !planeShowsOurs()) { planeW_ = 0; ++planeHides_; return; }
        int r;
        if (w <= 0) r = drm_.setPlane(planeFd_, planeId_, crtc_, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
        else if (planeS_.turn == 1)   // rotation 270
            r = drm_.setPlane(planeFd_, planeId_, crtc_, planeFb_, 0, cy_, planeLw_ - cx_ - w, (uint32_t)ch_, (uint32_t)w,
                              0, (uint32_t)(cw_ - w) << 16, (uint32_t)ch_ << 16, (uint32_t)w << 16);
        else if (planeS_.turn == 2)   // rotation 90
            r = drm_.setPlane(planeFd_, planeId_, crtc_, planeFb_, 0, planeLh_ - cy_ - ch_, cx_, (uint32_t)ch_, (uint32_t)w,
                              0, 0, (uint32_t)ch_ << 16, (uint32_t)w << 16);
        else
            r = drm_.setPlane(planeFd_, planeId_, crtc_, planeFb_, 0, cx_, cy_, (uint32_t)w, (uint32_t)ch_,
                              0, 0, (uint32_t)w << 16, (uint32_t)ch_ << 16);
        if (r != 0)
        {
            if (++planeFails_ <= 5) vlog("layer: SETPLANE %d: %s", w, std::strerror(errno));
            if (w > 0) ++planeShowFails_;
            return;
        }
        if (w > 0) planeShowFails_ = 0;
        if (!force) { if (w == 0) ++planeHides_; else ++planeShows_; }
        planeW_ = w;
    }

    // waits for the next vertical blank on our own handle (the struct filled in again for every call)
    void waitVblank()
    {
        if (planeNoVblank_ || planeW_ <= 0) return;
        for (int tries = 0; tries < 3; ++tries)
        {
            drm::VBlank v{};
            v.request.type = 1u /* _DRM_VBLANK_RELATIVE */ | (((uint32_t)crtcIndex_ << 1) & 0x3eu);
            v.request.sequence = 1;
            if (ioctl(fd_, VV_IOCTL_WAIT_VBLANK, &v) == 0) return;
            if (errno == EINTR) continue;
            planeNoVblank_ = true;
            vlog("layer: WAIT_VBLANK: %s (copying without it)", std::strerror(errno));
            return;
        }
    }

    // The copy path: the picture into the layer's buffer as premultiplied ARGB (alpha = the brightest
    // channel), only the pixels that changed, right after the vertical blank. Rows a notice covers and a
    // popup's rectangle stay see-through.
    void planeBlit()
    {
        const double t0 = cpu();
        waitVblank();
        const std::vector<uint32_t>& pic = gpu_.pic;
        if (planeFull_) planeMark(Rect{0, 0, cw_, ch_});
        for (int ty = 0; ty < pth_; ++ty)
        {
            uint8_t* row = &planeTiles_[(size_t)ty * ptw_];
            for (int tx = 0; tx < ptw_;)
            {
                if (!row[tx]) { ++tx; continue; }
                int te = tx;
                while (te < ptw_ && row[te]) row[te++] = 0;
                const Rect r = Rect{tx * kPlaneTile, ty * kPlaneTile, te * kPlaneTile, (ty + 1) * kPlaneTile}.clip(cw_, ch_);
                tx = te;
                for (int y = r.y0; y < r.y1; ++y)
                {
                    const uint32_t* src = &pic[(size_t)y * cw_];
                    uint32_t* sh = &planeSh_[(size_t)y * cw_];
                    const bool hidden = rowHidden_[(size_t)y] != 0;
                    const bool holeRow = !hole_.empty() && y >= hole_.y0 && y < hole_.y1;
                    for (int x = r.x0; x < r.x1; ++x)
                    {
                        const uint32_t v = src[x] & 0xFFFFFF;
                        const uint32_t a = std::max(std::max(v >> 16, (v >> 8) & 255u), v & 255u);
                        const bool off = hidden || (holeRow && x >= hole_.x0 && x < hole_.x1);
                        const uint32_t want = off ? 0u : (a << 24 | v);
                        if (want == sh[x] && !planeFull_) continue;
                        *planeS_.at(x, y) = want;
                        sh[x] = want;
                        ++pixels_;
                    }
                }
            }
        }
        planeFull_ = false; planePending_ = false; ++blits_;
        blitCpu_ += cpu() - t0;
    }

    // Zero copy: right after the vertical blank the GPU copies the staged picture into the buffer on
    // screen (no display commit). Before the plane is first shown, it waits for the copy to land.
    void zeroCopyBlit()
    {
        zcDrawn_ = false;
        waitVblank();
        const double c0 = cpu();
        gpu_.copyStage(planeW_ == 0);
        blitCpu_ += cpu() - c0;
        ++blits_;
    }

    void planeShutdown()
    {
        if (planeFd_ >= 0)
        {
            if (planeShowsOurs()) drm_.setPlane(planeFd_, planeId_, crtc_, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
            if (zc_) gpu_.outShutdown();   // the GPU lets go of the buffer first
            if (planeS_.base) munmap(planeS_.base, planeLen_);
            if (planeFb_) drm_.rmFB(planeFd_, planeFb_);
            if (planeHandle_) { drm::DestroyDumb dd{planeHandle_}; ioctl(planeFd_, VV_IOCTL_DESTROY_DUMB, &dd); }
            vlog("layer: plane %u off, buffer freed", planeId_);
        }
        zc_ = false; zcDrawn_ = false;
        planeFd_ = -1; planeId_ = planeFb_ = planeHandle_ = 0; planeS_ = Surf(); planeW_ = 0;   // (MPC's fd: never closed)
        planeOn_ = false; planeTried_ = false; planeFull_ = true;
    }

    bool openDisplay()
    {
        if (!drm_.load()) { vlog("display: libdrm functions not found"); return false; }
        for (int i = 0; i < 4; ++i)
        {
            char p[32]; std::snprintf(p, sizeof p, "/dev/dri/card%d", i);
            const int fd = open(p, O_RDWR | O_CLOEXEC);
            if (fd < 0) continue;
            ioctl(fd, VV_IOCTL_DROP_MASTER, 0);     // never master: MPC owns the display
            drm::ModeRes* r = drm_.getResources(fd);
            if (r)
            {
                for (int k = 0; k < r->count_crtcs; ++k)
                {
                    drm::ModeCrtc* c = drm_.getCrtc(fd, r->crtcs[k]);
                    if (c && c->buffer_id && c->mode_valid)
                    {
                        fd_ = fd; crtc_ = c->crtc_id; crtcIndex_ = k;
                        vlog("display: %s crtc %u fb %u %ux%u", p, c->crtc_id, c->buffer_id, c->width, c->height);
                        drm_.freeCrtc(c); drm_.freeResources(r);
                        return true;
                    }
                    if (c) drm_.freeCrtc(c);
                }
                drm_.freeResources(r);
            }
            close(fd);
        }
        vlog("display: none lit");
        return false;
    }

    FbMap* mapFb(uint32_t id)
    {
        for (int i = 0; i < nmaps_; ++i) if (maps_[i].fbId == id) return &maps_[i];
        drm::ModeFB2* f = drm_.getFB2(fd_, id);
        if (!f) { vlog("display: GETFB2 %u failed", id); return nullptr; }
        const uint32_t w = f->width, h = f->height, pitch = f->pitches[0], fmt = f->pixel_format, hd = f->handles[0];
        for (int i = 1; i < 4; ++i) if (f->handles[i] && f->handles[i] != hd) { drm::GemClose g{f->handles[i], 0}; ioctl(fd_, VV_IOCTL_GEM_CLOSE, &g); }
        drm_.freeFB2(f);
        if (!hd) { vlog("display: fb %u has no handle", id); return nullptr; }
        const bool ok = (fmt == 0x34325258u /*XR24*/ || fmt == 0x34325241u /*AR24*/) && pitch >= w * 4;
        drm::MapDumb md{hd, 0, 0};
        void* p = MAP_FAILED;
        const size_t len = (size_t)pitch * h;
        // read only: MPC's buffers are never written
        if (ok && ioctl(fd_, VV_IOCTL_MAP_DUMB, &md) == 0) p = mmap(nullptr, len, PROT_READ, MAP_SHARED, fd_, (off_t)md.offset);
        drm::GemClose g{hd, 0}; ioctl(fd_, VV_IOCTL_GEM_CLOSE, &g);
        if (!ok || p == MAP_FAILED) { vlog("display: can't map fb %u (format %08x pitch %u)", id, fmt, pitch); return nullptr; }
        if (nmaps_ == 4) { munmap(maps_[0].s.base, maps_[0].s.len); for (int i = 0; i < 3; ++i) maps_[i] = std::move(maps_[i + 1]); nmaps_ = 3; }
        FbMap& m = maps_[nmaps_++];
        m = FbMap(); m.fbId = id; m.s.base = (uint8_t*)p; m.s.len = len; m.s.pitch = pitch;
        m.s.turn = h > w ? (turn_ ? turn_ : 1) : 0; m.s.lw = (int)(h > w ? h : w); m.s.lh = (int)(h > w ? w : h);
        vlog("display: mapped fb %u %ux%u pitch %u%s", id, w, h, pitch, h > w ? " (portrait: turned)" : "");
        return &m;
    }

    // the longest alternating a/b run (either start) in col[0..n): start, length, whether it starts on a
    static int markerRun(const uint32_t* col, int n, uint32_t a, uint32_t b, int& start, int& startsA)
    {
        int best = 0, len = 0, st = 0; bool expA = true, firstA = true;
        for (int y = 0; y < n; ++y)
        {
            const uint32_t p = col[y] & 0xFFFFFF;
            if (len && near(p, expA ? a : b)) { ++len; expA = !expA; }
            else if (near(p, a) && !near(p, b)) { len = 1; st = y; firstA = true; expA = false; }
            else if (near(p, b) && !near(p, a)) { len = 1; st = y; firstA = false; expA = true; }
            else len = 0;
            if (len > best) { best = len; start = st; startsA = firstA; }
        }
        return best;
    }
    int runAt(const Surf& s, int x, uint32_t a, uint32_t b, int& st, int& sa)
    {
        std::vector<uint32_t> col((size_t)s.lh);
        for (int y = 0; y < s.lh; ++y) col[(size_t)y] = *s.at(x, y);
        return markerRun(col.data(), s.lh, a, b, st, sa);
    }

    // The canvas where the skin puts it: its whole left marker column (the Q-Link panel may cover the
    // right one). A portrait buffer is tried turned both ways (270, then 90) and the turn that finds it kept.
    bool findCanvas(FbMap& m)
    {
        const int turns[2] = {1, 2};
        for (int k = 0; k < (m.s.turn ? 2 : 1); ++k)
        {
            Surf s = m.s;
            if (s.turn) s.turn = turns[k];
            if (kCanvasX - 1 < 0 || kCanvasX + kW >= s.lw) return false;
            int st = 0, sa = 1;
            if (runAt(s, kCanvasX - 1, kMarkLA, kMarkLB, st, sa) != kH) continue;
            phase_ = sa; cx_ = kCanvasX; cw_ = kW; cy_ = st; ch_ = kH;
            if (s.turn != m.s.turn)
            {
                // every mapping turned the same way from now on
                turn_ = s.turn;
                for (int i = 0; i < nmaps_; ++i) if (maps_[i].s.turn) maps_[i].s.turn = turn_;
            }
            else if (s.turn) turn_ = s.turn;
            return true;
        }
        return false;
    }
    // The one full search, when the canvas never shows where it should: every column, both turns. Found
    // elsewhere, the skin and this code disagree (another model's screen?): logged, then a give-up.
    void fullSearch(const Surf& s0)
    {
        for (int k = 0; k < (s0.turn ? 2 : 1); ++k)
        {
            Surf s = s0;
            if (s.turn) s.turn = k == 0 ? 1 : 2;
            for (int x = 0; x < s.lw; ++x)
            {
                int st = 0, sa = 1;
                if (runAt(s, x, kMarkLA, kMarkLB, st, sa) >= 64)
                {
                    vlog("canvas: markers at landscape x %d, rows %d.. (turn %d), not at %d,%d where the skin puts them", x + 1, st, s.turn, kCanvasX, kCanvasY);
                    return;
                }
            }
        }
        vlog("canvas: no markers anywhere on the screen");
    }

    // which canvas rows this buffer shows (left and right markers), and the page and tag pixels
    int visible(FbMap& m, double t)
    {
        const Surf& s = m.s;
        m.vis.assign((size_t)ch_, 0);
        m.right.assign((size_t)ch_, 0);
        m.visAt = t;
        int cnt = 0;
        for (int i = 0; i < ch_; ++i)
        {
            const bool a = ((i & 1) == 0) == (phase_ != 0);
            const bool v = near(*s.at(cx_ - 1, cy_ + i) & 0xFFFFFF, a ? kMarkLA : kMarkLB);
            m.vis[(size_t)i] = v;
            m.right[(size_t)i] = near(*s.at(cx_ + cw_, cy_ + i) & 0xFFFFFF, a ? kMarkRA : kMarkRB);
            cnt += v;
        }
        // two readings that agree make a page or a tag; an unclean one keeps the last
        const int p = m.vis[0] ? pixelCode(*s.at(cx_ + 1, cy_) & 0xFFFFFF) : -1;
        if (p >= 0) { if (p == pageRead_) page_ = p; pageRead_ = p; }
        const int g = m.vis[0] ? pixelCode(*s.at(cx_ + 2, cy_) & 0xFFFFFF) : -1;
        if (g >= 0) { if (g == tagRead_) tagSeen_ = g; tagRead_ = g; }
        return cnt;
    }

    // what the MPC has lit inside the canvas (a popup), on a grid of every 16th pixel starting 8 in (the
    // page and tag pixels are never sampled): the rectangle around it, a step wider on each side; empty if
    // nothing is (a lone point is not a popup). Only rows that show and columns left of the crop.
    Rect coverOf(const FbMap& m, int visW) const
    {
        Rect r{cw_, ch_, 0, 0};
        int hits = 0;
        for (int y = kHoleStep / 2; y < ch_; y += kHoleStep)
        {
            if (!m.vis[(size_t)y]) continue;
            for (int x = kHoleStep / 2; x < visW; x += kHoleStep)
            {
                const uint32_t v = *m.s.at(cx_ + x, cy_ + y);
                if ((v >> 16 & 255) <= 8 && (v >> 8 & 255) <= 8 && (v & 255) <= 8) continue;
                r.x0 = std::min(r.x0, x); r.y0 = std::min(r.y0, y); r.x1 = std::max(r.x1, x + 1); r.y1 = std::max(r.y1, y + 1);
                ++hits;
            }
        }
        if (hits < 2) return Rect{};
        return Rect{r.x0 - kHoleStep, r.y0 - kHoleStep, r.x1 + kHoleStep, r.y1 + kHoleStep}.clip(cw_, ch_);
    }
    static bool sameRect(const Rect& a, const Rect& b)
    {
        if (a.empty() || b.empty()) return a.empty() == b.empty();
        return a.x0 == b.x0 && a.y0 == b.y0 && a.x1 == b.x1 && a.y1 == b.y1;
    }

    void adopt()
    {
        hole_ = Rect{}; holeAt_ = -1;
        for (int i = 0; i < nmaps_; ++i) { maps_[i].vis.clear(); maps_[i].visAt = -1; }
        found_ = true; planeFull_ = true; stillFrames_ = 0;
        pageRead_ = tagRead_ = -1; tagSeen_ = -1;
        if (!everFound().exchange(true)) vlog("canvas: at %d,%d size %dx%d (marker phase %d, turn %d)", cx_, cy_, cw_, ch_, phase_, turn_);
        handAt_ = 0;
        gpu_.restart();
    }

    static bool sameCtl(const Controls& a, const Controls& b) { return std::memcmp(&a, &b, sizeof a) == 0; }
    // something new to draw since the picture stood still
    bool wakes(const Controls& V, const Signals& G) const
    {
        if (!sameCtl(V, lastCtl_)) return true;
        if (!V.anim) return false;
        return G.env > 0.002f || G.hissPct >= 1.0f || G.head >= 0.04f || G.spin > 0.01f || G.spinOn
               || G.drops != lastSig_.drops || G.lost != lastSig_.lost || (G.lost & 1u) || std::fabs(G.agcGain - lastSig_.agcGain) > 1e-3f
               || std::fabs(G.edgeGain - lastSig_.edgeGain) > 1e-3f;
    }

    // the settings and signals into the picture: passes 1-3, then (zero copy) the output pass into the
    // stage, or (copy path) the changed tiles read back
    void drawFrame(double t, const Controls& V, const Signals& G)
    {
        const double t0 = cpu();
        const int look = std::max(0, std::min(kLooks - 1, V.look));
        if (look != look_)
        {
            std::string why;
            if (!gpu_.useLook(look, why)) { giveUp(("the scene would not build: " + why).c_str()); return; }
            if (look_ >= 0) vlog("look: %d", look);
            look_ = look;
        }
        const int page = std::max(1, std::min(kPages, page_)) - 1;
        if (titlesOk_ && page != titlePage_) { gpu_.setTitle(titles_.page[page].empty() ? nullptr : titles_.page[page].data()); titlePage_ = page; }
        const double dt = lastDraw_ > 0 ? std::min(0.25, t - lastDraw_) : 1.0 / kFps;
        lastDraw_ = t;
        const bool sound = src_->audio(audio_, kAudioN);
        vibes_.step(V, G, sound ? audio_ : nullptr, dt);
        SceneU U; TapeU T;
        vibes_.uniforms(V, U, T);
        if (!titlesOk_) U.titleOn = 0;
        gpu_.compose(look, U, T);
        if (zc_)
        {
            gpu_.stage(rowHidden_.size() == (size_t)ch_ ? rowHidden_.data() : nullptr, hole_);
            zcDrawn_ = true;
        }
        else
        {
            gpu_.frameRead();
            if (planeTiles_.size() == gpu_.dirtyTiles.size())
                for (size_t i = 0; i < planeTiles_.size(); ++i) { planeTiles_[i] |= gpu_.dirtyTiles[i]; planePending_ |= gpu_.dirtyTiles[i] != 0; }
            else planeFull_ = true;
        }
        lastCtl_ = V; lastSig_ = G;
        ++frames_;
        drawCpu_ += cpu() - t0;
    }

    void run()
    {
        pthread_setname_np(pthread_self(), "vv-gpu");
        {
            // normal priority, whatever the thread that started this one had (never realtime)
            sched_param sp{}; sp.sched_priority = 0;
            pthread_setschedparam(pthread_self(), SCHED_OTHER, &sp);
        }
        vlog("thread: up");
        if (fileThere("vhs_vibes_gpu.off")) { vlog("give up: vhs_vibes_gpu.off: back to the film strips"); failed_.store(true); return; }
        {
            std::string why;
            const double t0 = cpu();
            if (!gpu_.init(std::getenv("VV_GPU_SOFTWARE_GL") != nullptr, why))
            {
                vlog("give up: no GPU (%s): back to the film strips", why.c_str());
                gpu_.shutdown();
                failed_.store(true);
                return;
            }
            vlog("gpu: %s; programs and targets in %.1f ms%s%s", gpu_.renderer.c_str(), (cpu() - t0) * 1e3,
                 gpu_.tiles ? "" : "; no changed tiles: each frame read back whole: ", gpu_.tiles ? "" : gpu_.tilesWhy.c_str());
            std::string tw;
            titlesOk_ = titles_.load(mpc::contentPath("gpu_titles.bin"), tw);
            if (!titlesOk_) vlog("titles: %s: drawing no page words", tw.c_str());
        }
        double nextFrame = 0, lastScan = -1, statAt = now(), statCpu = cpu();
        while (!quit_.load())
        {
            usleep(found_ ? 4000 : 50000);   // 4 ms while the canvas shows, 50 ms otherwise
            const double t = now();
            if (failed_.load() || paused_.load()) { planeSet(0); found_ = false; lastDraw_ = 0; handAt_ = 0; byHand_.store(false); continue; }
            if (byHand_.exchange(false) && !everFound().load()) { handAt_ = t; fullSearched_ = false; }
            if (owner().load() != this) { planeSet(0); found_ = false; lastDraw_ = 0; continue; }
            if (fd_ < 0)
            {
                if (t - lastScan < 2.0) continue;
                lastScan = t;
                if (!openDisplay()) { if (++openFails_ >= 5) giveUp("the display would not open"); continue; }
                openFails_ = 0;
            }
            const double tc = now();
            drm::ModeCrtc* c = drm_.getCrtc(fd_, crtc_);   // waits while MPC's commit is in the kernel
            crtcMax_ = std::max(crtcMax_, now() - tc);
            if (!c || !c->buffer_id) { if (c) drm_.freeCrtc(c); vlog("display: went away"); closeDisplay(); continue; }
            const uint32_t fb = c->buffer_id;
            drm_.freeCrtc(c);
            const bool flipped = fb != lastFb_;
            if (flipped) { ++flips_; lastFb_ = fb; }
            FbMap* m = mapFb(fb);
            if (!m) { if (++mapFails_ >= 20) giveUp("MPC's screen could not be read"); continue; }
            mapFails_ = 0;
            if (!found_)
            {
                if (t - lastScan < 0.5) continue;
                lastScan = t;
                if (findCanvas(*m)) { adopt(); continue; }
                // Switched on by hand and never seen in this process: after about 3 s and one full search,
                // give up (another model's screen, or a firmware that draws the skin elsewhere).
                if (handAt_ > 0 && t - handAt_ > 3.0)
                {
                    if (!fullSearched_) { fullSearched_ = true; fullSearch(m->s); }
                    else giveUp("the canvas was never found");
                }
                continue;
            }
            if (!planeTried_)
            {
                if (t < planeRetryAt_) continue;
                if (fileThere("vhs_vibes_gpu.off")) { giveUp("vhs_vibes_gpu.off"); continue; }
                planeOn_ = planeSetup(m->s);
                if (!planeOn_ && planeBusy_ && ++planeBusyTries_ < kBusyTries) { planeRetryAt_ = t + 0.25; continue; }
                if (!planeOn_ && planeBusy_) vlog("layer: the overlay plane stayed in use");
                planeTried_ = true;
            }
            if (!planeOn_) { giveUp("no hardware layer"); continue; }
            if (planeShowFails_ >= 3) { giveUp("the display refuses to show the layer"); continue; }
            // another plugin's picture on our plane: the hardware's word, five times a second while we show;
            // the markers are then read again at once (never decided from a reading up to 0.1 s old)
            bool lost = false;
            if (planeW_ > 0 && t >= planeCheckAt_) { planeCheckAt_ = t + 0.2; lost = !planeShowsOurs(); }
            const bool look = lost || flipped || t - m->visAt >= 0.1 || m->vis.size() != (size_t)ch_;
            if (look) visible(*m, t);
            int rows = 0, rightMissing = 0;
            for (int y = 0; y < ch_; ++y) { rows += m->vis[(size_t)y]; rightMissing += m->vis[(size_t)y] && !m->right[(size_t)y]; }
            bool show = rows >= ch_ / 2;
            // whose page: the tag on the screen. Another instance's (one that draws too): hand the screen
            // over to it, hidden first, so the new owner never shows before we hide. One without a tag, or
            // a tag no instance holds: never draw over it.
            const int mine = tag_.load();
            if (show && tagSeen_ >= 0 && tagSeen_ != mine)
            {
                const void* other = tagSeen_ > 0 ? tags()[tagSeen_].load() : nullptr;
                if (other && other != this)
                {
                    planeSet(0);
                    const void* me = this;
                    if (owner().compare_exchange_strong(me, other) && tags()[tagSeen_].load() != other)
                    {
                        const void* gone = other;   // it closed meanwhile: don't leave the screen to it
                        owner().compare_exchange_strong(gone, nullptr);
                    }
                    vlog("screen: tag %d is up: handed over", tagSeen_);
                    found_ = false;
                    continue;
                }
                show = false;
            }
            if (tagSeen_ < 0) show = false;   // no clean reading yet
            // the Q-Link panel over the right part: cut at its edge
            const int want = !show ? 0 : rightMissing > ch_ / 2 ? std::max(0, std::min(cw_, kQlinkX - cx_)) : cw_;
            bool restage = false;
            if (show && look)
                for (int y = 0; y < ch_; ++y)
                {
                    const uint8_t h = m->vis[(size_t)y] ? 0 : 1;
                    if (h != rowHidden_[(size_t)y]) { rowHidden_[(size_t)y] = h; planeMark(Rect{0, y, cw_, y + 1}); restage = true; }
                }
            // a popup inside the canvas: looked for at each MPC flip and five times a second
            if (show && (flipped || t - holeAt_ >= 0.2))
            {
                holeAt_ = t;
                const Rect h = coverOf(*m, want);
                if (!sameRect(h, hole_))
                {
                    if (h.empty()) vlog("popup: gone");
                    else vlog("popup: canvas %d,%d to %d,%d left see-through", h.x0, h.y0, h.x1, h.y1);
                    planeMark(hole_.unite(h));
                    hole_ = h;
                    restage = true;
                }
            }
            // with zero copy, a change of what is see-through redoes only the output pass from the last picture
            if (restage && zc_ && gpu_.staged())
            {
                gpu_.stage(rowHidden_.data(), hole_);
                zcDrawn_ = true;
            }
            if (lost)
            {
                planeW_ = 0;
                if (show)
                {
                    if (t - planeRetakeFrom_ > kRetakeWindow) { planeRetakeFrom_ = t; planeRetakes_ = 0; }
                    if (++planeRetakes_ > kRetakes) { giveUp("something else keeps showing on the hardware layer"); continue; }
                    vlog("layer: plane %u showed another picture: shown again", planeId_);
                }
                else vlog("layer: plane %u handed over to another picture", planeId_);
            }
            if (show)
            {
                Controls V; std::memset(&V, 0, sizeof V);
                Signals G;
                src_->controls(V);
                src_->signals(G);
                if (still_ && wakes(V, G)) stillFrames_ = 0;
                if (page_ - 1 != titlePage_ && titlesOk_) stillFrames_ = 0;   // a new page: its words
                const bool still = stillFrames_ >= kStillFrames;
                if (still != still_) { still_ = still; vlog(still ? "frames: still" : "frames: moving again"); }
                if (!still && t >= nextFrame)
                {
                    const bool quiet = vibes_.quiet();
                    nextFrame = t + 1.0 / (quiet ? kQuietFps : kFps);
                    drawFrame(t, V, G);
                    if (failed_.load()) continue;
                    stillFrames_ = vibes_.resting() ? std::min(stillFrames_ + 1, kStillFrames) : 0;
                }
                if (zc_ && zcDrawn_) zeroCopyBlit();
                else if (!zc_ && (planeFull_ || planePending_)) planeBlit();
            }
            else lastDraw_ = 0;
            planeSet(want);
            // off the screen for a moment (another page or instance): look for the canvas again
            if (show) hiddenSince_ = 0;
            else if (hiddenSince_ == 0) hiddenSince_ = t;
            else if (t - hiddenSince_ > 0.3) { found_ = false; hiddenSince_ = 0; lastScan = t - 0.4; }
            if (t - statAt >= 5.0)
            {
                const double s = t - statAt;
                vlog("stats: %.1f fps, draw %.2f ms, copy %.2f ms (%ld px), thread cpu %.1f %%; plane %u %s%s, shown %d, hidden %d, %.1f flips/s, longest GETCRTC %.1f ms",
                     frames_ / s, frames_ ? drawCpu_ / frames_ * 1e3 : 0.0, blits_ ? blitCpu_ / blits_ * 1e3 : 0.0, blits_ ? pixels_ / blits_ : 0L,
                     (cpu() - statCpu) / s * 100.0, planeId_, planeW_ ? "on" : "off", zc_ ? " (zero copy)" : " (copy)",
                     planeShows_, planeHides_, flips_ / s, crtcMax_ * 1e3);
                frames_ = blits_ = flips_ = 0; pixels_ = 0;
                blitCpu_ = drawCpu_ = crtcMax_ = 0;
                planeShows_ = planeHides_ = 0;
                statAt = t; statCpu = cpu();
            }
        }
        closeDisplay();
        gpu_.shutdown();
        vlog("thread: down");
    }
};

#else

// Not on Linux (the desktop builds): there is no MPC screen. Switching GPU Vibes on fails at once, so the
// plugin turns it off again and the film strips stay.
class Screen
{
public:
    void start(const Source*, bool) { failed_ = true; }
    void pause() { failed_ = false; }
    void stop() {}
    bool on() const { return false; }
    bool failed() const { return failed_; }
    bool unowned() const { return false; }
    int tag() const { return 0; }

private:
    bool failed_ = false;
};

#endif

} // namespace gv
