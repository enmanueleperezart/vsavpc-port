// SPDX-License-Identifier: GPL-3.0-only
//
// Vampire Savior: what the console menu (runtime/console.h, port/console.h) needs to know of the game, and the art of its
// menus, in the manner of Darkstalkers 3's on the PlayStation (runtime/console_dark.h): the versus screen's picture, the
// game's three fonts and the small bat of one of its fighters, all read from the player's ROMs as it runs. Found by
// running it: the show with a coin put in, the character choice with its sounds traced, the versus screen's map as it is
// drawn (01F856).
#include "console.h"
#include "battle.h"
#include "court.h"
#include "modes.h"
#include "vsav.h"

#include "machine.h"

#include <algorithm>
#include <cstring>
#include <iterator>
#include <string_view>

namespace cps2recomp {

void BoardChoicesNow(); // board.cpp
void GridBeforeFrame(Machine &machine); // console_grid.cpp
void GridObjects(uint16_t *list, int last);
void RegisterGrid();

namespace {
    using namespace vsav;

    // kMode: the board's own start is over once it has been at the second; the title that waits for Start; a game; the
    // introduction, whose step (kGameStep) from kTitle on is the title
    constexpr uint16_t kBooted = 0x06, kLoop = 0x0C, kCoinTitle = 0x04, kPlaying = 0x02, kIntroduction = 0x18, kTitle = 0x10;
    bool g_booted = false;

    bool InGame() {
        return Ram16(kMode) == kPlaying && (Ram16(kGameStep) != 0 || Ram8(kPlayersIn) != 0);
    }
    bool CoinTitle() {
        return g_booted && Ram16(kMode) == kCoinTitle && Ram8(kCredits) != 0;
    }

    // --- sounds: the character choice's cursor, and a character taken, as it asks for them (the middle of the stereo) ---
    constexpr uint16_t kSounds[] = {0x170, 0x171, 0x171};
    constexpr uint16_t kQueueMask = 0xFF0;
    void Request(uint32_t code, uint32_t with) {
        const uint16_t at = Ram16(kSoundQueueEnd) & kQueueMask;
        SetRam32(kSoundQueue + at, code);
        SetRam32(kSoundQueue + at + 4, with);
        SetRam32(kSoundQueue + at + 8, 0);
        SetRam32(kSoundQueue + at + 12, 0);
        SetRam16(kSoundQueueEnd, static_cast<uint16_t>((at + 0x10) & kQueueMask));
    }

    // --- the art ---

    ConsoleGame g_console;
    DarkArt g_art;

    uint8_t PenOf(const uint8_t *strip, int column) { // (eight pixels, a bit plane a byte)
        const int s = 7 - column;
        return static_cast<uint8_t>(((strip[0] >> s) & 1) | (((strip[1] >> s) & 1) << 1) | (((strip[2] >> s) & 1) << 2) | (((strip[3] >> s) & 1) << 3));
    }
    uint32_t Shown(uint16_t colour) { // (a colour of the board's at its full brightness)
        const uint32_t r = ((colour >> 8) & 15) * 0x11, g = ((colour >> 4) & 15) * 0x11, b = (colour & 15) * 0x11;
        return r | g << 8 | b << 16;
    }

    // The versus screen's picture: the scroll screen of 32-pixel tiles, two blocks of eight by eight (down, then across) of
    // the game's table of them, each entry a tile less kFirst and its attributes; its nine palettes follow one another
    const uint32_t *Picture() {
        constexpr uint32_t kBlocks = 0x384B98, kPalettes = 0x3E40B8, kFirst = 0x600;
        constexpr uint32_t kBlock[2] = {34, 35};
        static std::vector<uint32_t> picture;
        if (picture.empty()) {
            picture.assign(512 * 256, 0);
            const std::vector<uint8_t> &graphics = *g_console.graphics;
            const auto word = [](uint32_t at) { return static_cast<uint16_t>(Program(at)[0] << 8 | Program(at)[1]); };
            for (int block = 0; block < 2; block++) {
                for (int n = 0; n < 64; n++) {
                    const uint32_t entry = At(kBlocks) + kBlock[block] * 256 + static_cast<uint32_t>(n) * 4;
                    const uint32_t tile = (word(entry) + kFirst) & 0x3FFF;
                    const uint16_t attributes = word(entry + 2);
                    const int left = block * 256 + (n >> 3) * 32, top = (n & 7) * 32;
                    for (int y = 0; y < 32; y++) {
                        const size_t row = 0x800000 + static_cast<size_t>(tile) * 512 + static_cast<size_t>(attributes & 0x40 ? 31 - y : y) * 16;
                        if (row + 16 > graphics.size()) {
                            continue;
                        }
                        for (int x = 0; x < 32; x++) {
                            const int column = attributes & 0x20 ? 31 - x : x;
                            const uint8_t pen = PenOf(&graphics[row + static_cast<size_t>(column >> 3) * 4], column & 7);
                            if (pen != 15) {
                                picture[static_cast<size_t>(top + y) * 512 + left + x] =
                                    Shown(word(At(kPalettes) + (attributes & 0x1Fu) * 32 + pen * 2u));
                            }
                        }
                    }
                }
            }
        }
        return picture.data();
    }

