#include "gog_scene.h"
#include "video.h"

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
constexpr const char *models[] = {"xwing"};
constexpr int craft_names[] = {24};
enum Screen { Title, Select, Craft, Flight, Options, Pilots, Settings };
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
    float angle = 0;
    bool paused = false, running = true;

    bool invert = false;
    Game() {
        title.jpeg(a["backdrop/title"]);
        backdrop.jpeg(a["backdrop/back1"]);

        printf("GOG archive ready, %zu files, %s / %s\n", a.files.size(),
               a.strings[StartText].c_str(), a.strings[OptionsText].c_str());
    }

    void load_craft() {
        ship = std::make_unique<Model>(a, std::string("pl_crafts/") + models[craft]);

        angle = 140;
    }

    void refresh() {
        if (screen == Select)
            preview.jpeg(a["backdrop/level" + std::to_string(level)]);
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

        if (k == Back) {
            constexpr Screen previous[] = {Title, Title, Select, Craft, Title, Options, Options};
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
                if (ok)
                    go(Craft);
                break;
            case Craft:
                if (ok)
                    go(Flight);
                break;
            case Flight:
                if (ok)
                    paused = !paused;
                break;
            case Options:
                row = (row + delta + 4) % 4;
                if (ok) {
                    if (row == 0)
                        go(Pilots);
                    else if (row == 1)
                        go(Settings);
                    else if (row == 2)
                        mister::handle(Action::Menu);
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
                row = (row + delta + 2) % 2;
                if (ok && row == 0)
                    invert = !invert;
                else if (ok)
                    go(Options);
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

        if (screen == Flight)
            return;

        if (screen == Title) {
            image(title, 0, 0, 640, 480);
            title_draw(row,dt);
            return;
        }

        image(backdrop, 0, 0, 640, 480);
        shade(0, 0, 640, 480, 142);
        if (screen == Select) {
            font.line(a.strings[57], 320, 23, .95f, gold);
            image(preview, 128, 77, 384, 240);
            font.line(a.strings[level], 320, 325, .72f, gold);
            paragraph(a.strings[33 + level], 320, 365, 554, .48f, 4);
        } else if (screen == Craft) {
            if (mister::selected < 0)
                angle = std::fmod(angle + dt * 30, 360.f);
            ship->ship(angle, 0, false);
            flat();
            font.line(a.strings[56], 320, 22, .9f, gold);
            font.line(a.strings[craft_names[craft]], 320, 383, .82f, gold);
        } else if (screen == Options) {
            font.line(a.strings[OptionsText], 320, 62, 1.15f, gold);
            choice(0, a.strings[BiographiesText], 164);
            choice(1, a.strings[SettingsText], 211);
            choice(2, "GRAPHICS", 258);
            choice(3, a.strings[BackText], 305);
        } else if (screen == Settings) {
            font.line(a.strings[SettingsText], 320, 62, 1.05f, gold);
            choice(0, invert ? "INVERT PITCH: ON" : "INVERT PITCH: OFF", 148);
            choice(1, a.strings[BackText], 220);
        } else {
            constexpr int names[] = {92, 93, 95, 96, 91, 94};
            font.line(a.strings[BiographiesText], 320, 27, 1, gold);
            image(portrait, 224, 85, 192, 160);
            font.line("<   " + a.strings[names[pilot]] + "   >", 320, 254, .82f, gold);
            paragraph(a.strings[66 + pilot], 320, 306, 546, .47f, 7);
        }

        font.line(screen == Craft ? "ENTER / START MISSION       ESC / BACK" : "ENTER / SELECT       ESC / BACK",
                  320, 448, .45f, blue);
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

extern "C" void mission_start();
extern "C" void mix_audio(short *, int);
extern "C" void load_effects();
extern "C" unsigned sndFXStart(unsigned short, unsigned char, unsigned char);
extern "C" void sound_stats();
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
    SDL_AudioSpec spec{};
    spec.freq = 48000;
    spec.channels = 2;
    spec.format = AUDIO_S16SYS;
    spec.samples = 512;
    spec.callback = [](void *, Uint8 *data, int bytes) {
        mix_audio(reinterpret_cast<short *>(data),bytes/4);
    };

    if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
        output = SDL_OpenAudioDevice(nullptr,0,&spec,nullptr,0);

    if (output) {
        printf("audio %s 48000 Hz stereo, 512 frames\n",SDL_GetCurrentAudioDriver());
        SDL_PauseAudioDevice(output,0);
    } else {
        printf("audio unavailable %s\n",SDL_GetError());
    }
}
extern "C" void register_asset(const char *, const uint8_t *, size_t);
static Game *active;
static SDL_GameController *pad;
static Uint64 last;
static bool testing, straight;

extern "C" float frame_time() {
    const auto now = SDL_GetPerformanceCounter();
    const float dt = testing || benchmark || !last ? 1.f/30 : float(now-last)/SDL_GetPerformanceFrequency();
    last = now;
    return std::clamp(dt, .001f, .1f);
}

static void events(Game &game) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_r && mister::selected >= 0)
            mister::handle(mister::Action::Reset);
        if (e.type == SDL_KEYDOWN && !e.key.repeat && game.screen == Title &&
            mister::selected < 0 && !testing && (e.key.keysym.sym == SDLK_F6 || e.key.keysym.sym == SDLK_F7)) {
            benchmark = e.key.keysym.sym == SDLK_F7 ? BenchmarkTurn : BenchmarkStraight;
            game.screen = Flight;
            break;
        }

        Key key = None;
        if (e.type == SDL_QUIT)
            game.running = false;
        if (e.type == SDL_KEYDOWN && !e.key.repeat)
            key = keyboard(e.key.keysym.sym);
        if (e.type == SDL_CONTROLLERBUTTONDOWN)
            key = button(e.cbutton.button);
        if (e.type == SDL_CONTROLLERDEVICEADDED && !pad)
            pad = SDL_GameControllerOpen(e.cdevice.which);
        if (e.type == SDL_CONTROLLERDEVICEREMOVED && pad && !SDL_GameControllerGetAttached(pad)) {
            SDL_GameControllerClose(pad);
            pad = nullptr;
        }

        if (game.screen != Flight && key != None)
            sndFXStart(key == Enter ? 24 : 23, 80, 64);
        if (game.screen != Flight || mister::selected >= 0 || key == Graphics || key == Stats || key == Fog)
            game.input(key);
        else if (key == Pause)
            game.paused = !game.paused;
        else if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE)
            game.running = false;
    }
}

