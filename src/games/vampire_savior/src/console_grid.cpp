// SPDX-License-Identifier: GPL-3.0-only
//
// Vampire Savior Arrange: the character choice's lower cells set as Darkstalkers 3 has them on the PlayStation. The
// arcade set puts Huitzil, Dee and Donovan in a box of their own under the others, a frame between them and Pyron. There they are part
// of the grid: closer in and higher, one frame round them all, the first step of what holds them up in its colour. The
// picture's tiles are changed once, as the graphics are read: the cells moved, what was between them cleared, the frame
// drawn along them; and every frame, while the characters are chosen, their faces and the players' cursors are moved
// with them. What a cursor chooses is the game's own.
#include "console.h"
#include "vsav.h"

#include "machine.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <vector>

namespace cps2recomp {

namespace {
    using namespace vsav;

    // The part changed: the picture's columns 128 to 191 (its right half is the same tiles turned over) and rows 144 to
    // 207, four tiles by four of the scroll screen of 16 x 16, in the graphics from 010000 on
    constexpr int kLeft = 128, kTop = 144, kSize = 64, kMiddle = 192;
    constexpr uint32_t kTiles[4] = {0x15782, 0x15789, 0x15791, 0x1579A};
    constexpr int kBlue = 14, kSoft = 13; // (the cells' pens: their blue and its edge)
    // The colour set of the frame, and the one of the row under it, which has none of its pinks: that row takes the first
    constexpr uint16_t kFrameSet = 0x0A, kStepSet = 0x08;
    constexpr int kStepRow = 176, kStepLeft = 144, kStairs = 192;
    // How far the cells move (the board's to the PlayStation's): Huitzil's and Donovan's in and up, Dee's up, Pyron's down
    constexpr int kInwards = 3, kHigher = 3, kDeeUp = 1, kPyronDown = 1;

    struct Dot {
        int x, y;
    };
    // The left half as pens, and its mirror
    struct Picture {
        std::array<uint8_t, kSize * kSize> pens;
        int At(int x, int y) const {
            x = x >= kMiddle ? 2 * kMiddle - 1 - x : x;
            return x < kLeft || y < kTop || y >= kTop + kSize ? 0 : pens[static_cast<size_t>((y - kTop) * kSize + x - kLeft)];
        }
        void Set(int x, int y, int pen) {
            if (x >= kLeft && x < kMiddle && y >= kTop && y < kTop + kSize) {
                pens[static_cast<size_t>((y - kTop) * kSize + x - kLeft)] = static_cast<uint8_t>(pen);
            }
        }
    };
    constexpr int kFieldLeft = 112, kFieldTop = 112, kFieldAcross = 160, kFieldDown = 104;
    struct Field { // (a set of dots)
        std::vector<bool> in = std::vector<bool>(kFieldAcross * kFieldDown);
        bool Has(int x, int y) const {
            x -= kFieldLeft;
            y -= kFieldTop;
            return x >= 0 && y >= 0 && x < kFieldAcross && y < kFieldDown && in[static_cast<size_t>(y * kFieldAcross + x)];
        }
        void Put(int x, int y) {
            x -= kFieldLeft;
            y -= kFieldTop;
            if (x >= 0 && y >= 0 && x < kFieldAcross && y < kFieldDown) {
                in[static_cast<size_t>(y * kFieldAcross + x)] = true;
            }
        }
        std::vector<Dot> Edge() const {
            std::vector<Dot> dots;
            for (int y = kFieldTop; y < kFieldTop + kFieldDown; y++) {
                for (int x = kFieldLeft; x < kFieldLeft + kFieldAcross; x++) {
                    if (Has(x, y) && !(Has(x + 1, y) && Has(x - 1, y) && Has(x, y + 1) && Has(x, y - 1))) {
                        dots.push_back({x, y});
                    }
                }
            }
            return dots;
        }
        Field Moved(int dx, int dy) const {
            Field moved;
            for (int y = kFieldTop; y < kFieldTop + kFieldDown; y++) {
                for (int x = kFieldLeft; x < kFieldLeft + kFieldAcross; x++) {
                    if (Has(x, y)) {
                        moved.Put(x + dx, y + dy);
                    }
                }
            }
            return moved;
        }
    };
    double Far(const std::vector<Dot> &edge, int x, int y) {
        double best = 1e9;
        for (const Dot &d : edge) {
            best = std::min(best, std::hypot(d.x - x, d.y - y));
        }
        return best;
    }

