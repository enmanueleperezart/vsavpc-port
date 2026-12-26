// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Vampire Savior: the model viewer (the toolkit's model/model.h), a mode of the menu's "Alternative modes" page:
// one character alone, on a stage or on plain white or black, at any size, standing as it does in a fight (and moved
// with player 1's controls), or going through any one of its animations.
//
// It is a round of a two-player match, reached unseen as the stage viewer's is (modes.h), with the second
// player put out of the way: not followed by the camera, out of the picture, and never drawn. The character's
// picture is its objects and its shadow; at its own size on a stage, what the stage has in front of the fighters
// (a table, a fence, a fire) is put back in front of it.
//
// A character's animations are in three tables in the ROM, by the character's number (the game starts one
// at 027EB8, 027EC0 or 027EC8): each a list of how far on from the table an animation is. An animation is
// frames of 0x18 bytes: how many frames of the game it is shown for, what follows it (the next, a jump to
// the frame a long names, or the end), and where its picture is. Showing one here is putting its frame in
// the player's record each frame, with the time left kept high so that the game's own stepping never
// comes round; the game goes on believing the player stands.
#include "colours.h"
#include "console.h"
#include "spare.h"
#include "state.h"
#include <chrono>
#include <vector>
#include "model.h"
#include "modes.h"
#include "state.h"
#include "widescreen.h"

#include <iterator>
#include <map>

namespace cps2recomp {

uint16_t TagCall(int character, int player); // livetag.cpp

namespace {
    using namespace vsav;

    constexpr const char *kModel = "Model viewer";
    constexpr int kStartMost = 9000; // frames after which getting to a round is given up

    // The characters in the menu's order (family.h), by their numbers in the game
    std::vector<int> CharacterNumbers() {
        std::vector<int> numbers;
        for (const Character &c : Roster()) {
            numbers.push_back(c.number);
        }
        return numbers;
    }
    // The "Animation" choice: standing as in a fight, or one of the three tables
    constexpr uint32_t kAnimationTables[3] = {At(0x0BCEFA), At(0x0BCF7A), At(0x0BCE7A)};
    constexpr int kMostAnimations = 256;
    constexpr uint32_t kFrameBytes = 0x18, kFramePicture = 0x04, kFrameJump = 0x18;
    constexpr uint32_t kTimer = 0x20;     // a player's record: frames the animation's frame is still shown for
    constexpr uint32_t kActionStep = 0x06; //   the action and its own step (a word): nothing, from its start

    struct State {
        bool on = false;
        bool starting = false;
        int32_t frames = 0;
        int32_t fought = 0; // (frames of the round run unseen since it began)
    } g;
    bool g_fast = false;
    bool g_noShadow = false; // the second player's shadow is not drawn (NoShadow)

    // The console's colour editor goes from character to character with its music playing on and the last one still moving: a
    // character's round is reached on a spare machine, a part of each frame's time, from where the character choice begins, and
    // the board there kept. While its list is shown the others are made ready so too, the nearest first: the one chosen is
    // mostly there already.
    struct Loader {
        Spare spare;
        std::vector<uint8_t> choosing; // the board as its character choice begins
        int32_t choosingFrames = 0;
        int character = -1; // on its way (-1: none; a place in CharacterNumbers)
        int32_t fought = 0;
        std::map<int, std::vector<uint8_t>> there; // the boards in a character's round
        int call = 0; // (frames to the call of the one shown; 0: made)
    } g_loader;
    constexpr int kAnnounced = 90; // (the round's first moments: "Fight!", shown and said)
    constexpr uint32_t kQueueNext = At(0xFF1E10);

    ConsoleGame *Edited() {
        return FeatureOn("console_menu") && colours::EditorAnimation() ? TheGame().console : nullptr;
    }
    // The character shown says something of its own: its call as it tags out (livetag.cpp). The cursor's
    // sound rings for most of a second, and while it does the sound board drops a voice asked for (it goes before it): it is
    // left to be heard a little, then stopped
    constexpr int kCallAfter = 10;
    void Call() {
        if (g_loader.call <= 0 || --g_loader.call > 0) {
            return;
        }
        const std::vector<int> numbers = CharacterNumbers();
        if (const uint16_t call = TagCall(numbers[static_cast<size_t>(model::Character())], 0)) {
            PlaySound(0xFF01); // (the sound effects stop, the music plays on)
            PlaySound(call);
        }
    }

    void Fast(bool on) {
        if (on != g_fast) {
            g_fast = on;
            SetFastForward(on);
        }
    }
    void End() {
        if (g.on) {
            g = State();
            g_loader.character = -1;
            g_loader.spare.Clear();
            g_loader.there.clear();
            Wanted() = MatchWanted();
            Fast(false);
            model::End();
        }
    }