extern "C" unsigned controls(float *turn, float *pitch) {
    Game &game = *active;
    events(game);
    const bool pause = game.paused || mister::selected >= 0;
    if (pause && output)
        SDL_PauseAudioDevice(output,1);
    while (game.running && (game.paused || mister::selected >= 0)) {
        game.draw(0);
        flat();
        game.font.line("PAUSED   /   TAB TO RESUME", 320, 420, .55f, white);
        S30Display_EndFrame();
        events(game);
        last = 0;
        profile_begin();
    }

    if (pause && output)
        SDL_PauseAudioDevice(output,0);
    if (!game.running)
        return 1u<<31;

    if (testing) {
        short buffer[3200];
        mix_audio(buffer,1600);
    }

    if (testing || benchmark) {
        static int frames;
        *turn = *pitch = 0;

        if (straight || benchmark == BenchmarkStraight)
            return 0;

        *turn = ++frames > 140 ? .4f : 0;
        return 1u<<13;
    }

    auto keys = SDL_GetKeyboardState(nullptr);
    auto held = [&](SDL_GameControllerButton b) { return pad && SDL_GameControllerGetButton(pad, b); };
    auto axis = [&](SDL_GameControllerAxis a) {
        float v = pad ? SDL_GameControllerGetAxis(pad, a) / 32768.f : 0;
        return std::abs(v) > .16f ? v : 0.f;
    };

    float steer = (keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D] || held(SDL_CONTROLLER_BUTTON_DPAD_RIGHT))
                - (keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_A] || held(SDL_CONTROLLER_BUTTON_DPAD_LEFT));
    float climb = (keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_W] || held(SDL_CONTROLLER_BUTTON_DPAD_UP))
                - (keys[SDL_SCANCODE_DOWN] || keys[SDL_SCANCODE_S] || held(SDL_CONTROLLER_BUTTON_DPAD_DOWN));

    *turn = std::clamp(steer + axis(SDL_CONTROLLER_AXIS_LEFTX), -1.f, 1.f);
    *pitch = std::clamp(climb - axis(SDL_CONTROLLER_AXIS_LEFTY), -1.f, 1.f) * (game.invert ? -1 : 1);
    unsigned bits = 0;
    if (keys[SDL_SCANCODE_SPACE] || held(SDL_CONTROLLER_BUTTON_A) || axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > .3f)
        bits |= 1u<<13;
    if (keys[SDL_SCANCODE_X] || held(SDL_CONTROLLER_BUTTON_B))
        bits |= 1u<<14;
    if (keys[SDL_SCANCODE_LSHIFT] || held(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER))
        bits |= 1u<<12;
    if (keys[SDL_SCANCODE_LCTRL] || held(SDL_CONTROLLER_BUTTON_LEFTSHOULDER))
        bits |= 1u<<9;
    if (keys[SDL_SCANCODE_R] || held(SDL_CONTROLLER_BUTTON_X))
        bits |= 1u<<16;
    if (keys[SDL_SCANCODE_F] || held(SDL_CONTROLLER_BUTTON_Y))
        bits |= 1u<<17;
    if (keys[SDL_SCANCODE_C])
        bits |= 1u<<1;
    return bits;
}

void run(bool offline, const char *script) {
    Game game;
    active = &game;
    testing = offline;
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
            last = 0;
            mission_start();
            break;
        }

        game.draw(frame_time());
        S30Display_EndFrame();
    }

    if (output) {
        SDL_CloseAudioDevice(output);
        output = 0;
    }
    sound_stats();
    if (pad)
        SDL_GameControllerClose(pad);
}

}

int main(int argc, char **argv) {
    setvbuf(stdout, nullptr, _IOLBF, 0);
    const bool offline = getenv("RS64_CAPTURE") != nullptr;
    mister::load_options();
    if (argc >= 3 && !strcmp(argv[1], "--resolution")) {
        auto opt = mister::options.load();
        for (unsigned a = 0; a < mister::aspect_count; ++a) {
            for (unsigned i = 0; i < mister::mode_count; ++i) {
                if (!strcmp(argv[2], mister::modes[a][i].label)) {
                    opt.aspect = a;
                    opt.resolution = i;
                }
            }
        }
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

    try {
        gog::run(offline, argc > 1 ? argv[1] : "");
    } catch (const std::exception &error) {
        puts(error.what());
        status = 1;
    }

    mister_close();
    if (mister_window)
        SDL_DestroyWindow(mister_window);
    SDL_Quit();
    return status;
}

extern "C" float video_options(int *filter) {
    auto o = mister::options.load();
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
