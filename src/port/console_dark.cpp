// SPDX-License-Identifier: GPL-3.0-only
// Part of cps2recomp (a change to it: a home console's menus round an arcade game). See console.h.
//
// The console menu in the manner of Darkstalkers 3's on the PlayStation (ConsoleGame::dark, runtime/console_dark.h): its
// pages, and how each is drawn. What a page's rows do, the presses and the way through the menus are console.cpp's.
#include "console.h"

#include "controls.h"
#include "port.h"

#include "../fight/battle.h"
#include "../fight/colours.h"
#include "../runtime/console_dark.h"
#include "../runtime/game.h"
#include "../sound/driver.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace port {

using namespace cps2recomp;

namespace {
    constexpr int kCounted = 170; // (console.cpp's: frames from a mode lost to its count)

    const char *OnOff(bool on) {
        return on ? "ON" : "OFF";
    }
    const Feature *Find(const char *name) {
        for (const Feature &f : TheGame().features) {
            if (!strcmp(f.name, name)) {
                return &f;
            }
        }
        return nullptr;
    }
    std::string Upper(std::string text) {
        for (char &c : text) {
            c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
        }
        return text;
    }
    std::string Named(const char *name) { // (a character)
        const auto nameOf = TheGame().console->nameOf;
        return Upper(nameOf ? nameOf(name) : name);
    }
    void Turn(const char *name, int by, int count) {
        SetFeatureValue(name, (std::clamp(FeatureSetting(name), 0, count - 1) + (by < 0 ? count - 1 : 1)) % count);
    }

    struct Button {
        const char *action, *label;
    };
    constexpr Button kButtonRows[] = {{"lp", "L.PUNCH"}, {"mp", "M.PUNCH"}, {"hp", "H.PUNCH"}, {"lk", "L.KICK"}, {"mk", "M.KICK"}, {"hk", "H.KICK"},
                                      {"pk1", "DARK FORCE1"}, {"pk3", "DARK FORCE2"}, {"ppp", "PUNCH X 3"}, {"kkk", "KICK X 3"}, {"start", "START"}};
    constexpr int kButtonCount = static_cast<int>(std::size(kButtonRows));
    constexpr int kLoudest = 8;

    constexpr const char *kTeamRows[2][3] = {{"team_1_1", "team_1_2", "team_1_3"}, {"team_2_1", "team_2_2", "team_2_3"}};
} // namespace

// (the rows of Key config., for console.cpp to listen for)
const char *DarkButton(int row) {
    return row >= 0 && row < kButtonCount ? kButtonRows[row].action : nullptr;
}
void DarkLoudness() {
    SoundDriver::loudMusic = (kLoudest - std::clamp(FeatureValue("music_volume"), 0, kLoudest)) * 256 / kLoudest;
    SoundDriver::loudEffects = (kLoudest - std::clamp(FeatureValue("effects_volume"), 0, kLoudest)) * 256 / kLoudest;
}

Console::Page Console::Before(Page page) const {
    switch (page) {
    case Page::Versus:
    case Page::Team:
    case Page::Colours: return Page::Main;
    case Page::Sure: return m_reset == 3 ? Page::GameOption : Page::Colours;
    default: return Page::Main;
    }
}

