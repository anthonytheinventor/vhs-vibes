// vv_gpu.h - GPU Vibes (experimental): draws the page sticker's picture with OpenGL ES 3.
//
// The passes are the approved mockup's (reports/vhs-vibes-gpu-vibes/mockup.html), with its GLSL ES 3.00
// sources unchanged (kVs, kScene, kBloom, kTape, kCopy below are those strings, character for character;
// the scene is compiled with "#define STYLE <look>" in front, as the mockup does):
//   1 scene  332 x 182: sky, sun, floor, the look's own parts, the page words (one program per look,
//            compiled when the look is first chosen)
//   2 glow   83 x 46: the bright parts of the scene, blurred
//   3 tape   332 x 182: the tape's wear over the scene, upright; it alternates between two textures, as
//            the afterglow reads the last finished picture
// and then, on the MPC (not in the mockup, which shows pass 3 as it is):
//   4 output turns the picture like the panel, writes premultiplied ARGB with alpha = the brightest
//            channel (black is see-through), and leaves the rows a notice covers and a popup's rectangle
//            see-through. No-flip zero copy (the skill's method 6.8 A2): into an off-screen stage the
//            size of the plane's buffer; right after the vertical blank,
//   5 copy   (the mockup's COPY) copies the stage into the plane's buffer, imported from its dma-buf.
// Where the driver will not import the plane's buffer, the copy path instead: a final pass writes the
// picture as XRGB into one of two textures in turn, a diff pass marks the 8 x 8 tiles that changed and a
// gather pass packs them, so only those are read back (the method of CHIMERA MPC's GPU Face and French 36).
//
// Nothing is linked: libEGL.so.1 and libGLESv2.so.2 (libgbm.so.1 if there) are opened when the drawing
// thread starts. Mesa's software renderers are refused unless the caller allows them (tests on a PC).
// eglTerminate is never called and the libraries stay loaded: the EGL display belongs to the whole MPC
// process, which other plugins that draw this way share.
// Rows: the scene, glow and tape textures have GL's row 0 at the picture's bottom (as the mockup draws
// them); `pic` and the plane's buffer have row 0 at the top.

#pragma once

#include "vv_vibes.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#if defined(__linux__)
#include <dlfcn.h>
#include <fcntl.h>
#include <time.h>
#include <type_traits>
#include <unistd.h>
#endif

namespace gv {

struct Rect
{
    int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    bool empty() const { return x1 <= x0 || y1 <= y0; }
    Rect unite(const Rect& o) const
    {
        if (empty()) return o;
        if (o.empty()) return *this;
        return Rect{std::min(x0, o.x0), std::min(y0, o.y0), std::max(x1, o.x1), std::max(y1, o.y1)};
    }
    Rect clip(int w, int h) const { return Rect{std::max(0, x0), std::max(0, y0), std::min(w, x1), std::min(h, y1)}; }
};

// ---- the shaders -------------------------------------------------------------------------------------
namespace shd {
// The mockup's sources, unchanged.
static const char* const kVs = R"GLSL(#version 300 es
void main(){ vec2 v = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2)); gl_Position = vec4(v*2.0 - 1.0, 0.0, 1.0); })GLSL";
static const char* const kScene = R"GLSL(
precision highp float;
uniform vec2 uRes;
uniform float uTime, uScroll, uLevel, uBend, uSway, uDrive, uKick, uRing, uExtra, uCx, uStripe, uTitleOn;
uniform vec3 uBands;                 // low, mid, high: 0..1
uniform float uSpec[16];             // spectrum, 0..1
uniform vec3 uSunTop, uSunBot, uSunHot, uHalo;
uniform sampler2D uTitle;
out vec4 o;
const vec3 CYAN = vec3(0.0, 0.941, 1.0);
const vec3 PINK = vec3(1.0, 0.180, 0.592);
const vec3 PURPLE = vec3(0.725, 0.404, 1.0);
const vec3 MINT = vec3(0.02, 1.0, 0.63);

float hash12(vec2 p){ vec3 q = fract(vec3(p.xyx)*0.1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y)*q.z); }
float hash11(float p){ p = fract(p*0.1031); p *= p + 33.33; p *= p + p; return fract(p); }
float spec(float x){ float f = clamp(x, 0.0, 1.0)*15.0; int i = int(f); int j = min(i + 1, 15); return mix(uSpec[i], uSpec[j], f - float(i)); }

// The sun: a disc with a vertical gradient and stripe cuts in its lower part. rgb is premultiplied by a.
vec4 sun(vec2 p, vec2 c, float r){
  vec2 d = p - c;
  float m = clamp(r - length(d) + 0.5, 0.0, 1.0);
  float sy = d.y/r;
  float bright = 0.5 + 0.5*uLevel, l2 = uLevel*uLevel;
  vec3 top = mix(uSunTop*bright, vec3(1.0), min(0.35*l2 + 0.30*uDrive*uLevel, 1.0));
  vec3 bot = mix(uSunBot*bright, uSunHot, 0.25*l2);
  // moving stripes that widen toward the horizon (GPU), or the one fixed cut the film strip has
  float w = max(sy + 0.62, 0.0)*0.62;
  float k = r/7.0;
  float fq = fract(sy*7.0 - uStripe);
  float cutNew = clamp(fq*k, 0.0, 1.0)*clamp((w - fq)*k + 0.5, 0.0, 1.0)*step(0.001, w);
  float cutOld = step(-0.05, sy)*step(sy, -0.05 + 2.5/r);
  m *= 1.0 - mix(cutOld, cutNew, uExtra);
  return vec4(mix(top, bot, clamp(sy*0.5 + 0.5, 0.0, 1.0))*m, m);
}
float halo(vec2 p, vec2 c, float r){
  float d = length(p - c) - r;
  float f = clamp(1.0 - d/(11.0 + 13.0*uLevel), 0.0, 1.0);
  return f*f*(0.235 + 0.667*uLevel);
}
float stars(vec2 p, float tw){
  vec2 cell = floor(p/13.0);
  float h = hash12(cell), h2 = fract(h*57.31);
  vec2 pos = (cell + 0.2 + 0.6*vec2(h2, fract(h*13.7)))*13.0;
  float t = 0.55 + 0.45*sin(uTime*(1.5 + 5.0*h2) + h*40.0);
  return step(0.68, fract(h*91.7))*clamp(1.3 - length(p - pos), 0.0, 1.0)*mix(1.0, t, tw);
}
// The floor grid, computed per pixel: the same geometry as the film strip (lines at depth^1.8, verticals
// fanning from 9 to 62 px, the bend wave that travels with the scroll), with a glow around each line.
vec3 floorGrid(vec2 p, float hor, float cx, vec3 colH, vec3 colV, out float t){
  float H = uRes.y, s = H/182.0;
  t = clamp((p.y - hor)/(H - hor), 0.0005, 1.0);
  float sp = (9.0 + 53.0*t)*s;
  float dx = (uBend*sin(6.2832*(1.6*t - uScroll)) + uSway)*s*(0.25 + t);
  float dv = abs(fract((p.x - cx - dx)/sp + 0.5) - 0.5)*sp;
  float tp = pow(t, 0.5556);
  float pxPerLine = (H - hor)*t/(3.3333*tp);
  float dh = abs(fract(6.0*tp - uScroll + 0.5) - 0.5)*pxPerLine;
  float fadeH = clamp(pxPerLine*0.45, 0.0, 1.0);
  float lineH = clamp(0.95 - dh, 0.0, 1.0)*fadeH, glowH = 0.30*fadeH/(1.0 + 0.5*dh*dh);
  float lineV = clamp(0.95 - dv, 0.0, 1.0),       glowV = 0.30/(1.0 + 0.5*dv*dv);
  return colH*(lineH + glowH) + colV*(lineV + glowV);
}