    // A cell of the grid as the board has it: its blue, from its middle out
    template <typename Pen> Field Cell(const Pen &pen, int left, int right, int top, int bottom) {
        Field cell;
        std::vector<Dot> next = {{(left + right) / 2, (top + bottom) / 2}};
        while (!next.empty()) {
            const Dot d = next.back();
            next.pop_back();
            if (d.x < left || d.x > right || d.y < top || d.y > bottom || cell.Has(d.x, d.y) || pen(d.x, d.y) != kBlue) {
                continue;
            }
            cell.Put(d.x, d.y);
            next.push_back({d.x + 1, d.y});
            next.push_back({d.x - 1, d.y});
            next.push_back({d.x, d.y + 1});
            next.push_back({d.x, d.y - 1});
        }
        return cell;
    }

    size_t Place(int x, int y, int &bit) {
        bit = 7 - (x & 7);
        const uint32_t tile = kTiles[(y - kTop) >> 4] + static_cast<uint32_t>((x - kLeft) >> 4);
        return static_cast<size_t>(tile) * 128 + static_cast<size_t>(y & 15) * 8 + static_cast<size_t>((x >> 3) & 1) * 4;
    }

    void MakeGrid(uint8_t *graphics, size_t size) {
        if (!Arrange() || size < 0x1000000) {
            return;
        }
        Picture was;
        for (int y = kTop; y < kTop + kSize; y++) {
            for (int x = kLeft; x < kMiddle; x++) {
                int bit;
                const uint8_t *const at = &graphics[Place(x, y, bit)];
                was.Set(x, y, ((at[0] >> bit) & 1) | (((at[1] >> bit) & 1) << 1) | (((at[2] >> bit) & 1) << 2) | (((at[3] >> bit) & 1) << 3));
            }
        }
        // (the tiles above the part changed: the cells begin there)
        const auto pen = [&](int x, int y) {
            if (y >= kTop) {
                return was.At(x, y);
            }
            constexpr uint32_t kAbove[2][4] = {{0x1577A, 0x1577B, 0x1381E, 0x1577C}, {0, 0x15773, 0x15774, 0x15775}};
            const int across = x >= kMiddle ? 2 * kMiddle - 1 - x : x, row = (kTop - 1 - y) >> 4;
            if (row > 1 || across < kLeft) {
                return 0;
            }
            const uint32_t tile = kAbove[row][(across - kLeft) >> 4];
            if (!tile) {
                return 0;
            }
            const uint8_t *const at = &graphics[static_cast<size_t>(tile) * 128 +
                                                static_cast<size_t>(y & 15) * 8 + static_cast<size_t>((across >> 3) & 1) * 4];
            const int bit = 7 - (across & 7);
            return ((at[0] >> bit) & 1) | (((at[1] >> bit) & 1) << 1) | (((at[2] >> bit) & 1) << 2) | (((at[3] >> bit) & 1) << 3);
        };
        const Field huitzil = Cell(pen, 149, 178, 152, 179), donovan = Cell(pen, 205, 234, 152, 179), dee = Cell(pen, 177, 206, 165, 190),
                    victor = Cell(pen, 151, 180, 120, 147), aulbath = Cell(pen, 203, 232, 120, 147), pyron = Cell(pen, 177, 206, 135, 160);
        if (!huitzil.Has(163, 166) || !dee.Has(191, 178) || !victor.Has(165, 134) || !pyron.Has(191, 148)) {
            return; // (another picture than the one this was made for: as it is)
        }
        // The row whose colour set changes, in the frame's pens
        static constexpr uint8_t kToFrame[16] = {0, 1, 1, 2, 4, 5, 5, 7, 8, 9, 10, 0, 0, 13, 14, 15};
        Picture now = was;
        for (int y = kStepRow; y < kStairs; y++) {
            for (int x = kStepLeft; x < kMiddle; x++) {
                now.Set(x, y, kToFrame[was.At(x, y)]);
            }
        }
        const Picture steps = now;
        const Field cells[] = {huitzil.Moved(kInwards, -kHigher), donovan.Moved(-kInwards, -kHigher), dee.Moved(0, -kDeeUp), victor, aulbath, pyron.Moved(0, kPyronDown)};

        // What was between and round them cleared; under them the stand goes on up to the frame, and where the frame was
        // over the steps, the steps as they are beside it
        const std::vector<Dot> deeWas = dee.Edge();
        constexpr double kDeesFrame = 7.5;
        for (int y = 147; y < 196; y++) {
            for (int x = 146; x < kMiddle; x++) {
                if ((y >= 184 && Far(deeWas, x, y) > kDeesFrame) || victor.Has(x, y) || (was.At(x, y) == kSoft && y < 149)) {
                    continue;
                }
                int v = 0;
                if (y >= 180 && y < 183) {
                    v = steps.At(x, y + 3);
                } else if (y >= 183) {
                    int from = x;
                    while (from > 150 && Far(deeWas, from, y) <= kDeesFrame) {
                        from -= 9;
                    }
                    v = steps.At(from, y);
                }
                now.Set(x, y, v == kSoft || v == kBlue ? 0 : v);
            }
        }
        // The cells, two dots of dark between them
        std::vector<std::vector<Dot>> edges;
        for (const Field &cell : cells) {
            edges.push_back(cell.Edge());
        }
        Field all;
        for (size_t n = 0; n < std::size(cells); n++) {
            for (int y = kTop; y < kTop + kSize; y++) {
                for (int x = kLeft; x < kMiddle + 16; x++) {
                    if (!cells[n].Has(x, y)) {
                        continue;
                    }
                    all.Put(x, y);
                    bool close = false;
                    for (size_t other = 0; other < std::size(cells); other++) {
                        close = close || (other != n && (cells[other].Has(x, y) || Far(edges[other], x, y) < 1.6));
                    }
                    if (n != 3) { // (Victor's stays as it is)
                        now.Set(x, y, close ? 0 : kBlue);
                    }
                }
            }
        }
        for (const Field &cell : cells) { // (what of them is above and beside the part)
            for (int y = kFieldTop; y < kFieldTop + kFieldDown; y++) {
                for (int x = kFieldLeft; x < kFieldLeft + kFieldAcross; x++) {
                    if (cell.Has(x, y)) {
                        all.Put(x, y);
                    }
                }
            }
        }
        // The frame's way round them: the corners under Huitzil's and Donovan's cells, beside Dee's, filled as a disc would
        Field lower;
        for (int n = 0; n < 3; n++) {
            for (int y = kFieldTop; y < kFieldTop + kFieldDown; y++) {
                for (int x = kFieldLeft; x < kFieldLeft + kFieldAcross; x++) {
                    if (cells[n].Has(x, y)) {
                        lower.Put(x, y);
                    }
                }
            }
        }
        constexpr double kDisc = 9;
        const std::vector<Dot> lowerEdge = lower.Edge();
        std::vector<Dot> clear; // (where the disc's middle can be)
        for (int y = 165; y < 215; y++) {
            for (int x = 130; x < 255; x++) {
                const double far = lower.Has(x, y) ? 0 : Far(lowerEdge, x, y);
                if (far > kDisc && far < kDisc + 3) {
                    clear.push_back({x, y});
                }
            }
        }
        Field round = all;
        for (int y = 176; y < 196; y++) {
            for (int x = 160; x < kMiddle; x++) {
                if (!lower.Has(x, y) && Far(lowerEdge, x, y) <= kDisc && Far(clear, x, y) > kDisc) {
                    round.Put(x, y);
                }
            }
        }
        const std::vector<Dot> way = round.Edge();
        for (int y = 146; y < 197; y++) {
            for (int x = kStepLeft; x < kMiddle; x++) {
                if (all.Has(x, y) || now.At(x, y) == kBlue || now.At(x, y) == kSoft || (x > 165 && y < 176)) {
                    continue;
                }
                const double far = round.Has(x, y) ? 0 : Far(way, x, y) - (y < 176 && x < 170 ? 0.6 : 0); // (a little further out at the sides)
                int ink = 0;
                if (far < 2.0) {
                    if (y >= 148) {
                        now.Set(x, y, 0);
                    }
                    continue;
                }
                if (y < 147 || far >= 3.7) {
                    continue;
                }
                if (far < 2.9) {
                    ink = x < 170 && y >= 160 && y <= 174 ? 9 : y == 148 || y == 149 || y == 178 || y == 179 ? 12 : 11;
                } else {
                    ink = 5;
                }
                if (y >= kStairs) { // (the stairs' own set)
                    ink = ink >= 11 ? 10 : ink;
                }
                now.Set(x, y, ink);
            }
        }
        for (int y = kTop; y < kTop + kSize; y++) {
            for (int x = kLeft; x < kMiddle; x++) {
                int bit;
                uint8_t *const at = &graphics[Place(x, y, bit)];
                const int v = now.At(x, y);
                for (int plane = 0; plane < 4; plane++) {
                    at[plane] = static_cast<uint8_t>((at[plane] & ~(1 << bit)) | (((v >> plane) & 1) << bit));
                }
            }
        }
    }