    uint32_t Read32(Machine &machine, uint32_t address) {
        return (static_cast<uint32_t>(machine.Read16(address)) << 16) | machine.Read16(address + 2);
    }
    // An address the game keeps in its tables, as its code loads it (in a game that runs another set's code, an
    // address in that set's tables is moved: M68K::PointerLoad)
    uint32_t ReadAddress(Machine &machine, uint32_t address) {
        return machine.cpu.PointerLoad(address, Read32(machine, address));
    }
    // (the tables are in the ROM's second half on; or in the same part of another set's program, where a game has
    // one: game.cfg's extra_set)
    bool InExtra(uint32_t address) {
        return ExtraBase() && address >= ExtraBase() && InProgram(address);
    }
    bool InRom(uint32_t address) {
        if (PlusBoard() && address >= Machine::kWindow) { // (Vampire Savior Arrange's own fighters, in its second ROM)
            return InProgram(address) && !(address & 1);
        }
        const uint32_t own = InExtra(address) ? address - ExtraBase() : address;
        return own >= At(0x100000) && own < 0x400000 && !(address & 1);
    }
    // Is this an animation's frame? (Its picture is somewhere in the ROM, and it is shown for a while.) A frame of
    // another set's names its picture as that set does (where it is there)
    bool IsFrame(Machine &machine, uint32_t frame) {
        if (!InRom(frame) || machine.Read8(frame) == 0) {
            return false;
        }
        const uint32_t picture = Read32(machine, frame + kFramePicture);
        return InExtra(frame) ? InRom(ExtraBase() + picture) : InRom(picture);
    }
    // Where an animation of the character's starts (0: there is none of that number)
    uint32_t AnimationAt(Machine &machine, int character, int table, int number) {
        const uint32_t list = ReadAddress(machine, kAnimationTables[table] + static_cast<uint32_t>(character) * 4);
        if (!InRom(list)) {
            return 0;
        }
        const uint32_t frame = list + machine.Read16(list + static_cast<uint32_t>(number) * 2);
        return IsFrame(machine, frame) ? frame : 0;
    }
    // The frame after a frame, by what follows it: the next, a jump to the frame a long names, or the end (0)
    uint32_t NextFrame(Machine &machine, uint32_t frame) {
        const uint8_t follows = machine.Read8(frame + kFrameEnd);
        return follows & 0x80 ? ReadAddress(machine, frame + kFrameJump) : follows & 0x40 ? 0 : frame + kFrameBytes;
    }
    void ShowFrame(Machine &machine, uint32_t frame) {
        if (!frame) {
            // (back to standing: the game's own "nothing" action from its start sets the animation again)
            SetRam16(Player(0) + kActionStep, 0);
            SetRam8(Player(0) + kTimer, 1);
            return;
        }
        SetRam32(Player(0) + kFrame, frame);
        SetRam32(Player(0) + kTimer, Read32(machine, frame));
        SetRam8(Player(0) + kTimer, 0x7F);
    }

    // Objects by what they are: for the frame's own picture, the stage's alone (modes.h, NotTheStage); for the
    // character's, player 1's own and what it throws, and its shadow; and for the picture as the board would show
    // it, everything but the panel and the second player
    bool IsModel(uint32_t tile, uint16_t attributes) {
        if (IsShadow(tile, attributes)) {
            return true;
        }
        const unsigned set = attributes & 0x1F;
        return !(set < 5 || set > 15 || ThePanel(tile, attributes));
    }
    bool InAFight(uint32_t tile, uint16_t attributes) {
        const unsigned set = attributes & 0x1F;
        return !(ThePanel(tile, attributes) || ((kPlayerSets[1] >> set) & 1));
    }

    void StartModel(Machine &machine) {
        End();
        EndModes();
        EndBattle();
        SetFeature("training_mode", false);
        g.on = true;
        g.starting = true;
        model::Begin();
        Wanted().stage = model::Plain(model::Background()) ? 1 : model::Background() + 1;
        const std::vector<int> numbers = CharacterNumbers();
        Wanted().characters[0] = static_cast<uint8_t>(numbers[model::Character()]);
        // (in the console's editor the other side is the same character: what is heard on the way is its own)
        Wanted().characters[1] = Edited() ? Wanted().characters[0] : static_cast<uint8_t>(numbers[(model::Character() + 1) % numbers.size()]);
        machine.Reset();
    }

