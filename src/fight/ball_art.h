// SPDX-License-Identifier: GPL-3.0-only
//
// The Ball battle's ball (court.cpp), drawn as the board's games draw theirs: a few flat steps of a colour, a dark line round
// it, the light from above and to the left whichever way it has turned. A blood-red ball with a golden bat on it; struck hard,
// in flames that trail behind it. All of it worked out here: no picture of any game's is used.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace cps2recomp::ball_art {

constexpr int kSize = 112;                  // the picture's side, the ball in its middle
constexpr float kPixel = 7.0f / 9;          // a pixel's width for its height, 384 x 224 of them shown 4:3: what is to be seen
                                            // round is drawn wider than it is tall
constexpr uint32_t kOpaque = 0xFF000000u;   // (0: nothing there)

constexpr uint32_t Rgb(uint32_t rgb) { // (0xRRGGBB, as the picture has it: red in the low byte)
    return kOpaque | (rgb >> 16 & 0xFF) | (rgb & 0xFF00) | (rgb & 0xFF) << 16;
}

// The bat, facing the viewer: half of it (the other is its reflection), y down, about -1 to 1
inline bool InBat(float x, float y) {
    static constexpr float kEdge[][2] = {
        {0.00f, -0.16f}, {0.08f, -0.18f}, {0.17f, -0.46f}, {0.22f, -0.06f}, {0.34f, -0.02f}, {0.46f, -0.30f}, {0.58f, -0.46f},
        {0.86f, -0.26f}, {1.02f, 0.26f},  {0.82f, 0.10f},  {0.70f, 0.14f},  {0.60f, 0.46f},  {0.46f, 0.20f},  {0.34f, 0.22f},
        {0.22f, 0.32f},  {0.12f, 0.40f},  {0.00f, 0.70f}};
    x = std::fabs(x);
    bool in = false;
    const int count = static_cast<int>(sizeof(kEdge) / sizeof(kEdge[0]));
    for (int i = 0, j = count - 1; i < count; j = i++) {
        const float *a = kEdge[i], *b = kEdge[j];
        if ((a[1] > y) != (b[1] > y) && x < (b[0] - a[0]) * (y - a[1]) / (b[1] - a[1]) + a[0]) {
            in = !in;
        }
    }
    return in;
}

