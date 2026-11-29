// gen_didje_art.cpp - Procedural Calibrated-Abyss FBM backdrops, 24 rhythm-barcode pads & Aether visualizers.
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

enum class BgLayout { Full4Rows = 0, ScopeBottomRow = 1, PatternGridTop3 = 2 };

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
                if (layout == BgLayout::PatternGridTop3 && row < 3) continue;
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

            // Recessed housing tray behind the 6x4 Pattern Matrix (y = 34..468)
            if (layout == BgLayout::PatternGridTop3 && y >= 32 && y <= 472) {
                const float d = sdRoundBox((float)x, (float)y, 640.0f, 251.0f, 624.0f, 217.0f, 12.0f);
                if (d < 2.0f) {
                    const float inside = smoothstep(1.5f, -2.5f, d);
                    r = r * (1.0f - 0.55f * inside) + 6.5f * 0.55f * inside;
                    g = g * (1.0f - 0.55f * inside) + 9.0f * 0.55f * inside;
                    b = b * (1.0f - 0.55f * inside) + 13.0f * 0.55f * inside;
                    const float edge = std::exp(-d * d * 1.2f);
                    r += edge * 3.0f;
                    g += edge * 18.0f;
                    b += edge * 18.0f;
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

// Mirror of Didje.cpp's 24 phrase definitions so every pad renders its true step barcode & sniff markers
struct PadPhrase {
    uint8_t length;
    uint8_t accent[16];
    uint8_t vowel[16];
    uint16_t sniffMask;
};

static constexpr PadPhrase kPadPhrases[24] = {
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
};

void renderPatternTile(const std::string& outPath, int patIdx, bool lit)
{
    constexpr int W = 197, H = 98;
    std::vector<uint8_t> img((size_t)(W * H * 4), 0);
    const PadPhrase& p = kPadPhrases[patIdx];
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
                // Concave matte obsidian surface
                r = 15.0f - 4.0f * ny;
                g = 20.5f - 5.0f * ny;
                b = 27.5f - 6.0f * ny;
                // Subtle recessed rhythm window in lower half (y = 54..90)
                if (y >= 54 && y <= 89 && x >= 10 && x <= W - 11) {
                    r *= 0.72f; g *= 0.74f; b *= 0.78f;
                }
                const float rim = std::exp(-d * d * 1.1f);
                r += rim * 16.0f;
                g += rim * 34.0f;
                b += rim * 40.0f;
            } else {
                // Lit bioluminescent Aether-Cyan concave pad with corner bloom
                const float glow = std::exp(-2.2f * ((nx - 0.5f) * (nx - 0.5f) + (ny - 0.35f) * (ny - 0.35f)));
                r = 12.0f + 10.0f * glow;
                g = 42.0f + 36.0f * glow - 8.0f * ny;
                b = 46.0f + 34.0f * glow - 6.0f * ny;
                if (y >= 54 && y <= 89 && x >= 10 && x <= W - 11) {
                    r *= 0.68f; g *= 0.68f; b *= 0.72f;
                }
                // Crisp glowing #00E5C8 rim + top active LED bar
                const float rim = std::exp(-d * d * 0.9f);
                r += rim * 12.0f;
                g += rim * 220.0f;
                b += rim * 195.0f;
                if (y >= 3 && y <= 5 && x >= 14 && x <= W - 15) {
                    r = std::min(255.0f, r + 20.0f);
                    g = std::min(255.0f, g + 185.0f);
                    b = std::min(255.0f, b + 165.0f);
                }
            }

            // Draw the pattern's exact step accent bars + amber sniff dots inside x = 14..182, y = 56..87
            if (x >= 14 && x <= 182 && y >= 55 && y <= 88) {
                const float barSpan = 169.0f;
                const float cellW = barSpan / (float)nSteps;
                const float relX = (float)(x - 14);
                int sIdx = (int)(relX / cellW);
                if (sIdx >= nSteps) sIdx = nSteps - 1;
                const float localX = relX - (float)sIdx * cellW;
                const float gap = (nSteps <= 4) ? 4.0f : ((nSteps <= 8) ? 2.5f : 1.5f);

                if (localX >= 0.5f * gap && localX <= cellW - 0.5f * gap) {
                    const float acc01 = (float)p.accent[sIdx] * 0.1f;
                    const float vow01 = (float)p.vowel[sIdx] * 0.1f;
                    const int barH = std::max(2, (int)std::round(acc01 * 24.0f));
                    const int barTop = 87 - barH;
                    if (acc01 > 0.02f && y >= barTop && y <= 87) {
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
                    // Circular-breathing inhale sniff marker dot at y = 57..60
                    const bool isSniff = ((p.sniffMask >> sIdx) & 1u) != 0u;
                    if (isSniff) {
                        const float cx = 0.5f * cellW;
                        const float dist2 = (localX - cx) * (localX - cx) + ((float)y - 58.0f) * ((float)y - 58.0f);
                        if (dist2 <= 5.2f) {
                            const float dot = smoothstep(5.2f, 1.2f, dist2);
                            const float boost = lit ? 1.0f : 0.62f;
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

// 58 x 40 custom vector-icon segment button (glyph in top y = 4..21, label area in bottom y = 22..38)
// group: 0 = Bore, 1 = Throat, 2 = Toot, 3 = Space
void renderSegIconButton(const std::string& outPath, int group, int segIdx, bool lit)
{
    constexpr int W = 58, H = 40;
    std::vector<uint8_t> img((size_t)(W * H * 4), 0);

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

            // Compute anti-aliased vector glyph coverage in upper half (x = 10..47, y = 4..21, center = (28.5, 12.5))
            float glyph = 0.0f;
            float amberGlyph = 0.0f;
            const float fx = (float)x, fy = (float)y;
            if (y >= 2 && y <= 23 && x >= 6 && x <= 51) {
                if (group == 0) {
                    // Bore Model: 0=Euca cone, 1=Cylinder, 2=Bell Horn, 3=Deep Log double-ring
                    if (segIdx == 3) {
                        const float rad = std::sqrt((fx - 28.5f) * (fx - 28.5f) + (fy - 12.5f) * (fy - 12.5f));
                        const float dOuter = std::fabs(rad - 7.2f);
                        const float dInner = std::fabs(rad - 3.2f);
                        glyph = std::max(smoothstep(1.4f, 0.3f, dOuter), smoothstep(1.3f, 0.2f, dInner));
                    } else {
                        const float t = clampf((fx - 13.0f) / 31.0f, 0.0f, 1.0f);
                        float halfH = 4.0f;
                        if (segIdx == 0) halfH = 2.2f + 4.4f * t;               // Eucalypt natural taper
                        else if (segIdx == 1) halfH = 4.2f;                     // Cylinder parallel walls
                        else if (segIdx == 2) halfH = 1.8f + 6.8f * t * t;      // Bell Horn flare
                        if (fx >= 13.0f && fx <= 44.0f) {
                            const float dTop = std::fabs(fy - (12.5f - halfH));
                            const float dBot = std::fabs(fy - (12.5f + halfH));
                            glyph = smoothstep(1.35f, 0.25f, std::min(dTop, dBot));
                        }
                    }
                } else if (group == 1) {
                    // Throat Tune: 0=Sub 0.5x, 1=Unison twin, 2=Fifth 3x, 3=Bark pitch-drop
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
                            // Bark: steep downward pitch-swoop fang
                            const float wy = 6.5f + 12.0f * (1.0f - std::exp(-3.4f * t));
                            glyph = smoothstep(1.5f, 0.3f, std::fabs(fy - wy));
                            if (t < 0.22f) amberGlyph = glyph;
                        }
                    }
                } else if (group == 2) {
                    // Toot Harm: harmonic overtone bars (10th, 11th, 12th, 2nd Hoot)
                    static constexpr float kBarX[4] = { 17.0f, 24.5f, 32.0f, 39.5f };
                    static constexpr float kHeights[4][4] = {
                        { 6.0f, 12.0f,  5.0f,  0.0f }, // 10th
                        { 5.5f,  7.0f, 13.0f,  0.0f }, // 11th
                        { 5.5f,  5.0f, 14.5f,  4.0f }, // 12th
                        { 4.5f,  6.5f,  9.5f, 15.5f }, // 2nd Hoot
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
                    // Space Type: 0=Dry dot, 1=Wood room box, 2=Cave arch, 3=Aether star+halo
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
                        // Aether: 4-point star + orbital halo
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
    renderBackdrop(dir + "/bg_patterns.rgba", 0xD1D3E05u, 1.10f, 0.75f, BgLayout::PatternGridTop3);

    char nameBuf[64];
    for (int i = 0; i < 24; ++i) {
        std::snprintf(nameBuf, sizeof(nameBuf), "/pat_%02d_off.rgba", i);
        renderPatternTile(dir + nameBuf, i, false);
        std::snprintf(nameBuf, sizeof(nameBuf), "/pat_%02d_on.rgba", i);
        renderPatternTile(dir + nameBuf, i, true);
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
    return 0;
}