std::vector<Console::Row> Console::DarkRows(const Port &) const {
    const ConsoleGame &game = *TheGame().console;
    auto *me = const_cast<Console *>(this);
    std::vector<Row> rows;
    const auto choose = [&](const char *label, std::function<void(Port &, int)> run, const char *value = "") {
        rows.push_back({label, value, -1, 0, std::move(run), true});
    };
    const auto begins = [&](const char *label, Mode mode) {
        choose(label, [me, mode](Port &p, int) { me->Begin(p, mode, mode == Mode::Arcade ? std::min(me->m_askPlayer, 1) : 0); });
        rows.back().mode = mode;
    };
    const auto opens = [&](const char *label, Page page) {
        choose(label, [me, page](Port &, int) { me->Go(page); });
        rows.back().page = page;
    };
    const auto under = [&](const char *label, Page page) { // (a page that goes back to the one it was opened from)
        choose(label, [me, page](Port &, int) {
            me->m_under = me->m_page;
            me->m_underRow = me->m_row;
            me->Go(page);
        });
    };
    const auto back = [&](const char *label, Page page) {
        choose(label, [me, page](Port &p, int) {
            const Page was = me->m_page;
            me->Go(page, page == Page::Main ? me->MainRow(p, was, Mode::None) : me->m_underRow);
        });
    };
    const auto choice = [&](const char *label, const char *feature, std::vector<const char *> names) {
        if (Find(feature)) {
            const int count = static_cast<int>(names.size());
            rows.push_back({label, names[static_cast<size_t>(std::clamp(FeatureSetting(feature), 0, count - 1))], -1, 0,
                            [feature, count](Port &, int by) { Turn(feature, by, count); }});
        }
    };
    // (a setting of the board's: 0 as the board is set, which is `asSet`; else its level)
    const auto level = [&](const char *label, const char *feature, int asSet, int most) {
        const int set = FeatureSetting(feature), now = set > 0 ? set : asSet;
        rows.push_back({label, "", now, most, [feature, now, most](Port &, int by) {
                            SetFeatureValue(feature, by < 0 ? (now > 1 ? now - 1 : most) : now % most + 1);
                            TheGame().console->settings();
                        }});
    };
    const auto loud = [&](const char *label, const char *feature) {
        const int now = kLoudest - std::clamp(FeatureSetting(feature), 0, kLoudest);
        rows.push_back({label, "", now, kLoudest, [feature, now](Port &, int by) {
                            SetFeatureValue(feature, kLoudest - (now + (by < 0 ? kLoudest : 1)) % (kLoudest + 1));
                            DarkLoudness();
                        }});
    };
    const auto difficulty = [&](const char *label) {
        const int set = FeatureSetting("board_difficulty"), now = set > 0 ? set : game.difficultyAsSet;
        rows.push_back({label, "", now, 8, [now](Port &, int by) {
                            const int next = by < 0 ? (now > 1 ? now - 1 : 8) : now % 8 + 1;
                            SetFeatureValue("board_difficulty", next);
                            TheGame().console->difficulty(next - 1);
                        }});
    };
    const auto fighter = [&](const std::string &label, const char *feature) {
        const Feature *f = Find(feature);
        if (f) {
            const int count = static_cast<int>(f->choices.size()), now = std::clamp(FeatureSetting(feature), 0, count - 1);
            rows.push_back({label, Named(f->choices[static_cast<size_t>(now)]), -1, 0, [feature, count](Port &, int by) { Turn(feature, by, count); }});
        }
    };

    switch (m_page) {
    case Page::Main:
        begins("ARCADE", Mode::Arcade);
        opens("VERSUS", Page::Versus);
        if (game.teams) {
            opens("TEAM BATTLE", Page::Team);
        }
        if (game.survival) {
            begins("SURVIVAL", Mode::Survival);
        }
        begins("TRAINING", Mode::Training);
        opens("COLOR EDIT", Page::Colours);
        opens("OPTION", Page::Option);
        choose("EXIT", [me](Port &, int) { me->m_quitAsked = true; });
        break;
    case Page::Versus:
        begins("NORMAL", Mode::Versus);
        if (game.ringOut) {
            begins("RING OUT", Mode::RingOut);
        }
        if (game.ballBattle) {
            begins("BALL VS 2P", Mode::Ball);
            begins("BALL VS CPU", Mode::BallCpu);
        }
        back("QUIT", Page::Main);
        break;
    case Page::Team: {
        choice("STYLE", "team_style", {"TAG", "KNOCK OUT"});
        choice("FIGHTERS", "team_size", {"2 ON 2", "3 ON 3"});
        choice("PLAYER2 TEAM", "team_opponent", {"COMPUTER", "PLAYER2"});
        const int each = FeatureSetting("team_size") == 1 ? 3 : 2;
        for (int side = 0; side < 2; side++) {
            for (int n = 0; n < each; n++) {
                fighter("PLAYER" + std::to_string(side + 1) + " NO." + std::to_string(n + 1), kTeamRows[side][n]);
            }
        }
        begins("START", Mode::Team);
        break;
    }
    case Page::Colours: {
        begins("EDIT", Mode::Colours);
        const auto sure = [&](const char *label, int what) {
            choose(label, [me, what](Port &, int) {
                me->m_underRow = me->m_row;
                me->m_reset = what;
                me->Go(Page::Sure, 1);
            });
        };
        sure("RESET COLORS", 2);
        choice("IN GAME", "custom_colours", {"OFF", "ON"});
        back("QUIT", Page::Main);
        break;
    }
    case Page::Sure:
        choose("YES", [me](Port &, int) {
            if (me->m_reset == 2) {
                const colours::Description &d = colours::TheDescription();
                for (const colours::Character &c : d.characters) {
                    const int lines = d.palettesOf ? d.palettesOf(c.number) : d.palettesInSet;
                    for (int set = 0; set < static_cast<int>(d.setNames.size()); set++) {
                        for (int line = 0; line < lines; line++) {
                            for (int n = 0; n < colours::kColoursInPalette; n++) {
                                colours::SetColour(c.number, set, line, n, colours::GameColour(c.number, set, line, n));
                            }
                        }
                    }
                    colours::SaveColours(c.number);
                }
            }
            me->Go(me->Before(Page::Sure), me->m_underRow);
        });
        choose("NO", [me](Port &, int) { me->Go(me->Before(Page::Sure), me->m_underRow); });
        break;
    case Page::Option:
        under("GAME", Page::GameOption);
        under("KEY CONFIG", Page::Buttons);
        under("SCREEN", Page::Screen);
        under("SOUND", Page::Sound);
        back("QUIT", Page::Main);
        break;
    case Page::GameOption: {
        difficulty("DIFFICULTY");
        rows.push_back({"TIME LIMIT", OnOff(!FeatureOn("infinite_time")), -1, 0, [](Port &, int) { SetFeature("infinite_time", !FeatureOn("infinite_time")); }});
        level("TIMER SPEED", "board_timer", 2, 4);
        level("DAMAGE", "board_attack", 2, 4);
        level("DAMAGE GAUGE", "board_gauges", 2, 4);
        {
            // (the board's: normal, three turbos, and the players' choice, which a new board has)
            const int set = std::clamp(FeatureSetting("board_speed"), 0, 4);
            rows.push_back({"TURBO SPEED", set ? "" : "PLAYER SELECT", set ? set - 1 : -1, 3, [set](Port &, int by) {
                                SetFeatureValue("board_speed", (set + (by < 0 ? 4 : 1)) % 5);
                                TheGame().console->settings();
                            }});
        }
        const auto board = [&](const char *label, const char *feature, const char *off, const char *on) {
            const bool now = FeatureSetting(feature) != 1; // (as the board is set: on)
            rows.push_back({label, now ? on : off, -1, 0, [feature, now](Port &, int) {
                                SetFeatureValue(feature, now ? 1 : 0);
                                TheGame().console->settings();
                            }});
        };
        board("AUTO GUARD", "board_automatic", "OFF", "PLAYER SELECT");
        board("CONTINUE", "board_continue", "OFF", "ON");
        if (game.hiddenCharacters) {
            choice("HIDDEN CHARACTERS", "hidden_characters", {"OFF", "PLAYER1", "PLAYER2", "BOTH"});
        }
        rows.push_back({"VIBRATION", OnOff(FeatureOn("vibration")), -1, 0, [me](Port &, int) {
                            SetFeature("vibration", !FeatureOn("vibration"));
                            me->shake[0] = me->shake[1] = FeatureOn("vibration") ? 250 : 0;
                        }});
        choose("DEFAULT", [](Port &, int) {
            for (const char *name : {"board_difficulty", "infinite_time", "board_timer", "board_attack", "board_gauges", "board_speed", "board_automatic",
                                     "board_continue", "hidden_characters", "vibration"}) {
                if (Find(name)) {
                    SetFeatureValue(name, 0);
                }
            }
            TheGame().console->settings();
        });
        break;
    }
    case Page::Screen:
        rows.push_back({"FULL SCREEN", OnOff(fullScreen), -1, 0, [me](Port &, int) { me->m_fullScreenAsked = true; }});
        choice("WIDESCREEN", "widescreen", {"OFF", "ON"});
        choice("SCREEN SHAPE", "display_shape", {"4:3", "SQUARE PIXELS", "FILL"});
        choice("SCALING", "display_scaling", {"SHARP", "WHOLE PIXELS", "SMOOTH"});
        choice("WINDOW SIZE", "window_size", {"3X", "2X", "4X", "5X", "6X"});
        choice("VSYNC", "display_vsync", {"OFF", "ON"});
        choice("SOFT SHADOWS", "soft_shadows", {"OFF", "ON"});
        choice("TRANSPARENCY", "smooth_meshes", {"OFF", "ON"});
        choose("DEFAULT", [](Port &, int) {
            for (const char *name : {"widescreen", "display_shape", "display_scaling", "window_size", "display_vsync"}) {
                if (Find(name)) {
                    SetFeatureValue(name, 0);
                }
            }
            SetFeatureValue("soft_shadows", 1);
            SetFeatureValue("smooth_meshes", 1);
        });
        break;
    case Page::Sound: {
        choice("SOUND MODE", "audio_output", {"STEREO", "MONO"});
        loud("BGM VOLUME", "music_volume");
        loud("S.E. VOLUME", "effects_volume");
        const int songs = static_cast<int>(TheGame().songs.size());
        if (songs && m_under != Page::PauseMenu) {
            char number[8];
            snprintf(number, sizeof(number), "%02d", m_song);
            rows.push_back({"SOUND TEST", number, -1, 0, [me, songs](Port &p, int by) {
                                if (by) {
                                    me->m_song = (me->m_song + by + songs) % songs;
                                } else {
                                    TheGame().console->tune(*p.machine, TheGame().songs[static_cast<size_t>(me->m_song)].number);
                                    me->m_songPlays = true;
                                }
                            }});
        }
        break;
    }
    case Page::Buttons: {
        const auto turned = [](int column) { return 1 - (column & 1); };
        rows.push_back({"", m_padNames ? "GAMEPAD" : "KEYBOARD", -1, 0, [me](Port &, int) { me->m_padNames = !me->m_padNames; }});
        for (const Button &button : kButtonRows) {
            rows.push_back({button.label, "", -1, 0, [me, turned](Port &, int by) {
                                if (by) {
                                    me->m_column = turned(me->m_column);
                                } else {
                                    me->m_listening = true;
                                }
                            }});
        }
        rows.push_back({"DEFAULT", "", -1, 0, [me, turned](Port &p, int by) {
                            if (by) {
                                me->m_column = turned(me->m_column);
                            } else if (p.menu.controls) {
                                p.menu.controls->Reset(me->m_column);
                            }
                        }});
        break;
    }
    case Page::PauseMenu:
        choose("CONTINUE", [me](Port &, int) { me->Go(Page::None); });
        if (m_mode == Mode::Training) {
            choice("2P ACTION", "dummy_does", {"2P CONTROLS", "STAND", "CROUCH", "JUMP"});
            choice("2P GUARD", "dummy_guard", {"OFF", "ALWAYS", "AFTER A HIT", "AT RANDOM"});
            choice("LIFE RECOVERY", "health_refill", {"OFF", "ON"});
            choice("SPECIAL GAUGE", "gauge_refill", {"NORMAL", "FULL"});
            choice("DAMAGE", "damage_readout", {"OFF", "ON"});
            choice("KEY DISPLAY", "input_display", {"OFF", "ON"});
            choice("HIT BOXES", "hit_boxes", {"OFF", "ON"});
        }
        under("KEY CONFIG", Page::Buttons);
        under("SCREEN", Page::Screen);
        under("SOUND", Page::Sound);
        if (m_mode != Mode::Arcade && m_mode != Mode::None && m_mode != Mode::Team && m_mode != Mode::Ball && m_mode != Mode::BallCpu) {
            choose("CHARACTER SELECT", [me](Port &p, int) {
                const Mode mode = me->m_mode;
                if (Command(mode)) {
                    me->Begin(p, mode, 0);
                } else {
                    // (the title again, unseen, and both in from there)
                    me->Leave(p);
                    me->m_mode = mode;
                }
            });
        }
        choose("QUIT", [me](Port &p, int) { me->Leave(p); });
        break;
    default: break;
    }
    return rows;
}

