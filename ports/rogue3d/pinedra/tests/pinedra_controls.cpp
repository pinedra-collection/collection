#include "../flight_mouse.h"
#include "../flight_bindings.h"
#include "../options.h"
#include "../campaign.h"
#include <cassert>
#include <cstdio>

static void check_mouse(int hz)
{
    FlightMouse mouse;
    for (int i = 0; i < hz; ++i)
        mouse.update(360 / hz, -240 / hz, 1.f / hz, 2);
    assert(std::abs(mouse.turn - .45f) < .001f);
    assert(std::abs(mouse.pitch - .30f) < .001f);

    for (int i = 0; i < hz / 2; ++i)
        mouse.update(0, 0, 1.f / hz, 2);
    assert(mouse.turn == 0 && mouse.pitch == 0);

    mouse.update(-1000, 1000, 1.f / hz, 3);
    assert(mouse.turn == -1 && mouse.pitch == -1);
    mouse.update(120, -120, 1.f / hz, 0);
    assert(mouse.turn == 0 && mouse.pitch == 0);
}

static void check_pitch() {

    using namespace mister;
    for (unsigned mask = 0; mask < 8; ++mask) {
        Options v;
        v.invert_mouse = (mask & 1) != 0;
        v.invert_pad = (mask & 2) != 0;
        v.invert_keyboard = (mask & 4) != 0;
        const int mouse = v.invert_mouse ? -1 : 1;
        const int pad = v.invert_pad ? -1 : 1;
        const int keyboard = v.invert_keyboard ? -1 : 1;
        assert(v.flight_pitch(.25f, 0, 0, 0) == mouse * .25f);
        assert(v.flight_pitch(0, -.5f, 0, 0) == pad * -.5f);
        assert(v.flight_pitch(0, 0, 1, 0) == pad);
        assert(v.flight_pitch(0, 0, 0, -1) == -keyboard);
        assert(v.flight_pitch(.25f, -.5f, 0, 0) == mouse * .25f - pad * .5f);
        assert(v.flight_pitch(0, 0, 1, 1) == std::clamp(pad + keyboard, -1, 1));
        assert(v.flight_pitch(1, 1, 0, 0) == std::clamp(mouse + pad, -1, 1));
        assert(save_options(v));
        options.store({});
        load_options();
        const auto saved = options.load();
        assert(saved.invert_mouse == v.invert_mouse && saved.invert_pad == v.invert_pad &&
               saved.invert_keyboard == v.invert_keyboard);
    }

    selected = Distance;
    handle(Action::Reset);
    const auto reset = options.load();
    assert(reset.invert_mouse && reset.invert_pad && reset.invert_keyboard);
    selected = -1;
}

static void check_bindings() {

    using gog::FlightBindings;
    FlightBindings bindings;
    const FlightBindings defaults;
    assert(bindings.find(false, SDL_SCANCODE_X) == 1);
    assert(bindings.find(true, SDL_CONTROLLER_BUTTON_B) == 1);
    assert(!bindings.assign(1, false, SDL_SCANCODE_TAB));
    assert(!bindings.assign(1, false, SDL_SCANCODE_W));
    assert(!bindings.assign(1, true, SDL_CONTROLLER_BUTTON_RIGHTSTICK));
    assert(!bindings.assign(1, true, SDL_CONTROLLER_BUTTON_START));
    assert(!bindings.assign(1, true, SDL_CONTROLLER_BUTTON_DPAD_UP));
    assert(bindings.assign(0, false, SDL_SCANCODE_X));
    assert(bindings.keys[1] == SDL_SCANCODE_SPACE);
    assert(bindings.assign(1, false, SDL_SCANCODE_T));
    assert(bindings.assign(1, true, SDL_CONTROLLER_BUTTON_A));
    assert(bindings.buttons[0] == SDL_CONTROLLER_BUTTON_B);
    assert(bindings.assign(7, true, SDL_CONTROLLER_BUTTON_LEFTSTICK));
    assert(bindings.save());

    FlightBindings loaded;
    assert(loaded.load());
    assert(loaded.keys == bindings.keys && loaded.buttons == bindings.buttons);

    bindings.keys[1] = bindings.keys[0];
    assert(bindings.save());
    assert(!loaded.load() && loaded.keys[1] == SDL_SCANCODE_T);
    bindings.keys[0] = 9000;
    assert(bindings.save());
    assert(!loaded.load());
    assert(defaults.save());
    assert(loaded.load() && loaded.keys == defaults.keys && loaded.buttons == defaults.buttons);
}