    // One frame's part of the way to the character chosen (or, with it shown, to another of the list), and the board there put
    // in the place of the one shown, all but its sound side. True: it was (the frame goes on as the new one's first).
    bool Load(Machine &machine, ConsoleGame &console) {
        Loader &l = g_loader;
        const std::vector<int> numbers = CharacterNumbers();
        const int count = static_cast<int>(numbers.size()), now = model::Character(), wanted = FeatureValue("model_character");
        const bool another = wanted != now && wanted >= 0 && wanted < count;
        console.loading = another;
        int next = another && !l.there.contains(wanted) ? wanted : -1;
        for (int far = 1; !another && next < 0 && far < count && colours::EditorPicking(); far++) {
            for (const int by : {far, -far}) {
                const int one = ((now + by) % count + count) % count;
                next = next < 0 && !l.there.contains(one) ? one : next;
            }
        }
        if (next >= 0) {
            if (l.character != next) {
                l.character = next;
                l.spare.state = l.choosing;
                l.spare.frames = l.choosingFrames;
                l.spare.ready = false;
                l.fought = 0;
            }
            const auto began = std::chrono::steady_clock::now();
            const auto most = std::chrono::microseconds(another ? 5000 : 2500);
            int frames = 0;
            RunSpare(machine, l.spare, [&](Machine &spare) {
                Wanted().stage = 1;
                Wanted().characters[0] = Wanted().characters[1] = static_cast<uint8_t>(numbers[static_cast<size_t>(next)]);
                if (ToRound(spare, l.spare.frames)) {
                    spare.players[0] = spare.players[1] = 0;
                    l.fought++;
                }
            }, nullptr, [&](Machine &) { l.spare.ready = l.fought > kAnnounced; }, [&] {
                return !l.spare.ready && ++frames < 60 && std::chrono::steady_clock::now() - began < most;
            });
            if (l.spare.ready) {
                l.there[next] = std::move(l.spare.state);
                l.spare.Clear();
                l.character = -1;
            } else if (l.spare.frames > kStartMost) {
                l.character = -1; // (never there: it starts over)
            }
            return false; // (the board is put in at the next frame)
        }
        if (!another) {
            return false;
        }
        static std::vector<uint8_t> sound;
        sound.clear();
        {
            Archive ar(sound, true);
            machine.SerializeSound(ar);
        }
        Spare there;
        there.state = l.there[wanted];
        Promote(machine, there);
        {
            Archive ar(sound, false);
            machine.SerializeSound(ar);
        }
        SetRam16(kQueueNext, Ram16(kSoundQueueEnd));
        console.loading = false;
        model::Begin();
        SetRam32(Player(0) + kX, static_cast<uint32_t>((kStageLeft + kStageRight) / 2) << 16);
        l.call = kCallAfter;
        return true;
    }