// The lines the game's sources show over the picture (a survival's count, who is on in a team), in the game's letters
void Console::DarkLines(uint32_t *pixels, int width, int height) const {
    const dark::Canvas canvas{pixels, width, height, 0};
    if (BattleOver() >= 0) {
        const bool quoting = TheGame().console->quoting && TheGame().console->quoting();
        if (quoting && m_mode != Mode::None) {
            dark::Backdrop(dark::Canvas{pixels, width, height, (width - Video::kWidth) / 2}, false); // (not the winner's words)
        }
        if (BattleOver() < kCounted && SurvivalOver() >= 0) {
            return;
        }
        canvas.Dim(0, height * 30 / 100, width, height * 34 / 100, 50);
    }
    if (!(BattleOver() >= 0 && TheGame().console->quoting && TheGame().console->quoting()) && TheGame().console->face) {
        // (a bar for each fighter of a team that is not on, its face at the outer end: under the players' own)
        const dark::Canvas middle{pixels, width, height, (width - Video::kWidth) / 2};
        for (int side = 0; side < 2; side++) {
            TeamMate mates[2];
            const int count = TeamMates(side, mates);
            for (int n = 0; n < count; n++) {
                dark::Mate(middle, side, n, mates[n].character, mates[n].colours, mates[n].health, mates[n].ceiling);
            }
        }
    }
    for (const HudLine &line : Hud()) {
        std::string text = Upper(line.text);
        const bool large = text == "SURVIVAL OVER" || (text == "RING OUT" && BattleOver() >= 0) || text.ends_with(" WINS") || text == "DRAW" || text.starts_with("POINT ");
        const dark::Font font = large ? dark::kTall : dark::kSmall;
        const int wide = dark::Width(font, text), at = static_cast<int>(line.x * static_cast<float>(width));
        const int x = line.align < 0 ? at : line.align > 0 ? at - wide : at - wide / 2;
        dark::Text(canvas, std::clamp(x, 0, std::max(width - wide, 0)), static_cast<int>(line.y * static_cast<float>(height)), font, text, large ? dark::kSkyLit : dark::kGold);
    }
}

