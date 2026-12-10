// gen_didje_art.cpp - Procedural Calibrated-Abyss FBM backdrops, 48 rhythm-barcode pads,
//                     9 direct-tap division buttons, icon switches & live Aether visualizers.
//
// SPDX-License-Identifier: MIT
//
// Writes raw RGBA8 buffers (.rgba: u32 width, u32 height, width*height*4 bytes)
// consumed by make_didje_skin.py to write compressed PNGs via Python stdlib zlib.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace {

constexpr float kPi = 3.14159265358979323846f;

inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline float smoothstep(float e0, float e1, float x)
{
    const float t = clampf((x - e0) / (e1 - e0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// 4x4 Bayer matrix normalized to [-0.5, +0.5] to eliminate 8-bit dark gradient banding
inline float bayer4x4(int x, int y)
{
    static constexpr int kM[16] = {
         0,  8,  2, 10,
        12,  4, 14,  6,
         3, 11,  1,  9,
        15,  7, 13,  5
    };
    return ((float)kM[((y & 3) << 2) | (x & 3)] + 0.5f) * (1.0f / 16.0f) - 0.5f;
}

inline uint32_t hash2(int x, int y, uint32_t seed)
{
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

inline float vnoise(float x, float y, uint32_t seed)
{
    const int ix = (int)std::floor(x);
    const int iy = (int)std::floor(y);
    const float fx = x - (float)ix;
    const float fy = y - (float)iy;
    const float ux = fx * fx * (3.0f - 2.0f * fx);
    const float uy = fy * fy * (3.0f - 2.0f * fy);

    auto rnd = [&](int gx, int gy) {
        return (float)(hash2(gx, gy, seed) & 0xFFFFu) * (1.0f / 65535.0f);
    };
    const float a = rnd(ix, iy);
    const float b = rnd(ix + 1, iy);
    const float c = rnd(ix, iy + 1);
    const float d = rnd(ix + 1, iy + 1);
    return (a + (b - a) * ux) + ((c - a) + (a - b - c + d) * ux) * uy;
}

inline float fbm(float x, float y, uint32_t seed)
{
    float sum = 0.0f, amp = 0.5f;
    for (int i = 0; i < 5; ++i) {
        sum += amp * vnoise(x, y, seed + (uint32_t)i * 101u);
        x = x * 2.03f + 13.7f;
        y = y * 2.01f + 7.3f;
        amp *= 0.5f;
    }
    return sum;
}

// Domain-warped organic eucalyptus grain + bioluminescent mist
inline float eucalyptusField(float nx, float ny, uint32_t seed, float& warpOut)
{
    const float wx = fbm(nx * 2.6f, ny * 3.8f, seed);
    const float wy = fbm(nx * 2.4f + 5.2f, ny * 3.6f + 1.9f, seed + 17u);
    const float grain = fbm(nx * 3.2f + 1.4f * wx, ny * 11.5f + 2.1f * wy, seed + 53u);
    warpOut = wx * 0.6f + wy * 0.4f;
    return grain;
}

inline float sdRoundBox(float px, float py, float cx, float cy, float hx, float hy, float r)
{
    const float dx = std::fabs(px - cx) - (hx - r);
    const float dy = std::fabs(py - cy) - (hy - r);
    const float ox = std::max(dx, 0.0f);
    const float oy = std::max(dy, 0.0f);
    return std::sqrt(ox * ox + oy * oy) + std::min(std::max(dx, dy), 0.0f) - r;
}

bool writeRaw(const std::string& path, int w, int h, const std::vector<uint8_t>& rgba)
{
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return false;
    const uint32_t uw = (uint32_t)w, uh = (uint32_t)h;
    std::fwrite(&uw, 4, 1, f);
    std::fwrite(&uh, 4, 1, f);
    std::fwrite(rgba.data(), 1, rgba.size(), f);
    std::fclose(f);
    return true;
}

enum class BgLayout { Full4Rows = 0, ScopeBottomRow = 1, PatternGridTop3 = 2, SampleGridTop3 = 3 };

void renderBackdrop(const std::string& outPath, uint32_t seed, float tealWeight, float amberWeight, BgLayout layout)
{
    constexpr int W = 1280, H = 628;
    std::vector<uint8_t> img((size_t)(W * H * 4), 255);

    static constexpr float kRowCy[4] = { 98.5f, 249.5f, 399.5f, 550.5f };
    static constexpr float kColCx[4] = { 162.0f, 482.0f, 802.0f, 1122.0f };

    for (int y = 0; y < H; ++y) {
        const float ny = (float)y / (float)H;
        for (int x = 0; x < W; ++x) {
            const float nx = (float)x / (float)W;
            float warp = 0.0f;
            const float grain = eucalyptusField(nx, ny, seed, warp);

            float r = 8.0f  + 7.5f * grain + 3.0f * warp;
            float g = 10.5f + 9.5f * grain + 4.5f * warp;
            float b = 14.5f + 12.0f * grain + 6.5f * warp;

            const float vein = smoothstep(0.54f, 0.84f, grain);
            const float radial = std::exp(-2.6f * ((nx - 0.5f) * (nx - 0.5f) + (ny - 0.52f) * (ny - 0.52f)));
            r += vein * radial * (26.0f * amberWeight + 3.0f * tealWeight);
            g += vein * radial * (14.0f * amberWeight + 24.0f * tealWeight);
            b += vein * radial * (4.0f  * amberWeight + 22.0f * tealWeight);

            if (y < 30) {
                const float hdr = smoothstep(30.0f, 24.0f, (float)y);
                r *= (1.0f - 0.32f * hdr);
                g *= (1.0f - 0.30f * hdr);
                b *= (1.0f - 0.26f * hdr);
                if (y == 29) {
                    r += 10.0f * tealWeight;
                    g += 28.0f * tealWeight;
                    b += 26.0f * tealWeight;
                }
            }

            // Recessed control slots for active knob/fader/switch rows
            for (int row = 0; row < 4; ++row) {
                if (layout == BgLayout::ScopeBottomRow && row == 3) continue;
                if ((layout == BgLayout::PatternGridTop3 || layout == BgLayout::SampleGridTop3) && row < 3) continue;
                if (std::fabs((float)y - kRowCy[row]) > 68.0f) continue;
                for (int col = 0; col < 4; ++col) {
                    if (std::fabs((float)x - kColCx[col]) > 146.0f) continue;
                    const float d = sdRoundBox((float)x, (float)y, kColCx[col], kRowCy[row], 139.0f, 54.0f, 9.0f);
                    if (d < 1.5f) {
                        const float inside = smoothstep(1.0f, -2.5f, d);
                        r = r * (1.0f - 0.45f * inside) + 12.5f * 0.45f * inside;
                        g = g * (1.0f - 0.45f * inside) + 17.0f * 0.45f * inside;
                        b = b * (1.0f - 0.45f * inside) + 23.0f * 0.45f * inside;
                        const float edge = std::exp(-d * d * 1.4f);
                        const float vy = ((float)y - kRowCy[row]) / 54.0f;
                        const float rim = edge * vy * 7.5f;
                        r += rim * 0.6f;
                        g += rim * 1.0f;
                        b += rim * 1.1f;
                    }
                }
            }

            if (layout == BgLayout::PatternGridTop3) {
                // 1. Recessed housing tray behind the 4x3 Pattern Sub-Page Matrix (y = 30..288)
                if (y >= 24 && y <= 295) {
                    const float d = sdRoundBox((float)x, (float)y, 640.0f, 159.0f, 621.0f, 134.0f, 11.0f);
                    if (d < 2.0f) {
                        const float inside = smoothstep(1.5f, -2.5f, d);
                        r = r * (1.0f - 0.55f * inside) + 6.5f * 0.55f * inside;
                        g = g * (1.0f - 0.55f * inside) + 9.0f * 0.55f * inside;
                        b = b * (1.0f - 0.55f * inside) + 13.0f * 0.55f * inside;
                        const float edge = std::exp(-d * d * 1.2f);
                        r += edge * 3.0f; g += edge * 18.0f; b += edge * 18.0f;
                    }
                }
                // 2. Recessed Full-Width Tall Direct-Tap Division Rail (y = 294..384)
                if (y >= 290 && y <= 388) {
                    const float d = sdRoundBox((float)x, (float)y, 640.0f, 339.0f, 621.0f, 45.0f, 9.5f);
                    if (d < 2.0f) {
                        const float inside = smoothstep(1.5f, -2.0f, d);
                        r = r * (1.0f - 0.62f * inside) + 6.8f * 0.62f * inside;
                        g = g * (1.0f - 0.62f * inside) + 9.8f * 0.62f * inside;
                        b = b * (1.0f - 0.62f * inside) + 14.2f * 0.62f * inside;
                        const float edge = std::exp(-d * d * 1.3f);
                        r += edge * 3.0f; g += edge * 18.0f; b += edge * 18.0f;
                    }
                }
                // 3. Obsidian 16-Step Playhead & Live Vowel Tracker Bay (y = 389..477, safely above Q-Link rect y=487)
                if (y >= 387 && y <= 480) {
                    const float d = sdRoundBox((float)x, (float)y, 640.0f, 433.0f, 621.0f, 44.0f, 9.0f);
                    if (d < 2.0f) {
                        const float inside = smoothstep(1.5f, -2.0f, d);
                        r = r * (1.0f - 0.78f * inside) + 5.5f * 0.78f * inside;
                        g = g * (1.0f - 0.78f * inside) + 8.0f * 0.78f * inside;
                        b = b * (1.0f - 0.78f * inside) + 11.5f * 0.78f * inside;
                        const float edge = std::exp(-d * d * 1.2f);
                        r += edge * 4.0f; g += edge * 24.0f; b += edge * 22.0f;
                    }
                }
            }

            if (layout == BgLayout::SampleGridTop3) {
                // 1. Recessed housing tray behind OFF bar + 4x4 Sample Slot Matrix (y = 24..351)
                if (y >= 22 && y <= 353) {
                    const float d = sdRoundBox((float)x, (float)y, 640.0f, 187.5f, 621.0f, 163.5f, 11.0f);
                    if (d < 2.0f) {
                        const float inside = smoothstep(1.5f, -2.5f, d);
                        r = r * (1.0f - 0.56f * inside) + 6.5f * 0.56f * inside;
                        g = g * (1.0f - 0.56f * inside) + 9.2f * 0.56f * inside;
                        b = b * (1.0f - 0.56f * inside) + 13.5f * 0.56f * inside;
                        const float edge = std::exp(-d * d * 1.2f);
                        r += edge * 4.0f; g += edge * 18.0f; b += edge * 20.0f;
                    }
                }
                // 2. Recessed tray behind Route / Mode / Pitch Direct-Tap Strip (y = 359..462, safely above Q-Link rect y=487)
                if (y >= 357 && y <= 465) {
                    const float d = sdRoundBox((float)x, (float)y, 640.0f, 410.5f, 621.0f, 51.5f, 9.5f);
                    if (d < 2.0f) {
                        const float inside = smoothstep(1.5f, -2.0f, d);
                        r = r * (1.0f - 0.64f * inside) + 6.8f * 0.64f * inside;
                        g = g * (1.0f - 0.64f * inside) + 9.8f * 0.64f * inside;
                        b = b * (1.0f - 0.64f * inside) + 14.2f * 0.64f * inside;
                        const float edge = std::exp(-d * d * 1.3f);
                        r += edge * 5.0f; g += edge * 18.0f; b += edge * 18.0f;
                    }
                }
            }

            // Dedicated Row 4 Obsidian Visualizer Bay on GROOVE & SPACE tabs
            if (layout == BgLayout::ScopeBottomRow && y >= 486 && y <= 612) {
                const float d = sdRoundBox((float)x, (float)y, 640.0f, 548.0f, 617.0f, 54.0f, 10.0f);
                if (d < 2.0f) {
                    const float inside = smoothstep(1.5f, -2.0f, d);
                    r = r * (1.0f - 0.78f * inside) + 5.5f * 0.78f * inside;
                    g = g * (1.0f - 0.78f * inside) + 8.0f * 0.78f * inside;
                    b = b * (1.0f - 0.78f * inside) + 11.5f * 0.78f * inside;

                    if (inside > 0.8f) {
                        for (int k = 0; k < 5; ++k) {
                            const float gx = 95.0f + (float)k * (1090.0f / 4.0f);
                            const float dx = std::fabs((float)x - gx);
                            if (dx < 1.2f) {
                                const float line = (1.2f - dx) * 0.85f;
                                r += 6.0f * line;
                                g += 22.0f * line;
                                b += 22.0f * line;
                            }
                        }
                        const float dy = std::fabs((float)y - 548.0f);
                        if (dy < 1.0f) {
                            r += 4.0f; g += 12.0f; b += 14.0f;
                        }
                    }

                    const float edge = std::exp(-d * d * 1.2f);
                    r += edge * 4.0f;
                    g += edge * 26.0f;
                    b += edge * 24.0f;
                }
            }

            const float dither = bayer4x4(x, y);
            const size_t idx = ((size_t)y * W + (size_t)x) * 4u;
            img[idx + 0] = (uint8_t)clampf(r + dither, 0.0f, 255.0f);
            img[idx + 1] = (uint8_t)clampf(g + dither, 0.0f, 255.0f);
            img[idx + 2] = (uint8_t)clampf(b + dither, 0.0f, 255.0f);
            img[idx + 3] = 255u;
        }
    }

    writeRaw(outPath, W, H, img);
}

// Mirror of Didje.cpp's 48 phrase definitions so every pad renders its true step barcode & sniff markers
struct PadPhrase {
    uint8_t length;
    uint8_t accent[16];
    uint8_t vowel[16];
    uint16_t sniffMask;
};

static constexpr PadPhrase kPadPhrases[48] = {
    // 0..23: v1.2 Core Patterns
    {  1, {10},                                                 {10},                                                 0x0000u },
    {  8, {10, 4, 8, 9, 6, 3, 9, 7},                            { 8, 3, 9,10, 4, 2, 7, 9},                            0x0088u },
    {  4, {10, 7, 9, 3},                                        { 9, 5,10, 1},                                        0x0008u },
    {  4, { 9, 3, 6,10},                                        { 7, 2, 5,10},                                        0x0008u },
    {  3, {10, 6, 8},                                           {10, 4, 7},                                           0x0004u },
    {  4, { 2, 9, 8,10},                                        { 1, 8, 7,10},                                        0x0008u },
    {  8, {10, 0, 5, 8, 3, 9, 0, 7},                            { 9, 2, 4, 8, 2,10, 3, 6},                            0x0080u },
    { 12, {10, 3, 6, 9, 4, 7,10, 3, 8, 9, 4, 6},                {10, 2, 5, 8, 3, 6, 9, 2, 7,10, 3, 5},                0x0840u },
    {  8, {10, 2, 9, 8, 2,10, 8, 3},                            {10, 1, 8, 6, 1, 9, 7, 2},                            0x0080u },
    { 16, {10, 2, 8, 3, 9, 2, 8, 4,10, 2, 9, 3, 8, 2, 9, 5},    { 9, 2, 7, 3,10, 2, 6, 4, 9, 2, 8, 3, 7, 2,10, 5},    0x8080u },
    {  4, {10, 8, 9, 7},                                        {10, 6, 9, 5},                                        0x0008u },
    {  4, {10, 8, 4, 9},                                        { 9,10, 3, 7},                                        0x0004u },
    {  8, {10, 9, 2, 0, 8,10, 3, 0},                            {10, 8, 2, 0, 7,10, 3, 1},                            0x0040u },
    {  8, { 8, 9,10, 9, 7, 4, 2, 0},                            { 6, 8,10, 9, 7, 4, 2, 0},                            0x0080u },
    {  2, {10, 5},                                              { 8, 3},                                              0x0000u },
    {  8, {10, 0, 9,10, 0, 8, 4,10},                            {10, 1, 8,10, 1, 9, 3,10},                            0x0080u },
    {  8, {10, 0, 8, 0,10, 9, 0, 8},                            {10, 0, 7, 0, 9,10, 0, 8},                            0x0020u },
    {  4, { 2,10, 3, 9},                                        { 1,10, 2, 8},                                        0x0008u },
    { 16, {10, 0, 4, 9, 0, 3,10, 0, 6, 9, 0, 4,10, 0, 8, 5},    { 9, 1, 3,10, 1, 2, 9, 1, 5, 8, 1, 4,10, 1, 7, 5},    0x8400u },
    { 16, {10, 5, 8, 6, 9, 4,10, 8, 9, 5, 8, 7,10, 9, 7,10},    { 7, 3, 8, 4, 9, 2,10, 6, 8, 3, 7, 5,10, 9, 6,10},    0x8080u },
    {  4, { 6, 9,10, 4},                                        { 4, 8,10, 3},                                        0x0008u },
    {  2, { 9,10},                                              { 8,10},                                              0x0002u },
    {  8, { 9, 9, 9, 9, 9, 9, 9,10},                            { 0, 5,10, 3, 8, 2, 9, 6},                            0x0080u },
    {  8, { 9, 6, 8, 5,10, 4, 9, 7},                            { 8, 4, 9, 3,10, 2, 7, 6},                            0x0044u },
    // 24..47: v1.3 Expanded Sub-Pages
    {  8, {10, 8, 9, 7,10, 6, 9, 8},                            { 9, 6, 8, 5,10, 4, 8, 9},                            0x0088u },
    {  8, {10, 5, 4, 9, 8, 7, 5, 9},                            { 8, 3, 2, 9, 7, 6, 3,10},                            0x00C6u },
    {  4, { 0, 5, 9,10},                                        { 0, 4, 8,10},                                        0x0008u },
    {  6, { 1, 9, 8,10, 7, 9},                                  { 1, 8, 6,10, 5, 9},                                  0x0020u },
    {  8, {10, 3, 5,10, 3, 6,10, 7},                            {10, 2, 4, 9, 2, 5,10, 6},                            0x0080u },
    {  8, { 2, 7, 9, 6, 2, 8,10, 7},                            { 1, 5, 7, 4, 1, 6, 9, 5},                            0x0080u },
    { 16, { 9, 3, 7,10, 2, 8, 6, 9, 9, 3, 8,10, 4, 9, 7,10},    { 8, 2, 6,10, 1, 7, 4, 8, 8, 2, 7,10, 3, 8, 6,10},    0x8080u },
    { 16, {10, 0, 7,10, 0, 9, 0, 8,10, 6, 0,10, 8, 0, 9,10},    {10, 0, 5, 9, 0,10, 0, 6, 9, 4, 0,10, 7, 0, 8,10},    0x8200u },
    { 16, { 2, 9, 8, 9, 2, 9, 8,10, 2, 9, 8, 9,10, 9,10,10},    { 1, 7, 6, 8, 1, 7, 6, 9, 1, 8, 7, 8,10, 8, 9,10},    0x9000u },
    { 16, {10, 2, 3, 9, 2, 3,10, 2, 3, 4, 9, 2, 3,10, 4, 6},    { 9, 2, 3, 8, 2, 3,10, 2, 3, 4, 8, 2, 3, 9, 4, 6},    0x8400u },
    {  7, {10, 4, 9, 4,10, 6, 8},                               { 9, 3, 8, 3,10, 5, 7},                               0x0040u },
    { 16, {10, 4, 9, 8, 3,10, 7, 9, 4,10, 8, 3, 9, 8,10, 5},    { 9, 3, 8, 7, 2,10, 6, 8, 3, 9, 7, 2, 8, 7,10, 4},    0x8220u },
    { 16, {10, 6, 0, 3, 0, 0, 8, 4, 0, 5,10, 7, 0, 3, 8, 5},    { 9, 5, 0, 2, 0, 0, 8, 3, 0, 4,10, 6, 0, 2, 9, 4},    0x4080u },
    {  8, {10, 5, 2, 0,10, 8, 4, 7},                            { 8, 4, 1, 0,10, 9, 3, 6},                            0x0080u },
    {  8, { 8, 8, 9, 9,10, 9, 9, 8},                            { 0, 3, 5, 8,10, 8, 5, 3},                            0x0000u },
    {  8, {10, 6, 9, 4,10, 7, 8, 5},                            { 1, 8, 5,10, 0, 9, 4, 7},                            0x0088u },
    {  8, { 8, 8, 9, 9, 9, 9,10,10},                            { 0, 1, 3, 4, 6, 7, 9,10},                            0x0080u },
    { 16, {10, 9, 0,10, 9, 0,10, 0,10, 9, 0,10, 0,10, 0,10},    { 8, 7, 0, 9, 7, 0,10, 0, 8, 7, 0, 9, 0,10, 0,10},    0x8000u },
    {  8, { 2, 3, 4, 6, 7, 8, 9,10},                            { 1, 2, 3, 5, 6, 8, 9,10},                            0x0080u },
    {  8, {10, 6, 9, 6,10, 7, 9, 7},                            { 9, 3, 8, 3,10, 4, 8, 4},                            0x00AAu },
    {  8, { 9, 9, 8, 9, 9,10, 8, 9},                            { 0,10, 1, 9, 2,10, 0, 8},                            0x0080u },
    {  4, { 8, 7, 7,10},                                        { 0, 1, 2,10},                                        0x0008u },
    { 12, {10, 7, 5, 3, 9, 6, 4, 2,10, 8, 6, 4},                { 2, 4, 6, 8, 3, 5, 7, 9, 1, 5, 8,10},                0x0808u },
    {  8, {10, 9, 8, 7, 6, 5, 4, 3},                            {10, 9, 7, 6, 5, 4, 2, 1},                            0x0080u },
};

struct PadLabel {
    const char* title;
    const char* badge;
};

static constexpr PadLabel kPadLabels[48] = {
    { "PULSE",          "01 ~ 1 ST"  }, { "AETHER DIGIRI",  "02 ~ 8 ST"  },
    { "WAKATA ROLL",    "03 ~ 4 ST"  }, { "INHALE SNIFF",   "04 ~ 4 ST"  },
    { "TRIPLET WHIP",   "05 ~ 3 ST"  }, { "PSY GALLOP",     "06 ~ 4 ST"  },
    { "TRIP-HOP SWAY",  "07 ~ 8 ST"  }, { "3:4 POLYRHYTHM", "08 ~ 12 ST" },
    { "5:8 EUCLIDEAN",  "09 ~ 8 ST"  }, { "7:16 SHAMAN",    "10 ~ 16 ST" },
    { "DOUBLE TONGUE",  "11 ~ 4 ST"  }, { "CHEEK BOUNCE",   "12 ~ 4 ST"  },
    { "DINGO CALL",     "13 ~ 8 ST"  }, { "KOOKABURRA",     "14 ~ 8 ST"  },
    { "SUB THROB",      "15 ~ 2 ST"  }, { "ACID SQUELCH",   "16 ~ 8 ST"  },
    { "NEURO CHOP",     "17 ~ 8 ST"  }, { "DUB OFFBEAT",    "18 ~ 4 ST"  },
    { "BROKEN BEAT",    "19 ~ 16 ST" }, { "DIDJE ROLL 16",  "20 ~ 16 ST" },
    { "BREATH TIDE",    "21 ~ 4 ST"  }, { "REVERSE SUCK",   "22 ~ 2 ST"  },
    { "STEP ARP VOW",   "23 ~ 8 ST"  }, { "CHAOS DRIFT",    "24 ~ 8 ST"  },
    { "YIDAKI DHIRRL",  "25 ~ 8 ST"  }, { "DOUBLE SNIFF",   "26 ~ 8 ST"  },
    { "OFFBEAT PUMP",   "27 ~ 4 ST"  }, { "ROLLING 16T",    "28 ~ 6 ST"  },
    { "GOA 3-3-2",      "29 ~ 8 ST"  }, { "TECHNO RUMBLE",  "30 ~ 8 ST"  },
    { "HARDGROOVE",     "31 ~ 16 ST" }, { "303 ACCENT 16",  "32 ~ 16 ST" },
    { "TRIP-16 FILL",   "33 ~ 16 ST" }, { "5:16 AFRO",      "34 ~ 16 ST" },
    { "7:8 BALKAN",     "35 ~ 7 ST"  }, { "9:16 RITUAL",    "36 ~ 16 ST" },
    { "DNB 2-STEP",     "37 ~ 16 ST" }, { "HALFTIME STOMP", "38 ~ 8 ST"  },
    { "AEIOU SWEEP",    "39 ~ 8 ST"  }, { "TALKING WAH",    "40 ~ 8 ST"  },
    { "FORMANT LADDER", "41 ~ 8 ST"  }, { "STUTTER GATE",   "42 ~ 16 ST" },
    { "SWELL-DROP 8",   "43 ~ 8 ST"  }, { "SNIFF STUTTER",  "44 ~ 8 ST"  },
    { "PING-PONG VOW",  "45 ~ 8 ST"  }, { "SUB-TO-SCREAM",  "46 ~ 4 ST"  },
    { "THROAT MANTRA",  "47 ~ 12 ST" }, { "LASER CASCADE",  "48 ~ 8 ST"  },
};

// Signed distance to a line segment (ax, ay) -> (bx, by)
inline float sdSegment(float px, float py, float ax, float ay, float bx, float by)
{
    const float vx = bx - ax, vy = by - ay;
    const float wx = px - ax, wy = py - ay;
    const float len2 = vx * vx + vy * vy;
    const float t = (len2 > 1.0e-6f) ? clampf((wx * vx + wy * vy) / len2, 0.0f, 1.0f) : 0.0f;
    const float dx = wx - t * vx, dy = wy - t * vy;
    return std::sqrt(dx * dx + dy * dy);
}

// Exact Euclidean signed distance to a circular arc from deg0 to deg1 (deg0 < deg1, span < 360)
inline float sdArc(float px, float py, float cx, float cy, float rad, float deg0, float deg1)
{
    const float a0 = deg0 * (kPi / 180.0f);
    const float a1 = deg1 * (kPi / 180.0f);
    const float am = 0.5f * (a0 + a1);
    const float ha = 0.5f * (a1 - a0);
    const float dx = px - cx, dy = py - cy;
    const float len = std::sqrt(dx * dx + dy * dy);
    if (len > 1.0e-5f && (dx * std::cos(am) + dy * std::sin(am)) >= len * std::cos(ha)) {
        return std::fabs(len - rad);
    }
    const float x0 = cx + rad * std::cos(a0), y0 = cy + rad * std::sin(a0);
    const float x1 = cx + rad * std::cos(a1), y1 = cy + rad * std::sin(a1);
    const float d0 = std::sqrt((px - x0) * (px - x0) + (py - y0) * (py - y0));
    const float d1 = std::sqrt((px - x1) * (px - x1) + (py - y1) * (py - y1));
    return std::min(d0, d1);
}

// Scalable geometric sans-serif glyph advance in canonical [0..adv] x [0..20] space
inline float glyphAdvance20(char ch)
{
    if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
    switch (ch) {
        case ' ': return 6.6f;
        case 'I': return 4.6f;
        case ':': return 5.0f;
        case '.': return 4.4f;
        case '~': return 6.0f; // centered dot separator
        case '1': return 8.0f;
        case '-': return 8.4f;
        case '/': return 8.6f;
        case 'J': return 10.4f;
        case 'L': return 10.8f;
        case 'E': case 'F': return 11.4f;
        case 'S': case 'T': case 'Z': return 12.2f;
        case 'M': return 15.6f;
        case 'W': return 16.6f;
        default:  return 13.0f;
    }
}

// Scalable geometric sans-serif glyph centerline SDF in canonical [0..adv] x [0..20] space
inline float sdGlyph20(char ch, float lx, float ly)
{
    if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
    switch (ch) {
        case '0':
        case 'O': {
            const float dTop = sdArc(lx, ly, 6.5f, 5.8f, 5.2f, -180.0f, 0.0f);
            const float dBot = sdArc(lx, ly, 6.5f, 14.2f, 5.2f, 0.0f, 180.0f);
            const float dL   = sdSegment(lx, ly, 1.3f, 5.8f, 1.3f, 14.2f);
            const float dR   = sdSegment(lx, ly, 11.7f, 5.8f, 11.7f, 14.2f);
            return std::min(std::min(dTop, dBot), std::min(dL, dR));
        }
        case '1':
            return std::min(sdSegment(lx, ly, 1.4f, 4.6f, 5.2f, 0.5f),
                            sdSegment(lx, ly, 5.2f, 0.5f, 5.2f, 19.5f));
        case '2': {
            const float dTop  = sdArc(lx, ly, 6.4f, 5.6f, 5.0f, -165.0f, 42.0f);
            const float dDiag = sdSegment(lx, ly, 10.12f, 8.95f, 1.3f, 19.5f);
            const float dBase = sdSegment(lx, ly, 1.3f, 19.5f, 11.7f, 19.5f);
            return std::min(dTop, std::min(dDiag, dBase));
        }
        case '3': {
            const float dUp  = sdArc(lx, ly, 6.2f, 5.3f, 4.7f, -152.0f, 90.0f);
            const float dMid = sdSegment(lx, ly, 4.3f, 10.0f, 6.2f, 10.0f);
            const float dLo  = sdArc(lx, ly, 6.2f, 14.7f, 4.8f, -90.0f, 154.0f);
            return std::min(dUp, std::min(dMid, dLo));
        }
        case '4': {
            const float dDiag = sdSegment(lx, ly, 9.1f, 0.5f, 1.1f, 13.6f);
            const float dBar  = sdSegment(lx, ly, 1.1f, 13.6f, 12.1f, 13.6f);
            const float dStem = sdSegment(lx, ly, 9.1f, 0.5f, 9.1f, 19.5f);
            return std::min(dDiag, std::min(dBar, dStem));
        }
        case '5': {
            const float dTop  = sdSegment(lx, ly, 1.9f, 0.5f, 11.1f, 0.5f);
            const float dStem = sdSegment(lx, ly, 1.9f, 0.5f, 1.7f, 9.6f);
            const float dBowl = sdArc(lx, ly, 6.1f, 14.3f, 5.1f, -135.0f, 152.0f);
            return std::min(dTop, std::min(dStem, dBowl));
        }
        case '6': {
            const float rad   = std::sqrt((lx - 6.5f) * (lx - 6.5f) + (ly - 14.3f) * (ly - 14.3f));
            const float dBowl = std::fabs(rad - 5.2f);
            const float dStem = sdSegment(lx, ly, 9.2f, 0.5f, 1.82f, 12.0f);
            return std::min(dBowl, dStem);
        }
        case '7':
            return std::min(sdSegment(lx, ly, 1.1f, 0.5f, 11.7f, 0.5f),
                            sdSegment(lx, ly, 11.7f, 0.5f, 4.4f, 19.5f));
        case '8': {
            const float rTop = std::sqrt((lx - 6.5f) * (lx - 6.5f) + (ly - 5.2f) * (ly - 5.2f));
            const float rBot = std::sqrt((lx - 6.5f) * (lx - 6.5f) + (ly - 14.6f) * (ly - 14.6f));
            return std::min(std::fabs(rTop - 4.5f), std::fabs(rBot - 4.9f));
        }
        case '9': {
            const float rad   = std::sqrt((lx - 6.5f) * (lx - 6.5f) + (ly - 5.7f) * (ly - 5.7f));
            const float dBowl = std::fabs(rad - 5.2f);
            const float dStem = sdSegment(lx, ly, 11.18f, 8.0f, 3.8f, 19.5f);
            return std::min(dBowl, dStem);
        }
        case '-': return sdSegment(lx, ly, 1.2f, 10.0f, 7.2f, 10.0f);
        case '/': return sdSegment(lx, ly, 7.6f, 0.0f, 1.0f, 20.0f);
        case '.': return std::max(0.0f, std::sqrt((lx - 2.2f) * (lx - 2.2f) + (ly - 18.6f) * (ly - 18.6f)) - 0.35f);
        case '~': return std::max(0.0f, std::sqrt((lx - 3.0f) * (lx - 3.0f) + (ly - 10.0f) * (ly - 10.0f)) - 0.45f);
        case ':': {
            const float d0 = std::sqrt((lx - 2.5f) * (lx - 2.5f) + (ly - 5.6f) * (ly - 5.6f));
            const float d1 = std::sqrt((lx - 2.5f) * (lx - 2.5f) + (ly - 14.6f) * (ly - 14.6f));
            return std::max(0.0f, std::min(d0, d1) - 0.35f);
        }
        case 'A':
            return std::min(sdSegment(lx, ly, 3.1f, 13.2f, 9.9f, 13.2f),
                            std::min(sdSegment(lx, ly, 1.0f, 19.5f, 6.5f, 0.5f),
                                     sdSegment(lx, ly, 6.5f, 0.5f, 12.0f, 19.5f)));
        case 'B': {
            const float dStem = sdSegment(lx, ly, 1.5f, 0.5f, 1.5f, 19.5f);
            const float dBars = std::min(sdSegment(lx, ly, 1.5f, 0.5f, 6.6f, 0.5f),
                                         std::min(sdSegment(lx, ly, 1.5f, 9.7f, 6.8f, 9.7f),
                                                  sdSegment(lx, ly, 1.5f, 19.5f, 6.8f, 19.5f)));
            const float dArcs = std::min(sdArc(lx, ly, 6.6f, 5.1f, 4.6f, -90.0f, 90.0f),
                                         sdArc(lx, ly, 6.8f, 14.6f, 4.9f, -90.0f, 90.0f));
            return std::min(dStem, std::min(dBars, dArcs));
        }
        case 'C': {
            const float dTop = sdArc(lx, ly, 6.7f, 5.8f, 5.3f, -180.0f, -30.0f);
            const float dBot = sdArc(lx, ly, 6.7f, 14.2f, 5.3f, 30.0f, 180.0f);
            const float dL   = sdSegment(lx, ly, 1.4f, 5.8f, 1.4f, 14.2f);
            return std::min(dL, std::min(dTop, dBot));
        }
        case 'D': {
            const float dStem = sdSegment(lx, ly, 1.5f, 0.5f, 1.5f, 19.5f);
            const float dBars = std::min(sdSegment(lx, ly, 1.5f, 0.5f, 5.6f, 0.5f),
                                         sdSegment(lx, ly, 1.5f, 19.5f, 5.6f, 19.5f));
            const float dTop  = sdArc(lx, ly, 5.6f, 6.2f, 5.7f, -90.0f, 0.0f);
            const float dBot  = sdArc(lx, ly, 5.6f, 13.8f, 5.7f, 0.0f, 90.0f);
            const float dR    = sdSegment(lx, ly, 11.3f, 6.2f, 11.3f, 13.8f);
            return std::min(std::min(dStem, dBars), std::min(dR, std::min(dTop, dBot)));
        }
        case 'E':
            return std::min(sdSegment(lx, ly, 1.5f, 0.5f, 1.5f, 19.5f),
                            std::min(sdSegment(lx, ly, 1.5f, 9.8f, 9.2f, 9.8f),
                                     std::min(sdSegment(lx, ly, 1.5f, 0.5f, 10.4f, 0.5f),
                                              sdSegment(lx, ly, 1.5f, 19.5f, 10.4f, 19.5f))));
        case 'F':
            return std::min(sdSegment(lx, ly, 1.5f, 0.5f, 1.5f, 19.5f),
                            std::min(sdSegment(lx, ly, 1.5f, 0.5f, 10.4f, 0.5f),
                                     sdSegment(lx, ly, 1.5f, 9.8f, 8.8f, 9.8f)));
        case 'G': {
            const float dTop  = sdArc(lx, ly, 6.7f, 5.8f, 5.3f, -180.0f, -30.0f);
            const float dBot  = sdArc(lx, ly, 6.7f, 14.2f, 5.3f, 0.0f, 180.0f);
            const float dL    = sdSegment(lx, ly, 1.4f, 5.8f, 1.4f, 14.2f);
            const float dChin = std::min(sdSegment(lx, ly, 6.8f, 10.5f, 12.0f, 10.5f),
                                         sdSegment(lx, ly, 12.0f, 10.5f, 12.0f, 14.2f));
            return std::min(std::min(dTop, dBot), std::min(dL, dChin));
        }
        case 'H':
            return std::min(sdSegment(lx, ly, 1.5f, 9.8f, 11.5f, 9.8f),
                            std::min(sdSegment(lx, ly, 1.5f, 0.5f, 1.5f, 19.5f),
                                     sdSegment(lx, ly, 11.5f, 0.5f, 11.5f, 19.5f)));
        case 'I':
            return sdSegment(lx, ly, 2.3f, 0.5f, 2.3f, 19.5f);
        case 'J':
            return std::min(sdSegment(lx, ly, 9.0f, 0.5f, 9.0f, 14.4f),
                            sdArc(lx, ly, 5.0f, 14.4f, 4.0f, 0.0f, 165.0f));
        case 'K':
            return std::min(sdSegment(lx, ly, 1.5f, 0.5f, 1.5f, 19.5f),
                            std::min(sdSegment(lx, ly, 11.3f, 0.5f, 1.8f, 10.8f),
                                     sdSegment(lx, ly, 4.6f, 7.9f, 11.6f, 19.5f)));
        case 'L':
            return std::min(sdSegment(lx, ly, 1.5f, 0.5f, 1.5f, 19.5f),
                            sdSegment(lx, ly, 1.5f, 19.5f, 10.2f, 19.5f));
        case 'M':
            return std::min(std::min(sdSegment(lx, ly, 1.5f, 19.5f, 1.5f, 0.5f),
                                     sdSegment(lx, ly, 14.1f, 19.5f, 14.1f, 0.5f)),
                            std::min(sdSegment(lx, ly, 1.5f, 0.5f, 7.8f, 12.6f),
                                     sdSegment(lx, ly, 7.8f, 12.6f, 14.1f, 0.5f)));
        case 'N':
            return std::min(sdSegment(lx, ly, 1.5f, 0.5f, 11.5f, 19.5f),
                            std::min(sdSegment(lx, ly, 1.5f, 19.5f, 1.5f, 0.5f),
                                     sdSegment(lx, ly, 11.5f, 19.5f, 11.5f, 0.5f)));
        case 'P':
            return std::min(sdSegment(lx, ly, 1.5f, 0.5f, 1.5f, 19.5f),
                            std::min(sdArc(lx, ly, 6.5f, 5.4f, 4.9f, -90.0f, 90.0f),
                                     std::min(sdSegment(lx, ly, 1.5f, 0.5f, 6.5f, 0.5f),
                                              sdSegment(lx, ly, 1.5f, 10.3f, 6.5f, 10.3f))));
        case 'Q':
            return std::min(sdGlyph20('O', lx, ly), sdSegment(lx, ly, 7.4f, 13.8f, 12.1f, 19.8f));
        case 'R':
            return std::min(sdGlyph20('P', lx, ly), sdSegment(lx, ly, 6.2f, 10.3f, 11.5f, 19.5f));
        case 'S': {
            const float dUp  = sdArc(lx, ly, 6.1f, 5.3f, 4.7f, -265.0f, -25.0f);
            const float dMid = sdSegment(lx, ly, 5.7f, 9.98f, 6.5f, 10.02f);
            const float dLo  = sdArc(lx, ly, 6.1f, 14.7f, 4.7f, -85.0f, 155.0f);
            return std::min(dMid, std::min(dUp, dLo));
        }
        case 'T':
            return std::min(sdSegment(lx, ly, 0.7f, 0.5f, 11.5f, 0.5f),
                            sdSegment(lx, ly, 6.1f, 0.5f, 6.1f, 19.5f));
        case 'U':
            return std::min(sdArc(lx, ly, 6.5f, 14.3f, 5.1f, 0.0f, 180.0f),
                            std::min(sdSegment(lx, ly, 1.4f, 0.5f, 1.4f, 14.3f),
                                     sdSegment(lx, ly, 11.6f, 0.5f, 11.6f, 14.3f)));
        case 'V':
            return std::min(sdSegment(lx, ly, 1.0f, 0.5f, 6.5f, 19.5f),
                            sdSegment(lx, ly, 6.5f, 19.5f, 12.0f, 0.5f));
        case 'W':
            return std::min(std::min(sdSegment(lx, ly, 1.0f, 0.5f, 4.5f, 19.5f),
                                     sdSegment(lx, ly, 4.5f, 19.5f, 8.3f, 6.5f)),
                            std::min(sdSegment(lx, ly, 8.3f, 6.5f, 12.1f, 19.5f),
                                     sdSegment(lx, ly, 12.1f, 19.5f, 15.6f, 0.5f)));
        case 'X':
            return std::min(sdSegment(lx, ly, 1.3f, 0.5f, 11.7f, 19.5f),
                            sdSegment(lx, ly, 11.7f, 0.5f, 1.3f, 19.5f));
        case 'Y':
            return std::min(sdSegment(lx, ly, 6.5f, 10.2f, 6.5f, 19.5f),
                            std::min(sdSegment(lx, ly, 1.1f, 0.5f, 6.5f, 10.2f),
                                     sdSegment(lx, ly, 11.9f, 0.5f, 6.5f, 10.2f)));
        case 'Z':
            return std::min(sdSegment(lx, ly, 1.2f, 0.5f, 11.0f, 0.5f),
                            std::min(sdSegment(lx, ly, 11.0f, 0.5f, 1.2f, 19.5f),
                                     sdSegment(lx, ly, 1.2f, 19.5f, 11.0f, 19.5f)));
        default:
            return 999.0f;
    }
}

// Evaluate pixel-space Euclidean distance to a scaled string (centred == true -> anchorX is center; else left X)
inline float sdTextLine(const char* txt, float px, float py, float anchorX, float topY, float capH, bool centred, float track20 = 2.8f)
{
    const float sc = capH * 0.05f; // canonical height = 20
    if (py < topY - 4.0f || py > topY + capH + 4.0f) return 999.0f;

    float totalW20 = 0.0f;
    int len = 0;
    for (const char* p = txt; *p; ++p, ++len) {
        if (len > 0) totalW20 += track20;
        totalW20 += glyphAdvance20(*p);
    }
    const float startX = centred ? (anchorX - 0.5f * totalW20 * sc) : anchorX;
    if (px < startX - 4.0f || px > startX + totalW20 * sc + 4.0f) return 999.0f;

    float curX20 = 0.0f;
    const float lxTotal = (px - startX) / sc;
    const float ly20 = (py - topY) / sc;
    float best20 = 999.0f;
    for (const char* p = txt; *p; ++p) {
        const float adv = glyphAdvance20(*p);
        if (*p != ' ' && lxTotal >= curX20 - 4.5f && lxTotal <= curX20 + adv + 4.5f) {
            best20 = std::min(best20, sdGlyph20(*p, lxTotal - curX20, ly20));
        }
        curX20 += adv + track20;
    }
    return best20 * sc;
}

// 295 x 82 expressive pattern tile with 100% baked SDF badge + title typography (zero Label touch occlusion!)
void renderPatternTile(const std::string& outPath, int patIdx, bool lit)
{
    constexpr int W = 295, H = 82;
    std::vector<uint8_t> img((size_t)(W * H * 4), 0);
    const PadPhrase& p = kPadPhrases[patIdx];
    const PadLabel& lbl = kPadLabels[patIdx];
    const int nSteps = std::max(1, (int)p.length);

    for (int y = 0; y < H; ++y) {
        const float ny = (float)y / (float)(H - 1);
        for (int x = 0; x < W; ++x) {
            const float nx = (float)x / (float)(W - 1);
            const float d = sdRoundBox((float)x, (float)y, 0.5f * (W - 1), 0.5f * (H - 1), 0.5f * W - 1.5f, 0.5f * H - 1.5f, 8.0f);
            if (d > 1.2f) continue;

            const float alpha = smoothstep(1.2f, -0.6f, d);
            float r, g, b;
            if (!lit) {
                r = 15.5f - 4.0f * ny;
                g = 21.0f - 5.0f * ny;
                b = 28.5f - 6.0f * ny;
                if (y >= 2 && y <= 4 && x >= 12 && x <= W - 13) {
                    r += 7.0f; g += 11.0f; b += 14.0f;
                }
                if (y >= 46 && y <= 74 && x >= 11 && x <= W - 12) {
                    r *= 0.72f; g *= 0.74f; b *= 0.78f;
                }
                const float rim = std::exp(-d * d * 1.1f);
                r += rim * 16.0f; g += rim * 34.0f; b += rim * 40.0f;
            } else {
                const float glow = std::exp(-2.2f * ((nx - 0.5f) * (nx - 0.5f) + (ny - 0.35f) * (ny - 0.35f)));
                r = 12.0f + 10.0f * glow;
                g = 42.0f + 36.0f * glow - 8.0f * ny;
                b = 46.0f + 34.0f * glow - 6.0f * ny;
                if (y >= 46 && y <= 74 && x >= 11 && x <= W - 12) {
                    r *= 0.68f; g *= 0.68f; b *= 0.72f;
                }
                const float rim = std::exp(-d * d * 0.9f);
                r += rim * 12.0f; g += rim * 220.0f; b += rim * 195.0f;
                if (y >= 3 && y <= 5 && x >= 16 && x <= W - 17) {
                    r = std::min(255.0f, r + 20.0f);
                    g = std::min(255.0f, g + 185.0f);
                    b = std::min(255.0f, b + 165.0f);
                }
            }

            // Baked SDF micro-badge ("01 · 1 ST") at y = 8..18 & pattern title ("AETHER DIGIRI") at y = 23..39
            if (x >= 12 && x <= W - 12 && y >= 5 && y <= 43) {
                if (y <= 20) {
                    const float dBadge = sdTextLine(lbl.badge, (float)x, (float)y, 15.0f, 8.5f, 8.6f, false, 3.0f);
                    const float cov = smoothstep(1.30f, 0.35f, dBadge);
                    if (cov > 0.005f) {
                        const float br = lit ? 140.0f : 112.0f;
                        const float bg = lit ? 218.0f : 162.0f;
                        const float bb = lit ? 222.0f : 174.0f;
                        r = r * (1.0f - cov) + br * cov;
                        g = g * (1.0f - cov) + bg * cov;
                        b = b * (1.0f - cov) + bb * cov;
                    }
                }
                if (y >= 20) {
                    const float dTitle = sdTextLine(lbl.title, (float)x, (float)y, 15.0f, 23.5f, 13.6f, false, 2.7f);
                    const float cov = smoothstep(1.75f, 0.72f, dTitle);
                    const float halo = lit ? (std::exp(-std::max(0.0f, dTitle - 1.2f) * 0.65f) * 0.28f) : 0.0f;
                    if (halo > 0.01f) {
                        r += halo * 20.0f; g += halo * 215.0f; b += halo * 205.0f;
                    }
                    if (cov > 0.005f) {
                        const float tr = lit ? 246.0f : 206.0f;
                        const float tg = lit ? 254.0f : 220.0f;
                        const float tb = lit ? 255.0f : 228.0f;
                        r = r * (1.0f - cov) + tr * cov;
                        g = g * (1.0f - cov) + tg * cov;
                        b = b * (1.0f - cov) + tb * cov;
                    }
                }
            }

            // Step accent barcode + vowel tint + amber circular-breathing sniff dots (x = 15..279, y = 47..73)
            if (x >= 15 && x <= 279 && y >= 47 && y <= 73) {
                const float barSpan = 265.0f;
                const float cellW = barSpan / (float)nSteps;
                const float relX = (float)(x - 15);
                int sIdx = (int)(relX / cellW);
                if (sIdx >= nSteps) sIdx = nSteps - 1;
                const float localX = relX - (float)sIdx * cellW;
                const float gap = (nSteps <= 4) ? 5.0f : ((nSteps <= 8) ? 3.5f : 2.2f);

                if (localX >= 0.5f * gap && localX <= cellW - 0.5f * gap) {
                    const float acc01 = (float)p.accent[sIdx] * 0.1f;
                    const float vow01 = (float)p.vowel[sIdx] * 0.1f;
                    const int barH = std::max(2, (int)std::round(acc01 * 20.0f));
                    const int barTop = 72 - barH;
                    if (acc01 > 0.02f && y >= barTop && y <= 72) {
                        if (lit) {
                            r = 18.0f + 225.0f * vow01 * 0.45f;
                            g = 175.0f + 72.0f * acc01;
                            b = 158.0f + 56.0f * (1.0f - 0.4f * vow01);
                        } else {
                            r = 14.0f + 42.0f * vow01 * 0.35f;
                            g = 64.0f + 54.0f * acc01;
                            b = 68.0f + 48.0f * acc01;
                        }
                    }
                    const bool isSniff = ((p.sniffMask >> sIdx) & 1u) != 0u;
                    if (isSniff) {
                        const float cx = 0.5f * cellW;
                        const float dist2 = (localX - cx) * (localX - cx) + ((float)y - 50.0f) * ((float)y - 50.0f);
                        if (dist2 <= 6.2f) {
                            const float dot = smoothstep(6.2f, 1.4f, dist2);
                            const float boost = lit ? 1.0f : 0.65f;
                            r = r * (1.0f - dot) + 255.0f * boost * dot;
                            g = g * (1.0f - dot) + 172.0f * boost * dot;
                            b = b * (1.0f - dot) + 62.0f  * boost * dot;
                        }
                    }
                }
            }

            const float dither = bayer4x4(x, y);
            const size_t idx = ((size_t)y * W + (size_t)x) * 4u;
            img[idx + 0] = (uint8_t)clampf(r + dither, 0.0f, 255.0f);
            img[idx + 1] = (uint8_t)clampf(g + dither, 0.0f, 255.0f);
            img[idx + 2] = (uint8_t)clampf(b + dither, 0.0f, 255.0f);
            img[idx + 3] = (uint8_t)clampf(alpha * 255.0f, 0.0f, 255.0f);
        }
    }

    writeRaw(outPath, W, H, img);
}

// 128 x 68 Full-Height Direct-Tap Wobble Division Keycap with Baked SDF Typography (zero Label overlap!)
void renderDivisionButton(const std::string& outPath, int divIdx, bool lit)
{
    constexpr int W = 128, H = 68;
    std::vector<uint8_t> img((size_t)(W * H * 4), 0);
    const bool isDotted = (divIdx == 2 || divIdx == 4 || divIdx == 8);
    const bool isTriplet = (divIdx == 5 || divIdx == 7);
    static constexpr const char* kDivText[9] = {
        "1/2", "1/4", "1/4D", "1/8", "1/8D", "1/8T", "1/16", "1/16T", "1/16D"
    };
    static constexpr int kSubTicks[9] = { 1, 2, 2, 4, 3, 3, 8, 6, 6 };
    const char* txt = kDivText[divIdx];
    const int nTicks = kSubTicks[divIdx];

    for (int y = 0; y < H; ++y) {
        const float ny = (float)y / (float)(H - 1);
        for (int x = 0; x < W; ++x) {
            const float nx = (float)x / (float)(W - 1);
            const float d = sdRoundBox((float)x, (float)y, 0.5f * (W - 1), 0.5f * (H - 1), 0.5f * W - 1.4f, 0.5f * H - 1.4f, 7.5f);
            if (d > 1.2f) continue;

            const float alpha = smoothstep(1.2f, -0.6f, d);
            float r, g, b;
            if (!lit) {
                r = 18.0f - 4.5f * ny + (isDotted ? 4.5f : 0.0f);
                g = 24.0f - 5.5f * ny + (isTriplet ? 3.0f : 0.0f);
                b = 32.0f - 6.5f * ny + (isTriplet ? 6.5f : 0.0f);
                if (y >= 2 && y <= 4 && x >= 10 && x <= W - 11) {
                    r += 9.0f; g += 14.0f; b += 18.0f;
                }
                if (y >= 48 && y <= 59 && x >= 12 && x <= W - 13) {
                    r *= 0.72f; g *= 0.74f; b *= 0.78f;
                }
                const float rim = std::exp(-d * d * 1.15f);
                r += rim * (isDotted ? 42.0f : 20.0f);
                g += rim * (isDotted ? 32.0f : 42.0f);
                b += rim * (isTriplet ? 60.0f : 48.0f);
            } else {
                const float glow = std::exp(-2.2f * ((nx - 0.5f) * (nx - 0.5f) + (ny - 0.36f) * (ny - 0.36f)));
                if (isDotted) {
                    r = 48.0f + 46.0f * glow;
                    g = 36.0f + 32.0f * glow - 6.0f * ny;
                    b = 18.0f + 16.0f * glow;
                } else if (isTriplet) {
                    r = 14.0f + 16.0f * glow;
                    g = 44.0f + 40.0f * glow - 8.0f * ny;
                    b = 64.0f + 52.0f * glow - 6.0f * ny;
                } else {
                    r = 11.0f + 13.0f * glow;
                    g = 48.0f + 44.0f * glow - 8.0f * ny;
                    b = 54.0f + 42.0f * glow - 6.0f * ny;
                }
                if (y >= 48 && y <= 59 && x >= 12 && x <= W - 13) {
                    r *= 0.68f; g *= 0.68f; b *= 0.72f;
                }
                const float rim = std::exp(-d * d * 0.9f);
                r += rim * (isDotted ? 250.0f : (isTriplet ? 65.0f  : 14.0f));
                g += rim * (isDotted ? 180.0f : (isTriplet ? 205.0f : 228.0f));
                b += rim * (isDotted ? 68.0f  : (isTriplet ? 255.0f : 202.0f));

                if (y >= 4 && y <= 6 && x >= 18 && x <= W - 19) {
                    r = std::min(255.0f, r + (isDotted ? 210.0f : 35.0f));
                    g = std::min(255.0f, g + (isDotted ? 145.0f : 195.0f));
                    b = std::min(255.0f, b + (isDotted ? 50.0f  : 195.0f));
                }
            }

            if (y >= 10 && y <= 43 && x >= 10 && x <= W - 11) {
                const float dTxt = sdTextLine(txt, (float)x, (float)y, 0.5f * (W - 1), 15.0f, 21.5f, true, 3.0f);
                const float stroke = smoothstep(2.40f, 1.20f, dTxt);
                const float halo = lit ? (std::exp(-std::max(0.0f, dTxt - 1.8f) * 0.55f) * 0.35f) : 0.0f;
                if (halo > 0.01f) {
                    r += halo * (isDotted ? 255.0f : 25.0f);
                    g += halo * (isDotted ? 175.0f : 225.0f);
                    b += halo * (isDotted ? 65.0f  : 225.0f);
                }
                if (stroke > 0.005f) {
                    float tr, tg, tb;
                    if (lit) {
                        tr = isDotted ? 255.0f : 244.0f;
                        tg = isDotted ? 242.0f : 253.0f;
                        tb = isDotted ? 208.0f : 255.0f;
                    } else {
                        tr = isDotted ? 222.0f : (isTriplet ? 186.0f : 198.0f);
                        tg = isDotted ? 190.0f : (isTriplet ? 216.0f : 214.0f);
                        tb = isDotted ? 132.0f : (isTriplet ? 232.0f : 222.0f);
                    }
                    r = r * (1.0f - stroke) + tr * stroke;
                    g = g * (1.0f - stroke) + tg * stroke;
                    b = b * (1.0f - stroke) + tb * stroke;
                }
            }

            if (y >= 51 && y <= 56 && x >= 16 && x <= W - 17) {
                const float span = (float)(W - 32);
                const float cell = span / (float)nTicks;
                const float lx = std::fmod((float)(x - 16), cell);
                if (lx >= 1.5f && lx <= std::max(3.0f, cell - 2.5f)) {
                    const float k = lit ? 0.90f : 0.38f;
                    const float mr = isDotted ? 255.0f : (isTriplet ? 80.0f  : 20.0f);
                    const float mg = isDotted ? 185.0f : (isTriplet ? 210.0f : 232.0f);
                    const float mb = isDotted ? 72.0f  : (isTriplet ? 255.0f : 206.0f);
                    r = r * (1.0f - k) + mr * k;
                    g = g * (1.0f - k) + mg * k;
                    b = b * (1.0f - k) + mb * k;
                }
            }

            const float dither = bayer4x4(x, y);
            const size_t idx = ((size_t)y * W + (size_t)x) * 4u;
            img[idx + 0] = (uint8_t)clampf(r + dither, 0.0f, 255.0f);
            img[idx + 1] = (uint8_t)clampf(g + dither, 0.0f, 255.0f);
            img[idx + 2] = (uint8_t)clampf(b + dither, 0.0f, 255.0f);
            img[idx + 3] = (uint8_t)clampf(alpha * 255.0f, 0.0f, 255.0f);
        }
    }

    writeRaw(outPath, W, H, img);
}

// 58 x 40 custom vector-icon segment button with baked SDF caption (zero Label overlap!)
void renderSegIconButton(const std::string& outPath, int group, int segIdx, bool lit)
{
    constexpr int W = 58, H = 40;
    std::vector<uint8_t> img((size_t)(W * H * 4), 0);
    static constexpr const char* kSegCaps[4][4] = {
        { "EUCA", "CYL",  "HORN", "LOG"  },
        { "0.5X", "UNI",  "5TH",  "BARK" },
        { "10TH", "11TH", "12TH", "HOOT" },
        { "DRY",  "WOOD", "CAVE", "AETH" },
    };
    const char* capTxt = kSegCaps[group][segIdx];

    for (int y = 0; y < H; ++y) {
        const float ny = (float)y / (float)(H - 1);
        for (int x = 0; x < W; ++x) {
            const float nx = (float)x / (float)(W - 1);
            const float dBox = sdRoundBox((float)x, (float)y, 0.5f * (W - 1), 0.5f * (H - 1), 0.5f * W - 1.2f, 0.5f * H - 1.2f, 5.5f);
            if (dBox > 1.2f) continue;

            const float alpha = smoothstep(1.2f, -0.6f, dBox);
            float r, g, b;
            if (!lit) {
                r = 18.0f - 4.0f * ny;
                g = 23.0f - 5.0f * ny;
                b = 30.0f - 6.0f * ny;
                const float rim = std::exp(-dBox * dBox * 1.3f);
                r += rim * 16.0f; g += rim * 32.0f; b += rim * 38.0f;
            } else {
                const float glow = std::exp(-2.5f * ((nx - 0.5f) * (nx - 0.5f) + (ny - 0.32f) * (ny - 0.32f)));
                r = 11.0f + 12.0f * glow;
                g = 46.0f + 42.0f * glow - 8.0f * ny;
                b = 50.0f + 38.0f * glow - 6.0f * ny;
                const float rim = std::exp(-dBox * dBox * 0.95f);
                r += rim * 14.0f; g += rim * 220.0f; b += rim * 195.0f;
            }

            float glyph = 0.0f;
            float amberGlyph = 0.0f;
            const float fx = (float)x, fy = (float)y;
            if (y >= 2 && y <= 23 && x >= 6 && x <= 51) {
                if (group == 0) {
                    if (segIdx == 3) {
                        const float rad = std::sqrt((fx - 28.5f) * (fx - 28.5f) + (fy - 12.5f) * (fy - 12.5f));
                        const float dOuter = std::fabs(rad - 7.2f);
                        const float dInner = std::fabs(rad - 3.2f);
                        glyph = std::max(smoothstep(1.4f, 0.3f, dOuter), smoothstep(1.3f, 0.2f, dInner));
                    } else {
                        const float t = clampf((fx - 13.0f) / 31.0f, 0.0f, 1.0f);
                        float halfH = 4.0f;
                        if (segIdx == 0) halfH = 2.2f + 4.4f * t;
                        else if (segIdx == 1) halfH = 4.2f;
                        else if (segIdx == 2) halfH = 1.8f + 6.8f * t * t;
                        if (fx >= 13.0f && fx <= 44.0f) {
                            const float dTop = std::fabs(fy - (12.5f - halfH));
                            const float dBot = std::fabs(fy - (12.5f + halfH));
                            glyph = smoothstep(1.35f, 0.25f, std::min(dTop, dBot));
                        }
                    }
                } else if (group == 1) {
                    const float t = clampf((fx - 12.0f) / 33.0f, 0.0f, 1.0f);
                    if (fx >= 12.0f && fx <= 45.0f) {
                        if (segIdx == 0) {
                            const float wy = 12.5f - 5.2f * std::sin(t * kPi * 2.0f);
                            glyph = smoothstep(1.4f, 0.3f, std::fabs(fy - wy));
                        } else if (segIdx == 1) {
                            const float wy1 = 11.2f - 4.0f * std::sin(t * kPi * 3.0f);
                            const float wy2 = 14.0f - 4.0f * std::sin(t * kPi * 3.0f + 0.7f);
                            glyph = std::max(smoothstep(1.2f, 0.2f, std::fabs(fy - wy1)),
                                             smoothstep(1.2f, 0.2f, std::fabs(fy - wy2)) * 0.8f);
                        } else if (segIdx == 2) {
                            const float wy = 12.5f - 5.0f * std::sin(t * kPi * 5.0f);
                            glyph = smoothstep(1.35f, 0.25f, std::fabs(fy - wy));
                        } else {
                            const float wy = 6.5f + 12.0f * (1.0f - std::exp(-3.4f * t));
                            glyph = smoothstep(1.5f, 0.3f, std::fabs(fy - wy));
                            if (t < 0.22f) amberGlyph = glyph;
                        }
                    }
                } else if (group == 2) {
                    static constexpr float kBarX[4] = { 17.0f, 24.5f, 32.0f, 39.5f };
                    static constexpr float kHeights[4][4] = {
                        { 6.0f, 12.0f,  5.0f,  0.0f },
                        { 5.5f,  7.0f, 13.0f,  0.0f },
                        { 5.5f,  5.0f, 14.5f,  4.0f },
                        { 4.5f,  6.5f,  9.5f, 15.5f },
                    };
                    static constexpr int kPeakBar[4] = { 1, 2, 2, 3 };
                    for (int bIdx = 0; bIdx < 4; ++bIdx) {
                        const float bh = kHeights[segIdx][bIdx];
                        if (bh <= 0.5f) continue;
                        const float dSeg = sdSegment(fx, fy, kBarX[bIdx], 19.5f, kBarX[bIdx], 19.5f - bh);
                        const float cov = smoothstep(1.8f, 0.5f, dSeg);
                        if (bIdx == kPeakBar[segIdx]) amberGlyph = std::max(amberGlyph, cov);
                        glyph = std::max(glyph, cov);
                    }
                } else if (group == 3) {
                    const float dx = fx - 28.5f, dy = fy - 12.5f;
                    const float rad = std::sqrt(dx * dx + dy * dy);
                    if (segIdx == 0) {
                        glyph = smoothstep(3.2f, 1.2f, rad);
                    } else if (segIdx == 1) {
                        const float dRoom = std::fabs(sdRoundBox(fx, fy, 28.5f, 12.5f, 10.5f, 6.2f, 2.0f));
                        glyph = std::max(smoothstep(1.3f, 0.25f, dRoom), smoothstep(2.4f, 0.8f, rad));
                    } else if (segIdx == 2) {
                        if (dy <= 3.5f) {
                            const float d1 = std::fabs(rad - 5.2f);
                            const float d2 = std::fabs(rad - 9.2f);
                            glyph = std::max(smoothstep(1.3f, 0.25f, d1), smoothstep(1.3f, 0.25f, d2) * 0.85f);
                        }
                        glyph = std::max(glyph, smoothstep(2.2f, 0.8f, std::sqrt(dx * dx + (dy - 2.5f) * (dy - 2.5f))));
                    } else {
                        const float star = std::exp(-0.55f * std::fabs(dx)) * smoothstep(8.5f, 0.0f, std::fabs(dy))
                                         + std::exp(-0.55f * std::fabs(dy)) * smoothstep(10.5f, 0.0f, std::fabs(dx));
                        const float ring = smoothstep(1.3f, 0.25f, std::fabs(rad - 7.5f)) * 0.65f;
                        glyph = clampf(star + ring, 0.0f, 1.0f);
                        amberGlyph = smoothstep(2.6f, 0.5f, rad);
                    }
                }
            }

            if (glyph > 0.01f) {
                const float br = lit ? 1.0f : 0.62f;
                const float gr = (amberGlyph > 0.01f) ? (255.0f * amberGlyph + 35.0f * (1.0f - amberGlyph)) : 40.0f;
                const float gg = (amberGlyph > 0.01f) ? (185.0f * amberGlyph + 242.0f * (1.0f - amberGlyph)) : 238.0f;
                const float gb = (amberGlyph > 0.01f) ? (75.0f  * amberGlyph + 215.0f * (1.0f - amberGlyph)) : 208.0f;
                r = r * (1.0f - glyph) + gr * br * glyph;
                g = g * (1.0f - glyph) + gg * br * glyph;
                b = b * (1.0f - glyph) + gb * br * glyph;
            }

            // Baked SDF micro-caption in lower half (y = 23..37) so zero Label widgets sit over switch buttons
            if (y >= 22 && y <= 38 && x >= 3 && x <= W - 4) {
                const float dCap = sdTextLine(capTxt, (float)x, (float)y, 0.5f * (W - 1), 25.0f, 8.8f, true, 2.5f);
                const float cov = smoothstep(1.30f, 0.35f, dCap);
                if (cov > 0.005f) {
                    const float cr = lit ? 245.0f : 196.0f;
                    const float cg = lit ? 253.0f : 212.0f;
                    const float cb = lit ? 255.0f : 220.0f;
                    r = r * (1.0f - cov) + cr * cov;
                    g = g * (1.0f - cov) + cg * cov;
                    b = b * (1.0f - cov) + cb * cov;
                }
            }

            const float dither = bayer4x4(x, y);
            const size_t idx = ((size_t)y * W + (size_t)x) * 4u;
            img[idx + 0] = (uint8_t)clampf(r + dither, 0.0f, 255.0f);
            img[idx + 1] = (uint8_t)clampf(g + dither, 0.0f, 255.0f);
            img[idx + 2] = (uint8_t)clampf(b + dither, 0.0f, 255.0f);
            img[idx + 3] = (uint8_t)clampf(alpha * 255.0f, 0.0f, 255.0f);
        }
    }

    writeRaw(outPath, W, H, img);
}

// 24-frame standing-wave waveguide bore filament visualizer (1234 x 104 per frame -> 1234 x 2496 <= 4096)
void renderBreathStrip(const std::string& outPath)
{
    constexpr int W = 1234, FH = 104, FRAMES = 24, H = FH * FRAMES;
    std::vector<uint8_t> img((size_t)(W * H * 4), 0);

    for (int f = 0; f < FRAMES; ++f) {
        const float energy = (float)f / (float)(FRAMES - 1);
        const int yOff = f * FH;

        for (int x = 0; x < W; ++x) {
            const float nx = (float)x / (float)(W - 1);
            const float env = std::sin(nx * kPi);
            const float m1 = std::sin(nx * kPi * 3.0f + energy * 2.1f);
            const float m3 = std::sin(nx * kPi * 9.0f - energy * 3.7f);
            const float m5 = std::sin(nx * kPi * 15.0f + energy * 5.3f);

            const float amp = (4.0f + 36.0f * energy) * env;
            const float yWaveA = 0.5f * FH + amp * (0.62f * m1 + 0.26f * m3 + 0.12f * m5);
            const float yWaveB = 0.5f * FH - amp * (0.54f * m1 - 0.30f * m3 + 0.16f * m5);

            for (int y = 0; y < FH; ++y) {
                if (x < 8 || x >= W - 8 || y < 4 || y >= FH - 4) continue;
                const float fy = (float)y;
                const float dA = std::fabs(fy - yWaveA);
                const float dB = std::fabs(fy - yWaveB);

                const float coreA = std::exp(-dA * dA * 0.36f);
                const float haloA = std::exp(-dA * 0.14f) * (0.18f + 0.52f * energy);
                const float coreB = std::exp(-dB * dB * 0.32f);
                const float haloB = std::exp(-dB * 0.13f) * (0.12f + 0.44f * energy);

                const float teal = clampf(coreA + haloA, 0.0f, 1.0f);
                const float amber = clampf((coreB + haloB) * (0.25f + 0.75f * energy), 0.0f, 1.0f);

                const float rf = amber * 255.0f + teal * 12.0f;
                const float gf = teal * 232.0f + amber * 158.0f;
                const float bf = teal * 204.0f + amber * 48.0f;
                const float af = clampf(std::max(teal, amber) * (0.35f + 0.60f * energy), 0.0f, 0.92f) * 255.0f;

                if (af > 1.5f) {
                    const float dither = bayer4x4(x, y);
                    const size_t idx = ((size_t)(yOff + y) * W + (size_t)x) * 4u;
                    img[idx + 0] = (uint8_t)clampf(rf + dither, 0.0f, 255.0f);
                    img[idx + 1] = (uint8_t)clampf(gf + dither, 0.0f, 255.0f);
                    img[idx + 2] = (uint8_t)clampf(bf + dither, 0.0f, 255.0f);
                    img[idx + 3] = (uint8_t)clampf(af, 0.0f, 255.0f);
                }
            }
        }
    }

    writeRaw(outPath, W, H, img);
}

// 24-frame traveling A-E-I-O-U 3-band formant resonance curve + luminous cursor
void renderVowelStrip(const std::string& outPath)
{
    constexpr int W = 1234, FH = 104, FRAMES = 24, H = FH * FRAMES;
    std::vector<uint8_t> img((size_t)(W * H * 4), 0);

    static constexpr float kFormants[5][3] = {
        { 730.0f, 1090.0f, 2440.0f }, // A
        { 530.0f, 1840.0f, 2480.0f }, // E
        { 270.0f, 2290.0f, 3010.0f }, // I
        { 570.0f,  840.0f, 2410.0f }, // O
        { 300.0f,  870.0f, 2240.0f }, // U
    };

    for (int f = 0; f < FRAMES; ++f) {
        const float morph = (float)f / (float)(FRAMES - 1);
        const float pos = morph * 4.0f;
        const int idx0 = std::min((int)pos, 3);
        const float frac = pos - (float)idx0;

        float fHz[3];
        for (int k = 0; k < 3; ++k) {
            fHz[k] = kFormants[idx0][k] + (kFormants[idx0 + 1][k] - kFormants[idx0][k]) * frac;
        }

        const float cursorX = 72.0f + morph * 1090.0f;
        const int yOff = f * FH;

        for (int x = 8; x < W - 8; ++x) {
            const float nx = (float)x / (float)(W - 1);
            const float freq = 180.0f * std::pow(20.0f, nx);
            float mag = 0.0f;
            static constexpr float kWeights[3] = { 1.00f, 0.82f, 0.58f };
            for (int k = 0; k < 3; ++k) {
                const float octDiff = std::log2(freq / fHz[k]);
                mag += kWeights[k] * std::exp(-octDiff * octDiff * 26.0f);
            }
            mag = clampf(mag, 0.0f, 1.15f);
            const float curveY = (float)(FH - 14) - mag * 72.0f;
            const float dCursor = std::fabs((float)x - cursorX);
            const float cursorGlow = std::exp(-dCursor * dCursor * 0.012f);

            for (int y = 4; y < FH - 4; ++y) {
                const float fy = (float)y;
                const float dCurve = fy - curveY;
                float ridge = std::exp(-dCurve * dCurve * 0.42f);
                float fill = (dCurve > 0.0f && fy < (float)(FH - 10))
                    ? (std::exp(-dCurve * 0.045f) * 0.26f * mag)
                    : 0.0f;

                const float dyMid = std::fabs(fy - 52.0f);
                const float beacon = cursorGlow * smoothstep(44.0f, 8.0f, dyMid) * 0.85f;

                const float intensity = clampf(ridge + fill + beacon, 0.0f, 1.0f);
                if (intensity > 0.02f) {
                    const float rf = clampf(beacon * 255.0f + (ridge + fill) * 32.0f, 0.0f, 255.0f);
                    const float gf = clampf(beacon * 195.0f + (ridge + fill) * 235.0f, 0.0f, 255.0f);
                    const float bf = clampf(beacon * 95.0f  + (ridge + fill) * 215.0f, 0.0f, 255.0f);
                    const float af = clampf((ridge * 0.90f + fill * 0.75f + beacon * 0.88f) * 255.0f, 0.0f, 255.0f);
                    const size_t pIdx = ((size_t)(yOff + y) * W + (size_t)x) * 4u;
                    img[pIdx + 0] = (uint8_t)rf;
                    img[pIdx + 1] = (uint8_t)gf;
                    img[pIdx + 2] = (uint8_t)bf;
                    img[pIdx + 3] = (uint8_t)af;
                }
            }
        }
    }

    writeRaw(outPath, W, H, img);
}

// 17-frame Live 16-Step Sequencer Playhead Runway for PATTERNS Sub-Pages
// (1222 x 64 per frame -> 1222 x 1088 <= 4096; frame 0 = idle, frames 1..16 = active step 0..15)
void renderPatternStepStrip(const std::string& outPath)
{
    constexpr int W = 1222, FH = 64, FRAMES = 17, H = FH * FRAMES;
    std::vector<uint8_t> img((size_t)(W * H * 4), 0);

    const float padX = 14.0f;
    const float spanW = (float)W - 2.0f * padX;
    const float cellW = spanW / 16.0f;

    for (int f = 0; f < FRAMES; ++f) {
        const int activeStep = f - 1; // -1 when idle, 0..15 when playing
        const int yOff = f * FH;

        for (int s = 0; s < 16; ++s) {
            const float cx = padX + ((float)s + 0.5f) * cellW;
            const float hx = 0.5f * cellW - 3.0f;
            const bool isBeat = ((s & 3) == 0);
            const bool isLit = (s == activeStep);
            const bool isTrail = (activeStep >= 0 && ((activeStep + 16 - s) % 16) == 1);

            const int x0 = std::max(0, (int)(cx - hx - 6.0f));
            const int x1 = std::min(W - 1, (int)(cx + hx + 6.0f));

            for (int y = 4; y < 38; ++y) {
                for (int x = x0; x <= x1; ++x) {
                    const float d = sdRoundBox((float)x, (float)y, cx, 21.0f, hx, 12.0f, 4.5f);
                    if (d > 4.0f) continue;

                    float rf = 0.0f, gf = 0.0f, bf = 0.0f, af = 0.0f;
                    if (isLit) {
                        const float core = smoothstep(1.2f, -1.5f, d);
                        const float halo = std::exp(-std::max(0.0f, d) * 0.7f);
                        rf = 35.0f * halo + (isBeat ? 255.0f : 48.0f) * core;
                        gf = 225.0f * halo + 245.0f * core;
                        bf = 198.0f * halo + (isBeat ? 155.0f : 220.0f) * core;
                        af = clampf(core * 0.96f + halo * 0.55f, 0.0f, 1.0f) * 255.0f;
                    } else if (isTrail) {
                        const float core = smoothstep(1.0f, -1.2f, d);
                        rf = 14.0f; gf = 135.0f; bf = 122.0f;
                        af = core * 140.0f;
                    } else if (d <= 0.8f) {
                        const float core = smoothstep(0.8f, -1.0f, d);
                        rf = isBeat ? 34.0f : 18.0f;
                        gf = isBeat ? 56.0f : 32.0f;
                        bf = isBeat ? 66.0f : 42.0f;
                        af = core * (isBeat ? 195.0f : 135.0f);
                    }

                    if (af > 1.0f) {
                        const size_t pIdx = ((size_t)(yOff + y) * W + (size_t)x) * 4u;
                        img[pIdx + 0] = (uint8_t)clampf(rf, 0.0f, 255.0f);
                        img[pIdx + 1] = (uint8_t)clampf(gf, 0.0f, 255.0f);
                        img[pIdx + 2] = (uint8_t)clampf(bf, 0.0f, 255.0f);
                        img[pIdx + 3] = (uint8_t)clampf(af, 0.0f, 255.0f);
                    }
                }
            }
        }
    }

    writeRaw(outPath, W, H, img);
}

// 24-frame Slim Formant Vowel Cursor Rail for PATTERNS Sub-Pages (1222 x 64 per frame -> 1222 x 1536 <= 4096)
void renderPatternVowelStrip(const std::string& outPath)
{
    constexpr int W = 1222, FH = 64, FRAMES = 24, H = FH * FRAMES;
    std::vector<uint8_t> img((size_t)(W * H * 4), 0);

    for (int f = 0; f < FRAMES; ++f) {
        const float morph = (float)f / (float)(FRAMES - 1);
        const float cursorX = 56.0f + morph * (float)(W - 112);
        const int yOff = f * FH;

        for (int x = 14; x < W - 14; ++x) {
            const float fx = (float)x;
            const float dx = std::fabs(fx - cursorX);
            const float glow = std::exp(-dx * dx * 0.0028f);
            const float core = std::exp(-dx * dx * 0.045f);

            for (int y = 42; y < 60; ++y) {
                const float dy = std::fabs((float)y - 51.0f);
                const float rail = smoothstep(2.2f, 0.4f, dy) * 0.35f;
                const float puck = (glow * smoothstep(7.5f, 1.0f, dy) * 0.65f) + (core * smoothstep(5.5f, 0.5f, dy));
                const float tot = clampf(rail + puck, 0.0f, 1.0f);
                if (tot > 0.02f) {
                    const float rf = clampf(rail * 30.0f + puck * 255.0f, 0.0f, 255.0f);
                    const float gf = clampf(rail * 110.0f + puck * 195.0f, 0.0f, 255.0f);
                    const float bf = clampf(rail * 115.0f + puck * 82.0f, 0.0f, 255.0f);
                    const float af = clampf((rail * 0.55f + puck * 0.95f) * 255.0f, 0.0f, 255.0f);
                    const size_t pIdx = ((size_t)(yOff + y) * W + (size_t)x) * 4u;
                    img[pIdx + 0] = (uint8_t)rf;
                    img[pIdx + 1] = (uint8_t)gf;
                    img[pIdx + 2] = (uint8_t)bf;
                    img[pIdx + 3] = (uint8_t)af;
                }
            }
        }
    }

    writeRaw(outPath, W, H, img);
}

// ---------------------------------------------------------------------------
// v1.4 OPx4-Style Sample Layer Touch Art (100% baked SDF typography)
// ---------------------------------------------------------------------------
void renderSampleOffButton(const std::string& outPath, bool lit)
{
    constexpr int W = 114, H = 314;
    std::vector<uint8_t> img((size_t)(W * H * 4), 0);
    for (int y = 0; y < H; ++y) {
        const float ny = (float)y / (float)(H - 1);
        for (int x = 0; x < W; ++x) {
            const float d = sdRoundBox((float)x, (float)y, 0.5f * (W - 1), 0.5f * (H - 1), 0.5f * W - 1.5f, 0.5f * H - 1.5f, 9.0f);
            if (d > 1.2f) continue;
            const float alpha = smoothstep(1.2f, -0.6f, d);
            float r, g, b;
            if (!lit) {
                r = 16.0f - 3.0f * ny;
                g = 20.0f - 4.0f * ny;
                b = 27.0f - 5.0f * ny;
                const float rim = std::exp(-d * d * 1.1f);
                r += rim * 18.0f; g += rim * 28.0f; b += rim * 34.0f;
            } else {
                r = 38.0f + 14.0f * (1.0f - ny);
                g = 24.0f + 8.0f * (1.0f - ny);
                b = 20.0f + 4.0f * (1.0f - ny);
                const float rim = std::exp(-d * d * 0.9f);
                r += rim * 225.0f; g += rim * 145.0f; b += rim * 55.0f;
            }
            const float dMain = sdTextLine("OFF", (float)x, (float)y, 0.5f * W, 128.0f, 22.0f, true, 3.0f);
            const float covMain = smoothstep(1.9f, 0.8f, dMain);
            if (covMain > 0.005f) {
                const float tr = lit ? 255.0f : 190.0f;
                const float tg = lit ? 218.0f : 206.0f;
                const float tb = lit ? 160.0f : 216.0f;
                r = r * (1.0f - covMain) + tr * covMain;
                g = g * (1.0f - covMain) + tg * covMain;
                b = b * (1.0f - covMain) + tb * covMain;
            }
            const float dSub = sdTextLine("BYPASS", (float)x, (float)y, 0.5f * W, 162.0f, 9.5f, true, 2.8f);
            const float covSub = smoothstep(1.4f, 0.4f, dSub);
            if (covSub > 0.005f) {
                const float sr = lit ? 220.0f : 115.0f;
                const float sg = lit ? 165.0f : 145.0f;
                const float sb = lit ? 110.0f : 160.0f;
                r = r * (1.0f - covSub) + sr * covSub;
                g = g * (1.0f - covSub) + sg * covSub;
                b = b * (1.0f - covSub) + sb * covSub;
            }
            const float dither = bayer4x4(x, y);
            const size_t idx = ((size_t)y * W + (size_t)x) * 4u;
            img[idx + 0] = (uint8_t)clampf(r + dither, 0.0f, 255.0f);
            img[idx + 1] = (uint8_t)clampf(g + dither, 0.0f, 255.0f);
            img[idx + 2] = (uint8_t)clampf(b + dither, 0.0f, 255.0f);
            img[idx + 3] = (uint8_t)clampf(alpha * 255.0f, 0.0f, 255.0f);
        }
    }
    writeRaw(outPath, W, H, img);
}

void renderSampleSlotTile(const std::string& outPath, int slot1Based, bool lit)
{
    static const char* kSlotTitles[16] = {
        "BREATH CHANT", "TRIBAL SYL",  "THROAT OVERT", "WIND WHISPER",
        "WOOD CLAVES",  "SHAMAN PULSE","SUB GROWL",    "AETHER CHOIR",
        "USER WAV",     "USER WAV",    "USER WAV",     "USER WAV",
        "USER WAV",     "USER WAV",    "USER WAV",     "USER WAV"
    };
    constexpr int W = 266, H = 74;
    std::vector<uint8_t> img((size_t)(W * H * 4), 0);
    char badge[24];
    std::snprintf(badge, sizeof(badge), "SLOT %02d", slot1Based);
    const char* title = kSlotTitles[(slot1Based - 1) & 15];
    const bool isFactory = (slot1Based <= 8);

    for (int y = 0; y < H; ++y) {
        const float ny = (float)y / (float)(H - 1);
        for (int x = 0; x < W; ++x) {
            const float nx = (float)x / (float)(W - 1);
            const float d = sdRoundBox((float)x, (float)y, 0.5f * (W - 1), 0.5f * (H - 1), 0.5f * W - 1.5f, 0.5f * H - 1.5f, 8.0f);
            if (d > 1.2f) continue;
            const float alpha = smoothstep(1.2f, -0.6f, d);
            float r, g, b;
            if (!lit) {
                r = (isFactory ? 15.5f : 13.0f) - 3.5f * ny;
                g = (isFactory ? 21.5f : 17.5f) - 4.5f * ny;
                b = (isFactory ? 29.0f : 24.0f) - 5.5f * ny;
                if (y >= 2 && y <= 4 && x >= 12 && x <= W - 13) {
                    r += 6.0f; g += 10.0f; b += 13.0f;
                }
                const float rim = std::exp(-d * d * 1.1f);
                r += rim * 14.0f; g += rim * (isFactory ? 34.0f : 24.0f); b += rim * (isFactory ? 38.0f : 28.0f);
            } else {
                const float glow = std::exp(-2.2f * ((nx - 0.5f) * (nx - 0.5f) + (ny - 0.4f) * (ny - 0.4f)));
                r = 12.0f + 10.0f * glow;
                g = 44.0f + 36.0f * glow - 8.0f * ny;
                b = 48.0f + 34.0f * glow - 6.0f * ny;
                const float rim = std::exp(-d * d * 0.9f);
                r += rim * 12.0f; g += rim * 220.0f; b += rim * 195.0f;
                if (y >= 3 && y <= 5 && x >= 14 && x <= W - 15) {
                    r = std::min(255.0f, r + 20.0f);
                    g = std::min(255.0f, g + 185.0f);
                    b = std::min(255.0f, b + 165.0f);
                }
            }

            if (x >= 12 && x <= W - 12 && y >= 8 && y <= 66) {
                if (y <= 28) {
                    const float dBadge = sdTextLine(badge, (float)x, (float)y, 16.0f, 12.0f, 9.5f, false, 3.0f);
                    const float cov = smoothstep(1.35f, 0.38f, dBadge);
                    if (cov > 0.005f) {
                        const float br = lit ? 145.0f : (isFactory ? 115.0f : 92.0f);
                        const float bg = lit ? 225.0f : (isFactory ? 175.0f : 128.0f);
                        const float bb = lit ? 228.0f : (isFactory ? 185.0f : 140.0f);
                        r = r * (1.0f - cov) + br * cov;
                        g = g * (1.0f - cov) + bg * cov;
                        b = b * (1.0f - cov) + bb * cov;
                    }
                }
                if (y >= 28) {
                    const float dTitle = sdTextLine(title, (float)x, (float)y, 16.0f, 35.0f, 14.5f, false, 2.7f);
                    const float cov = smoothstep(1.80f, 0.72f, dTitle);
                    if (cov > 0.005f) {
                        const float tr = lit ? 248.0f : (isFactory ? 208.0f : 145.0f);
                        const float tg = lit ? 255.0f : (isFactory ? 222.0f : 162.0f);
                        const float tb = lit ? 255.0f : (isFactory ? 230.0f : 172.0f);
                        r = r * (1.0f - cov) + tr * cov;
                        g = g * (1.0f - cov) + tg * cov;
                        b = b * (1.0f - cov) + tb * cov;
                    }
                }
            }

            const float dither = bayer4x4(x, y);
            const size_t idx = ((size_t)y * W + (size_t)x) * 4u;
            img[idx + 0] = (uint8_t)clampf(r + dither, 0.0f, 255.0f);
            img[idx + 1] = (uint8_t)clampf(g + dither, 0.0f, 255.0f);
            img[idx + 2] = (uint8_t)clampf(b + dither, 0.0f, 255.0f);
            img[idx + 3] = (uint8_t)clampf(alpha * 255.0f, 0.0f, 255.0f);
        }
    }
    writeRaw(outPath, W, H, img);
}

void renderSampleOptionButton(const std::string& outPath, int W, int H, const char* label, int accentKind, bool lit)
{
    // accentKind: 0 = cyan, 1 = amber, 2 = ice
    std::vector<uint8_t> img((size_t)(W * H * 4), 0);
    const float ar = (accentKind == 1) ? 245.0f : ((accentKind == 2) ? 135.0f : 18.0f);
    const float ag = (accentKind == 1) ? 172.0f : ((accentKind == 2) ? 215.0f : 228.0f);
    const float ab = (accentKind == 1) ?  62.0f : ((accentKind == 2) ? 255.0f : 200.0f);

    for (int y = 0; y < H; ++y) {
        const float ny = (float)y / (float)(H - 1);
        for (int x = 0; x < W; ++x) {
            const float d = sdRoundBox((float)x, (float)y, 0.5f * (W - 1), 0.5f * (H - 1), 0.5f * W - 1.5f, 0.5f * H - 1.5f, 8.0f);
            if (d > 1.2f) continue;
            const float alpha = smoothstep(1.2f, -0.6f, d);
            float r, g, b;
            if (!lit) {
                r = 15.0f - 3.5f * ny;
                g = 21.0f - 4.5f * ny;
                b = 28.0f - 5.5f * ny;
                const float rim = std::exp(-d * d * 1.1f);
                r += rim * (ar * 0.16f); g += rim * (ag * 0.16f); b += rim * (ab * 0.16f);
            } else {
                r = 12.0f + ar * 0.22f * (1.0f - 0.25f * ny);
                g = 18.0f + ag * 0.25f * (1.0f - 0.25f * ny);
                b = 22.0f + ab * 0.25f * (1.0f - 0.25f * ny);
                const float rim = std::exp(-d * d * 0.9f);
                r += rim * ar * 0.92f; g += rim * ag * 0.92f; b += rim * ab * 0.92f;
                if (y >= 3 && y <= 5 && x >= 14 && x <= W - 15) {
                    r = std::min(255.0f, r + ar * 0.72f);
                    g = std::min(255.0f, g + ag * 0.72f);
                    b = std::min(255.0f, b + ab * 0.72f);
                }
            }

            const float capH = 15.5f;
            const float dTxt = sdTextLine(label, (float)x, (float)y, 0.5f * W, 0.5f * (H - capH), capH, true, 2.7f);
            const float cov = smoothstep(1.85f, 0.75f, dTxt);
            if (cov > 0.005f) {
                const float tr = lit ? 248.0f : 198.0f;
                const float tg = lit ? 254.0f : 214.0f;
                const float tb = lit ? 255.0f : 224.0f;
                r = r * (1.0f - cov) + tr * cov;
                g = g * (1.0f - cov) + tg * cov;
                b = b * (1.0f - cov) + tb * cov;
            }

            const float dither = bayer4x4(x, y);
            const size_t idx = ((size_t)y * W + (size_t)x) * 4u;
            img[idx + 0] = (uint8_t)clampf(r + dither, 0.0f, 255.0f);
            img[idx + 1] = (uint8_t)clampf(g + dither, 0.0f, 255.0f);
            img[idx + 2] = (uint8_t)clampf(b + dither, 0.0f, 255.0f);
            img[idx + 3] = (uint8_t)clampf(alpha * 255.0f, 0.0f, 255.0f);
        }
    }
    writeRaw(outPath, W, H, img);
}

} // namespace

int main(int argc, char** argv)
{
    if (argc < 2) {
        std::fprintf(stderr, "Usage: gen_didje_art <out_dir>\n");
        return 1;
    }
    const std::string dir = argv[1];
    renderBackdrop(dir + "/bg_perform.rgba",  0xD1D3E01u, 1.00f, 0.65f, BgLayout::Full4Rows);
    renderBackdrop(dir + "/bg_groove.rgba",   0xD1D3E02u, 1.05f, 0.80f, BgLayout::ScopeBottomRow);
    renderBackdrop(dir + "/bg_bore.rgba",     0xD1D3E03u, 0.70f, 1.10f, BgLayout::Full4Rows);
    renderBackdrop(dir + "/bg_space.rgba",    0xD1D3E04u, 1.15f, 0.45f, BgLayout::ScopeBottomRow);
    renderBackdrop(dir + "/bg_sample.rgba",   0xD1D3E06u, 0.95f, 0.85f, BgLayout::SampleGridTop3);
    renderBackdrop(dir + "/bg_patterns.rgba", 0xD1D3E05u, 1.10f, 0.75f, BgLayout::PatternGridTop3);

    char nameBuf[64];
    for (int i = 0; i < 48; ++i) {
        std::snprintf(nameBuf, sizeof(nameBuf), "/pat_%02d_off.rgba", i);
        renderPatternTile(dir + nameBuf, i, false);
        std::snprintf(nameBuf, sizeof(nameBuf), "/pat_%02d_on.rgba", i);
        renderPatternTile(dir + nameBuf, i, true);
    }

    for (int d = 0; d < 9; ++d) {
        std::snprintf(nameBuf, sizeof(nameBuf), "/div_%d_off.rgba", d);
        renderDivisionButton(dir + nameBuf, d, false);
        std::snprintf(nameBuf, sizeof(nameBuf), "/div_%d_on.rgba", d);
        renderDivisionButton(dir + nameBuf, d, true);
    }

    static const char* kSegGroups[4] = { "bore", "throat", "toot", "space" };
    for (int g = 0; g < 4; ++g) {
        for (int s = 0; s < 4; ++s) {
            std::snprintf(nameBuf, sizeof(nameBuf), "/btn_%s_%d_off.rgba", kSegGroups[g], s);
            renderSegIconButton(dir + nameBuf, g, s, false);
            std::snprintf(nameBuf, sizeof(nameBuf), "/btn_%s_%d_on.rgba", kSegGroups[g], s);
            renderSegIconButton(dir + nameBuf, g, s, true);
        }
    }

    renderBreathStrip(dir + "/viz_breath_strip.rgba");
    renderVowelStrip(dir + "/viz_vowel_strip.rgba");
    renderPatternStepStrip(dir + "/viz_step_strip.rgba");
    renderPatternVowelStrip(dir + "/viz_pat_vowel_strip.rgba");

    // v1.4 Sample Layer art
    renderSampleOffButton(dir + "/smp_slot_00_off.rgba", false);
    renderSampleOffButton(dir + "/smp_slot_00_on.rgba", true);
    for (int s = 1; s <= 16; ++s) {
        std::snprintf(nameBuf, sizeof(nameBuf), "/smp_slot_%02d_off.rgba", s);
        renderSampleSlotTile(dir + nameBuf, s, false);
        std::snprintf(nameBuf, sizeof(nameBuf), "/smp_slot_%02d_on.rgba", s);
        renderSampleSlotTile(dir + nameBuf, s, true);
    }
    renderSampleOptionButton(dir + "/smp_route_0_off.rgba", 178, 72, "EXCITER",   0, false);
    renderSampleOptionButton(dir + "/smp_route_0_on.rgba",  178, 72, "EXCITER",   0, true);
    renderSampleOptionButton(dir + "/smp_route_1_off.rgba", 178, 72, "LAYER",     1, false);
    renderSampleOptionButton(dir + "/smp_route_1_on.rgba",  178, 72, "LAYER",     1, true);
    renderSampleOptionButton(dir + "/smp_mode_0_off.rgba",  148, 72, "ONE-SHOT",  0, false);
    renderSampleOptionButton(dir + "/smp_mode_0_on.rgba",   148, 72, "ONE-SHOT",  0, true);
    renderSampleOptionButton(dir + "/smp_mode_1_off.rgba",  148, 72, "LOOP",      2, false);
    renderSampleOptionButton(dir + "/smp_mode_1_on.rgba",   148, 72, "LOOP",      2, true);
    renderSampleOptionButton(dir + "/smp_mode_2_off.rgba",  148, 72, "STEP-TRIG", 1, false);
    renderSampleOptionButton(dir + "/smp_mode_2_on.rgba",   148, 72, "STEP-TRIG", 1, true);
    renderSampleOptionButton(dir + "/smp_pitch_0_off.rgba", 174, 72, "FIXED",     0, false);
    renderSampleOptionButton(dir + "/smp_pitch_0_on.rgba",  174, 72, "FIXED",     0, true);
    renderSampleOptionButton(dir + "/smp_pitch_1_off.rgba", 174, 72, "TRACK",     1, false);
    renderSampleOptionButton(dir + "/smp_pitch_1_on.rgba",  174, 72, "TRACK",     1, true);
    return 0;
}