#if STYLE == 0
// ---------------------------------------------------------------------------- 1. Sunset Drive
void main(){
  vec2 p = vec2(gl_FragCoord.x, uRes.y - gl_FragCoord.y);
  float H = uRes.y, s = H/182.0, hor = floor(H*0.665);
  float r = 67.7*s*(1.0 + 0.04*uBands.x*uExtra);
  vec2 c = vec2(uCx, hor - 4.0*s);
  vec3 col;
  if (p.y < hor) {
    col = mix(vec3(0.086, 0.024, 0.227), vec3(0.588, 0.157, 0.588), p.y/H);
    col += vec3(stars(p, (0.3 + 0.7*uBands.z)*uExtra));
    float gl = clamp(1.0 - (hor - p.y)/(46.0*s), 0.0, 1.0);
    col += uHalo*gl*gl*(0.10 + 0.25*uLevel)*uExtra;
    col = mix(col, uHalo, halo(p, c, r));
    vec4 sn = sun(p, c, r);
    col = col*(1.0 - sn.a) + sn.rgb;
    // mountains on both sides of the sun; their heights follow the spectrum
    float xm = abs(p.x - c.x)/(uRes.x*0.62);
    float xi = p.x/(7.0*s);
    float jag = mix(hash11(floor(xi)), hash11(floor(xi) + 1.0), fract(xi));
    float hM = s*(3.0 + 9.0*jag + 34.0*spec(xm)*(0.4 + 0.6*jag))*smoothstep(0.30, 0.62, xm)*uExtra;
    float e = (hor - p.y) - hM;
    col = mix(col, vec3(0.07, 0.02, 0.17), clamp(0.5 - e, 0.0, 1.0));
    col += mix(PURPLE, CYAN, uBands.y)*clamp(1.0 - abs(e), 0.0, 1.0)*(0.35 + 0.65*uBands.y)*step(0.5, hM);
  } else {
    float t;
    vec3 g = floorGrid(p, hor, c.x, CYAN, PINK, t);
    col = vec3(0.063, 0.016, 0.173);
    // the sun mirrored in the floor, broken into ripples
    vec2 pm = vec2(p.x + sin(p.y*1.1 + uTime*2.5)*2.0*t*s, hor - (p.y - hor)*1.5);
    vec4 rf = sun(pm, c, r);
    col += rf.rgb*0.45*(1.0 - t)*(0.55 + 0.45*step(0.5, fract(p.y*0.25 - uTime*0.7)))*uExtra;
    float ring = clamp(1.0 - abs(t - uRing)*9.0, 0.0, 1.0)*uKick*uExtra;
    col += g*(mix(0.9, 0.80 + 0.6*uBands.x, uExtra) + 1.2*ring) + CYAN*ring*0.15;
    col += CYAN*clamp(1.25 - abs(p.y - hor), 0.0, 1.0);
  }
  vec4 tt = texture(uTitle, gl_FragCoord.xy/uRes)*uTitleOn;
  o = vec4(col*(1.0 - tt.a) + tt.rgb, 1.0);
}
#elif STYLE == 1
// ---------------------------------------------------------------------------- 2. Neon City
float bld(vec2 p, float hor, float bw, float seed, float amp, float s, out float win, out float tone){
  float xi = p.x/bw, i = floor(xi), fx = xi - i;
  float h0 = hash11(i*1.37 + seed);
  float hgt = (5.0 + 22.0*h0*h0 + amp*spec(fract(h0*5.3)))*s;
  float y = hor - p.y;
  float inside = step(y, hgt)*step(0.1, fx)*step(0.0, y);
  float wx = fx*bw/(3.0*s), wy = y/(4.0*s);
  vec2 w = vec2(floor(wx), floor(wy));
  float hw = hash12(w + vec2(i*13.1, seed));
  float fl = step(0.93 - 0.30*uBands.z, hash12(w + vec2(i, floor(uTime*3.0))));
  win = inside*step(0.5, hw + fl)*step(0.34, fract(wx))*step(0.3, fract(wy))*step(y, hgt - 2.0*s);
  tone = hw;
  return inside;
}
void main(){
  vec2 p = vec2(gl_FragCoord.x, uRes.y - gl_FragCoord.y);
  float H = uRes.y, s = H/182.0, hor = floor(H*0.665);
  float r = 58.0*s*(1.0 + 0.04*uBands.x);
  vec2 c = vec2(uCx, hor - 22.0*s);
  vec3 nearCol = vec3(0.03, 0.015, 0.09);
  vec3 col;
  if (p.y < hor) {
    float q = p.y/hor;
    col = mix(vec3(0.016, 0.02, 0.10), vec3(0.34, 0.07, 0.42), q*q);
    col += vec3(stars(p, 0.3 + 0.7*uBands.z))*(1.0 - 0.6*q);
    col = mix(col, uHalo, halo(p, c, r));
    vec4 sn = sun(p, c, r);
    col = col*(1.0 - sn.a) + sn.rgb;
    float w1, t1, w2, t2;
    float b1 = bld(p, hor, 8.0*s, 3.0, 14.0, s, w1, t1);
    col = mix(col, vec3(0.13, 0.04, 0.26), b1) + PINK*0.45*w1;
    float b2 = bld(p, hor, 14.0*s, 11.0, 30.0, s, w2, t2);
    col = mix(col, nearCol, b2) + mix(CYAN, vec3(1.0, 0.95, 0.6), step(0.75, t2))*0.9*w2;
  } else {
    float t;
    vec3 g = floorGrid(p, hor, c.x, PINK, CYAN*0.8, t);
    col = vec3(0.02, 0.012, 0.07);
    // a wet road: the sun, its halo and the near skyline mirrored
    vec2 pm = vec2(p.x + sin(p.y*1.3 + uTime*3.0)*1.5*s, hor - (p.y - hor)*1.3);
    vec4 rf = sun(pm, c, r);
    float w2, t2;
    float b2 = bld(pm, hor, 14.0*s, 11.0, 30.0, s, w2, t2);
    vec3 rc = uHalo*halo(pm, c, r)*0.6;
    rc = rc*(1.0 - rf.a) + rf.rgb;
    rc = mix(rc, nearCol, b2) + mix(CYAN, vec3(1.0, 0.95, 0.6), step(0.75, t2))*0.9*w2;
    col += rc*0.55*(1.0 - 0.8*t)*(0.7 + 0.3*step(0.5, fract(p.y*0.5)));
    float ring = clamp(1.0 - abs(t - uRing)*9.0, 0.0, 1.0)*uKick;
    col += g*(0.50 + 0.6*uBands.x + 1.2*ring) + PINK*ring*0.15;
    col += PINK*0.8*clamp(1.25 - abs(p.y - hor), 0.0, 1.0);
  }
  vec4 tt = texture(uTitle, gl_FragCoord.xy/uRes)*uTitleOn;
  o = vec4(col*(1.0 - tt.a) + tt.rgb, 1.0);
}
#else
// ---------------------------------------------------------------------------- 3. Worn Tape
void main(){
  vec2 p = vec2(gl_FragCoord.x, uRes.y - gl_FragCoord.y);
  float H = uRes.y, s = H/182.0, hor = floor(H*0.665);
  float r = 60.0*s*(1.0 + 0.05*uBands.x);
  vec2 c = vec2(uCx, hor - 16.0*s);
  // the grid rises into valley walls on both sides; the walls follow the spectrum
  float xn = abs(p.x - c.x)/(uRes.x*0.55);
  float hor2 = hor - s*46.0*smoothstep(0.10, 0.90, xn)*(0.35 + 0.9*spec(xn));
  vec3 col;
  if (p.y < hor2) {
    float q = floor(p.y/hor*9.0)/9.0;                       // a sky in coarse bands
    col = mix(vec3(0.03, 0.03, 0.11), vec3(0.42, 0.10, 0.40), q*q);
    col += vec3(stars(p, 0.3 + 0.7*uBands.z))*0.8;
    // the sun cut into slices that jump sideways on a transient
    float gs = hash12(vec2(floor(p.y/(5.0*s)), floor(uTime*6.0)));
    vec2 ps = p + vec2((gs - 0.5)*step(0.72, gs)*(2.0 + 26.0*uKick)*s, 0.0);
    col = mix(col, uHalo, halo(ps, c, r));
    vec4 sn = sun(ps, c, r);
    col = col*(1.0 - sn.a) + sn.rgb;
  } else {
    float t;
    vec3 g = floorGrid(p, hor2, c.x, MINT, PURPLE, t);
    col = vec3(0.02, 0.02, 0.08);
    float ring = clamp(1.0 - abs(t - uRing)*9.0, 0.0, 1.0)*uKick;
    col += g*(0.70 + 0.6*uBands.x + 1.2*ring);
  }
  col += mix(MINT, vec3(1.0), uBands.y*0.5)*clamp(1.3 - abs(p.y - hor2), 0.0, 1.0)*(0.5 + 0.5*uBands.y);
  vec4 tt = texture(uTitle, gl_FragCoord.xy/uRes)*uTitleOn;
  o = vec4(col*(1.0 - tt.a) + tt.rgb, 1.0);
}
#endif
)GLSL";
static const char* const kBloom = R"GLSL(#version 300 es
precision highp float;
uniform sampler2D uScene; uniform vec2 uRes;
out vec4 o;
void main(){
  vec2 uv = gl_FragCoord.xy/uRes, t = 1.3/uRes;
  vec3 a = vec3(0.0);
  for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i)
    a += max(texture(uScene, uv + vec2(float(i), float(j))*t).rgb - 0.45, 0.0);
  o = vec4(a*(1.8/9.0), 1.0);
})GLSL";
static const char* const kTape = R"GLSL(#version 300 es
precision highp float;
uniform sampler2D uScene, uBloom, uPrev;
uniform vec2 uRes;
uniform float uTime, uSeed, uHor;
uniform float uSnow, uHead, uHaze, uDrop, uDropSeed, uBandY, uBandAmt;
uniform vec4 uWarp;                  // slow bend px, its cycles over the height, its phase, flutter px
uniform float uFlutPh, uJit, uOff, uChroma, uSat, uSoft, uGhost, uGhostDx, uAzi, uMono, uMix;
uniform vec3 uTint;
uniform float uHum, uHumY, uBuzz, uCrk, uCrkSeed, uWhistle, uGain, uBloomAmt, uPersist, uPause, uPauseY, uCam, uScan, uVig, uField;
out vec4 o;
const vec3 LUM = vec3(0.299, 0.587, 0.114);
const vec3 LAV = vec3(0.92, 0.85, 1.0);
float hash12(vec2 p){ vec3 q = fract(vec3(p.xyx)*0.1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y)*q.z); }
void main(){
  vec2 f = gl_FragCoord.xy;
  vec2 p = vec2(f.x, uRes.y - f.y);
  float W = uRes.x, H = uRes.y, s = H/182.0;
  float row = floor(p.y);
  float rj = hash12(vec2(row, uSeed));
  // ---- how far this line is pulled sideways, in pixels
  float dx = uWarp.x*sin(6.2832*(p.y/H*uWarp.y + uWarp.z)) + uWarp.w*sin(6.2832*(p.y/H*3.0 + uFlutPh));
  dx += (rj - 0.5)*uJit;
  float nH = (4.0 + 11.0*uHead)*s;                                   // head switch strip: bottom rows torn sideways
  float hi = clamp((p.y - (H - nH))/nH, 0.0, 1.0);
  float inHead = step(0.0001, hi)*step(0.001, uHead);
  dx += inHead*(2.0 + hi*(6.0 + 26.0*uHead))*(0.75 + 0.5*hash12(vec2(row, floor(uSeed*0.5))))*s;
  float bd = (p.y - uBandY)/(17.0*s);                                // tracking band
  float inBand = step(abs(bd), 0.5)*uBandAmt;
  dx += inBand*(hash12(vec2(row*3.1, uSeed)) - 0.5)*46.0*s;
  float pbar = uPause*step(abs(p.y - uPauseY), 5.0*s);               // pause bar when the tape stops
  dx += pbar*(rj - 0.5)*40.0*s;

  vec2 uv = (f - vec2(dx, 0.0))/uRes;
  vec2 px = vec2(uOff/W, 0.0);
  vec3 c0 = texture(uScene, uv).rgb;
  vec3 c1 = texture(uScene, uv - px).rgb;
  vec3 c2 = texture(uScene, uv - px*2.2).rgb;
  float y0 = dot(c0, LUM), y1 = dot(c1, LUM), y2 = dot(c2, LUM);
  float y = y0 + uSoft*((y1 + y2)*0.5 - y0);                         // soft (>0) or sharpened (<0) brightness
  vec3 ch = mix(c0 - y0, ((c1 - y1) + (c2 - y2))*0.5, uChroma);      // color lags behind and smears
  vec3 c = vec3(y) + ch*uSat;
  c.r = mix(c.r, c2.r, uAzi); c.b = mix(c.b, c0.b, uAzi*0.5);        // azimuth: red slips out of register
  c = mix(c, texture(uScene, uv - vec2(uGhostDx/W, 0.0)).rgb, 0.45*uGhost);   // ghost image
  c += texture(uBloom, uv).rgb*uBloomAmt;
  c = mix(c, vec3(dot(c, LUM))*vec3(0.95, 0.97, 1.05), uMono);
  c *= uTint*uGain;
  // ---- hum bar, buzz bars, whistle
  float hb = 1.0 - abs(fract(p.y/H - uHumY) - 0.5)*2.0;
  c *= 1.0 - uHum*0.5*smoothstep(0.55, 1.0, hb);
  c += uBuzz*0.16*step(0.88, fract(p.y/H*2.0 - uHumY*2.0))*(0.4 + 0.6*rj);
  c += uWhistle*0.08*sin(p.x*2.4 + p.y*1.7 + uTime*50.0);
  // ---- haze
  c = mix(c, vec3(0.471, 0.361, 0.588), uHaze);
  // ---- snow: grain plus bright specks, stronger in the sky
  float n1 = hash12(p + vec2(uSeed*17.0, uSeed*31.0));
  float n2 = hash12(vec2(floor(p.x*0.5), row) + uSeed*7.0);
  float skyW = mix(0.43, 1.0, step(p.y, uHor));
  float son = step(0.001, uSnow);
  vec3 grain = LAV*floor(n2*4.0)/3.0;
  c = mix(c, grain, (0.05 + 0.20*uSnow)*skyW*son);
  c = mix(c, LAV*(0.6 + 0.4*n2), step(n1, (0.006 + 0.075*uSnow)*skyW*son));
  // ---- head switch strip: pale, noisy, with a ragged bright edge
  c = mix(c, vec3(dot(c, LUM)), 0.5*inHead);
  c = mix(c, grain, inHead*(0.25 + 0.35*uHead));
  float edge = inHead*step(abs(p.y - (H - nH)), 0.6)*step(0.4, hash12(vec2(floor(p.x/14.0), uSeed)));
  c = mix(c, vec3(0.92, 0.88, 1.0), edge);
  // ---- tracking band: blocks of noise and torn colored smears
  float nb = floor(hash12(vec2(floor(p.x/5.0), row + uSeed))*4.0)/3.0;
  c = mix(c, vec3(0.95, 0.9, 1.0)*nb, inBand*(0.45 + 0.5*cos(3.1416*bd)));
  float rs = hash12(vec2(row, uSeed*1.3));
  float x0 = hash12(vec2(row, uSeed + 5.0))*W - 30.0;
  float seg = step(0.6, rs)*step(x0, p.x)*step(p.x, x0 + 20.0 + rs*100.0);
  vec3 pal = mix(mix(vec3(1.0, 0.18, 0.59), vec3(0.0, 0.94, 1.0), step(0.7, rs)), vec3(1.0, 0.98, 0.36), step(0.85, rs));
  c = mix(c, pal, 0.8*inBand*seg);
  c = mix(c, grain, pbar*0.6);
  // ---- dropout streaks: white, fading to the right
  float dOn = step(hash12(vec2(row, uDropSeed)), 0.028);
  float dq = (p.x - (hash12(vec2(row, uDropSeed + 3.0))*W - 20.0))/(12.0 + 150.0*hash12(vec2(row, uDropSeed + 9.0)));
  float streak = dOn*step(0.0, dq)*step(dq, 1.0)*(1.0 - dq)*(1.0 - 0.3*dq);
  c = mix(c, vec3(1.0), streak*uDrop);
  // ---- crackle: short white dashes
  c += vec3(step(hash12(floor(p/vec2(3.0, 1.0)) + uCrkSeed), 0.004)*uCrk);
  // ---- scan lines (alternate fields), vignette
  c *= 1.0 - uScan*mod(row + uField, 2.0);
  vec2 q = f/uRes; q *= 1.0 - q;
  c *= mix(1.0, clamp(sqrt(sqrt(16.0*q.x*q.y)), 0.0, 1.0), uVig);
  // ---- dry / wet, afterglow, camcorder marks
  c = mix(texture(uScene, f/uRes).rgb, c, uMix);
  c = max(c, texture(uPrev, f/uRes).rgb*uPersist);
  vec2 e = min(p - 9.0, (uRes - 9.0) - p);
  float br = max(step(abs(e.x), 0.6)*step(0.0, e.y)*step(e.y, 13.0), step(abs(e.y), 0.6)*step(0.0, e.x)*step(e.x, 13.0));
  c = mix(c, vec3(1.0), br*uCam*0.85);
  float dot_ = clamp(4.5 - length(p - vec2(20.0, H - 20.0)), 0.0, 1.0)*step(0.5, fract(uTime));
  c = mix(c, vec3(1.0, 0.1, 0.1), dot_*uCam);
  // ---- the sticker's rounded corners (the skin shows through where the picture is black)
  vec2 rq = abs(vec2(p.x + 1.0, p.y) - vec2(167.0, 91.0)*s) - (vec2(167.0, 91.0)*s - 7.0);
  c *= clamp(0.5 - (length(max(rq, 0.0)) - 7.0), 0.0, 1.0);
  o = vec4(clamp(c, 0.0, 1.0), 1.0);
})GLSL";
static const char* const kCopy = R"GLSL(#version 300 es
precision highp float;
uniform sampler2D uTex; out vec4 o;
void main(){ o = texelFetch(uTex, ivec2(gl_FragCoord.xy), 0); })GLSL";

