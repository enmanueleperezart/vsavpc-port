// SPDX-License-Identifier: GPL-3.0-only
// Where this game's ROMs have the portraits of its icon (rom_icon.cpp): the numbers of their tiles, where each goes on
// the screen and the addresses of their colours in the program. The pictures and the colours stay in the ROMs.
#pragma once

#include <cstddef>
#include <cstdint>

namespace port::rom_icon {

struct Tile {
    int16_t x, y;
    uint32_t tile;
    uint8_t flip, palette, w, h; // (flip: 1 sideways, 2 upside down; w, h: 16 x 16 tiles)
};
inline constexpr int kRamp = 6;
struct Portrait {
    size_t first, count;          // its tiles
    int left, top, right, bottom; // the part of the screen taken
    double scale;
    int x, y; // where it goes in the icon, 1024 x 1024
    bool turned;
    int side; // (two portraits: -1 left, 1 right)
    uint32_t ramp[kRamp]; // the rays behind it
    double more;          // ... and how much brighter
};

// The game's data all this reads, summed: another set's is not drawn
inline constexpr uint32_t kSum = 0xB2DF2191;
inline constexpr bool kWeb = false;
// Two portraits: where the line between them is, at the icon's top and bottom (one: -1)
inline constexpr int kSeamTop = -1, kSeamBottom = -1;
inline constexpr uint32_t kFrame[5] = {0x4A2478, 0x743090, 0xA83C94, 0xDC5C94, 0xFF9C8C};
inline constexpr uint32_t kPalettes[] = {0x3AC0A0};
inline constexpr Portrait kPortraits[] = {
    // Morrigan
    {0, 16, 16, 0, 144, 122, 10, -160, 18, false, -1, {0x1C0838, 0x380C50, 0x641060, 0x9C1C80, 0xD03CA0, 0xF880C0}, 0},
};
inline constexpr Tile kTiles[] = {
    {144, 0, 0x1B0A0, 0, 0, 1, 10}, {128, 64, 0x1B02D, 0, 0, 1, 4}, {128, 0, 0x1B037, 0, 0, 1, 2}, {112, 96, 0x1AB5F, 0, 0, 1, 1},
    {112, 80, 0x19A64, 0, 0, 1, 1}, {112, 64, 0x1AB4F, 0, 0, 1, 1}, {80, 112, 0x1AB78, 0, 0, 3, 1}, {64, 112, 0x19A64, 0, 0, 1, 1},
    {48, 112, 0x1B038, 0, 0, 1, 1}, {48, 64, 0x1AB4A, 0, 0, 4, 3}, {32, 80, 0x1AB48, 0, 0, 1, 3}, {32, 64, 0x196EF, 0, 0, 1, 1},
    {32, 0, 0x1AB42, 0, 0, 6, 4}, {16, 128, 0x1B097, 0, 0, 8, 2}, {16, 0, 0x1B01E, 0, 0, 1, 8}, {0, 0, 0x1B04F, 0, 0, 1, 10},
};

} // namespace port::rom_icon
