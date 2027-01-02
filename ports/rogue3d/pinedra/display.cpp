#include "gog_scene.h"
#include "flight_mouse.h"
#include "flight_bindings.h"
#include "video.h"
#include "campaign.h"
#include <sched.h>
#include <unistd.h>

SDL_Window *mister_window;
int mister_width, mister_height;
extern "C" void mister_open();
extern "C" void mister_close();
extern "C" void S30Display_EndFrame();

extern "C" void title_start();
extern "C" void title_draw(int, float);

namespace gog {

constexpr unsigned gold = 0xffd24b;
constexpr unsigned white = 0xe9f3ff;
constexpr unsigned blue = 0x9bd5ff;
constexpr const char *models[] = {"xwing", "ywing", "awing", "vwing", "snowspeeder", "falcon", "tieinter", "t16", "koelsch"};
static_assert(std::size(models) == CraftCount);
constexpr const char *medal_names[] = {"", "BRONZE", "SILVER", "GOLD"};
enum Screen { Title, Select, Craft, Flight, Options, Pilots, Settings, Bindings, Results };
constexpr char controls_title[] = "CONTROLS";
constexpr char flight_title[] = "FLIGHT SETTINGS";
enum TextId { StartText = 162, OptionsText, BackText, BiographiesText = 172, SettingsText = 177, DefaultsText = 182 };
enum Key { None, Up, Down, Left, Right, Enter, Back, Graphics, Stats, Fog, Pause, Quit };

void flat() {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrthof(0, 640, 480, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void image(Texture &t, int x, int y, int w, int h, unsigned color = 0xffffff) {
    t.bind();
    tint(color);
    glBegin(GL_QUADS);
    quad(x, y, w, h);
    glEnd();
}

void shade(int x, int y, int w, int h, int opacity) {
    glDisable(GL_TEXTURE_2D);
    tint(0x040912, opacity);
    glBegin(GL_QUADS);
    quad(x, y, w, h);
    glEnd();
}

struct Game {
    Archive a;
    Font font{a};
    Texture title, backdrop, preview, portrait;
    std::unique_ptr<Model> ship;

    int row = 0, level = 0, craft = 0, pilot = 0;
    Screen screen = Title;
    MissionResult result{};
    Campaign campaign;
    bool progress_saved = true;
    int next_level = -1;
    float angle = 0;
    enum class PausePage { Closed, Menu, Controls, FlightSettings };
    enum PauseRow { Resume, EditControls, EditGraphics, EditFlight, ReturnToTitle, PauseRows };
    enum FlightRow { MouseY, PadY, KeyboardY, Sensitivity, FlightBack, FlightRows };
    PausePage pause_page = PausePage::Closed;
    bool running = true;
    bool return_to_title = false;
    static constexpr int reset_row = FlightBindings::count;

    bool flight_save_failed = false;
    unsigned long long pressed = 0, wait_release = 0;
    FlightMouse mouse;
    FlightBindings bindings;
    bool listening = false, reserved = false, save_failed = false;
    Game() {
        bindings.load();
        title.jpeg(a["backdrop/title"]);
        backdrop.jpeg(a["backdrop/back1"]);

        printf("GOG archive ready, %zu files, %s / %s\n", a.files.size(),
               a.strings[StartText].c_str(), a.strings[OptionsText].c_str());
    }

    void load_craft() {
        const char *folder = craft == 6 ? "imp_stuff/" : craft == 8 ? "" : "pl_crafts/";
        ship = std::make_unique<Model>(a, std::string(folder) + models[craft]);

        angle = 140;
    }

    void refresh() {
        if (screen == Select) {
            craft = mission_default(level);
            preview.jpeg(a["backdrop/level" + std::to_string(level)]);
        }
        if (screen == Craft)
            load_craft();
        if (screen == Pilots) {
            const char *portraits[] = {"dack", "hobbie", "janson", "kasan", "wedge", "zev"};
            portrait.jpeg(a[std::string("backdrop/b_") + portraits[pilot]]);
        }
        printf("screen=%d level=%d craft=%s\n", int(screen), level, models[craft]);
    }

    void go(Screen next) {
        row = 0;
        screen = next;
        refresh();
    }

    bool paused() const { return pause_page != PausePage::Closed; }

    void pause_input(Key k) {

        if (k == Pause || k == Back) {
            pause_page = PausePage::Closed;
        } else if (k == Up || k == Down) {
            row = (row + (k == Up ? PauseRows - 1 : 1)) % PauseRows;
        } else if (k == Enter) {
            switch (row) {
                case Resume:
                    pause_page = PausePage::Closed;
                    break;
                case EditControls:
                    pause_page = PausePage::Controls;
                    row = 0;
                    break;
                case EditGraphics:
                    mister::handle(mister::Action::Menu);
                    break;
                case EditFlight:
                    pause_page = PausePage::FlightSettings;
                    row = MouseY;
                    break;
                case ReturnToTitle:
                    listening = true;
                    break;
            }
        }
    }

    void flight_settings_input(Key k) {

        const bool ok = k == Enter || (!paused() && k == Pause);

        if (k == Back || (paused() && k == Pause) || (ok && row == FlightBack)) {
            if (paused()) {
                pause_page = PausePage::Menu;
                row = EditFlight;
            } else {
                go(Options);
                row = 1;
            }
            return;
        }

        if (k == Up || k == Down) {
            row = (row + (k == Up ? FlightRows - 1 : 1)) % FlightRows;
        } else if (ok || k == Left || k == Right) {
            auto v = mister::options.load();

            switch (row) {
                case MouseY:
                    v.invert_mouse ^= 1;
                    break;
                case PadY:
                    v.invert_pad ^= 1;
                    break;
                case KeyboardY:
                    v.invert_keyboard ^= 1;
                    break;
                case Sensitivity:
                    v.mouse = (v.mouse + (k == Left ? 3 : 1)) % 4;
                    break;
                default:
                    return;
            }

            flight_save_failed = !mister::save_options(v);
        }
    }

    void controls_input(Key k) {

        if (k == Up || k == Down) {
            constexpr int rows = reset_row + 1;
            row = (row + (k == Up ? rows - 1 : 1)) % rows;
        } else if (k == Enter) {
            listening = true;
            reserved = false;
        } else if (pause_page == PausePage::Controls && (k == Pause || k == Back)) {
            pause_page = PausePage::Menu;
            row = EditControls;
        } else if (k == Back) {
            go(Options);
            row = 3;
        }
    }

    void capture(bool pad, int code) {

        if (pad ? code == SDL_CONTROLLER_BUTTON_START : code == SDL_SCANCODE_ESCAPE || code == SDL_SCANCODE_TAB) {
            listening = false;
            return;
        }

        if (pause_page == PausePage::Menu || row == reset_row) {
            listening = false;

            if (pad ? code != SDL_CONTROLLER_BUTTON_A : code != SDL_SCANCODE_RETURN)
                return;

            if (pause_page == PausePage::Menu && row == ReturnToTitle) {
                return_to_title = true;
                running = false;
                return;
            }

            bindings = {};
        } else if (!bindings.assign(row, pad, code)) {
            reserved = true;
            return;
        }

        listening = false;
        save_failed = !bindings.save();
    }

    void input(Key k) {
        using mister::Action;
        if (k == Quit) {
            running = false;
            return;
        }

        if (k == Graphics || k == Fog || k == Stats || mister::selected >= 0) {
            static const Action mapping[] = {
                Action::None, Action::Up, Action::Down, Action::Left, Action::Right,
                Action::Right, Action::Back, Action::Menu, Action::Stats, Action::CycleFog, Action::Back
            };

            mister::handle(mapping[k]);
            return;
        }

        if (pause_page == PausePage::Menu) {
            pause_input(k);
            return;
        }

        if (screen == Settings || pause_page == PausePage::FlightSettings) {
            flight_settings_input(k);
            return;
        }

        if (screen == Bindings || pause_page == PausePage::Controls) {
            controls_input(k);
            return;
        }

        if (screen == Results) {
            if (k == Enter || k == Back || k == Pause) {
                if (k != Back) {
                    next_level = level;

                    if (result.outcome == MissionComplete && progress_saved)
                        next_level = campaign.resume();
                }

                return_to_title = true;
                running = false;
            }
            return;
        }

        if (k == Back) {
            constexpr Screen previous[] = {Title, Title, Select, Craft, Title, Options, Options, Options};
            if (screen == Title)
                running = false;
            else
                go(previous[screen]);
            return;
        }

        const int delta = (k == Left || k == Up) ? -1 : (k == Right || k == Down) ? 1 : 0;
        const bool ok = k == Enter || k == Pause;

        switch (screen) {
            case Title:
                row = (row + delta + 2) % 2;
                if (ok)
                    go(row == 0 ? Select : Options);
                break;
            case Select:
                if (delta) {
                    const int count = campaign.last() + 1;
                    level = (level + count + delta) % count;
                    refresh();
                }

                if (ok)
                    go(Craft);
                break;
            case Craft:
                if (delta) {
                    const unsigned mask = mission_crafts(level);

                    for (int i = 0; i < CraftCount; ++i) {
                        craft = (craft + CraftCount + delta) % CraftCount;

                        if (mask & (1u << craft))
                            break;
                    }

                    refresh();
                }

                if (ok)
                    go(Flight);
                break;
            case Flight:
                if (k == Pause) {
                    row = Resume;
                    pause_page = PausePage::Menu;
                }
                break;
            case Options:
                row = (row + delta + 5) % 5;
                if (ok) {
                    if (row == 0)
                        go(Pilots);
                    else if (row == 1)
                        go(Settings);
                    else if (row == 2)
                        mister::handle(Action::Menu);
                    else if (row == 3)
                        go(Bindings);
                    else
                        go(Title);
                }
                break;
            case Pilots:
                if (delta) {
                    pilot = (pilot + delta + 6) % 6;
                    refresh();
                }
                if (ok)
                    go(Options);
                break;
            case Settings:
            case Bindings:
            case Results:
                break;
        }
    }

    void paragraph(const std::string &s, float x, float y, float width, float scale, int lines) {
        size_t pos = 0;
        std::string line;

        while (pos < s.size() && lines > 0) {
            const auto end = s.find_first_of(" \n\r", pos);
            const auto word = s.substr(pos, end - pos);
            const auto combined = line.empty() ? word : line + " " + word;

            if (!line.empty() && font.width(combined) * scale > width) {
                font.line(line, x, y, scale, white, width);
                y += scale * 37;
                --lines;
                line.clear();
            }

            if (!word.empty())
                line += (line.empty() ? "" : " ") + word;
            if (end == std::string::npos)
                break;
            pos = end + 1;
        }

        if (lines > 0)
            font.line(line, x, y, scale, white, width);
    }

    void choice(int index, const std::string &s, int y) {
        const auto text = index == row ? ">  " + s + "  <" : s;
        font.line(text, 321, y + 2, .78f, 0x000000);
        font.line(text, 320, y, .78f, index == row ? gold : white);
    }

    void draw_results() {

        const char *heading = result.outcome == MissionComplete && level == StoryCount - 1 ? "CAMPAIGN COMPLETE" :
                              result.outcome == MissionComplete ? "MISSION COMPLETE" :
                              result.outcome == MissionGameOver ? "GAME OVER" : "MISSION FAILED";
        char elapsed[24];
        std::snprintf(elapsed, sizeof elapsed, "%u:%02u", result.seconds / 60, result.seconds % 60);

        font.line(heading, 320, 40, 1.05f, gold);
        font.line(a.strings[level], 320, 97, .63f, blue);
        shade(92, 141, 456, 218, 180);

        auto stat = [&](int line, const char *label, const std::string &value) {
            const int y = 154 + line * 33;
            font.line(label, 234, y, .58f, white, 265);
            font.line(value, 451, y, .62f, gold, 145);
        };

        stat(0, "MISSION TIME", elapsed);
        stat(1, "ENEMIES DESTROYED", std::to_string(result.kills));
        stat(2, "HITS / SHOTS", std::to_string(result.hits) + " / " + std::to_string(result.shots));
        stat(3, "ACCURACY", std::to_string(result.accuracy) + " PCT");
        stat(4, "FRIENDLIES SAVED", std::to_string(result.saved));
        stat(5, "BONUSES", std::to_string(result.bonus));

        if (!progress_saved)
            font.line("PROGRESS NOT SAVED", 320, 376, .70f, gold);
        else if (result.medal > 0 && result.medal < std::size(medal_names))
            font.line(std::string(medal_names[result.medal]) + " MEDAL", 320, 376, .76f, gold);
        else if (result.outcome == MissionComplete && level == StoryCount - 1)
            font.line("EARN BRONZE ON EVERY MISSION TO UNLOCK BONUS 1", 320, 376, .52f, gold);

        font.line("ENTER / A   MISSIONS       ESC / B   TITLE", 320, 434, .53f, blue);
    }

    void draw_pause() {

        font.line("PAUSED", 320, 49, 1.15f, gold);
        font.line(a.strings[level], 320, 105, .58f, blue);
        choice(Resume, "RESUME", 148);
        choice(EditControls, controls_title, 191);
        choice(EditGraphics, "GRAPHICS", 234);
        choice(EditFlight, flight_title, 277);
        choice(ReturnToTitle, "RETURN TO TITLE", 335);

        if (listening) {
            font.line("ABANDON MISSION?", 320, 389, .65f, gold);
            font.line("ENTER / A TO CONFIRM      ESC / B TO CANCEL", 320, 435, .47f, white);
        } else {
            font.line("ENTER / A TO SELECT", 320, 408, .49f, white);
            font.line("ESC / TAB / START TO RESUME", 320, 439, .49f, blue);
        }
    }

    void draw_controls() {

        constexpr int first = 108;
        constexpr int spacing = 26;
        constexpr int action = 122, keyboard = 320, pad = 518;
        font.line(paused() ? "PAUSED   /   CONTROLS" : controls_title, 320, 12, .87f, gold);
        shade(24, 53, 592, 288, 164);
        font.line("ACTION", action, 56, .5f, blue);
        font.line("KEYBOARD", keyboard, 56, .5f, blue);
        font.line("GAMEPAD", pad, 56, .5f, blue);
        font.line("STEER", action, 81, .54f, white);
        font.line("WASD / ARROWS", keyboard, 81, .51f, white, 182);
        font.line("L STICK / D-PAD", pad, 81, .51f, white, 182);
        shade(26, first + row * spacing - 2, 588, spacing - 1, 238);

        for (int i = 0; i < reset_row; ++i) {
            const int y = first + i * spacing;
            const unsigned color = row == i ? gold : white;
            const auto code = static_cast<SDL_Scancode>(bindings.keys[i]);
            std::string button = FlightBindings::button_name(bindings.buttons[i]);

            if (i == 0)
                button = button == "-" ? "R2" : button + " / R2";

            font.line(FlightBindings::actions[i].label, action, y, .56f, color, 170);
            font.line(SDL_GetScancodeName(code), keyboard, y, .56f, color, 182);
            font.line(button, pad, y, .56f, color, 182);
        }

        font.line("RESTORE DEFAULTS", 320, first + reset_row * spacing, .51f, row == reset_row ? gold : blue);

        const bool enabled = mister::options.load().mouse;
        font.line(enabled ? "MOUSE   /   MOVE TO STEER    LEFT FIRE    RIGHT SECONDARY" : "MOUSE OFF   /   ENABLE IN SETTINGS",
                  320, 348, .46f, white);
        font.line("GRAPHICS  F2 OR R3      PROFILE  F3      FOG  F4", 320, 371, .46f, white);

        if (listening) {
            const char *prompt = row == reset_row ? "RESTORE ALL BINDINGS?   ENTER OR A TO CONFIRM" :
                                 reserved ? "RESERVED   /   TRY ANOTHER KEY OR BUTTON" : "PRESS A KEY OR GAMEPAD BUTTON";
            font.line(prompt, 320, 422, .52f, gold);
            font.line(row == reset_row ? "ESC OR START TO CANCEL" : "USED INPUTS SWAP     ESC OR START TO CANCEL",
                      320, 448, .46f, blue);
        } else {
            font.line(paused() ? "ESC / B TO RETURN TO PAUSE MENU" : "PAUSE  ESC / TAB / START", 320, 394, .46f, white);
            font.line(save_failed ? "COULD NOT SAVE BINDINGS" : "UP / DOWN TO SELECT",
                      320, 422, .49f, save_failed ? gold : blue);
            font.line(paused() ? "ENTER OR A TO CHANGE" : "ENTER OR A TO CHANGE     ESC OR B TO GO BACK",
                      320, 448, .49f, gold);
        }
    }

    void draw(float dt) {
        const auto opt = mister::options.load();
        const int panel = mister_height * 4 / 3;
        glViewport((mister_width-panel)/2, 0, panel, mister_height);
        glDepthMask(GL_TRUE);
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        if (opt.msaa)
            glEnable(GL_MULTISAMPLE);
        else
            glDisable(GL_MULTISAMPLE);
        flat();

        if (screen == Flight && (!paused() || mister::selected >= 0))
            return;

        if (screen == Title) {
            image(title, 0, 0, 640, 480);
            title_draw(row,dt);
            return;
        }

        image(backdrop, 0, 0, 640, 480);
        shade(0, 0, 640, 480, 142);
        if (screen == Results) {
            draw_results();
            return;
        }

        if (pause_page == PausePage::Menu) {
            draw_pause();
            return;
        }
        if (screen == Bindings || pause_page == PausePage::Controls) {
            draw_controls();
            return;
        }
        if (screen == Select) {
            const bool story = level < StoryCount;
            const int index = story ? level + 1 : level - StoryCount + 1;
            std::string caption = (story ? "MISSION " : "BONUS ") + std::to_string(index) + (story ? " / 16" : " / 3");

            if (campaign.last())
                caption = "<   " + caption + "   >";

            font.line(caption, 320, 20, .9f, gold);
            image(preview, 128, 77, 384, 240);
            font.line(a.strings[level], 320, 322, .72f, gold, 600);
            paragraph(a.strings[33 + level], 320, 358, 554, .48f, 4);
            const char *status = campaign.medals[level] ? medal_names[campaign.medals[level]] :
                                 campaign.completed & (1u << level) ? "COMPLETE" : "NEW";
            const std::string label = campaign.writable ? status : "SAVE UNREADABLE";
            font.line(label + "       ENTER / A   SELECT       ESC / B   BACK", 320, 447, .48f, blue);
            return;
        } else if (screen == Craft) {
            if (mister::selected < 0)
                angle = std::fmod(angle + dt * 30, 360.f);
            ship->ship(angle, 0, false);
            flat();
            font.line(a.strings[56], 320, 22, .9f, gold);
            const bool multiple = mission_crafts(level) != (1u << craft);
            const auto &name = a.strings[24 + craft];
            font.line(multiple ? "<   " + name + "   >" : name, 320, 383, .82f, gold);
            font.line("ENTER / A   LAUNCH       ESC / B   BACK", 320, 434, .52f, blue);
            return;
        } else if (screen == Options) {
            font.line(a.strings[OptionsText], 320, 62, 1.15f, gold);
            choice(0, a.strings[BiographiesText], 164);
            choice(1, a.strings[SettingsText], 211);
            choice(2, "GRAPHICS", 258);
            choice(3, controls_title, 305);
            choice(4, a.strings[BackText], 352);
        } else if (screen == Settings || pause_page == PausePage::FlightSettings) {
            font.line(flight_title, 320, 47, 1.05f, gold);
            font.line("Y AXIS CHANGES APPLY ONLY IN FLIGHT", 320, 101, .48f, blue);
            choice(MouseY, opt.invert_mouse ? "INVERT MOUSE Y: ON" : "INVERT MOUSE Y: OFF", 148);
            choice(PadY, opt.invert_pad ? "INVERT GAMEPAD Y: ON" : "INVERT GAMEPAD Y: OFF", 193);
            choice(KeyboardY, opt.invert_keyboard ? "INVERT KEYBOARD Y: ON" : "INVERT KEYBOARD Y: OFF", 238);
            constexpr const char *mouse[] = {"MOUSE FLIGHT: OFF", "MOUSE FLIGHT: LOW", "MOUSE FLIGHT: NORMAL", "MOUSE FLIGHT: HIGH"};
            choice(Sensitivity, mouse[opt.mouse], 283);
            choice(FlightBack, a.strings[BackText], 342);
            font.line(flight_save_failed ? "COULD NOT SAVE SETTINGS" : "LEFT / RIGHT TO CHANGE     ESC / B TO GO BACK",
                      320, 431, .48f, flight_save_failed ? gold : blue);
            return;
        } else {
            constexpr int names[] = {92, 93, 95, 96, 91, 94};
            font.line(a.strings[BiographiesText], 320, 27, 1, gold);
            image(portrait, 224, 85, 192, 160);
            font.line("<   " + a.strings[names[pilot]] + "   >", 320, 254, .82f, gold);
            paragraph(a.strings[66 + pilot], 320, 306, 546, .47f, 7);
        }

        font.line("ENTER / SELECT       ESC / BACK", 320, 448, .45f, blue);
    }
};

Key keyboard(SDL_Keycode k) {
    switch (k) {
        case SDLK_UP: case SDLK_w: return Up;
        case SDLK_DOWN: case SDLK_s: return Down;
        case SDLK_LEFT: case SDLK_a: return Left;
        case SDLK_RIGHT: case SDLK_d: return Right;
        case SDLK_SPACE: case SDLK_RETURN: return Enter;
        case SDLK_TAB: return Pause;
        case SDLK_BACKSPACE: case SDLK_ESCAPE: return Back;
        case SDLK_F2: return Graphics;
        case SDLK_F3: return Stats;
        case SDLK_F4: return Fog;
        default: return None;
    }
}

Key button(int k) {
    switch (k) {
        case SDL_CONTROLLER_BUTTON_DPAD_UP: return Up;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return Down;
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return Left;
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return Right;
        case SDL_CONTROLLER_BUTTON_A: return Enter;
        case SDL_CONTROLLER_BUTTON_B: return Back;
        case SDL_CONTROLLER_BUTTON_START: return Pause;
        case SDL_CONTROLLER_BUTTON_RIGHTSTICK: return Graphics;
        default: return None;
    }
}

extern "C" void mix_audio(short *, int);
extern "C" void load_effects();
extern "C" unsigned sndFXStart(unsigned short, unsigned char, unsigned char);
extern "C" void sound_stats();
extern "C" void sndQuit();
static SDL_AudioDeviceID output;

extern "C" void lock_mix() {
    if (output)
        SDL_LockAudioDevice(output);
}

extern "C" void unlock_mix() {
    if (output)
        SDL_UnlockAudioDevice(output);
}

static void start_audio() {
    static int core;
    const char *setting = SDL_getenv("PND_AUDIO_CORE");
    core = setting && !strcmp(setting, "0") ? 0 : 1;

    SDL_AudioSpec spec{};
    spec.freq = 48000;
    spec.channels = 2;
    spec.format = AUDIO_S16SYS;
    spec.samples = 512;
    spec.callback = [](void *, Uint8 *data, int bytes) {
        static thread_local bool configured;
        if (!configured) {
            configured = true;
            cpu_set_t mask;
            CPU_ZERO(&mask);
            CPU_SET(core, &mask);
            if (sched_setaffinity(0, sizeof(mask), &mask))
                std::perror("audio thread affinity");
        }
        mix_audio(reinterpret_cast<short *>(data),bytes/4);
    };

    if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
        output = SDL_OpenAudioDevice(nullptr,0,&spec,nullptr,0);

    if (output) {
        printf("audio %s 48000 Hz stereo, 512 frames\n",SDL_GetCurrentAudioDriver());
        SDL_PauseAudioDevice(output,0);
    } else {
        printf("audio unavailable %s\n",SDL_GetError());
        sndQuit();
    }
}
extern "C" void register_asset(const char *, const uint8_t *, size_t);
static Game *active;
static SDL_GameController *pad;
static Uint64 last;
static bool testing, straight, test_cockpit;

extern "C" float frame_time() {
    const auto now = SDL_GetPerformanceCounter();
    const float dt = testing || benchmark || !last ? 1.f/30 : float(now-last)/SDL_GetPerformanceFrequency();
    last = now;
    return std::clamp(dt, .001f, .1f);
}

static void events(Game &game) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        const bool keyboard_press = e.type == SDL_KEYDOWN && !e.key.repeat;
        const bool button_press = e.type == SDL_CONTROLLERBUTTONDOWN && pad &&
                                  e.cbutton.which == SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad));
        const int code = button_press ? int(e.cbutton.button) : keyboard_press ? int(e.key.keysym.scancode) : -1;