// Pass 4 (the MPC's own): the tape picture into the plane's buffer or the stage. gl_FragCoord is a pixel
// of the buffer; c the canvas pixel it shows (x right, y down from the canvas's top): turned a quarter
// for a portrait panel (uTurn 1: rotation 270, landscape x running up the buffer's rows; 2: rotation 90).
// The tape texture has row 0 at the bottom. Rows a notice covers (uMask, read only while uMasked) and the
// rectangle a popup covers (uHole: x0, y0, x1, y1) stay see-through.
static const char* const kOutFs = R"GLSL(#version 300 es
precision highp float;
uniform highp sampler2D uTex; uniform highp sampler2D uMask; uniform vec2 uCanvas; uniform int uTurn; uniform vec4 uHole; uniform int uMasked;
out vec4 o;
void main(){
  vec2 b = gl_FragCoord.xy;
  vec2 c = uTurn == 1 ? vec2(uCanvas.x - b.y, b.x) : uTurn == 2 ? vec2(b.y, uCanvas.y - b.x) : b;
  ivec2 t = ivec2(int(c.x), int(uCanvas.y) - 1 - int(c.y));
  vec3 col = clamp(texelFetch(uTex, t, 0).rgb, 0.0, 1.0);
  float a = max(col.r, max(col.g, col.b));
  float hidden = uMasked != 0 ? texelFetch(uMask, ivec2(int(c.y), 0), 0).r : 0.0;
  bool hole = all(greaterThanEqual(c, uHole.xy)) && all(lessThan(c, uHole.zw));
  o = hidden > 0.5 || hole ? vec4(0.0) : vec4(col, a);
}
)GLSL";
// The copy path's final pass: the tape picture with row 0 at the top, as BGR for an XRGB word (alpha 0).
static const char* const kFinalFs = R"GLSL(#version 300 es
precision highp float;
uniform highp sampler2D uTex; uniform vec2 uCanvas;
out vec4 o;
void main(){
  ivec2 p = ivec2(gl_FragCoord.xy);
  vec3 c = clamp(texelFetch(uTex, ivec2(p.x, int(uCanvas.y) - 1 - p.y), 0).rgb, 0.0, 1.0);
  o = vec4(c.b, c.g, c.r, 0.0);
}
)GLSL";
// which 8 x 8 tiles differ from the last picture: one fragment a tile, 1 if any pixel does
static const char* const kDiffFs = R"GLSL(#version 300 es
precision highp float;
precision highp int;
uniform highp sampler2D uA;
uniform highp sampler2D uB;
uniform vec2 uSize;
out vec4 o;
void main() {
    ivec2 t = ivec2(gl_FragCoord.xy) * 8;
    ivec2 n = ivec2(uSize);
    for (int j = 0; j < 8; ++j)
        for (int i = 0; i < 8; ++i) {
            ivec2 p = t + ivec2(i, j);
            if (p.x < n.x && p.y < n.y && texelFetch(uA, p, 0) != texelFetch(uB, p, 0)) { o = vec4(1.0); return; }
        }
    o = vec4(0.0);
}
)GLSL";
static const char* const kGatherVs = R"GLSL(#version 300 es
layout(location = 0) in vec2 corner;
layout(location = 1) in vec4 tile;
uniform vec2 uSize;
flat out ivec2 vOff;
void main() {
    vec2 p = tile.xy + (corner * 0.5 + 0.5) * 8.0;
    gl_Position = vec4(p / uSize * 2.0 - 1.0, 0.0, 1.0);
    vOff = ivec2(tile.zw) - ivec2(tile.xy);
}
)GLSL";
static const char* const kGatherFs = R"GLSL(#version 300 es
precision highp float;
uniform highp sampler2D uSrc;
flat in ivec2 vOff;
out vec4 o;
void main() { o = texelFetch(uSrc, ivec2(gl_FragCoord.xy) + vOff, 0); }
)GLSL";
} // namespace shd

#if defined(__linux__)