    // How far down the lines under a player's bar go, for the meter of its Dark Force ("TIME", there while one lasts): they
    // slide down as it comes and back up a little after it is gone
    int g_down[2] = {0, 0}, g_metered[2] = {0, 0};
    void MeterSeen(const uint16_t *list, int last) {
        constexpr int kMeterY = 32, kRoom = 11, kAfter = 12;
        for (int i = 0; i <= last; i += 4) {
            const uint32_t tile = native_video::FirstTile(list[i + 2], list[i + 1], PlusBoard());
            if (tile >= 0x13EA0 && tile < 0x13EF0 && (list[i + 3] & 0x1F) < 5 && (list[i + 1] & 0x3FF) - 16 == kMeterY) {
                g_metered[(list[i] & 0x3FF) - 64 >= 192] = kAfter;
            }
        }
        for (int side = 0; side < 2; side++) {
            g_metered[side] = std::max(g_metered[side] - 1, 0);
            g_down[side] = std::clamp(g_down[side] + (g_metered[side] ? 2 : -2), 0, kRoom);
        }
    }

    // The life bars' colours of the moment: pens of the panel's palette, the green's pulsing as the game changes it (see_through.cpp
    // has them over the stage in the same shares)
    uint32_t g_bars[3] = {};
    void BarsSeen(Machine &machine) {
        constexpr uint32_t kPens[3] = {8, 7, 1};
        for (int part = 0; part < 3; part++) {
            const uint32_t colour = machine.cpu.Read(Ram32(kPaletteBuffer) + kPens[part] * 2, 1), bright = 0x0F + ((colour >> 12 & 15) << 1);
            const auto level = [&](int shift) { return (colour >> shift & 15) * 0x11 * bright / 0x2D; };
            g_bars[part] = level(8) << 16 | level(4) << 8 | level(0);
        }
    }
    uint32_t Bar(int part, int &share) {
        constexpr int kShares[3] = {16, 22, 19}; // (the green half as much: a veil is over it)
        share = FeatureOn("smooth_meshes") ? kShares[part] : 0;
        return g_bars[part];
    }

    // The faces the panel has beside the clock: four objects' tiles each (the ones under them a row of sixteen on), by the
    // character's number, as they come in at the start of a round; in the first palette of a set of the character's
    bool Face(int character, int colours, uint32_t *out) {
        static constexpr uint32_t kFaces[] = {
            0x13DCE, 0x13DA4, 0x13DC6, 0x13DA6, 0x13DAA, 0x13DAC, 0x13DAE, 0x13DC4, 0x13DA2, 0x13DC0, 0x13DC2, 0,       0x13DCA,
            0x13DA8, 0x13DCC, 0x13DC8, 0x1FFA2, 0x1FFA4, 0x13DC6, 0x1FFA6, 0,       0x1FFA0, 0,       0,       0x13DA2};
        const std::vector<uint8_t> &graphics = *g_console.graphics;
        if (character < 0 || character >= static_cast<int>(std::size(kFaces)) || !kFaces[character] || (kFaces[character] + 18) * 128u > graphics.size()) {
            return false;
        }
        const auto word = [](uint32_t at) { return static_cast<uint32_t>(Program(at)[0] << 8 | Program(at)[1]); };
        const uint32_t entry = kColourSets + 4u * static_cast<uint32_t>(character);
        const bool hidden = std::any_of(std::begin(family::kHidden), std::end(family::kHidden), [character](const Character &c) { return c.number == character; });
        const int set = hidden ? colours & 1 : colours % kColourSetsEach;
        const uint32_t palette = (word(entry) << 16 | word(entry + 2)) + static_cast<uint32_t>(set) * kColourSetSize;
        for (int y = 0; y < 32; y++) {
            for (int x = 0; x < 32; x++) {
                const uint32_t tile = kFaces[character] + static_cast<uint32_t>((y >> 4) * 16 + (x >> 4));
                const size_t at = static_cast<size_t>(tile) * 128 + static_cast<size_t>(y & 15) * 8 + static_cast<size_t>((x >> 3) & 1) * 4;
                const uint8_t pen = PenOf(&graphics[at], x & 7);
                out[y * 32 + x] = pen == 15 ? 0 : 0xFF000000u | Shown(static_cast<uint16_t>(word(palette + pen * 2u)));
            }
        }
        return true;
    }

