// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Vampire Savior as one of the games made from its program, which build its sources (src/): what is its own.
// The places its sources name are its own, so there is no list of them (src/places.h).
#pragma once

#include "../dstlk/guest.h"
#include "../sfa2/guest.h"
#include "../sfa3/guest.h"
#include "../msh/guest.h"
#include "../mshvsf/guest.h"
#include "../mvsc/guest.h"
#include "../xmcota/guest.h"
#include "../xmvsf/guest.h"
#include "../nwarr/guest.h"
#include "../pocket_fighter/guest.h"
#include "../cybots/guest.h"
#include "../sf2/guest.h"
#include "../sf2ce/guest.h"
#include "../sf2hf/guest.h"
#include "../sfa/guest.h"
#include "../ssf2t/guest.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>

namespace vsav::family {

struct Place {
    uint32_t vsav, here;
};
inline constexpr std::array<Place, 0> kPlaces = {};

// The characters a player chooses, by the number the game keeps for each (a player's record, +382), with
// what this set calls them and, if another, what the American and European sets do
struct Character {
    uint8_t number;
    const char *name, *otherName;
};
inline constexpr Character kRoster[] = {
    {0x00, "Bulleta", "BB Hood"}, {0x01, "Demitri", nullptr},    {0x02, "Gallon", "Talbain"},     {0x03, "Victor", nullptr},
    {0x04, "Zabel", "Lord Raptor"}, {0x05, "Morrigan", nullptr}, {0x06, "Anakaris", nullptr},     {0x07, "Felicia", nullptr},
    {0x08, "Bishamon", nullptr},  {0x09, "Aulbath", "Rikuo"},   {0x0A, "Sasquatch", nullptr},    {0x0C, "Q-Bee", nullptr},
    {0x0D, "Lei-Lei", "Hsien-Ko"}, {0x0E, "Lilith", nullptr},   {0x0F, "Jedah", nullptr},
};
// The hidden ones (src/choosing.cpp): Gallon's and Bishamon's numbers with bit 4; and what the "Hidden characters"
// feature gives (its words for the menu). The feature works in the rewrites of the choosing code (no hooks: 0)
inline constexpr Character kHidden[] = {{0x12, "Dark Gallon", "Dark Talbain"}, {0x18, "Oboro Bishamon", nullptr}};
inline constexpr uint8_t kDarkGallon = 0x12, kOboroBishamon = 0x18;
inline constexpr uint32_t kHiddenAtColours = 0, kHiddenShadow = 0;
inline constexpr const char *kHiddenWords =
    "Gallon gives Dark Gallon and Bishamon gives Oboro Bishamon (punch or kick picks their colours); the \"?\" box gives "
    "Shadow. For either player, the modes' fighters too.";

// Its Arrange (patched/: the PlayStation 2 collection's, as arcade sets), which this program plays: the sets, the characters
// it has besides, whether its fights have rules of their own and its stages' animations a table of their own, its own Dark
// Gallon if this game has none, and its own of what is further down (kFirstLineOnly, the faces in kPanelTiles)
inline constexpr const char *kArrangeSets = "vsavs01 vsavs02";
inline constexpr std::initializer_list<Character> kArrangeRoster = {{0x10, "Huitzil", nullptr}, {0x11, "Pyron", nullptr}, {0x13, "Donovan", nullptr}, {0x15, "Dee", nullptr}};
// One frame less (src/early_picture.cpp, game.cfg's watches): Vampire Savior's program
inline constexpr bool kOneFrameLess = true;
// Where the interrupt writes the layers' bases to the registers (move.w 0x40(a5),$804102) and the frame service begins: the
// same in each game made from this program (its work RAM variables are too: src/early_picture.cpp)
inline constexpr uint32_t kEarlyWriteBases = 0x001282, kEarlyFrameService = 0x00161A;
inline constexpr bool kArrangeHasRules = false, kOwnStageAnimations = true;
inline constexpr uint8_t kArrangeDarkGallon = 0;
inline constexpr uint32_t kArrangeFirstLineOnly = 0xEFBAEF96, kArrangeFaces[2] = {0x1FFA0, 0x1FFA8};

// The stages, in the order of their numbers (the word at FF8100 is the number doubled)
inline constexpr const char *kStageNames[] = {
    "Feast of the Damned", "Concrete Cave", "Tower of Arrogance", "Red Thirst", "Deserted Chateau", "Abaraya",
    "Vanity Paradise", "War Agony", "Forever Torment", "Green Scream", "Iron Horse, Iron Terror", "Fetus of God",
};


// Other games' stages, shown after these (fight/guest_stages.h; src/stages.cpp: each run from its own stage code), in the
// lists a stage is chosen from by name (the menu's Stage page's, the stage viewer's): the first Darkstalkers' (each
// character's, in that game's order), then Street Fighter Alpha 2's (game.cfg's guests, in the same order)
template <size_t A, size_t B>
constexpr std::array<const char *, A + B> Joined(const std::array<const char *, A> &a, const std::array<const char *, B> &b) {
    std::array<const char *, A + B> out{};
    for (size_t i = 0; i < A; i++) {
        out[i] = a[i];
    }
    for (size_t i = 0; i < B; i++) {
        out[A + i] = b[i];
    }
    return out;
}
inline constexpr auto kMoreStageNames = Joined(Joined(Joined(Joined(Joined(Joined(Joined(Joined(Joined(Joined(Joined(Joined(Joined(Joined(Joined(dstlk_guest::kStageNames, sfa2_guest::kStageNames), sfa3_guest::kStageNames), ssf2t_guest::kStageNames), sfa_guest::kStageNames), nwarr_guest::kStageNames), msh_guest::kStageNames), xmvsf_guest::kStageNames), mshvsf_guest::kStageNames), mvsc_guest::kStageNames), xmcota_guest::kStageNames), pocket_fighter_guest::kStageNames), cybots_guest::kStageNames), sf2_guest::kStageNames),
                                             sf2ce_guest::kStageNames), sf2hf_guest::kStageNames);

// The frame's lists of objects to draw that the objects of kind 12 have, one for each depth (src/picture.cpp)
inline constexpr int kTwelveLists = 7;

// Each stage's own tune (src/modes.cpp: the stage viewer's music)
inline constexpr uint16_t kStageTunes[] = {0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14};

// Its music, for a custom soundtrack (src/music.cpp): the sound program (driver 1.30) keeps a table of its songs (a
// word, how many; song 0's entry four bytes on), and each piece of music named. Found by playing: each stage, the
// arcade ladder to the end with every character (player 1's character byte held), a lost game and attract mode
// (CPS2RECOMP_SOUNDTRACK_LOG), and --music-test for the ones the board plays once (`true`: quiet before 90 s)
struct Song {
    uint16_t number;
    const char *name, *title;
    bool once = false;
};
inline constexpr uint32_t kSongTable = 0x9006, kSongCount = 0x6D8;
inline constexpr Song kSongs[] = {
    // Each stage's own (kStageTunes)
    {0x09, "feast_of_the_damned", "Feast of the Damned"},
    {0x0A, "concrete_cave", "Concrete Cave"},
    {0x0B, "tower_of_arrogance", "Tower of Arrogance"},
    {0x0C, "red_thirst", "Red Thirst"},
    {0x0D, "deserted_chateau", "Deserted Chateau"},
    {0x0E, "abaraya", "Abaraya"},
    {0x0F, "vanity_paradise", "Vanity Paradise"},
    {0x10, "war_agony", "War Agony"},
    {0x11, "forever_torment", "Forever Torment"},
    {0x12, "green_scream", "Green Scream"},
    {0x13, "iron_horse_iron_terror", "Iron Horse, Iron Terror"},
    {0x14, "fetus_of_god", "Fetus of God"},
    // Around the fights
    {0x55, "qsound", "The QSound logo", true},
    {0x57, "capcom", "The Capcom logo", true},
    {0x01, "opening", "The opening", true},
    {0x02, "character_select", "Character select"},
    {0x03, "next", "Between a win and the next versus screen"},
    {0x05, "versus", "Versus screen", true},
    {0x47, "rival", "Before the last fight (the rival)"},
    {0xE2, "jedah_appears", "Jedah appears", true},
    {0x06, "continue", "Continue?"},
    {0x07, "game_over", "Game over", true},
    {0x08, "ranking", "Score ranking", true},
    {0x45, "staff_roll", "Staff roll"},
// The winner's, on the screen after a win (each heard with its character, in the Arrange; the last ones are the Arrange's)
    {0x15, "bulleta_win", "B.B.Hood wins"},
    {0x16, "demitri_win", "Demitri wins"},
    {0x17, "gallon_win", "J.Talbain wins"},
    {0x18, "victor_win", "Victor wins"},
    {0x19, "zabel_win", "L.Raptor wins"},
    {0x1A, "morrigan_win", "Morrigan wins"},
    {0x1B, "anakaris_win", "Anakaris wins"},
    {0x1C, "felicia_win", "Felicia wins"},
    {0x1D, "bishamon_win", "Bishamon wins"},
    {0x1E, "aulbath_win", "Rikuo wins"},
    {0x1F, "sasquatch_win", "Sasquatch wins"},
    {0x21, "qbee_win", "Q-Bee wins"},
    {0x22, "leilei_win", "Hsien-Ko wins"},
    {0x23, "lilith_win", "Lilith wins"},
    {0x24, "jedah_win", "Jedah wins"},
    {0x58, "huitzil_win", "Huitzil wins"},
    {0x59, "pyron_win", "Pyron wins"},
    {0x5A, "donovan_win", "Donovan wins"},
    {0x50, "dee_win", "Dee wins"},
    {0x52, "dark_gallon_win", "Dark Talbain wins"},
    {0x5B, "oboro_win", "Oboro Bishamon wins"},
    // The endings, most in two parts (the added characters' are some of these)
    {0x25, "bulleta_ending", "B.B.Hood's ending"},
    {0x35, "bulleta_ending_2", "B.B.Hood's ending, part 2"},
    {0x26, "demitri_ending", "Demitri's ending", true},
    {0x36, "demitri_ending_2", "Demitri's ending, part 2"},
    {0x27, "gallon_ending", "J.Talbain's ending", true},
    {0x37, "gallon_ending_2", "J.Talbain's ending, part 2"},
    {0x28, "victor_ending", "Victor's ending"},
    {0x38, "victor_ending_2", "Victor's ending, part 2"},
    {0x29, "zabel_ending", "L.Raptor's ending"},
    {0x39, "zabel_ending_2", "L.Raptor's ending, part 2"},
    {0x2A, "morrigan_ending", "Morrigan's ending"},
    {0x3A, "morrigan_ending_2", "Morrigan's ending, part 2"},
    {0x2B, "anakaris_ending", "Anakaris's ending"},
    {0x3B, "anakaris_ending_2", "Anakaris's ending, part 2"},
    {0x2C, "felicia_ending", "Felicia's ending"},
    {0x3C, "felicia_ending_2", "Felicia's ending, part 2"},
    {0x2D, "bishamon_ending", "Bishamon's ending"},
    {0x3D, "bishamon_ending_2", "Bishamon's ending, part 2"},
    {0x2E, "aulbath_ending", "Rikuo's ending"},
    {0x3E, "aulbath_ending_2", "Rikuo's ending, part 2"},
    {0x2F, "sasquatch_ending", "Sasquatch's ending"},
    {0x3F, "sasquatch_ending_2", "Sasquatch's ending, part 2"},
    {0x31, "qbee_ending", "Q-Bee's ending"},
    {0x32, "leilei_ending", "Hsien-Ko's ending"},
    {0x42, "leilei_ending_2", "Hsien-Ko's ending, part 2"},
    {0x33, "lilith_ending", "Lilith's ending"},
    {0x43, "lilith_ending_2", "Lilith's ending, part 2"},
    {0x34, "jedah_ending", "Jedah's ending"},
    {0x44, "jedah_ending_2", "Jedah's ending, part 2"},
    // Music the game has whose place is not known (not asked for in a whole game with any character)
    {0x04, "music_04", "Extra tune 1", true},
    {0x46, "music_46", "Extra tune 2"},
    {0x4E, "music_4e", "Extra tune 3"},
    {0x4F, "music_4f", "Extra tune 4"},
    {0x51, "music_51", "Extra tune 5"},
    {0x53, "music_53", "Extra tune 6"},
    {0x54, "music_54", "Extra tune 7", true},
    {0x7F, "music_7f", "Extra tune 8"},
};

// Where the hit test goes on to when an attack has hit (src/collision.cpp): HitLands (018230)
inline constexpr uint32_t kHitTestHit = 0x018230;

// How the fight's rules differ from game to game (src/fight.cpp, src/edges.cpp; 0: as in Vampire Savior):
// - a byte of the attacker's record that, set, has all of a hit's damage taken for good, and where (from A5) the game
//   keeps A0 while it looks
// - one more kind of attack that is an overhead
// - a byte of the victim's record that, set, lets it guard the attacks that cannot be guarded
// - how near (across) the other player has to be for a player to guard by being near
// - a byte of a player's record set (FF) when the player is kept in at the picture's edge
inline constexpr uint32_t kAllForGood = 0;
inline constexpr int32_t kAllForGoodKeep = 0;
inline constexpr uint8_t kOverheadToo = 0;
inline constexpr uint32_t kGuardsAnything = 0;
inline constexpr uint16_t kGuardNear = 0x80;
inline constexpr uint32_t kAtEdgeToo = 0;

// How the computer player differs from game to game (src/computer.cpp; as Vampire Savior's here):
// - the stocks a wait for a stock move (kind 22) needs, and a byte of the player's record that, set, keeps it from one
// - one more character whose jump's move waits while its +1BC is set (-1: none)
// - how near (across) the end of the other's attack has to be for it to be coming, and whether the numbers of its
//   attack's boxes are read unsigned
// - whether the guarding pose crouches for the other's low attacks too
inline constexpr uint8_t kStockMoveStocks = 1;
inline constexpr uint32_t kNoStockMove = 0x111;
inline constexpr int kJumpMoveWaitsToo = -1;
inline constexpr uint16_t kComingNear = 0x80;
inline constexpr bool kComingBoxesUnsigned = false;
inline constexpr bool kGuardsLowAttacks = false;

// Tiles of the objects the port tells apart (src/machines.cpp, src/widescreen.cpp), from one to one less than the
// other: the shadows (colour set 22), the panel's faces beside the bars (drawn in the players' own colours), the red
// curtain between a match's screens (set 3)
inline constexpr uint32_t kShadowTiles[2] = {0xF8E0, 0xF920};
inline constexpr uint32_t kPanelTiles[2] = {0x13800, 0x14400};
inline constexpr uint32_t kCurtainTiles[2] = {0x2C600, 0x2FE00};

// The characters whose three other palettes go elsewhere when their effects need them, a bit by number (02ADB2)
inline constexpr uint32_t kFirstLineOnly = 0xEF92EF96;

// The ROM file whose colours PalMod changes, and which set it is
inline constexpr const char *kColoursFile = "vm3j.10b", *kColoursFileWhose = "the Japanese set's, 970519";

// What this game's own sources add (none: Vampire Savior's sources are all it has)
// Other games' stages (src/stages.cpp), as a game of these sources' own does last
void RegisterOtherStages();
inline void RegisterOwnSources() {
    RegisterOtherStages();
}

// What a character put in by a mode in place of the one chosen needs besides its number (src/training.cpp)
inline void CharacterPut(uint32_t, int) {}


} // namespace vsav::family