namespace gl {
typedef void* EGLDisplay; typedef void* EGLContext; typedef void* EGLConfig; typedef void* EGLSurface;
typedef int32_t EGLint; typedef unsigned int EGLBoolean; typedef unsigned int EGLenum;
enum : EGLint
{
    EGL_NONE = 0x3038, EGL_RENDERABLE_TYPE = 0x3040, EGL_SURFACE_TYPE = 0x3033, EGL_OPENGL_ES3_BIT = 0x40,
    EGL_CONTEXT_MAJOR_VERSION = 0x3098, EGL_CONTEXT_MINOR_VERSION = 0x30FB, EGL_EXTENSIONS = 0x3055,
    EGL_WIDTH = 0x3057, EGL_HEIGHT = 0x3056, EGL_LINUX_DRM_FOURCC_EXT = 0x3271, EGL_DMA_BUF_PLANE0_FD_EXT = 0x3272,
    EGL_DMA_BUF_PLANE0_OFFSET_EXT = 0x3273, EGL_DMA_BUF_PLANE0_PITCH_EXT = 0x3274
};
constexpr EGLenum EGL_LINUX_DMA_BUF_EXT = 0x3270;
typedef void* EGLImage;
constexpr EGLenum EGL_OPENGL_ES_API = 0x30A0, EGL_PLATFORM_SURFACELESS_MESA = 0x31DD, EGL_PLATFORM_GBM_KHR = 0x31D7;
typedef unsigned int GLenum; typedef unsigned int GLuint; typedef int GLint; typedef int GLsizei;
typedef unsigned char GLboolean; typedef float GLfloat; typedef unsigned int GLbitfield; typedef char GLchar;
typedef intptr_t GLsizeiptr;
enum : GLenum
{
    GL_RENDERER = 0x1F01, GL_VERSION = 0x1F02, GL_EXTENSIONS = 0x1F03,
    GL_FRAGMENT_SHADER = 0x8B30, GL_VERTEX_SHADER = 0x8B31, GL_COMPILE_STATUS = 0x8B81, GL_LINK_STATUS = 0x8B82,
    GL_ARRAY_BUFFER = 0x8892, GL_STATIC_DRAW = 0x88E4, GL_STREAM_DRAW = 0x88E0, GL_FLOAT = 0x1406,
    GL_TRIANGLES = 0x0004, GL_TRIANGLE_STRIP = 0x0005,
    GL_TEXTURE_2D = 0x0DE1, GL_RGBA = 0x1908, GL_RGBA8 = 0x8058, GL_UNSIGNED_BYTE = 0x1401,
    GL_TEXTURE_MIN_FILTER = 0x2801, GL_TEXTURE_MAG_FILTER = 0x2800, GL_TEXTURE_WRAP_S = 0x2802, GL_TEXTURE_WRAP_T = 0x2803,
    GL_NEAREST = 0x2600, GL_LINEAR = 0x2601, GL_CLAMP_TO_EDGE = 0x812F, GL_TEXTURE0 = 0x84C0,
    GL_FRAMEBUFFER = 0x8D40, GL_COLOR_ATTACHMENT0 = 0x8CE0, GL_FRAMEBUFFER_COMPLETE = 0x8CD5,
    GL_COLOR_BUFFER_BIT = 0x4000, GL_BLEND = 0x0BE2, GL_SCISSOR_TEST = 0x0C11, GL_DEPTH_TEST = 0x0B71, GL_DITHER = 0x0BD0,
    GL_PACK_ALIGNMENT = 0x0D05, GL_UNPACK_ALIGNMENT = 0x0CF5, GL_FALSE = 0,
    GL_R8 = 0x8229, GL_RED = 0x1903
};
} // namespace gl

struct GlFns
{
    void* (*eglGetProcAddress)(const char*) = nullptr;
    gl::EGLDisplay (*eglGetPlatformDisplay)(gl::EGLenum, void*, const intptr_t*) = nullptr;
    gl::EGLDisplay (*eglGetPlatformDisplayEXT)(gl::EGLenum, void*, const gl::EGLint*) = nullptr;
    gl::EGLBoolean (*eglInitialize)(gl::EGLDisplay, gl::EGLint*, gl::EGLint*) = nullptr;
    gl::EGLBoolean (*eglBindAPI)(gl::EGLenum) = nullptr;
    gl::EGLBoolean (*eglChooseConfig)(gl::EGLDisplay, const gl::EGLint*, gl::EGLConfig*, gl::EGLint, gl::EGLint*) = nullptr;
    gl::EGLContext (*eglCreateContext)(gl::EGLDisplay, gl::EGLConfig, gl::EGLContext, const gl::EGLint*) = nullptr;
    gl::EGLBoolean (*eglDestroyContext)(gl::EGLDisplay, gl::EGLContext) = nullptr;
    gl::EGLBoolean (*eglMakeCurrent)(gl::EGLDisplay, gl::EGLSurface, gl::EGLSurface, gl::EGLContext) = nullptr;
    gl::EGLBoolean (*eglReleaseThread)() = nullptr;
    const char* (*eglQueryString)(gl::EGLDisplay, gl::EGLint) = nullptr;
    gl::EGLint (*eglGetError)() = nullptr;
    void* (*gbm_create_device)(int) = nullptr;
    void (*gbm_device_destroy)(void*) = nullptr;
    const unsigned char* (*glGetString)(gl::GLenum) = nullptr;
    gl::GLenum (*glGetError)() = nullptr;
    gl::GLuint (*glCreateShader)(gl::GLenum) = nullptr;
    void (*glShaderSource)(gl::GLuint, gl::GLsizei, const gl::GLchar* const*, const gl::GLint*) = nullptr;
    void (*glCompileShader)(gl::GLuint) = nullptr;
    void (*glGetShaderiv)(gl::GLuint, gl::GLenum, gl::GLint*) = nullptr;
    void (*glGetShaderInfoLog)(gl::GLuint, gl::GLsizei, gl::GLsizei*, gl::GLchar*) = nullptr;
    void (*glDeleteShader)(gl::GLuint) = nullptr;
    gl::GLuint (*glCreateProgram)() = nullptr;
    void (*glAttachShader)(gl::GLuint, gl::GLuint) = nullptr;
    void (*glLinkProgram)(gl::GLuint) = nullptr;
    void (*glGetProgramiv)(gl::GLuint, gl::GLenum, gl::GLint*) = nullptr;
    void (*glGetProgramInfoLog)(gl::GLuint, gl::GLsizei, gl::GLsizei*, gl::GLchar*) = nullptr;
    void (*glDeleteProgram)(gl::GLuint) = nullptr;
    void (*glUseProgram)(gl::GLuint) = nullptr;
    gl::GLint (*glGetUniformLocation)(gl::GLuint, const gl::GLchar*) = nullptr;
    void (*glUniform1i)(gl::GLint, gl::GLint) = nullptr;
    void (*glUniform1f)(gl::GLint, gl::GLfloat) = nullptr;
    void (*glUniform2f)(gl::GLint, gl::GLfloat, gl::GLfloat) = nullptr;
    void (*glUniform4f)(gl::GLint, gl::GLfloat, gl::GLfloat, gl::GLfloat, gl::GLfloat) = nullptr;
    void (*glUniform1fv)(gl::GLint, gl::GLsizei, const gl::GLfloat*) = nullptr;
    void (*glUniform3fv)(gl::GLint, gl::GLsizei, const gl::GLfloat*) = nullptr;
    void (*glUniform4fv)(gl::GLint, gl::GLsizei, const gl::GLfloat*) = nullptr;
    void (*glGenBuffers)(gl::GLsizei, gl::GLuint*) = nullptr;
    void (*glDeleteBuffers)(gl::GLsizei, const gl::GLuint*) = nullptr;
    void (*glBindBuffer)(gl::GLenum, gl::GLuint) = nullptr;
    void (*glBufferData)(gl::GLenum, gl::GLsizeiptr, const void*, gl::GLenum) = nullptr;
    void (*glGenVertexArrays)(gl::GLsizei, gl::GLuint*) = nullptr;
    void (*glDeleteVertexArrays)(gl::GLsizei, const gl::GLuint*) = nullptr;
    void (*glBindVertexArray)(gl::GLuint) = nullptr;
    void (*glVertexAttribPointer)(gl::GLuint, gl::GLint, gl::GLenum, gl::GLboolean, gl::GLsizei, const void*) = nullptr;
    void (*glEnableVertexAttribArray)(gl::GLuint) = nullptr;
    void (*glVertexAttribDivisor)(gl::GLuint, gl::GLuint) = nullptr;
    void (*glDrawArrays)(gl::GLenum, gl::GLint, gl::GLsizei) = nullptr;
    void (*glDrawArraysInstanced)(gl::GLenum, gl::GLint, gl::GLsizei, gl::GLsizei) = nullptr;
    void (*glGenTextures)(gl::GLsizei, gl::GLuint*) = nullptr;
    void (*glDeleteTextures)(gl::GLsizei, const gl::GLuint*) = nullptr;
    void (*glBindTexture)(gl::GLenum, gl::GLuint) = nullptr;
    void (*glActiveTexture)(gl::GLenum) = nullptr;
    void (*glTexStorage2D)(gl::GLenum, gl::GLsizei, gl::GLenum, gl::GLsizei, gl::GLsizei) = nullptr;
    void (*glTexParameteri)(gl::GLenum, gl::GLenum, gl::GLint) = nullptr;
    void (*glTexSubImage2D)(gl::GLenum, gl::GLint, gl::GLint, gl::GLint, gl::GLsizei, gl::GLsizei, gl::GLenum, gl::GLenum, const void*) = nullptr;
    void (*glGenFramebuffers)(gl::GLsizei, gl::GLuint*) = nullptr;
    void (*glDeleteFramebuffers)(gl::GLsizei, const gl::GLuint*) = nullptr;
    void (*glBindFramebuffer)(gl::GLenum, gl::GLuint) = nullptr;
    void (*glFramebufferTexture2D)(gl::GLenum, gl::GLenum, gl::GLenum, gl::GLuint, gl::GLint) = nullptr;
    gl::GLenum (*glCheckFramebufferStatus)(gl::GLenum) = nullptr;
    void (*glViewport)(gl::GLint, gl::GLint, gl::GLsizei, gl::GLsizei) = nullptr;
    void (*glClearColor)(gl::GLfloat, gl::GLfloat, gl::GLfloat, gl::GLfloat) = nullptr;
    void (*glClear)(gl::GLbitfield) = nullptr;
    void (*glEnable)(gl::GLenum) = nullptr;
    void (*glDisable)(gl::GLenum) = nullptr;
    void (*glPixelStorei)(gl::GLenum, gl::GLint) = nullptr;
    void (*glReadPixels)(gl::GLint, gl::GLint, gl::GLsizei, gl::GLsizei, gl::GLenum, gl::GLenum, void*) = nullptr;
    void (*glFinish)() = nullptr;
    void (*glFlush)() = nullptr;
    // zero copy (optional: a missing one only turns it off)
    gl::EGLImage (*eglCreateImageKHR)(gl::EGLDisplay, gl::EGLContext, gl::EGLenum, void*, const gl::EGLint*) = nullptr;
    gl::EGLBoolean (*eglDestroyImageKHR)(gl::EGLDisplay, gl::EGLImage) = nullptr;
    void (*glEGLImageTargetTexture2DOES)(gl::GLenum, void*) = nullptr;

    void* egl = nullptr; void* gles = nullptr; void* gbm = nullptr;