    // The letters, by their ASCII codes: the small ones are tiles of the scroll screen of 8 x 8, the others objects' tiles
    int Letter(int font, char letter, int column, int row) {
        constexpr size_t kSmall = 0x800000, kTall = 0x138A0, kLarge = 0x13980;
        const size_t code = static_cast<uint8_t>(letter);
        const size_t at = font == 0 ? kSmall + code * 64 + static_cast<size_t>(row) * 8
                                    : ((font == 1 ? kTall : kLarge) + code) * 128 + static_cast<size_t>(row) * 8 + static_cast<size_t>(column >> 3) * 4;
        const std::vector<uint8_t> &graphics = *g_console.graphics;
        if (at + 4 > graphics.size()) {
            return -1;
        }
        const uint8_t pen = PenOf(&graphics[at], column & 7);
        return pen == 15 ? -1 : std::min<int>(pen, 6);
    }

    // The bat: four steps of its wings, each of up to three tiles, set so that its face stays where it is
    int Bat(int frame, int column, int row) {
        struct Step {
            uint32_t tile;
            int x, y;
        };
        static constexpr Step kSteps[] = {{0x17AE9, 0, 0}, {0x17AE0, 0, 1}, {0x17AE3, 0, 2}, {0x17AE0, 0, 1}, {0x17AE9, 0, 0}, {0x17AE6, 0, -1}};
        static constexpr int kColours[16] = {0, 0, 0, 0, 0, 0, 0, 0, 0x6B085A, 0x6B6B6B, 0x8C8C8C, 0xADADAD, 0xDE8C7B, 0xFFAD8C, 0xFFFFFF, -1};
        const Step &step = kSteps[frame % static_cast<int>(std::size(kSteps))];
        column -= step.x;
        row -= step.y;
        if (column < 0 || column >= (step.tile == 0x17AE9 ? 32 : 48) || row < 0 || row >= 16) {
            return -1;
        }
        const size_t at = (static_cast<size_t>(step.tile) + static_cast<size_t>(column >> 4)) * 128 + static_cast<size_t>(row) * 8 + static_cast<size_t>((column >> 3) & 1) * 4;
        const std::vector<uint8_t> &graphics = *g_console.graphics;
        return at + 4 > graphics.size() ? -1 : kColours[PenOf(&graphics[at], column & 7)];
    }

    // --- the board's own words: a console asks for no coins, and only its title asks for Start ---