    bool Choosing() {
        return Ram16(kMode) == 2 && Ram16(kGameStep) == kGameChoosing;
    }
} // namespace

// Before a frame: the map's tiles of the row under the frame in its colours
void GridBeforeFrame(Machine &machine) {
    if (!Arrange() || !Choosing()) {
        return;
    }
    const uint32_t base = (static_cast<uint32_t>(machine.cpsA[2]) * 256) & ~0x3FFFu & 0x3FFFF;
    for (uint32_t at = base; at < base + 0x4000 && at + 4 <= machine.videoRam.size(); at += 4) {
        uint8_t *const entry = &machine.videoRam[at];
        const uint32_t tile = static_cast<uint32_t>(entry[0] << 8 | entry[1]);
        if (tile >= (kTiles[2] & 0xFFFF) + 1 && tile <= (kTiles[2] & 0xFFFF) + 3 && (entry[3] & 0x1F) == kStepSet) {
            entry[3] = static_cast<uint8_t>((entry[3] & 0xE0) | kFrameSet);
        }
    }
}

// The object list as the board takes it: the faces of the lower cells, and the cursors on them, moved with them
void GridObjects(uint16_t *list, int last) {
    if (!Arrange() || !Choosing()) {
        return;
    }
    constexpr uint8_t kPyronsPlace = 0x11, kPlace = 0x03;
    const auto move = [](uint16_t *entry, int dx, int dy) {
        entry[0] = static_cast<uint16_t>((entry[0] & 0xFC00) | ((entry[0] + dx) & 0x3FF));
        entry[1] = static_cast<uint16_t>((entry[1] & 0xFC00) | ((entry[1] + dy) & 0x3FF));
    };
    for (int n = 0; n <= last; n += 4) {
        uint16_t *const entry = &list[n];
        if ((entry[1] & 0x7000) != 0x2000) {
            continue; // (the tiles from 010000 on)
        }
        const uint16_t tile = entry[2], set = entry[3] & 0x1F;
        if (set == 0x1E || set == 0x1F) { // (the players' cursors; the lower three cells' are tiles of their own)
            const bool huitzils = (tile >= 0x17EC && tile <= 0x17EF) || tile == 0x17F6 || tile == 0x17F7;
            const bool donovans = (tile >= 0x17F0 && tile <= 0x17F3) || tile == 0x17F8 || tile == 0x17F9;
            const bool dees = (tile >= 0x17E8 && tile <= 0x17EB) || tile == 0x17F4 || tile == 0x17F5;
            if (huitzils || donovans) {
                move(entry, huitzils ? kInwards : -kInwards, -kHigher);
            } else if (dees) {
                move(entry, 0, -kDeeUp);
            } else if (tile >= 0xB400 && tile < 0xB500 && Ram8(Player(set == 0x1F) + kPlace) == kPyronsPlace) {
                move(entry, 0, kPyronDown);
            }
            continue;
        }
        switch (tile) {
        case 0x3708:
        case 0x370A:
        case 0x388D: move(entry, kInwards, -kHigher); break;                 // Huitzil
        case 0x370D:
        case 0x370F: move(entry, -kInwards + 1, -kHigher); break;            // Donovan (a dot less: his face is one off its cell's middle)
        case 0x3700: move(entry, 0, -kDeeUp); break;                     // Dee
        case 0x370B: move(entry, 0, kPyronDown); break;                  // Pyron
        default: break;
        }
    }
}

void RegisterGrid() {
    TheGame().graphics = MakeGrid;
}

} // namespace cps2recomp