        if (game.listening && (button_press || keyboard_press)) {
            game.capture(button_press, code);
            continue;
        }

        if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_r && mister::selected >= 0)
            mister::handle(mister::Action::Reset);
        if (e.type == SDL_KEYDOWN && !e.key.repeat && game.screen == Title &&
            mister::selected < 0 && !testing && (e.key.keysym.sym == SDLK_F6 || e.key.keysym.sym == SDLK_F7)) {
            benchmark = e.key.keysym.sym == SDLK_F7 ? BenchmarkTurn : BenchmarkStraight;
            game.level = game.craft = 0;
            game.screen = Flight;
            break;
        }

        Key key = None;
        if (game.screen == Flight && !game.paused() && mister::selected < 0 && !benchmark) {
            if (e.type == SDL_MOUSEBUTTONDOWN && mister::options.load().mouse) {
                if (e.button.button == SDL_BUTTON_LEFT)
                    game.pressed |= 1u << 13;
                if (e.button.button == SDL_BUTTON_RIGHT)
                    game.pressed |= 1u << 14;
            }
            if (keyboard_press || button_press) {
                const int index = game.bindings.find(button_press, code);
                if (index >= 0)
                    game.pressed |= FlightBindings::actions[index].bit;
            }
        }
        if (e.type == SDL_QUIT)
            game.running = false;
        if (keyboard_press)
            key = keyboard(e.key.keysym.sym);
        if (button_press)
            key = button(e.cbutton.button);
        if (e.type == SDL_CONTROLLERDEVICEADDED && !pad)
            pad = SDL_GameControllerOpen(e.cdevice.which);
        if (e.type == SDL_CONTROLLERDEVICEREMOVED && pad && !SDL_GameControllerGetAttached(pad)) {
            SDL_GameControllerClose(pad);
            pad = nullptr;
        }

        if (game.screen != Flight && game.screen != Results && key != None)
            sndFXStart(key == Enter ? 24 : 23, 80, 64);
        if (game.screen != Flight || game.paused() || mister::selected >= 0 || key == Graphics || key == Stats || key == Fog)
            game.input(key);
        else if (key == Pause || (keyboard_press && e.key.keysym.sym == SDLK_ESCAPE))
            game.input(Pause);
    }
}

