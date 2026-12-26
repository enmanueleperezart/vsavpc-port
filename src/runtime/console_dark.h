// SPDX-License-Identifier: GPL-3.0-only
// Part of cps2recomp (a change to it: a home console's menus round an arcade game).
//
// The menus in the manner of Darkstalkers 3's on the PlayStation (ConsoleGame::dark): the game's own picture behind them,
// as it is or half as bright, panels half as bright again where the words are, and the game's own letters, all from its
// ROMs (DarkArt). The inks are ramps from light to dark, as that game's.
#pragma once

#include "console.h"
#include "console_letters.h"
#include "game.h"

#include <algorithm>
#include <cstdint>
#include <string>

namespace cps2recomp::dark {

using letters::Canvas;

enum Font { kSmall, kTall, kLarge };
constexpr int kAcross[3] = {8, 8, 16};
constexpr int kDown[3] = {8, 16, 16};

struct Ink {
    uint32_t ramp[6], shadow;
};
inline constexpr Ink kGold = {{0xFFFFFF, 0xFFFF88, 0xFFEE00, 0xFFDD00, 0xFFCC00, 0xFFBB00}, 0x101010};
inline constexpr Ink kGoldDim = {{0x7B7B7B, 0x7B7B42, 0x7B7300, 0x7B6B00, 0x7B6300, 0x7B5A00}, 0x080808};
inline constexpr Ink kGreen = {{0xFFFFFF, 0xC5FFC5, 0x94FF94, 0x63FF63, 0x31FF31, 0x00FF00}, 0x000000};
inline constexpr Ink kSilver = {{0xFFFFFF, 0xDEDEDE, 0xBDBDBD, 0xA5A5A5, 0x848484, 0x6B6B6B}, 0x000000};
inline constexpr Ink kSky = {{0xDDFFEE, 0x00FFEE, 0x00EEFF, 0x00DDFF, 0x00CCFF, 0x00BBFF}, 0x101010};
inline constexpr Ink kSkyLit = {{0xFFFFFF, 0xAAFFFF, 0x55FFFF, 0x22FFFF, 0x00FFFF, 0x00EEFF}, 0x191919};
inline constexpr Ink kSkyRow = {{0xB5D6C5, 0x00D6C5, 0x00C5D6, 0x00B5D6, 0x00ADD6, 0x009CD6}, 0x080808};
inline constexpr Ink kSkyDim = {{0x6B7B73, 0x007B73, 0x00737B, 0x006B7B, 0x00637B, 0x005A7B}, 0x080808};
inline constexpr Ink kGreyDim = {{0x7B7B7B, 0x6B6B6B, 0x636363, 0x525252, 0x4A4A4A, 0x424242}, 0x080808};
inline constexpr Ink kRed = {{0xFFEEEE, 0xFFAA99, 0xFF7766, 0xFF5544, 0xFF3322, 0xEE1111}, 0x101010};

inline const DarkArt *Art() {
    return TheGame().console ? TheGame().console->dark : nullptr;
}

inline int Width(Font font, const std::string &text) {
    return static_cast<int>(text.size()) * kAcross[font];
}
inline void Text(const Canvas &canvas, int x, int y, Font font, const std::string &text, const Ink &ink) {
    const DarkArt &art = *Art();
    for (const char c : text) {
        if (c > ' ' && c <= '~') {
            for (int row = 0; row < kDown[font]; row++) {
                for (int column = 0; column < kAcross[font] || (font == kTall && column < 16); column++) {
                    const int pen = art.pen(font, c, column, row);
                    if (pen >= 0) {
                        canvas.Set(x + column, y + row, pen < 6 ? ink.ramp[pen] : ink.shadow);
                    }
                }
            }
        }
        x += kAcross[font];
    }
}
// (across the board's own 384 columns, or round another middle)
inline void Middle(const Canvas &canvas, int y, Font font, const std::string &text, const Ink &ink, int middle = 192) {
    Text(canvas, middle - Width(font, text) / 2, y, font, text, ink);
}
inline void Right(const Canvas &canvas, int right, int y, Font font, const std::string &text, const Ink &ink) {
    Text(canvas, right - Width(font, text), y, font, text, ink);
}

// The picture behind it all; `half`: half as bright, as behind the lists
inline void Backdrop(const Canvas &canvas, bool half) {
    const uint32_t *picture = Art()->picture();
    for (int y = 0; y < canvas.height && y + 16 < 256; y++) {
        for (int x = 0; x < canvas.width; x++) {
            const int from = std::clamp(x - canvas.left + 64, 0, 511);
            const uint32_t p = picture[(y + 16) * 512 + from];
            canvas.pixels[static_cast<size_t>(y) * canvas.width + x] = (half ? (p >> 1) & 0x7F7F7F : p) | 0xFF000000u;
        }
    }
}
// A panel: what is under it half as bright
inline void Panel(const Canvas &canvas, int x, int y, int w, int h) {
    canvas.Dim(x + canvas.left, y, w, h, 50);
}

inline void Bat(const Canvas &canvas, int x, int y, int64_t tick) {
    const DarkArt &art = *Art();
    const int frame = static_cast<int>(tick / 5 % art.batFrames);
    for (int row = 0; row < 16; row++) {
        for (int column = 0; column < 48; column++) {
            const int colour = art.bat(frame, column, row);
            if (colour >= 0) {
                canvas.Set(x + column, y + row, static_cast<uint32_t>(colour));
            }
        }
    }
}

// A small bar for a fighter waiting (of 1000: `health`, and `ceiling`, what it can still get back), its face in a frame at
// the outer end: the `n`th of side `side`, under that side's own bar. In the manner of the game's panel: silver round the
// face, yellow round the bar and a dark line in it, and inside the panel's own colours of the moment, seen through as its are:
// green, which pulses, white what can come back, red what is lost; one that is out, dark
inline void Mate(const Canvas &canvas, int side, int n, int character, int colours, int health, int ceiling) {
    const int lower = TheGame().console->lower ? TheGame().console->lower(side) : 0;
    constexpr int kTop = 39, kLeft = 8, kEach = 62;       // where the first is, and how far on the next
    constexpr int kFaceW = 18, kFaceH = 12, kFromX = 10, kFromY = 7; // the part of the face shown
    constexpr int kBarAt = kFaceW + 3, kBarTop = 3, kBarW = 36, kBarH = 6;
    const bool out = health <= 0;
    // (drawn as player 1's; player 2's is its reflection)
    const auto set = [&](int x, int y, uint32_t colour) {
        x += kLeft + n * kEach;
        if (out) {
            const uint32_t grey = ((colour >> 16 & 255) * 3 + (colour >> 8 & 255) * 5 + (colour & 255)) / 9 * 2 / 5;
            colour = grey << 16 | grey << 8 | grey;
        }
        canvas.Set(side == 0 ? x : 383 - x, kTop + lower + y, colour);
    };
    // The bar, and the slanted end the panel's bars have
    const auto glass = [&](int x, int y) { return x > 0 && x < kBarW - 1 && y > 0 && y < kBarH - 1; };
    for (int y = -2; y < kBarH + 2; y++) {
        const int slant = (kBarH + 1 - y) / 2;
        for (int x = -2; x < kBarW + slant; x++) {
            if (glass(x, y)) {
                continue;
            }
            const bool edge = y == -2 || y == kBarH + 1 || x >= kBarW + slant - 1, line = x >= 0 && x < kBarW && y >= 0 && y < kBarH;
            set(kBarAt + x, kBarTop + y, edge ? 0x181008 : line ? 0x444444 : y == -1 ? 0xFFFF77 : 0xFFEE00);
        }
    }
    const int inside = kBarW - 2, green = out ? 0 : std::max(health * inside / 1000, 1), white = std::max(ceiling * inside / 1000, green);
    for (int part = 0; part < 3; part++) {
        int share = 0;
        const uint32_t colour = TheGame().console->bar ? TheGame().console->bar(part, share) : part == 0 ? 0x20A868 : part == 1 ? 0xD0D8D4 : 0x700810;
        for (int x = part == 0 ? 0 : part == 1 ? green : white; x < (part == 0 ? green : part == 1 ? white : inside); x++) {
            for (int y = 1; y < kBarH - 1; y++) {
                const int across = kLeft + n * kEach + kBarAt + 1 + x, down = kTop + lower + kBarTop + y;
                const uint32_t under = share ? canvas.Get(side == 0 ? across : 383 - across, down) : 0;
                uint32_t lit = share ? 0 : colour;
                for (int shift = 0; share && shift < 24; shift += 8) {
                    lit |= std::min<uint32_t>((under >> shift & 0xFF) * 5 / 8 + (colour >> shift & 0xFF) * static_cast<uint32_t>(share) / 32, 255) << shift;
                }
                set(kBarAt + 1 + x, kBarTop + y, lit);
            }
        }
    }
    // The face
    uint32_t face[32 * 32];
    if (!TheGame().console->face(character, colours, face)) {
        std::fill_n(face, 32 * 32, 0u);
    }
    for (int y = -2; y < kFaceH + 2; y++) {
        for (int x = -2; x < kFaceW + 2; x++) {
            const int across = std::min(x + 2, kFaceW + 1 - x), down = std::min(y + 2, kFaceH + 1 - y), corner = across + down;
            if (corner < 2) {
                continue; // (round corners)
            }
            if (across == 0 || down == 0 || corner == 2) {
                set(x, y, 0x181418);
            } else if (across == 1 || down == 1 || corner == 4) {
                set(x, y, y < kFaceH / 3 ? 0xF0F0F8 : y < kFaceH * 2 / 3 ? 0xB8B8C8 : 0x808090);
            } else {
                // (the faces look left; what the panel's frame hides of one, as what is beside it)
                const int row = kFromY + y;
                int column = kFromX + kFaceW - 1 - x;
                while (column > 0 && !face[row * 32 + column]) {
                    column--;
                }
                const uint32_t p = face[row * 32 + column];
                set(x, y, (p & 0xFF) << 16 | (p & 0xFF00) | (p >> 16 & 0xFF));
            }
        }
    }
}

// A star of a list's levels (the arcade game has none: this one is drawn here)
inline void Star(const Canvas &canvas, int x, int y, bool full, bool lit) {
    static constexpr char kStar[7][9] = {"...11...", "...12...", "11122233", ".122233.", "..2233..", ".22..33.", ".3....3."};
    static constexpr uint32_t kShades[2][3] = {{0xFFFFFF, 0xCCCCCC, 0x888888}, {0xFFFF99, 0xFFEE00, 0xDD9900}};
    for (int pass = 0; pass < 2; pass++) {
        for (int row = 0; row < 7; row++) {
            for (int column = 0; column < 8; column++) {
                const char c = kStar[row][column];
                if (c == '.') {
                    continue;
                }
                uint32_t shade = kShades[full][c - '1'];
                if (!lit) {
                    shade = ((shade >> 1) & 0x7F7F7F) + ((shade >> 2) & 0x3F3F3F);
                }
                canvas.Set(x + column + (pass ? 0 : 1), y + row + (pass ? 0 : 1), pass ? shade : 0x080808);
            }
        }
    }
}

// The four signs of a PlayStation gamepad's buttons, in their colours, eight by eight (`which`: 0 cross, 1 circle, 2 square,
// 3 triangle)
inline void Sign(const Canvas &canvas, int x, int y, int which, bool lit) {
    static constexpr uint8_t kSigns[4][8] = {{0xC3, 0x66, 0x3C, 0x18, 0x18, 0x3C, 0x66, 0xC3},
                                             {0x3C, 0x66, 0xC3, 0xC3, 0xC3, 0xC3, 0x66, 0x3C},
                                             {0xFF, 0xFF, 0xC3, 0xC3, 0xC3, 0xC3, 0xFF, 0xFF},
                                             {0x18, 0x18, 0x3C, 0x24, 0x66, 0x42, 0xFF, 0xFF}};
    static constexpr uint32_t kColours[4] = {0x33AAFF, 0xFF4455, 0xFF88BB, 0x44DD66};
    for (int pass = 0; pass < 2; pass++) {
        for (int row = 0; row < 8; row++) {
            for (int column = 0; column < 8; column++) {
                if ((kSigns[which][row] >> (7 - column)) & 1) {
                    const uint32_t c = kColours[which];
                    canvas.Set(x + column + 1 - pass, y + row + 1 - pass, !pass ? 0x080808 : lit ? c : (c >> 1) & 0x7F7F7F);
                }
            }
        }
    }
}

} // namespace cps2recomp::dark