void Console::DarkDraw(const Port &port, uint32_t *pixels, int width, int height) const {
    const ConsoleGame &game = *TheGame().console;
    const dark::Canvas canvas{pixels, width, height, (width - Video::kWidth) / 2};
    if (m_page == Page::None) {
        // (only the title asks for Start)
        if (game.address && game.demo && game.demo() && !game.playing() && m_ask == Ask::None) {
            int lit = 0; // (not over the black before and after it)
            for (int x = 8; x < width; x += 16) {
                for (int y = 8; y < height; y += 16) {
                    lit += (pixels[static_cast<size_t>(y) * width + x] & 0xF0F0F0) != 0;
                }
            }
            if (lit > 60) {
                dark::Middle(canvas, 188, dark::kSmall, game.address, dark::kGold);
            }
        }
        if (game.coinTitle() && !game.playing() && m_ask == Ask::None && game.notice && (pixels[static_cast<size_t>(200) * width + canvas.left] & 0xFFFFFF)) { // (the title there)
            // (the maker's lines, as the show's title has them; what the board's own lines were behind is made as the rest)
            static constexpr dark::Ink kNotice = {{0xFFFFFF, 0xFFFF88, 0xFFEE00, 0xFFDD00, 0xFFCC00, 0xFFBB00}, 0x550088};
            for (int y = 180; y < height; y++) {
                uint32_t *const row = &pixels[static_cast<size_t>(y) * width];
                for (int x = 0; x < width; x++) {
                    row[x] = (row[x] & 0xFFFFFF) == 0 ? row[canvas.left] : row[x];
                }
            }
            dark::Text(canvas, 0, 208, dark::kSmall, game.notice[0], kNotice);
            dark::Text(canvas, 0, 216, dark::kSmall, game.notice[1], kNotice);
        }
        if (game.title() && !game.playing() && m_ask == Ask::None && port.tick / 32 % 2 == 0) {
            dark::Middle(canvas, 186, dark::kSmall, "PRESS START BUTTON", dark::kGold);
        }
        m_batX = -1;
        return;
    }
    const std::vector<Row> rows = Rows(port);
    const int count = static_cast<int>(rows.size()), chosen = std::clamp(m_row, 0, std::max(count - 1, 0));
    const auto start = [&](const char *words) { dark::Middle(canvas, 200, dark::kSmall, words, dark::kGold); };

    if (m_page == Page::Main) {
        dark::Backdrop(canvas, true);
        dark::Middle(canvas, 16, dark::kLarge, "MODE SELECT", dark::kGreen);
        const int step = count > 6 ? 20 : 24, top = count > 6 ? 42 : 48;
        for (int n = 0; n < count; n++) {
            dark::Middle(canvas, top + n * step, dark::kLarge, rows[static_cast<size_t>(n)].label, n == chosen ? dark::kGold : dark::kSilver);
        }
        return;
    }

    // --- a short list of what to do, in a panel, a bat flying to the row chosen ---
    const bool panel = m_page == Page::Versus || m_page == Page::Colours || m_page == Page::Option || m_page == Page::Sure || m_page == Page::PauseMenu;
    if (panel) {
        const bool pause = m_page == Page::PauseMenu;
        dark::Backdrop(canvas, false);
        dark::Middle(canvas, 16, dark::kLarge,
                     m_page == Page::Versus ? "VERSUS" : m_page == Page::Colours ? "COLOR EDIT" : m_page == Page::Option ? "OPTION" : pause ? "PAUSE" : "RESET COLORS?",
                     dark::kGold);
        // (what each row says: its words, and a choice's value)
        const auto words = [&](const Row &row) { return row.value.empty() ? row.label : row.label + "  " + row.value; };
        int wide = 80;
        for (const Row &row : rows) {
            wide = std::max(wide, dark::Width(dark::kTall, words(row)));
        }
        wide += 48;
        const bool many = count > 6;
        const int step = many ? std::min(24, 160 / count) : 24, tall = many ? step * count + 8 : std::max(count * step + 16, 96);
        const int first = many ? 40 + (164 - tall) / 2 : 48 + (152 - tall) / 2;
        const dark::Font font = step < 16 ? dark::kSmall : dark::kTall;
        dark::Panel(canvas, 192 - wide / 2, first, wide, tall);
        const int top = first + (tall - count * step) / 2 + (step - dark::kDown[font]) / 2;
        for (int n = 0; n < count; n++) {
            const std::string text = words(rows[static_cast<size_t>(n)]);
            dark::Middle(canvas, top + n * step, font, text, n == chosen ? dark::kSky : dark::kSkyDim);
        }
        if (count) {
            const float toX = static_cast<float>(192 - dark::Width(font, words(rows[static_cast<size_t>(chosen)])) / 2 - 38);
            const float toY = static_cast<float>(top + chosen * step - (font == dark::kSmall ? 7 : 8));
            if (m_batX < 0) {
                m_batX = toX;
                m_batY = toY;
            }
            m_batX += (toX - m_batX) * 0.25f;
            m_batY += (toY - m_batY) * 0.25f;
            const float bob = 2.0f * std::sin(static_cast<float>(port.tick % 100000) * 0.1f);
            dark::Bat(canvas, static_cast<int>(std::lround(m_batX)), static_cast<int>(std::lround(m_batY + bob)), static_cast<int64_t>(port.tick));
        }
        if (m_page == Page::Versus) {
            for (int player = 0; player < 2; player++) {
                const int middle = player ? 340 : 44;
                dark::Middle(canvas, 176, dark::kSmall, "PLAYER" + std::to_string(player + 1), dark::kGold, middle);
                dark::Middle(canvas, 184, dark::kSmall, gamepads[player] ? "GAMEPAD" : player ? "NO PAD" : "KEYBOARD", gamepads[player] || !player ? dark::kGold : dark::kGoldDim, middle);
            }
        }
        return;
    }
    m_batX = -1;

    dark::Backdrop(canvas, true);
    if (m_page == Page::Buttons) {
        dark::Middle(canvas, 16, dark::kLarge, "KEY CONFIG.", dark::kGold);
        dark::Panel(canvas, 76, 37, 232, 160);
        const Controls *controls = port.menu.controls;
        const auto across = [&](int column) { return column ? 280 : 104; };
        const auto put = [&](int column, int y, const std::string &text, bool lit) {
            dark::Middle(canvas, y, dark::kSmall, text.substr(0, 8), lit ? dark::kGold : dark::kGoldDim, across(column));
        };
        // (a gamepad's button, a PlayStation's in its own signs)
        const auto value = [&](int column, int row, int y, bool lit) {
            int action = -1;
            for (int n = 0; controls && n < controls->Actions(); n++) {
                action = !strcmp(controls->Name(n), kButtonRows[row].action) ? n : action;
            }
            if (action < 0) {
                put(column, y, "---", lit);
                return;
            }
            if (!m_padNames) {
                const std::string key = Upper(Controls::KeyLabel(controls->Key(column, action)));
                put(column, y, key == "NO KEY" ? "---" : key, lit);
                return;
            }
            const PadInput pad = controls->Pad(column, action);
            const bool sony = (gamepads[column] ? padKind[column] : padKind[column ^ 1]) == 1; // (with none there, as the other's)
            const auto is = [&](int button) { return pad.axis < 0 && pad.button == button; };
            const int sign = is(SDL_GAMEPAD_BUTTON_SOUTH) ? 0 : is(SDL_GAMEPAD_BUTTON_EAST) ? 1 : is(SDL_GAMEPAD_BUTTON_WEST) ? 2 : is(SDL_GAMEPAD_BUTTON_NORTH) ? 3 : -1;
            if (sign >= 0) {
                if (sony) {
                    dark::Sign(canvas, across(column) - 4, y, sign, lit);
                } else {
                    put(column, y, std::string(1, "ABXY"[sign]), lit);
                }
                return;
            }
            std::string text = pad.axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER ? (sony ? "L2" : "LT") : pad.axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER ? (sony ? "R2" : "RT")
                             : is(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) ? (sony ? "L1" : "LB") : is(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) ? (sony ? "R1" : "RB")
                             : is(SDL_GAMEPAD_BUTTON_LEFT_STICK) ? "L3" : is(SDL_GAMEPAD_BUTTON_RIGHT_STICK) ? "R3" : Upper(Controls::PadLabel(pad));
            put(column, y, text == "NO BUTTON" ? "---" : text, lit);
        };
        for (int column = 0; column < 2; column++) {
            dark::Middle(canvas, 42, dark::kSmall, "PLAYER" + std::to_string(column + 1), dark::kGold, across(column));
        }
        for (int n = 0; n < count; n++) {
            const int y = 42 + n * 12;
            const bool here = n == chosen;
            if (n == 0) {
                dark::Middle(canvas, y, dark::kSmall, "<" + rows[0].value + ">", here ? dark::kSky : dark::kSkyDim);
                continue;
            }
            const bool isDefault = n == count - 1;
            if (!isDefault) {
                dark::Middle(canvas, y, dark::kSmall, rows[static_cast<size_t>(n)].label, here ? dark::kSky : dark::kGold);
            }
            for (int column = 0; column < 2; column++) {
                const bool on = here && column == (m_column & 1);
                if (isDefault) {
                    put(column, y, "DEFAULT", on);
                } else if (on && m_listening) {
                    if ((port.tick / 16) % 2) {
                        put(column, y, "PRESS!", true);
                    }
                } else {
                    value(column, n - 1, y, on);
                }
            }
        }
        start("PRESS START BUTTON TO EXIT");
        return;
    }

    // --- the lists of settings: words at the left, values or stars at the right ---
    dark::Middle(canvas, 16, dark::kLarge,
                 m_page == Page::GameOption ? "GAME OPTION" : m_page == Page::Screen ? "SCREEN" : m_page == Page::Team ? "TEAM BATTLE" : "SOUND", dark::kGold);
    const int step = count > 11 ? 12 : count > 6 ? 13 : 18, top = 44 + (152 - count * step) / 2 * (count > 6 ? 1 : 0);
    for (int n = 0; n < count; n++) {
        const Row &row = rows[static_cast<size_t>(n)];
        const bool lit = n == chosen;
        const int y = top + n * step;
        const dark::Ink &ink = lit ? dark::kSkyLit : dark::kSkyRow;
        if (row.value.empty() && row.stars < 0) {
            dark::Middle(canvas, y, dark::kSmall, row.label, ink);
            continue;
        }
        dark::Text(canvas, 64, y, dark::kSmall, row.label, ink);
        if (row.stars >= 0) {
            for (int star = 0; star < row.of; star++) {
                dark::Star(canvas, 208 + star * 9, y, star < row.stars, lit);
            }
        } else {
            dark::Text(canvas, 208, y, dark::kSmall, row.value, ink);
        }
    }
    if (m_page == Page::Sound && !TheGame().songs.empty() && m_under != Page::PauseMenu) {
        const auto &song = TheGame().songs[static_cast<size_t>(std::clamp(m_song, 0, static_cast<int>(TheGame().songs.size()) - 1))];
        const std::string title = Upper(song.title).substr(0, 40);
        dark::Middle(canvas, top + count * step + 4, dark::kSmall, title.starts_with("WHERE IT PLAYS") ? "" : title, dark::kGoldDim);
    }
    start(m_page == Page::Team ? "CHOOSE START TO FIGHT" : "PRESS START BUTTON TO EXIT");
}

} // namespace port