static void capture_flight_mouse(bool enabled) {

    const SDL_bool relative = enabled ? SDL_TRUE : SDL_FALSE;

    if (SDL_GetRelativeMouseMode() != relative && SDL_SetRelativeMouseMode(relative) != 0)
        fprintf(stderr, "Mouse capture failed: %s\n", SDL_GetError());

    SDL_GetRelativeMouseState(nullptr, nullptr);
}

extern "C" unsigned long long controls(float *turn, float *pitch, float dt) {
    Game &game = *active;
    events(game);
    const bool pause = game.paused() || mister::selected >= 0;
    if (pause && output)
        SDL_PauseAudioDevice(output,1);
    while (game.running && (game.paused() || mister::selected >= 0)) {
        game.draw(0);
        S30Display_EndFrame();
        events(game);
        last = 0;
        profile_begin();
    }

    if (pause && output)
        SDL_PauseAudioDevice(output,0);
    if (pause) {
        game.mouse = {};
        game.pressed = 0;
        if (!testing && !benchmark && game.running)
            capture_flight_mouse(mister::options.load().mouse != 0);
    }
    if (!game.running)
        return 1ull<<63;

    if (testing) {
        short buffer[3200];
        mix_audio(buffer,1600);
    }

    unsigned long long bits = game.pressed;
    game.pressed = 0;

    if (testing || benchmark) {
        static int frames;
        *turn = *pitch = 0;

        if (straight || benchmark == BenchmarkStraight)
            return 0;

        *turn = ++frames > 140 ? .4f : 0;
        if (test_cockpit && frames == 120)
            bits |= 1ull << 33;
        return bits | (1u << 13);
    }

    auto keys = SDL_GetKeyboardState(nullptr);
    auto held = [&](SDL_GameControllerButton b) { return pad && SDL_GameControllerGetButton(pad, b); };
    auto axis = [&](SDL_GameControllerAxis a) {
        float v = pad ? SDL_GameControllerGetAxis(pad, a) / 32768.f : 0;
        return std::abs(v) > .16f ? v : 0.f;
    };

    float steer = (keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D] || held(SDL_CONTROLLER_BUTTON_DPAD_RIGHT))
                - (keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_A] || held(SDL_CONTROLLER_BUTTON_DPAD_LEFT));
    const int keyboard_y = (keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_W])
                         - (keys[SDL_SCANCODE_DOWN] || keys[SDL_SCANCODE_S]);
    const int dpad_y = held(SDL_CONTROLLER_BUTTON_DPAD_UP) - held(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
    const auto opt = mister::options.load();

    if (opt.mouse) {
        int dx, dy;
        const auto buttons = SDL_GetRelativeMouseState(&dx, &dy);
        game.mouse.update(dx, dy, dt, opt.mouse);
        steer += game.mouse.turn;
        if (buttons & SDL_BUTTON_LMASK)
            bits |= 1u << 13;
        if (buttons & SDL_BUTTON_RMASK)
            bits |= 1u << 14;
    }
    *turn = std::clamp(steer + axis(SDL_CONTROLLER_AXIS_LEFTX), -1.f, 1.f);
    *pitch = opt.flight_pitch(opt.mouse ? game.mouse.pitch : 0.f, -axis(SDL_CONTROLLER_AXIS_LEFTY), dpad_y, keyboard_y);
    if (axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > .3f)
        bits |= 1u<<13;

    unsigned long long held_actions = 0;

    for (int i = 0; i < FlightBindings::count; ++i) {
        const auto &action = FlightBindings::actions[i];
        const int button = game.bindings.buttons[i];

        if (!action.tap && (keys[game.bindings.keys[i]] ||
            (button != FlightBindings::unbound && held(static_cast<SDL_GameControllerButton>(button)))))
            held_actions |= action.bit;
    }

    // Buttons held through the pause menu must be released before firing.
    game.wait_release = pause ? held_actions : game.wait_release & held_actions & ~bits;

    return bits | (held_actions & ~game.wait_release);
}