static void check_campaign()
{
    Campaign save;
    assert(save.last() == 0 && save.resume() == 0);

    for (int i = 0; i < StoryCount; ++i) {
        assert(save.resume() == i);
        save.completed |= 1u << i;
        assert(save.valid());
    }

    assert(save.last() == StoryCount - 1);

    for (int tier = 1; tier <= 3; ++tier) {
        std::fill_n(save.medals, StoryCount - 1, tier);
        assert(save.last() == StoryCount - 2 + tier);
        save.medals[StoryCount - 1] = tier;
        assert(save.last() == StoryCount - 1 + tier);
        assert(save.resume() == save.last());
        save.completed |= 1u << save.last();
    }

    save.upgrades = CraftUpgrades;
    assert(save.store());
    Campaign loaded;
    assert(loaded.load() && loaded.resume() == MissionCount - 1);
    assert(loaded.upgrades == save.upgrades && loaded.completed == save.completed);
    loaded.medals[0] = 4;
    assert(!loaded.store());
    FILE *broken = fopen(Campaign::path, "w");
    assert(broken);
    fputs("RS3D 1 00001", broken);
    fclose(broken);
    assert(!save.load() && !save.store());
    assert(!std::remove(Campaign::path));
}

int main()
{
    using namespace mister;
    check_campaign();
    check_bindings();
    check_pitch();
    check_mouse(30);
    check_mouse(60);
    check_mouse(120);

    FILE *old = fopen("mister-video.cfg", "w");
    assert(old);
    fputs("distance=4\nfog=2\nfilter=0\nprofile=0\nresolution=2\nmipmaps=2\nmsaa=1\naspect=1\n", old);
    fclose(old);
    load_options();
    assert(options.load().mode().width == 1280 && options.load().mouse == 2);
    auto legacy = options.load();
    assert(legacy.bloom == 1);
    assert(legacy.cool_lasers);
    assert(legacy.sharp_reticle);
    selected = Bloom;
    handle(Action::Right);
    options.store({});
    load_options();
    assert(options.load().bloom == 2);
    handle(Action::Down);
    assert(selected == Lasers);
    handle(Action::Left);
    options.store({});
    load_options();
    assert(!options.load().cool_lasers && options.load().bloom == 2);
    handle(Action::Down);
    assert(selected == Reticle);
    handle(Action::Left);
    options.store({});
    load_options();
    assert(!options.load().sharp_reticle && !options.load().cool_lasers);
    handle(Action::Up);
    handle(Action::Right);
    assert(options.load().cool_lasers && options.load().bloom == 2);
    handle(Action::Up);
    assert(selected == Bloom);
    handle(Action::Right);
    assert(options.load().bloom == 0);
    handle(Action::Down);
    handle(Action::Left);
    handle(Action::Reset);
    assert(options.load().cool_lasers);
    assert(options.load().sharp_reticle);
    assert(!legacy.invert_mouse && !legacy.invert_pad && !legacy.invert_keyboard);
    legacy.mouse = 3;
    assert(save_options(legacy));
    selected = Aspect;
    handle(Action::Left);
    assert(options.load().mode().width == 960 && options.load().mode().height == 720);

    selected = Resolution;
    for (unsigned i = 0; i < mode_count; ++i) {
        const auto expected = modes[(i + 3) % mode_count];
        options.store({});
        load_options();
        const auto actual = options.load();
        assert(actual.mode().width == expected.width && actual.mode().height == expected.height);
        assert(actual.mouse == 3 && actual.distance == 4 && actual.msaa == 1);
        handle(Action::Right);
    }
    assert(options.load().mode().width == 960);
    handle(Action::Left);
    assert(options.load().mode().width == 800);
}