    // In the program (its data, which the game reads as it writes them on the picture)
    void Words(bool ours) {
        struct Change {
            uint32_t at;
            std::string was;
        };
        static std::vector<Change> changes;
        static bool found = false, now = false;
        if (!found) {
            found = true;
            std::vector<std::string> words = {"FREE PLAY", "CONTINUE REQUIRES ONLY 1 COIN", "PRESS 1P OR 2P START", "PRESS START", "INSERT COIN",
                                              "INSERT 1 MORE COIN", "1 MORE COIN", "CREDITS:", "COINS:"};
            for (int n = 2; n <= 9; n++) {
                words.push_back("INSERT " + std::to_string(n) + " MORE COINS");
                words.push_back("INSERT " + std::to_string(n) + " COINS");
            }
            // (Arrange reads a copy of them in its second ROM)
            std::vector<std::pair<uint32_t, uint32_t>> where = {{At(0x1D2F0), At(0x1D700)}};
            if (Arrange() && InProgram(Machine::kWindow + 0x3F90)) {
                where.push_back({Machine::kWindow + 0x3B80, Machine::kWindow + 0x3F90});
            }
            for (const auto &[from, to] : where)
            for (uint32_t at = from; at < to;) {
                size_t size = 1;
                for (const std::string &word : words) {
                    if (memcmp(Program(at), word.data(), word.size()) == 0) {
                        changes.push_back({at, word});
                        size = word.size();
                        break;
                    }
                }
                at += static_cast<uint32_t>(size);
            }
        }
        if (ours != now) {
            now = ours;
            for (const Change &c : changes) {
                if (ours) {
                    memset(Program(c.at), 0x1F, c.was.size());
                } else {
                    memcpy(Program(c.at), c.was.data(), c.was.size());
                }
            }
        }
    }
    // ... and the panel's, which are objects: INSERT COIN and the like, FREE PLAY, PRESS START, JOIN IN
    void PanelWords(uint16_t *list, int &last) {
        GridObjects(list, last);
        MeterSeen(list, last);
        court::MarkFront(list, last);
        const bool count = g_console.noContinue && g_console.quoting();
        for (int n = 0; n <= last; n += 4) {
            const uint16_t tile = list[n + 2];
            if ((list[n + 1] & 0x7000) == 0x2000 && tile >= 0x3D0A && tile <= 0x3D5F &&
                (tile <= 0x3D2F || (tile >= 0x3D40 && tile <= 0x3D46) || tile >= 0x3D5A || count)) { // (count: CONTINUE and its number)
                list[n + 1] = static_cast<uint16_t>((list[n + 1] & 0xFC00) | 0x100); // (under the picture)
            }
        }
    }
    // The title that waits for Start counts the credits: the number, on the screen of 8 x 8 tiles
    void NoCount(Machine &machine) {
        constexpr uint16_t kBlank = 0x20, kPalette = 0x1F;
        for (uint32_t at = 0; at < 0x4000; at += 4) {
            uint8_t *entry = &machine.videoRam[at];
            const uint16_t tile = static_cast<uint16_t>(entry[0] << 8 | entry[1]);
            if ((tile <= 9 || (tile >= '0' && tile <= '9')) && (entry[3] & 0x1F) == kPalette) {
                entry[0] = 0;
                entry[1] = kBlank;
            }
        }
    }