bool run(bool offline, const char *script, int &next_level) {
    Game game;
    active = &game;
    testing = offline;
    if (offline && script && *script == '@') {
        test_cockpit = true;
        script++;
    }
    if (offline && script && *script=='!') {
        script++;
        straight = true;
        auto opt=mister::options.load();
        opt.distance=4;
        opt.fog=2;
        mister::options.store(opt);
    }
    for (auto &[name, data] : game.a.files)
        register_asset(name.c_str()+name.find('/')+1, data.p, data.size);
    title_start();
    if (!game.campaign.load())
        puts("Campaign save unreadable, preserving the original file");
    campaign_apply(&game.campaign);
    game.level = game.campaign.resume();

    if (!offline && !strncmp(script, "--select=", 9)) {
        game.level = std::clamp(atoi(script + 9), 0, game.campaign.last());
        game.go(Select);
    }

    load_effects();
    if (!offline)
        start_audio();

    while (game.running) {
        events(game);
        if (offline && script && *script) {
            const char c = *script++;
            game.input(c == '+' ? Enter : keyboard(c));
        }

        if (game.screen == Flight) {

            game.ship.reset();
            if (!offline && !benchmark)
                capture_flight_mouse(mister::options.load().mouse != 0);
            last = 0;
            game.result = mission_start(game.level, game.craft, &game.campaign);
            if (!offline && !benchmark)
                capture_flight_mouse(false);

            if (!game.running || benchmark || !game.result.outcome)
                break;

            if (output)
                SDL_PauseAudioDevice(output, 1);

            if (game.result.outcome == MissionComplete) {
                game.progress_saved = game.campaign.store();
                printf("campaign saved=%d completed=%05x next=%d\n", game.progress_saved,
                       game.campaign.completed, game.campaign.resume());
            }

            game.go(Results);
            last = 0;
        }

        game.draw(frame_time());
        S30Display_EndFrame();
    }

    if (output) {
        SDL_CloseAudioDevice(output);
        output = 0;
    }
    sound_stats();
    sndQuit();
    if (pad)
        SDL_GameControllerClose(pad);

    next_level = game.next_level;
    return game.return_to_title;
}

}