    // The second player out of the way: the camera does not follow it (the game's own flag, which also
    // keeps it out of the hit tests and lets it leave the picture), and it stands far off to the right
    void PutAway() {
        SetRam8(Player(1) + kNotFollowed, 0x80);
        SetRam32(Player(1) + kX, (static_cast<uint32_t>(Ram16(Player(0) + kX)) + 0x300) << 16);
    }
} // namespace

void StartModelViewer(Machine &machine) {
    StartModel(machine);
}
// The character being shown, by its number in the game; and the number of a choice of "Character" (-1: none)
int ModelCharacter() {
    return model::CharacterNumber();
}
int ModelCharacterNumber(int choice) {
    return model::Number(choice);
}
int ModelAnimationStep(Machine &machine, int choice, int by) {
    return model::AnimationStep(machine, choice, by);
}
int ModelAnimationForLine(Machine &, int line) {
    return model::AnimationForLine(line);
}
const std::vector<const char *> &ModelAnimationNames() {
    return model::AnimationNames();
}

bool ModelViewer() {
    return g.on;
}
void EndModel() {
    End();
}

void ModelBeforeFrame(Machine &machine) {
    // (the second player stands 768 to the right, and the object list counts across in 1024: its shadow
    // would come round into the picture, on the floor, when the character walks to the right)
    const bool noShadow = g.on && !g.starting;
    if (noShadow != g_noShadow) {
        g_noShadow = noShadow;
        NoShadow(machine, noShadow ? 1 : -1);
    }
    if (!g.on) {
        return;
    }
    Wanted().stage = model::Plain(model::Background()) ? 1 : model::Background() + 1;
    if (g.starting) {
        Fast(true);
        // (the round's first moments unseen too, for the console's colour editor: "Fight!", shown and said)
        constexpr int kSettles = 6;
        ConsoleGame *const console = Edited();
        const bool there = ToRound(machine, g.frames);
        if (console && Ram16(kMode) == 2 && Ram16(kGameStep) != 0) {
            if (Ram16(kGameStep) == kGameChoosing && g_loader.choosing.empty()) {
                Archive ar(g_loader.choosing, true);
                machine.Serialize(ar);
                g_loader.choosingFrames = g.frames;
            }
        }
        if (there && console && g.fought++ < kAnnounced) {
            machine.players[0] = machine.players[1] = 0;
        } else if (there) {
            g.starting = false;
            if (console) {
                console->settling = kSettles;
                console->tune(machine, 0); // (first what the way there left sounding)
                PlaySound(0xFF00);
                PlaySound(0x02); // (the character choice's)
                g_loader.call = kCallAfter;
            }
            Fast(false);
            // (the character in the middle of the stage)
            SetRam32(Player(0) + kX, static_cast<uint32_t>((kStageLeft + kStageRight) / 2) << 16);
        } else if (g.frames > kStartMost) {
            End();
        }
        return;
    }
    if (ConsoleGame *const console = Edited(); console && !g_loader.choosing.empty() && Load(machine, *console)) {
        console->settling = 5; // (until the camera and the second player are where they are to be: not seen)
    }
    if (Edited()) {
        Call();
    }
    machine.players[1] = 0;
    PutAway();
    if (colours::EditorAnimation() && !colours::EditorPicking()) { // (while the list is shown, the time is the others')
        model::Scan(machine);
    }
    colours::EditorBeforeFrame(machine); // (takes player 1's controls, when it is on)
    SetRam8(kClock, kClockFull);
    model::BeforeFrame(machine);
}

void ModelFrame(Machine &machine) {
    if (!g.on) {
        return;
    }
    // (the board reset, by the menu or by another mode starting: the viewer is over)
    if (!g.starting && Ram16(kMode) == 0) {
        End();
        return;
    }
    if (g.starting) {
        return;
    }
    // Another character or background chosen in the menu: the viewer starts again with it
    if (model::Changed() && !(Edited() && !g_loader.choosing.empty() && model::Background() == std::clamp(FeatureValue("model_background"), 0, model::Black()))) {
        StartModel(machine);
        return;
    }
    machine.video.hideObject = NotTheStage;
    model::Frame(machine);
    colours::EditorFrame(machine);
}

// (Nothing of the viewer is kept in a save state, so that the states made before there was one still load:
// a state loaded while viewing ends the viewer, and what is loaded is the fight it holds.)
void ModelState(Archive &ar) {
    if (!ar.Saving() && !RunningAhead()) { // (not when run-ahead puts the frame back: runtime/game.h)
        End();
    }
}

void RegisterModel() {
    model::Description d;
    d.page = kModel;
    d.pageWords = "One character by itself, on a stage or on white or black, at any size, standing or going through any of its "
                  "animations.";
    d.resetWords = "Puts every choice of this page back: the first character and stage, its own size, standing, full speed, "
                   "repeating at once, one animation only. (While viewing, the viewer goes to that character and stage.)";
    d.animationWords = "What the character does: stands as in a fight, moved with player 1's controls, or goes through one of its "
                       "animations over and over. They are named by the game's three lists of them and a number (A34); the ones a "
                       "character has not got are passed over. While one is showing, left and right go to the one before and the "
                       "one after, and its name is shown.";
    d.foregroundWords = "What the stage has in front of the fighters (a table, a fence, a fire): in front of the character too, as in "
                        "a fight, or behind it so that all of it is seen. In front only at the character's own size, and not in the "
                        "colour editor.";
    d.characters = RosterChoices();
    d.numbers = CharacterNumbers();
    d.stages = StageChoices({});
    d.start = [](Machine &machine) {
        colours::EndEditor();
        StartModel(machine);
    };
    d.shadowSet = 22;
    d.lists = 3;
    d.perList = kMostAnimations;
    d.animationAt = AnimationAt;
    d.isFrame = IsFrame;
    d.frameTime = [](Machine &machine, uint32_t frame) { return static_cast<int>(machine.Read8(frame)); };
    d.nextFrame = NextFrame;
    d.showFrame = ShowFrame;
    d.animationChoice = colours::EditorAnimation;
    d.isModel = IsModel;
    d.inAFight = InAFight;
    d.anchor = [](Machine &, int &x, int &y) {
        x = static_cast<int16_t>(Ram16(Player(0) + kX)) - static_cast<int16_t>(Ram16(kCameraX)) + WideStage();
        y = 239 - (static_cast<int16_t>(Ram16(Player(0) + kY)) - static_cast<int16_t>(Ram16(kCameraY)));
    };
    d.shift = colours::EditorShift;
    d.linesInSet = kPalettesInSet;
    d.firstLine = [](Machine &) { return static_cast<int>(Ram8(Player(0) + kPaletteSlot)); };
    d.noScan = [](int character) { return ((FirstLineOnly() >> (character & 31)) & 1) != 0; };
    d.spareFrame = [](Machine &) { SetRam8(kClock, kClockFull); };
    model::Register(d);
}

} // namespace cps2recomp