    bool load(std::string& why)
    {
        egl = dlopen("libEGL.so.1", RTLD_NOW | RTLD_LOCAL);
        gles = dlopen("libGLESv2.so.2", RTLD_NOW | RTLD_LOCAL);
        if (!egl || !gles) { why = "libEGL.so.1 / libGLESv2.so.2 not found"; return false; }
        gbm = dlopen("libgbm.so.1", RTLD_NOW | RTLD_LOCAL);   // optional
        bool ok = true;
        auto E = [&](auto& fn, const char* name, bool need = true) {
            void* p = dlsym(egl, name);
            fn = reinterpret_cast<std::remove_reference_t<decltype(fn)>>(p);
            if (!p && need) { ok = false; why = std::string("missing ") + name; }
        };
        E(eglGetProcAddress, "eglGetProcAddress");
        E(eglGetPlatformDisplay, "eglGetPlatformDisplay", false);
        E(eglInitialize, "eglInitialize"); E(eglBindAPI, "eglBindAPI");
        E(eglChooseConfig, "eglChooseConfig"); E(eglCreateContext, "eglCreateContext"); E(eglDestroyContext, "eglDestroyContext");
        E(eglMakeCurrent, "eglMakeCurrent"); E(eglReleaseThread, "eglReleaseThread"); E(eglQueryString, "eglQueryString");
        E(eglGetError, "eglGetError");
        if (!ok) return false;
        eglGetPlatformDisplayEXT = reinterpret_cast<decltype(eglGetPlatformDisplayEXT)>(eglGetProcAddress("eglGetPlatformDisplayEXT"));
        if (gbm)
        {
            gbm_create_device = reinterpret_cast<decltype(gbm_create_device)>(dlsym(gbm, "gbm_create_device"));
            gbm_device_destroy = reinterpret_cast<decltype(gbm_device_destroy)>(dlsym(gbm, "gbm_device_destroy"));
        }
        auto G = [&](auto& fn, const char* name) {
            void* p = dlsym(gles, name);
            if (!p) p = eglGetProcAddress(name);
            fn = reinterpret_cast<std::remove_reference_t<decltype(fn)>>(p);
            if (!p) { ok = false; why = std::string("missing ") + name; }
        };
        G(glGetString, "glGetString"); G(glGetError, "glGetError");
        G(glCreateShader, "glCreateShader"); G(glShaderSource, "glShaderSource"); G(glCompileShader, "glCompileShader");
        G(glGetShaderiv, "glGetShaderiv"); G(glGetShaderInfoLog, "glGetShaderInfoLog"); G(glDeleteShader, "glDeleteShader");
        G(glCreateProgram, "glCreateProgram"); G(glAttachShader, "glAttachShader"); G(glLinkProgram, "glLinkProgram");
        G(glGetProgramiv, "glGetProgramiv"); G(glGetProgramInfoLog, "glGetProgramInfoLog"); G(glDeleteProgram, "glDeleteProgram");
        G(glUseProgram, "glUseProgram"); G(glGetUniformLocation, "glGetUniformLocation");
        G(glUniform1i, "glUniform1i"); G(glUniform1f, "glUniform1f"); G(glUniform2f, "glUniform2f"); G(glUniform4f, "glUniform4f");
        G(glUniform1fv, "glUniform1fv"); G(glUniform3fv, "glUniform3fv"); G(glUniform4fv, "glUniform4fv");
        G(glGenBuffers, "glGenBuffers"); G(glDeleteBuffers, "glDeleteBuffers"); G(glBindBuffer, "glBindBuffer"); G(glBufferData, "glBufferData");
        G(glGenVertexArrays, "glGenVertexArrays"); G(glDeleteVertexArrays, "glDeleteVertexArrays"); G(glBindVertexArray, "glBindVertexArray");
        G(glVertexAttribPointer, "glVertexAttribPointer"); G(glEnableVertexAttribArray, "glEnableVertexAttribArray");
        G(glVertexAttribDivisor, "glVertexAttribDivisor"); G(glDrawArrays, "glDrawArrays"); G(glDrawArraysInstanced, "glDrawArraysInstanced");
        G(glGenTextures, "glGenTextures"); G(glDeleteTextures, "glDeleteTextures"); G(glBindTexture, "glBindTexture");
        G(glActiveTexture, "glActiveTexture"); G(glTexStorage2D, "glTexStorage2D"); G(glTexParameteri, "glTexParameteri"); G(glTexSubImage2D, "glTexSubImage2D");
        G(glGenFramebuffers, "glGenFramebuffers"); G(glDeleteFramebuffers, "glDeleteFramebuffers"); G(glBindFramebuffer, "glBindFramebuffer");
        G(glFramebufferTexture2D, "glFramebufferTexture2D"); G(glCheckFramebufferStatus, "glCheckFramebufferStatus");
        G(glViewport, "glViewport"); G(glClearColor, "glClearColor"); G(glClear, "glClear");
        G(glEnable, "glEnable"); G(glDisable, "glDisable");
        G(glPixelStorei, "glPixelStorei"); G(glReadPixels, "glReadPixels"); G(glFinish, "glFinish"); G(glFlush, "glFlush");
        eglCreateImageKHR = reinterpret_cast<decltype(eglCreateImageKHR)>(eglGetProcAddress("eglCreateImageKHR"));
        eglDestroyImageKHR = reinterpret_cast<decltype(eglDestroyImageKHR)>(eglGetProcAddress("eglDestroyImageKHR"));
        glEGLImageTargetTexture2DOES = reinterpret_cast<decltype(glEGLImageTargetTexture2DOES)>(eglGetProcAddress("glEGLImageTargetTexture2DOES"));
        return ok;
    }
};

class Gpu
{
public:
    static constexpr int kTile = 8;
    static constexpr int W = kW, H = kH;
    int TW = 0, TH = 0;
    std::vector<uint32_t> pic;          // the copy path: XRGB, row 0 = the canvas's top, 0 = black
    std::vector<uint8_t> dirtyTiles;    // the tiles the last frame changed in pic
    long readPx = 0;
    bool tiles = false;                 // the GPU finds the changed tiles (false: why in tilesWhy)
    std::string tilesWhy, renderer;
    double tSubmit = 0, tRead = 0;      // ms of this thread's CPU in the last frame

    bool init(bool allowSoftware, std::string& why)
    {
        sizes();
        if (!f_.load(why)) return false;
        if (!openDisplay(why)) return false;
        f_.eglBindAPI(gl::EGL_OPENGL_ES_API);
        gl::EGLConfig cfg = nullptr; gl::EGLint ncfg = 0;
        const gl::EGLint ca[] = {gl::EGL_RENDERABLE_TYPE, gl::EGL_OPENGL_ES3_BIT, gl::EGL_SURFACE_TYPE, 0, gl::EGL_NONE};
        const char* ext = f_.eglQueryString(dpy_, gl::EGL_EXTENSIONS);
        const bool noConfig = ext && std::strstr(ext, "EGL_KHR_no_config_context");
        if (!noConfig && (!f_.eglChooseConfig(dpy_, ca, &cfg, 1, &ncfg) || ncfg < 1)) { why = "no GLES 3 config"; return false; }
        const gl::EGLint xa[] = {gl::EGL_CONTEXT_MAJOR_VERSION, 3, gl::EGL_CONTEXT_MINOR_VERSION, 0, gl::EGL_NONE};
        ctx_ = f_.eglCreateContext(dpy_, noConfig ? nullptr : cfg, nullptr, xa);
        if (!ctx_) { why = "eglCreateContext failed (" + hex(f_.eglGetError()) + ")"; return false; }
        if (!f_.eglMakeCurrent(dpy_, nullptr, nullptr, ctx_)) { why = "eglMakeCurrent failed (" + hex(f_.eglGetError()) + ")"; return false; }
        const char* r = (const char*)f_.glGetString(gl::GL_RENDERER);
        const char* v = (const char*)f_.glGetString(gl::GL_VERSION);
        renderer = std::string(r ? r : "?") + ", " + (v ? v : "?") + ", " + platform_;
        if (!allowSoftware && r && (std::strstr(r, "llvmpipe") || std::strstr(r, "softpipe") || std::strstr(r, "Software") || std::strstr(r, "swrast")))
        { why = "only a software renderer: " + renderer; return false; }
        if (!buildPrograms(why) || !buildTargets(why)) return false;
        ok_ = true;
        return true;
    }

    // Deletes everything this context made, then lets go of the context on this thread (the one that
    // made it). Never eglTerminate: the display is the whole process's.
    void shutdown()
    {
        if (ctx_)
        {
            if (ok_)
            {
                outShutdown();
                deleteTargets();
                for (gl::GLuint b : {vbCorner_, vbGather_}) if (b) f_.glDeleteBuffers(1, &b);
                for (gl::GLuint va : {vaFull_, vaGather_}) if (va) f_.glDeleteVertexArrays(1, &va);
                for (Prog& p : pScene_) if (p.p) f_.glDeleteProgram(p.p);
                for (const Prog* p : {&pBloom_, &pTape_, &pOut_, &pCopy_, &pFinal_, &pDiff_, &pGather_}) if (p->p) f_.glDeleteProgram(p->p);
                if (txTitle_) f_.glDeleteTextures(1, &txTitle_);
                f_.glFinish();
            }
            f_.eglMakeCurrent(dpy_, nullptr, nullptr, nullptr);
            f_.eglDestroyContext(dpy_, ctx_);
        }
        if (f_.eglReleaseThread) f_.eglReleaseThread();
        if (gbmDev_ && f_.gbm_device_destroy) f_.gbm_device_destroy(gbmDev_);
        if (gbmFd_ >= 0) close(gbmFd_);
        ctx_ = nullptr; dpy_ = nullptr; gbmDev_ = nullptr; gbmFd_ = -1; ok_ = false; txTitle_ = 0;
        for (Prog& p : pScene_) p = Prog();
        pBloom_ = pTape_ = pOut_ = pCopy_ = pFinal_ = pDiff_ = pGather_ = Prog();
    }
    ~Gpu() { shutdown(); }

    // The look's scene program, compiled the first time the look is chosen. False if it won't build.
    bool useLook(int look, std::string& why)
    {
        look = std::max(0, std::min(kLooks - 1, look));
        if (pScene_[look].p) return true;
        char head[64];
        std::snprintf(head, sizeof head, "#version 300 es\n#define STYLE %d\n", look);
        const std::string src = std::string(head) + shd::kScene;
        return program(pScene_[look], shd::kVs, src.c_str(), "scene", why);
    }

    // The page words: premultiplied RGBA, kW x kH, rows top first (nullptr: none). Uploaded with row 0 at
    // the picture's bottom, as the mockup's texture has it.
    void setTitle(const uint8_t* rgba)
    {
        std::vector<uint8_t> flip((size_t)W * H * 4, 0);
        if (rgba)
            for (int y = 0; y < H; ++y) std::memcpy(&flip[(size_t)(H - 1 - y) * W * 4], rgba + (size_t)y * W * 4, (size_t)W * 4);
        f_.glActiveTexture(gl::GL_TEXTURE0);
        f_.glBindTexture(gl::GL_TEXTURE_2D, txTitle_);
        f_.glPixelStorei(gl::GL_UNPACK_ALIGNMENT, 4);
        f_.glTexSubImage2D(gl::GL_TEXTURE_2D, 0, 0, 0, W, H, gl::GL_RGBA, gl::GL_UNSIGNED_BYTE, flip.data());
    }