int main(int argc, char **argv) {
    const char *program = argv[0];
    setvbuf(stdout, nullptr, _IOLBF, 0);
    const bool offline = getenv("RS64_CAPTURE") != nullptr;
    mister::load_options();
    if (argc >= 3 && !strcmp(argv[1], "--resolution")) {
        auto opt = mister::options.load();
        for (auto mode : mister::modes)
            if (!strcmp(argv[2], mode.label))
                opt.set_mode(mode);
        argc -= 2;
        argv += 2;
        mister::options.store(opt);
    }
    auto mode = mister::options.load().mode();
    mister_width = mode.width;
    mister_height = mode.height;

    if (!offline) {
        if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) < 0)
            return 1;
        mister_window = SDL_CreateWindow("Rogue Squadron 3D", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                                         mister_width, mister_height, SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN);
        if (!mister_window) {
            puts(SDL_GetError());
            return 1;
        }
    } else {
        SDL_Init(SDL_INIT_EVENTS | SDL_INIT_TIMER);
    }

    mister_open();
    int status = 0;
    int next_level = -1;
    bool return_to_title = false;

    try {
        return_to_title = gog::run(offline, argc > 1 ? argv[1] : "", next_level);
    } catch (const std::exception &error) {
        puts(error.what());
        status = 1;
    }

    mister_close();
    if (mister_window)
        SDL_DestroyWindow(mister_window);
    SDL_Quit();

    // Mission startup destroys the frontend pools and replaces global engine state.
    if (return_to_title && !offline) {
        const auto select = "--select=" + std::to_string(next_level);
        execl("/proc/self/exe", program, "--resolution", mister::options.load().mode().label,
              next_level < 0 ? nullptr : select.c_str(), (char *)nullptr);
        std::perror("Could not restart the title screen");
        return 1;
    }

    return status;
}

extern "C" float video_options(int *filter, int *bloom, int *cool_lasers, int *sharp_reticle) {
    auto o = mister::options.load();
    *bloom = o.bloom;
    *cool_lasers = o.cool_lasers;
    *sharp_reticle = o.sharp_reticle;
    *filter = o.filter ? 3 : o.mipmaps;
    if (o.msaa)
        glEnable(GL_MULTISAMPLE);
    else
        glDisable(GL_MULTISAMPLE);
    return mister::fog_start[o.fog];
}

extern "C" float terrain_distance() {
    return mister::distances[mister::options.load().distance];
}
