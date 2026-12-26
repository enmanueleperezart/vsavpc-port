// SPDX-License-Identifier: GPL-3.0-only
// Part of cps2recomp (a change to it: a home console's menus round an arcade game).
//
// What a game's sources tell the port's console menu (port/console.h) of the game: where it is, how a coin, a game and
// a match are started, its letters in the graphics ROMs, its sounds. A game that has none (Game::console null) has no
// such menu.
#pragma once

#include <cstdint>
#include <vector>

namespace cps2recomp {

class Machine;

// The art of a menu in the manner of Darkstalkers 3's on the PlayStation (runtime/console_dark.h): a picture behind it,
// letters of three sizes and a bat that flies to the row chosen, all read from the game's ROMs
struct DarkArt {
    // The picture, 512 x 256 (red in the low byte, as the window's): the board's 384 x 224 begins at 64, 16
    const uint32_t *(*picture)() = nullptr;
    // A letter's pixel: 0-5 its ramp from light to dark, 6 its shadow, -1 nothing. Fonts: 0 of 8 x 8, 1 of 8 x 16, 2 of 16 x 16
    int (*pen)(int font, char letter, int column, int row) = nullptr;
    // The bat's pixel (0xRRGGBB; -1 nothing), of 48 x 16, in one of its `batFrames`
    int (*bat)(int frame, int column, int row) = nullptr;
    int batFrames = 4;
};

struct ConsoleGame {
    const DarkArt *dark = nullptr; // (none: the menus as Marvel vs. Capcom's are)
    // --- where the game is ---
    bool (*booted)() = nullptr;    // (the board's start-up is over: a coin is taken)
    bool (*playing)() = nullptr;   // (a game has been begun)
    int (*playersIn)() = nullptr;  // (bit 0 player 1, bit 1 player 2)
    bool (*title)() = nullptr;     // (a title is in the picture, with a coin in or not: dark's PRESS START BUTTON goes there)
    const char *(*nameOf)(const char *name) = nullptr; // (a character's name as the game of this region has it)
    void (*settings)() = nullptr;  // (the board's settings chosen in the menus, taken at once)
    bool ringOut = false, ballBattle = false, teams = false; // (the "Alternative modes" of those names, for its menus)
    bool (*coinTitle)() = nullptr; // (the title that waits for Start, a coin being in)
    bool (*fighting)() = nullptr;  // (a round is being fought: it can be paused)
    bool (*versusOver)() = nullptr; // (a match of two is over and the game would go on with its winner alone)
    void (*credits)(int count) = nullptr;
    // While the menu keeps the front of the game (the show, the title), Start needs a coin, which the menu puts in
    bool coinsNeeded = false;
    // What else its main menu has: the survival of the "Alternative modes" (fight/battle.h), and teams of two people
    // (fight/tag.h, with the features tag_team and cross_fever); Option's row for the hidden characters
    bool survival = false, crossFever = false, hiddenCharacters = false;
    bool linesDrawn = false; // (the lines the game's sources show over the picture are drawn by the menu, in the game's letters)
    bool menuShown = false; // (the menu is over the title: its own words are not drawn)
    void (*shuffle)(uint32_t with) = nullptr; // (the first stage of a game taken at random: the board has just started, always alike)
    bool (*quoting)() = nullptr;   // (the winner's words after a match, or what follows them)
    bool (*demo)() = nullptr;      // (the show's own fight is on) ...
    const char *address = nullptr; // ... and what is written under it (none: null)
    const char *const *notice = nullptr; // (the title's last lines, two, where the title that waits for Start has none; none: null)
    int settling = 0; // (frames the model viewer's picture is still the fight's, after it has got to one: not to be shown)
    bool loading = false;    // (the character chosen in the colour editor is still on its way: another is shown)
    bool noContinue = false; // (a match of two of the menu's: no count for the one who lost to go on, both choose again)
    bool leaveAsked = false; // (the colour editor's Exit chosen: back to the menu)
    bool panelShown = false; // (the colour editor's panel is in the picture last made)
    // --- the letters: 16x16 tiles of the graphics ROMs. font 0: small, 8 pixels across; 1: large, 16; 2, a game that
    // has them: outlined ones of 32, four tiles each (the one after, and those a row of sixteen below) ---
    uint32_t (*glyph)(int font, char letter) = nullptr; // (0: none, a space)
    // What a pen of a letter is: 0-5 its ramp from light to dark, 6 its shadow, 7-9 its outline (none: as X-Men vs. Street
    // Fighter has them); and the colours of the game's own large letters, the ramp, the shadow and the outline (none: that
    // game's)
    int (*pen)(int font, int pen) = nullptr;
    const uint32_t *gold = nullptr;
    const std::vector<uint8_t> *graphics = nullptr; // (those ROMs, given by the port)
    // A character's face as the panel has it beside the bars, in one of its sets of colours: 32 x 32, looking left (0
    // where there is nothing, else as the window's, opaque). False: it has none (none: no faces for this game)
    bool (*face)(int character, int colours, uint32_t *out) = nullptr;
    // How far down what is drawn under a side's bar is to go, in lines (something of the game's is there; none: never)
    int (*lower)(int side) = nullptr;
    // What the panel's bars are of just now (0 what a player has, 1 what it can get back, 2 what is lost): the colour, and how
    // many 32nds of it are over five eighths of what is behind (video/see_through.h, Lit); 0: it is not seen through
    uint32_t (*bar)(int part, int &share) = nullptr;
    // --- the sounds: the game's own requests, sixteen bytes; and one given to the sound board with the game stopped ---
    enum Sound { kMove, kChoose, kStartSound };
    void (*sound)(Machine &machine, Sound sound) = nullptr;
    void (*tune)(Machine &machine, int code) = nullptr; // (0: silence)
    int (*characterTune)(int character) = nullptr; // (the colour editor's, where a round's is its stage's; 0: as the game has it)
    void (*soundWhileStopped)(Machine &machine) = nullptr; // (the oldest request handed over, as the game's loop does)
    // --- settings that take effect at once ---
    void (*difficulty)(int level) = nullptr; // (0-7)
    void (*speedSetting)(int choice) = nullptr; // (0 the players choose, 1-3 a speed: from the next game on)
    int (*speed)() = nullptr;                // (0-2, as the round being fought has it)
    void (*setSpeed)(int speed) = nullptr;
    int speeds = 3;                          // (how many there are; none: the menus have no row for it)
    const char *speedFeature = "board_speed"; // (the feature that keeps the choice: 0 the players', 1 on a speed)
    int difficultyAsSet = 2;                 // (the board's own, 1-8)
    int (*health)(int player) = nullptr; // (of the character on point, with which it is above: a drop shakes the gamepad)
};

} // namespace cps2recomp