// The ball `turn` radians round, `across` and `down` its half width and half height; `heat` 0, or 1 to be in flames, that
// trail away from (vx, vy) (y up) and flicker with `frame`
inline void Draw(std::vector<uint32_t> &out, float turn, float across, float down, bool heat, float vx, float vy, int frame) {
    out.assign(static_cast<size_t>(kSize) * kSize, 0);
    constexpr float kMiddle = kSize / 2.0f;
    if (heat) {
        static constexpr uint32_t kFlame[] = {Rgb(0x7A1018), Rgb(0xD83410), Rgb(0xFF8C18), Rgb(0xFFD848), Rgb(0xFFFCC8)};
        const float speed = std::sqrt(vx * vx + vy * vy);
        // (where the flames go: back along its way, and up a little; standing still, up)
        float bx = speed > 0.5f ? -vx / speed : 0, by = speed > 0.5f ? vy / speed : -1;
        by -= 0.35f;
        const float length = std::sqrt(bx * bx + by * by);
        bx /= length, by /= length;
        const float reach = 14.0f + std::min(speed, 14.0f) * 1.5f;
        for (int y = 0; y < kSize; y++) {
            for (int x = 0; x < kSize; x++) {
                const float dx = (x + 0.5f - kMiddle) * kPixel, dy = y + 0.5f - kMiddle;
                const float along = dx * bx + dy * by, side = -dx * by + dy * bx;
                // (tongues: how far back the flames go at each place across, moving with the frames)
                const float wave = std::sin(side * 0.55f + frame * 0.9f) * 0.5f + std::sin(side * 0.27f - frame * 0.55f + 1.3f) * 0.5f;
                const float licks = std::sin(along * 0.33f - frame * 1.1f) * 2.2f;
                const float radius = down + 3.0f;
                float far;
                if (along <= 0) {
                    far = 1.0f - (std::sqrt(dx * dx + dy * dy) - down) / 3.6f;
                } else {
                    const float narrow = std::max(0.0f, 1.0f - along / (radius + reach * (1.0f + 0.35f * wave)));
                    const float half = radius * std::pow(narrow, 0.62f) * 1.12f;
                    far = half > 0 ? (half - std::fabs(side + licks * along / 40.0f)) / 7.0f : -1.0f;
                }
                if (far > 0) {
                    out[static_cast<size_t>(y) * kSize + x] = kFlame[std::min(4, static_cast<int>(far * 3.2f))];
                }
            }
        }
    }
    static constexpr uint32_t kRed[] = {Rgb(0x30061A), Rgb(0x5C0A20), Rgb(0x941024), Rgb(0xC82028), Rgb(0xF04C38), Rgb(0xFF9068)};
    static constexpr uint32_t kHot[] = {Rgb(0x6C0C10), Rgb(0x9C1810), Rgb(0xD03010), Rgb(0xF05818), Rgb(0xFF8828), Rgb(0xFFC050)};
    static constexpr uint32_t kGold[] = {Rgb(0x5C2C10), Rgb(0x8C4C10), Rgb(0xC88018), Rgb(0xF0B428), Rgb(0xFFE060)};
    static constexpr uint32_t kPale[] = {Rgb(0xF0A020), Rgb(0xFFC838), Rgb(0xFFE468), Rgb(0xFFF4A0), Rgb(0xFFFCD8)};
    constexpr uint32_t kLine = Rgb(0x14040E), kRim = Rgb(0x7A3C98), kShine = Rgb(0xFFF4E4);
    const uint32_t *const body = heat ? kHot : kRed, *const mark = heat ? kPale : kGold;
    const float cosine = std::cos(turn), sine = std::sin(turn);
    // (the bat's place on the ball: bent round it)
    const auto bat = [&](float nx, float ny) {
        const float r = std::sqrt(nx * nx + ny * ny), bend = r > 0.001f ? std::asin(std::min(r, 1.0f)) / (r * 1.28f) : 1.0f / 1.28f;
        const float u = (nx * cosine + ny * sine) * bend, v = (-nx * sine + ny * cosine) * bend;
        return InBat(u / 0.92f, v / 0.92f + 0.03f);
    };
    for (int y = 0; y < kSize; y++) {
        for (int x = 0; x < kSize; x++) {
            const float nx = (x + 0.5f - kMiddle) / across, ny = (y + 0.5f - kMiddle) / down;
            const float r = nx * nx + ny * ny;
            const float ox = (x + 0.5f - kMiddle) / (across + 1.0f), oy = (y + 0.5f - kMiddle) / (down + 1.0f);
            uint32_t &pixel = out[static_cast<size_t>(y) * kSize + x];
            if (r >= 1.0f) {
                if (ox * ox + oy * oy < 1.0f) {
                    pixel = kLine;
                }
                continue;
            }
            const float nz = std::sqrt(1.0f - r);
            const float light = nx * -0.50f + ny * -0.62f + nz * 0.60f;
            int step = light < -0.12f ? 0 : light < 0.20f ? 1 : light < 0.52f ? 2 : light < 0.80f ? 3 : light < 0.94f ? 4 : 5;
            // (sixteen looks at each pixel: the bat's where half of them are)
            int seen = 0;
            for (int n = 0; n < 16; n++) {
                seen += bat(nx + ((n & 3) - 1.5f) * 0.25f / across, ny + ((n >> 2) - 1.5f) * 0.25f / down) ? 1 : 0;
            }
            if (seen >= 8) {
                pixel = mark[std::min(step + 1, 4)];
            } else {
                // (a dark line round the bat, that stands it off the ball)
                const float px = 1.0f / across, py = 1.0f / down;
                const bool under = bat(nx - px, ny) || bat(nx + px, ny) || bat(nx, ny - py) || bat(nx, ny + py);
                pixel = under ? (heat ? kHot[0] : kRed[0]) : body[step];
            }
            // (the light thrown back at it from below, as violet along the edge)
            if (!heat && r > 0.80f && nx * 0.62f + ny * 0.78f > 0.72f) {
                pixel = kRim;
            }
            // The shine
            const float sx = (nx + 0.42f) / 0.20f, sy = (ny + 0.52f) / 0.13f;
            if (sx * sx + sy * sy + sx * sy * 0.9f < 1.0f) {
                pixel = kShine;
            }
        }
    }
}

} // namespace cps2recomp::ball_art