    // The names the game of this region has for them (family.h's are the Japanese game's)
    const char *NameOf(const char *name) {
        static constexpr struct {
            std::string_view was;
            const char *is;
        } kNames[] = {{"Bulleta", "B.B.Hood"}, {"Gallon", "J.Talbain"}, {"Zabel", "L.Raptor"}, {"Aulbath", "Rikuo"}, {"Lei-Lei", "Hsien-Ko"}, {"Dark Gallon", "D.Talbain"}};
        for (const auto &n : kNames) {
            if (n.was == name) {
                return n.is;
            }
        }
        return name;
    }
} // namespace

void ConsoleBeforeFrame(Machine &machine) {
    BarsSeen(machine);
    if (machine.frame <= 1) {
        g_booted = false;
    }
    // (the show without its two notices, the violence rating's, shown twice, and "Winners don't use drugs": the step that would
    // begin one is the next)
    if (const uint16_t at = Ram16(kMode); FeatureOn("console_menu") && (at == 0x1C || at == 0x2E || at == 0x3A) && Ram16(kGameStep) == 0) {
        SetRam16(kMode, static_cast<uint16_t>(at + 2));
    } else if (at == kCoinTitle && g_booted && FeatureOn("console_menu") && Ram16(kGameStep) == 2) {
        // (... and the first of them again after a game over: the same step as the title with a credit, which stays at its 0)
        SetRam16(kMode, kBooted);
        SetRam16(kGameStep, 0);
    }
    const uint16_t mode = Ram16(kMode);
    g_booted = g_booted || mode == kBooted || mode >= kLoop;
    const bool on = FeatureOn("console_menu") && !OnlinePlay();
    Words(on);
    machine.video.objectsTaken = on ? PanelWords : nullptr;
    if (on) {
        GridBeforeFrame(machine);
    }
    if (on && mode == kCoinTitle) {
        NoCount(machine);
    }
}

void RegisterConsole() {
    g_art.picture = Picture;
    g_art.pen = Letter;
    g_art.bat = Bat;
    g_art.batFrames = 6;
    ConsoleGame &c = g_console;
    c.face = Face;
    c.lower = [](int side) { return g_down[side & 1]; };
    c.bar = Bar;
    c.dark = &g_art;
    c.booted = [] { return g_booted; };
    c.playing = InGame;
    c.playersIn = [] { return static_cast<int>((Ram8(kPlayersIn) ? Ram8(kPlayersIn) : Ram8(kPlayersThen)) & 3); };
    c.coinTitle = CoinTitle;
    c.title = [] { return CoinTitle() || (Ram16(kMode) == kIntroduction && Ram16(kGameStep) >= kTitle); };
    c.fighting = [] {
        return Ram16(kMode) == kPlaying && Ram16(kGameStep) == kGameMatch && Ram16(kMatchStep) == kMatchRound && Ram16(kRoundStep) == kRoundFought;
    };
    // (a match of two is over, and its winner's words said, the match's step 6: the game goes on to the winner's next one, against
    // the computer, from step 8, the map with who it is)
    c.versusOver = [] {
        const auto lone = [](int in) { return in == 1 || in == 2; };
        const bool next = Ram16(kGameStep) == kGameMatch && (Ram16(kMatchStep) >= 8 || Ram16(kMatchStep) <= kMatchRound) && Ram8(kPlayersIn) == 0 && lone(Ram8(kPlayersThen));
        // (nobody has won a draw: the game asks both to continue, the steps after a match's)
        return InGame() && (next || Ram16(kGameStep) > kGameMatch || (Ram16(kGameStep) == kGameChoosing && lone(Ram8(kPlayersIn))));
    };
    c.credits = [](int count) { SetRam8(kCredits, static_cast<uint8_t>(count)); };
    c.shuffle = [](uint32_t with) { SetRam16(At(0xFF80D4), static_cast<uint16_t>((with * 40503u >> 4) | 1)); };
    c.glyph = [](int, char) { return 0u; };
    c.sound = [](Machine &, ConsoleGame::Sound sound) { Request(kSounds[sound], 0x0E00); };
    c.tune = [](Machine &, int code) {
        Request(0xFF05, 0);
        if (code) {
            Request(static_cast<uint32_t>(code), 0);
        }
    };
    // (003136: the queue's oldest request written to the sound CPU's memory, if it has taken the last)
    c.soundWhileStopped = [](Machine &machine) {
        constexpr uint32_t kNext = At(0xFF1E10);
        static constexpr uint8_t kPlaces[12] = {0x07, 0x09, 0x01, 0x03, 0x05, 0x0D, 0x0F, 0x11, 0x17, 0x19, 0x13, 0x15};
        const uint16_t at = Ram16(kNext) & kQueueMask;
        if (at == Ram16(kSoundQueueEnd) || machine.Read8(0x61801F) != 0xFF) {
            return;
        }
        for (uint32_t n = 0; n < 12; n++) {
            machine.Write8(0x618000 + kPlaces[n], Ram8(kSoundQueue + at + n));
        }
        SetRam16(kNext, static_cast<uint16_t>((at + 0x10) & kQueueMask));
        machine.Write8(0x61801F, 0);
    };
    c.settings = BoardChoicesNow;
    c.difficulty = [](int level) {
        SetRam8(At(0xFF80A0), static_cast<uint8_t>(level));
        SetRam8(At(0xFF80BE), static_cast<uint8_t>(level));
    };
    c.speeds = 0;
    c.speedSetting = [](int) {};
    c.speed = [] { return 0; };
    c.setSpeed = [](int) {};
    c.difficultyAsSet = 2;
    c.health = [](int player) { return Ram8(Player(player) + kCharacter) * 0x1000 + static_cast<int16_t>(Ram16(Player(player) + kHealth)); };
    // (the match's step 8 on: a player has won and goes on; 6: the computer has won, its words before the count to go on; and a
    // draw goes on to another of the game's steps)
    c.quoting = [] { return Ram16(kMode) == kPlaying && (Ram16(kGameStep) != kGameMatch || Ram16(kMatchStep) > kMatchRound); };
    static const char *const kNotice[2] = {"(C)CAPCOM CO., LTD. 1997,", "(C)CAPCOM U.S.A., INC. 1997 ALL RIGHTS RESERVED."};
    c.notice = kNotice;
    // (as Marvel vs. Capcom has under its own)
    c.demo = [] { return Ram16(kMode) == 0x20 || Ram16(kMode) == 0x3E; };
    c.address = "http://www.capcom.co.jp/";
    c.nameOf = NameOf;
    c.survival = c.hiddenCharacters = c.ringOut = c.ballBattle = c.teams = true;
    TheGame().console = &g_console;
    RegisterGrid();
    TheGame().features.push_back({"console_menu", "Game", "Console menu",
                                  "The game as on a home console: Start puts a coin in and shows the title, Start again opens a menu "
                                  "(Arcade, Versus, Team battle, Survival, Training, Colour edit, Option), and Start in a fight pauses it.",
                                  kFeatureEnhanced});
}

} // namespace cps2recomp