    // Passes 1-3: the scene of `look`, its glow and the tape picture (into the next of the two textures).
    void compose(int look, const SceneU& U, const TapeU& T)
    {
        look = std::max(0, std::min(kLooks - 1, look));
        const Prog& ps = pScene_[look];
        f_.glDisable(gl::GL_BLEND);
        // 1 scene
        use(ps, fbScene_, W, H);
        bindTex(ps, "uTitle", 0, txTitle_);
        u2(ps, "uRes", (float)W, (float)H);
        u1(ps, "uTime", U.time); u1(ps, "uScroll", U.scroll); u1(ps, "uLevel", U.level); u1(ps, "uBend", U.bend);
        u1(ps, "uSway", U.sway); u1(ps, "uDrive", U.drive); u1(ps, "uKick", U.kick); u1(ps, "uRing", U.ring);
        u1(ps, "uExtra", U.extra); u1(ps, "uCx", U.cx); u1(ps, "uStripe", U.stripe); u1(ps, "uTitleOn", U.titleOn);
        u3(ps, "uBands", U.bands); u3(ps, "uSunTop", U.sunTop); u3(ps, "uSunBot", U.sunBot); u3(ps, "uSunHot", U.sunHot); u3(ps, "uHalo", U.halo);
        { const gl::GLint l = loc(ps, "uSpec"); if (l >= 0) f_.glUniform1fv(l, 16, U.spec); }
        tri();
        // 2 glow
        use(pBloom_, fbBloom_, kQW, kQH);
        bindTex(pBloom_, "uScene", 0, txScene_);
        u2(pBloom_, "uRes", (float)kQW, (float)kQH);
        tri();
        // 3 tape, into the next texture; the last one is the afterglow's
        cur_ ^= 1;
        const Prog& pt = pTape_;
        use(pt, fbPic_[cur_], W, H);
        bindTex(pt, "uScene", 0, txScene_); bindTex(pt, "uBloom", 1, txBloom_); bindTex(pt, "uPrev", 2, txPic_[cur_ ^ 1]);
        u2(pt, "uRes", (float)W, (float)H);
        u1(pt, "uTime", T.time); u1(pt, "uSeed", T.seed); u1(pt, "uHor", T.hor);
        u1(pt, "uSnow", T.snow); u1(pt, "uHead", T.head); u1(pt, "uHaze", T.haze); u1(pt, "uDrop", T.drop); u1(pt, "uDropSeed", T.dropSeed);
        u1(pt, "uBandY", T.bandY); u1(pt, "uBandAmt", T.bandAmt);
        { const gl::GLint l = loc(pt, "uWarp"); if (l >= 0) f_.glUniform4fv(l, 1, T.warp); }
        u1(pt, "uFlutPh", T.flutPh); u1(pt, "uJit", T.jit); u1(pt, "uOff", T.off); u1(pt, "uChroma", T.chroma); u1(pt, "uSat", T.sat);
        u1(pt, "uSoft", T.soft); u1(pt, "uGhost", T.ghost); u1(pt, "uGhostDx", T.ghostDx); u1(pt, "uAzi", T.azi); u1(pt, "uMono", T.mono);
        u1(pt, "uMix", T.mix); u3(pt, "uTint", T.tint);
        u1(pt, "uHum", T.hum); u1(pt, "uHumY", T.humY); u1(pt, "uBuzz", T.buzz); u1(pt, "uCrk", T.crk); u1(pt, "uCrkSeed", T.crkSeed);
        u1(pt, "uWhistle", T.whistle); u1(pt, "uGain", T.gain); u1(pt, "uBloomAmt", T.bloomAmt); u1(pt, "uPersist", T.persist);
        u1(pt, "uPause", T.pause); u1(pt, "uPauseY", T.pauseY); u1(pt, "uCam", T.cam); u1(pt, "uScan", T.scan); u1(pt, "uVig", T.vig);
        u1(pt, "uField", T.field);
        tri();
        f_.glActiveTexture(gl::GL_TEXTURE0);
        composed_ = true;
    }

    // ---- the copy path: the picture read back, only the tiles that changed (all of them after restart())
    void frameRead()
    {
        const double t0 = clk();
        if (!composed_) return;
        rd_ ^= 1;
        use(pFinal_, fbD_[rd_], W, H);
        bindTex(pFinal_, "uTex", 0, txPic_[cur_]);
        u2(pFinal_, "uCanvas", (float)W, (float)H);
        tri();
        const double t1 = clk();
        tSubmit = t1 - t0;
        if (readAll_ || !tiles) readWhole();
        else readChanged();
        readAll_ = false;
        f_.glBindFramebuffer(gl::GL_FRAMEBUFFER, 0);
        tRead = clk() - t1;
    }
    void restart() { readAll_ = true; }
    // tests: the whole last picture as the copy path would have it
    void readFull(std::vector<uint32_t>& out)
    {
        out.assign((size_t)W * H, 0);
        f_.glBindFramebuffer(gl::GL_FRAMEBUFFER, fbD_[rd_]);
        f_.glPixelStorei(gl::GL_PACK_ALIGNMENT, 4);
        f_.glReadPixels(0, 0, W, H, gl::GL_RGBA, gl::GL_UNSIGNED_BYTE, out.data());
        f_.glBindFramebuffer(gl::GL_FRAMEBUFFER, 0);
    }

    // ---- zero copy: the plane's buffer as a render target (6.8 A2) ----------------------------------------
    // fd: a dma-buf of the plane's ARGB8888 buffer, bw x bh with this pitch (turned: bw = the canvas's
    // height). Imported, not owned: the caller closes its fd. turn: 0, 1 (rotation 270) or 2 (90).
    bool outInit(int fd, int bw, int bh, int pitch, int turn, std::string& why)
    {
        outShutdown();
        if (!ok_) { why = "no GPU"; return false; }
        if (!f_.eglCreateImageKHR || !f_.eglDestroyImageKHR || !f_.glEGLImageTargetTexture2DOES || !pOut_.p || !pCopy_.p)
        { why = "the driver has no EGL image import"; return false; }
        const char* ext = f_.eglQueryString(dpy_, gl::EGL_EXTENSIONS);
        if (!ext || !std::strstr(ext, "EGL_EXT_image_dma_buf_import")) { why = "no EGL_EXT_image_dma_buf_import"; return false; }
        const char* gext = (const char*)f_.glGetString(gl::GL_EXTENSIONS);
        if (!gext || !std::strstr(gext, "GL_OES_EGL_image")) { why = "no GL_OES_EGL_image"; return false; }
        const gl::EGLint at[] = {gl::EGL_WIDTH, bw, gl::EGL_HEIGHT, bh, gl::EGL_LINUX_DRM_FOURCC_EXT, 0x34325241 /* AR24 */,
                                 gl::EGL_DMA_BUF_PLANE0_FD_EXT, fd, gl::EGL_DMA_BUF_PLANE0_OFFSET_EXT, 0,
                                 gl::EGL_DMA_BUF_PLANE0_PITCH_EXT, pitch, gl::EGL_NONE};
        outImg_ = f_.eglCreateImageKHR(dpy_, nullptr, gl::EGL_LINUX_DMA_BUF_EXT, nullptr, at);
        if (!outImg_) { why = "eglCreateImageKHR(dma-buf) failed (" + hex(f_.eglGetError()) + ")"; outShutdown(); return false; }
        f_.glGenTextures(1, &outTx_);
        f_.glBindTexture(gl::GL_TEXTURE_2D, outTx_);
        f_.glEGLImageTargetTexture2DOES(gl::GL_TEXTURE_2D, outImg_);
        if (!target(outFb_, outTx_, why)) { why = "the plane's buffer as a render target: " + why; outShutdown(); return false; }
        return outCommon(bw, bh, turn, why);
    }
    // tests: a plain texture stands in for the plane's buffer (readOut reads it back)
    bool outInitPlain(int bw, int bh, int turn, std::string& why)
    {
        outShutdown();
        if (!ok_ || !pOut_.p || !pCopy_.p) { why = "no GPU or no output pass"; return false; }
        outTx_ = texture(bw, bh, false);
        if (!target(outFb_, outTx_, why)) { outShutdown(); return false; }
        return outCommon(bw, bh, turn, why);
    }
    void readOut(std::vector<uint32_t>& out)
    {
        out.assign((size_t)outBw_ * outBh_, 0);
        f_.glBindFramebuffer(gl::GL_FRAMEBUFFER, outFb_);
        f_.glPixelStorei(gl::GL_PACK_ALIGNMENT, 4);
        f_.glReadPixels(0, 0, outBw_, outBh_, gl::GL_RGBA, gl::GL_UNSIGNED_BYTE, out.data());
        f_.glBindFramebuffer(gl::GL_FRAMEBUFFER, 0);
    }
    void outShutdown()
    {
        if (!ctx_) return;
        if (outFb_) f_.glDeleteFramebuffers(1, &outFb_);
        if (outTx_) f_.glDeleteTextures(1, &outTx_);
        if (outImg_) f_.eglDestroyImageKHR(dpy_, outImg_);
        if (maskTx_) f_.glDeleteTextures(1, &maskTx_);
        if (stageFb_) f_.glDeleteFramebuffers(1, &stageFb_);
        if (stageTx_) f_.glDeleteTextures(1, &stageTx_);
        outFb_ = outTx_ = maskTx_ = stageFb_ = stageTx_ = 0; outImg_ = nullptr; outOk_ = false;
    }
    bool outReady() const { return outOk_; }

