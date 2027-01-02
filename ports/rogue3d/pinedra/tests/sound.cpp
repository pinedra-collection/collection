#include "../gog_assets.h"

extern "C" void register_asset(const char *, const uint8_t *, size_t);
extern "C" int check_sound();

int main()
{
    gog::Archive game;
    for (auto &[name, data] : game.files)
        register_asset(name.c_str() + name.find('/') + 1, data.p, data.size);
    return check_sound();
}