    // Pass 4: the last tape picture into the stage (rows with hidden[y] != 0 and the rectangle hole
    // see-through), then a wait for the GPU, so the copy after the vertical blank is all that is left.
    // Also redoes only this pass when a popup or a notice changes what is see-through.
    void stage(const uint8_t* hidden, const Rect& hole)
    {
        const double t0 = clk();
        if (!composed_) return;
        if (hidden && std::memcmp(hidden, mask_.data(), mask_.size()) != 0)
        {
            std::memcpy(mask_.data(), hidden, mask_.size());
            std::vector<uint8_t> m(mask_.size());
            maskAny_ = false;
            for (size_t i = 0; i < m.size(); ++i) { m[i] = mask_[i] ? 255 : 0; maskAny_ |= m[i] != 0; }
            f_.glActiveTexture(gl::GL_TEXTURE0);
            f_.glBindTexture(gl::GL_TEXTURE_2D, maskTx_);
            f_.glPixelStorei(gl::GL_UNPACK_ALIGNMENT, 1);
            f_.glTexSubImage2D(gl::GL_TEXTURE_2D, 0, 0, 0, H, 1, gl::GL_RED, gl::GL_UNSIGNED_BYTE, m.data());
        }
        use(pOut_, stageFb_, outBw_, outBh_);
        bindTex(pOut_, "uTex", 0, txPic_[cur_]);
        bindTex(pOut_, "uMask", 1, maskTx_);
        u2(pOut_, "uCanvas", (float)W, (float)H);
        { const gl::GLint l = loc(pOut_, "uTurn"); if (l >= 0) f_.glUniform1i(l, outTurn_); }
        { const gl::GLint l = loc(pOut_, "uMasked"); if (l >= 0) f_.glUniform1i(l, maskAny_ ? 1 : 0); }
        { const gl::GLint l = loc(pOut_, "uHole"); if (l >= 0) {
            if (hole.empty()) f_.glUniform4f(l, 0, 0, 0, 0);
            else f_.glUniform4f(l, (float)hole.x0, (float)hole.y0, (float)hole.x1, (float)hole.y1); } }
        tri();
        f_.glActiveTexture(gl::GL_TEXTURE0);
        f_.glBindFramebuffer(gl::GL_FRAMEBUFFER, 0);
        const double t1 = clk();
        tSubmit = t1 - t0;
        f_.glFinish();
        tRead = clk() - t1;   // (here: the wait for the GPU)
        staged_ = true;
    }
    bool staged() const { return staged_; }
    // Pass 5, right after the vertical blank: a clear and one draw into the plane's buffer, nothing between
    // them (Panfrost then skips loading the old picture). wait: return only once the copy is in the buffer
    // (before the plane is first shown); otherwise only sent.
    void copyStage(bool wait)
    {
        use(pCopy_, outFb_, outBw_, outBh_);
        bindTex(pCopy_, "uTex", 0, stageTx_);
        tri();
        f_.glBindFramebuffer(gl::GL_FRAMEBUFFER, 0);
        if (wait) f_.glFinish();
        else f_.glFlush();
    }

private:
    struct Prog { gl::GLuint p = 0; struct U { const char* name; gl::GLint at; }; std::vector<U> u; };
    GlFns f_;
    gl::EGLDisplay dpy_ = nullptr; gl::EGLContext ctx_ = nullptr;
    void* gbmDev_ = nullptr; int gbmFd_ = -1;
    std::string platform_;
    bool ok_ = false, readAll_ = true, composed_ = false, staged_ = false, outOk_ = false;
    int cur_ = 0, rd_ = 0;
    Prog pScene_[kLooks], pBloom_, pTape_, pOut_, pCopy_, pFinal_, pDiff_, pGather_;
    gl::GLuint vbCorner_ = 0, vbGather_ = 0, vaFull_ = 0, vaGather_ = 0;
    gl::GLuint txScene_ = 0, fbScene_ = 0, txBloom_ = 0, fbBloom_ = 0, txPic_[2] = {0, 0}, fbPic_[2] = {0, 0}, txTitle_ = 0;
    gl::GLuint txD_[2] = {0, 0}, fbD_[2] = {0, 0}, txT_ = 0, fbT_ = 0, txP_ = 0, fbP_ = 0;
    // zero copy
    gl::EGLImage outImg_ = nullptr;
    gl::GLuint outTx_ = 0, outFb_ = 0, maskTx_ = 0, stageTx_ = 0, stageFb_ = 0;
    int outBw_ = 0, outBh_ = 0, outTurn_ = 0;
    std::vector<uint8_t> mask_;
    bool maskAny_ = true;
    // the copy path's tiles
    static constexpr int kPackRow = 64;
    int PH = 0;
    std::vector<uint32_t> tileFlags_, packed_;
    std::vector<float> gather_;
    std::vector<int> changed_;

    static std::string hex(int v) { char b[16]; std::snprintf(b, sizeof b, "0x%x", v); return b; }
    static double clk() { timespec t; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t); return (double)t.tv_sec * 1e3 + t.tv_nsec * 1e-6; }

    bool openDisplay(std::string& why)
    {
        // Mesa's surfaceless platform finds the GPU's render node itself; GBM on a render node is the fallback.
        auto get = [&](gl::EGLenum plat, void* native) -> gl::EGLDisplay {
            if (f_.eglGetPlatformDisplay) return f_.eglGetPlatformDisplay(plat, native, nullptr);
            if (f_.eglGetPlatformDisplayEXT) return f_.eglGetPlatformDisplayEXT(plat, native, nullptr);
            return nullptr;
        };
        dpy_ = get(gl::EGL_PLATFORM_SURFACELESS_MESA, nullptr);
        gl::EGLint maj = 0, mi = 0;
        if (dpy_ && f_.eglInitialize(dpy_, &maj, &mi)) { platform_ = "surfaceless"; return true; }
        dpy_ = nullptr;
        if (f_.gbm_create_device)
            for (int i = 128; i < 132 && !dpy_; ++i)
            {
                char p[32]; std::snprintf(p, sizeof p, "/dev/dri/renderD%d", i);
                const int fd = open(p, O_RDWR | O_CLOEXEC);
                if (fd < 0) continue;
                void* dev = f_.gbm_create_device(fd);
                gl::EGLDisplay d = dev ? get(gl::EGL_PLATFORM_GBM_KHR, dev) : nullptr;
                if (d && f_.eglInitialize(d, &maj, &mi)) { dpy_ = d; gbmDev_ = dev; gbmFd_ = fd; platform_ = std::string("gbm ") + p; return true; }
                if (dev) f_.gbm_device_destroy(dev);
                close(fd);
            }
        why = "no EGL display (surfaceless or GBM)";
        return false;
    }

    gl::GLuint shader(gl::GLenum type, const char* src, const char* name, std::string& why)
    {
        const gl::GLuint s = f_.glCreateShader(type);
        f_.glShaderSource(s, 1, &src, nullptr);
        f_.glCompileShader(s);
        gl::GLint ok = 0; f_.glGetShaderiv(s, gl::GL_COMPILE_STATUS, &ok);
        if (!ok) { char log[512] = {}; f_.glGetShaderInfoLog(s, sizeof log, nullptr, log); why = std::string("shader ") + name + ": " + log; f_.glDeleteShader(s); return 0; }
        return s;
    }
    bool program(Prog& pr, const char* vs, const char* fs, const char* name, std::string& why)
    {
        const gl::GLuint v = shader(gl::GL_VERTEX_SHADER, vs, name, why), fr = v ? shader(gl::GL_FRAGMENT_SHADER, fs, name, why) : 0;
        if (!v || !fr) { if (v) f_.glDeleteShader(v); return false; }
        const gl::GLuint p = f_.glCreateProgram();
        f_.glAttachShader(p, v); f_.glAttachShader(p, fr);
        f_.glLinkProgram(p);
        f_.glDeleteShader(v); f_.glDeleteShader(fr);
        gl::GLint ok = 0; f_.glGetProgramiv(p, gl::GL_LINK_STATUS, &ok);
        if (!ok) { char log[512] = {}; f_.glGetProgramInfoLog(p, sizeof log, nullptr, log); why = std::string("link ") + name + ": " + log; f_.glDeleteProgram(p); return false; }
        pr.p = p;
        pr.u.clear();
        return true;
    }
    // a uniform's location, looked up once per program (name: a string literal)
    gl::GLint loc(const Prog& pr, const char* name)
    {
        Prog& p = const_cast<Prog&>(pr);
        for (const Prog::U& u : p.u) if (u.name == name) return u.at;
        const gl::GLint at = f_.glGetUniformLocation(p.p, name);
        p.u.push_back({name, at});
        return at;
    }
    void u1(const Prog& p, const char* n, float v) { const gl::GLint l = loc(p, n); if (l >= 0) f_.glUniform1f(l, v); }
    void u2(const Prog& p, const char* n, float a, float b) { const gl::GLint l = loc(p, n); if (l >= 0) f_.glUniform2f(l, a, b); }
    void u3(const Prog& p, const char* n, const float* v) { const gl::GLint l = loc(p, n); if (l >= 0) f_.glUniform3fv(l, 1, v); }
    void bindTex(const Prog& p, const char* n, int unit, gl::GLuint tex)
    {
        f_.glActiveTexture(gl::GL_TEXTURE0 + (gl::GLenum)unit);
        f_.glBindTexture(gl::GL_TEXTURE_2D, tex);
        const gl::GLint l = loc(p, n);
        if (l >= 0) f_.glUniform1i(l, unit);
    }

    bool buildPrograms(std::string& why)
    {
        using namespace shd;
        if (!program(pBloom_, kVs, kBloom, "bloom", why)) return false;
        if (!program(pTape_, kVs, kTape, "tape", why)) return false;
        if (!program(pFinal_, kVs, kFinalFs, "final", why)) return false;
        {
            std::string w;   // the zero-copy passes: without them, the copy path
            if (!program(pOut_, kVs, kOutFs, "out", w) || !program(pCopy_, kVs, kCopy, "copy", w)) { pOut_ = Prog(); pCopy_ = Prog(); }
        }
        {
            // the changed tiles: without them (a driver that will not build these), every frame is read back whole
            std::string w;
            tiles = program(pDiff_, kVs, kDiffFs, "diff", w) && program(pGather_, kGatherVs, kGatherFs, "gather", w);
            if (!tiles) tilesWhy = w;
        }
        const float corners[8] = {-1, -1, 1, -1, -1, 1, 1, 1};
        gl::GLuint b[2]; f_.glGenBuffers(2, b);
        vbCorner_ = b[0]; vbGather_ = b[1];
        f_.glBindBuffer(gl::GL_ARRAY_BUFFER, vbCorner_);
        f_.glBufferData(gl::GL_ARRAY_BUFFER, sizeof corners, corners, gl::GL_STATIC_DRAW);
        gl::GLuint va[2]; f_.glGenVertexArrays(2, va);
        vaFull_ = va[0]; vaGather_ = va[1];
        // the mockup's passes need no vertex data (gl_VertexID); the gather pass has its instances
        f_.glBindVertexArray(vaGather_);
        f_.glBindBuffer(gl::GL_ARRAY_BUFFER, vbCorner_);
        f_.glEnableVertexAttribArray(0);
        f_.glVertexAttribPointer(0, 2, gl::GL_FLOAT, gl::GL_FALSE, 8, nullptr);
        f_.glBindBuffer(gl::GL_ARRAY_BUFFER, vbGather_);
        f_.glEnableVertexAttribArray(1);
        f_.glVertexAttribPointer(1, 4, gl::GL_FLOAT, gl::GL_FALSE, 16, nullptr);
        f_.glVertexAttribDivisor(1, 1);
        f_.glBindVertexArray(0);
        return f_.glGetError() == 0 || (why = "GL error setting up buffers", false);
    }

    void sizes()
    {
        TW = (W + kTile - 1) / kTile; TH = (H + kTile - 1) / kTile;
        PH = ((TW * TH + kPackRow - 1) / kPackRow) * kTile;
        pic.assign((size_t)W * H, 0);
        dirtyTiles.assign((size_t)TW * TH, 0);
        tileFlags_.assign((size_t)TW * TH, 0);
        packed_.assign((size_t)kPackRow * kTile * PH, 0);
    }
    void deleteTargets()
    {
        for (gl::GLuint* fb : {&fbScene_, &fbBloom_, &fbPic_[0], &fbPic_[1], &fbD_[0], &fbD_[1], &fbT_, &fbP_}) if (*fb) { f_.glDeleteFramebuffers(1, fb); *fb = 0; }
        for (gl::GLuint* tx : {&txScene_, &txBloom_, &txPic_[0], &txPic_[1], &txD_[0], &txD_[1], &txT_, &txP_}) if (*tx) { f_.glDeleteTextures(1, tx); *tx = 0; }
    }
    gl::GLuint texture(int w, int h, bool linear)
    {
        gl::GLuint t = 0; f_.glGenTextures(1, &t);
        f_.glBindTexture(gl::GL_TEXTURE_2D, t);
        f_.glTexStorage2D(gl::GL_TEXTURE_2D, 1, gl::GL_RGBA8, w, h);
        f_.glTexParameteri(gl::GL_TEXTURE_2D, gl::GL_TEXTURE_MIN_FILTER, linear ? gl::GL_LINEAR : gl::GL_NEAREST);
        f_.glTexParameteri(gl::GL_TEXTURE_2D, gl::GL_TEXTURE_MAG_FILTER, linear ? gl::GL_LINEAR : gl::GL_NEAREST);
        f_.glTexParameteri(gl::GL_TEXTURE_2D, gl::GL_TEXTURE_WRAP_S, gl::GL_CLAMP_TO_EDGE);
        f_.glTexParameteri(gl::GL_TEXTURE_2D, gl::GL_TEXTURE_WRAP_T, gl::GL_CLAMP_TO_EDGE);
        return t;
    }
    bool target(gl::GLuint& fb, gl::GLuint tx, std::string& why)
    {
        f_.glGenFramebuffers(1, &fb);
        f_.glBindFramebuffer(gl::GL_FRAMEBUFFER, fb);
        f_.glFramebufferTexture2D(gl::GL_FRAMEBUFFER, gl::GL_COLOR_ATTACHMENT0, gl::GL_TEXTURE_2D, tx, 0);
        if (f_.glCheckFramebufferStatus(gl::GL_FRAMEBUFFER) != gl::GL_FRAMEBUFFER_COMPLETE) { why = "framebuffer incomplete"; return false; }
        f_.glClearColor(0, 0, 0, 1);
        f_.glClear(gl::GL_COLOR_BUFFER_BIT);
        return true;
    }
    bool buildTargets(std::string& why)
    {
        // as the mockup's targets: linear filtering (the tape pass samples between pixels)
        txScene_ = texture(W, H, true); txBloom_ = texture(kQW, kQH, true);
        txPic_[0] = texture(W, H, true); txPic_[1] = texture(W, H, true);
        txD_[0] = texture(W, H, false); txD_[1] = texture(W, H, false);
        txT_ = texture(TW, TH, false); txP_ = texture(kPackRow * kTile, PH, false);
        txTitle_ = texture(W, H, true);
        if (!target(fbScene_, txScene_, why) || !target(fbBloom_, txBloom_, why) || !target(fbPic_[0], txPic_[0], why)
            || !target(fbPic_[1], txPic_[1], why) || !target(fbD_[0], txD_[0], why) || !target(fbD_[1], txD_[1], why)
            || !target(fbT_, txT_, why) || !target(fbP_, txP_, why)) return false;
        f_.glBindFramebuffer(gl::GL_FRAMEBUFFER, 0);
        f_.glDisable(gl::GL_DITHER);
        f_.glDisable(gl::GL_DEPTH_TEST);
        f_.glDisable(gl::GL_SCISSOR_TEST);
        setTitle(nullptr);
        return f_.glGetError() == 0 || (why = "GL error setting up targets", false);
    }
    bool outCommon(int bw, int bh, int turn, std::string& why)
    {
        stageTx_ = texture(bw, bh, false);
        if (!target(stageFb_, stageTx_, why)) { why = "the off-screen stage: " + why; outShutdown(); return false; }
        maskTx_ = 0; f_.glGenTextures(1, &maskTx_);
        f_.glBindTexture(gl::GL_TEXTURE_2D, maskTx_);
        f_.glTexStorage2D(gl::GL_TEXTURE_2D, 1, gl::GL_R8, H, 1);
        f_.glTexParameteri(gl::GL_TEXTURE_2D, gl::GL_TEXTURE_MIN_FILTER, gl::GL_NEAREST);
        f_.glTexParameteri(gl::GL_TEXTURE_2D, gl::GL_TEXTURE_MAG_FILTER, gl::GL_NEAREST);
        mask_.assign((size_t)H, 0xFF);   // (uploaded at the first stage)
        maskAny_ = true;
        outBw_ = bw; outBh_ = bh; outTurn_ = turn; staged_ = false;
        f_.glBindFramebuffer(gl::GL_FRAMEBUFFER, 0);
        if (f_.glGetError() != 0) { why = "GL error importing the plane's buffer"; outShutdown(); return false; }
        outOk_ = true;
        return true;
    }

    // Every target is cleared before its pass draws it (Mali is a tiler: no load of the old picture).
    void use(const Prog& pr, gl::GLuint fb, int w, int h)
    {
        f_.glBindFramebuffer(gl::GL_FRAMEBUFFER, fb);
        f_.glViewport(0, 0, w, h);
        f_.glClearColor(0, 0, 0, 1);
        f_.glClear(gl::GL_COLOR_BUFFER_BIT);
        f_.glUseProgram(pr.p);
    }
    // the mockup's full-screen triangle (gl_VertexID, no vertex data)
    void tri() { f_.glBindVertexArray(vaFull_); f_.glDrawArrays(gl::GL_TRIANGLES, 0, 3); f_.glBindVertexArray(0); }

    void readWhole()
    {
        f_.glBindFramebuffer(gl::GL_FRAMEBUFFER, fbD_[rd_]);
        f_.glPixelStorei(gl::GL_PACK_ALIGNMENT, 4);
        f_.glReadPixels(0, 0, W, H, gl::GL_RGBA, gl::GL_UNSIGNED_BYTE, pic.data());
        std::fill(dirtyTiles.begin(), dirtyTiles.end(), 1);
        readPx = (long)W * H;
    }
    void readChanged()
    {
        f_.glBindFramebuffer(gl::GL_FRAMEBUFFER, fbT_);
        f_.glViewport(0, 0, TW, TH);
        f_.glClear(gl::GL_COLOR_BUFFER_BIT);
        f_.glUseProgram(pDiff_.p);
        bindTex(pDiff_, "uA", 0, txD_[rd_]);
        bindTex(pDiff_, "uB", 1, txD_[rd_ ^ 1]);
        u2(pDiff_, "uSize", (float)W, (float)H);
        tri();
        f_.glActiveTexture(gl::GL_TEXTURE0);
        f_.glPixelStorei(gl::GL_PACK_ALIGNMENT, 4);
        f_.glReadPixels(0, 0, TW, TH, gl::GL_RGBA, gl::GL_UNSIGNED_BYTE, tileFlags_.data());
        readPx = (long)TW * TH;
        changed_.clear(); gather_.clear();
        for (int ty = 0; ty < TH; ++ty)
            for (int tx = 0; tx < TW; ++tx)
            {
                const size_t i = (size_t)ty * TW + tx;
                dirtyTiles[i] = tileFlags_[i] != 0;
                if (!dirtyTiles[i]) continue;
                const int k = (int)changed_.size();
                changed_.push_back((int)i);
                const float v[4] = {(float)(k % kPackRow * kTile), (float)(k / kPackRow * kTile), (float)(tx * kTile), (float)(ty * kTile)};
                gather_.insert(gather_.end(), v, v + 4);
            }
        if (changed_.empty()) return;
        const int n = (int)changed_.size();
        const int rows = (n + kPackRow - 1) / kPackRow * kTile;
        const int pw = kPackRow * kTile;
        f_.glBindFramebuffer(gl::GL_FRAMEBUFFER, fbP_);
        f_.glViewport(0, 0, pw, PH);
        f_.glClear(gl::GL_COLOR_BUFFER_BIT);
        f_.glUseProgram(pGather_.p);
        u2(pGather_, "uSize", (float)pw, (float)PH);
        bindTex(pGather_, "uSrc", 0, txD_[rd_]);
        f_.glBindBuffer(gl::GL_ARRAY_BUFFER, vbGather_);
        f_.glBufferData(gl::GL_ARRAY_BUFFER, (gl::GLsizeiptr)(gather_.size() * 4), gather_.data(), gl::GL_STREAM_DRAW);
        f_.glBindVertexArray(vaGather_);
        f_.glDrawArraysInstanced(gl::GL_TRIANGLE_STRIP, 0, 4, n);
        f_.glBindVertexArray(0);
        // a part row of tiles is read whole: a call less, and at most kPackRow - 1 tiles more
        f_.glReadPixels(0, 0, pw, rows, gl::GL_RGBA, gl::GL_UNSIGNED_BYTE, packed_.data());
        readPx += (long)pw * rows;
        for (int k = 0; k < n; ++k)
        {
            const int tx = changed_[(size_t)k] % TW, ty = changed_[(size_t)k] / TW;
            const int x0 = tx * kTile, w = std::min(kTile, W - x0);
            const uint32_t* s = &packed_[(size_t)(k / kPackRow * kTile) * pw + (size_t)(k % kPackRow * kTile)];
            for (int j = 0; j < kTile && ty * kTile + j < H; ++j)
                std::memcpy(&pic[(size_t)(ty * kTile + j) * W + x0], s + (size_t)j * pw, (size_t)w * 4);
        }
    }
};

#endif // __linux__

} // namespace gv
