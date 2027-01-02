#pragma once

#include "video.h"
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <unistd.h>

struct Campaign : CampaignData {
    static constexpr char path[] = "campaign.sav";
    static constexpr char temp[] = "campaign.sav.tmp";
    bool writable = true;

    Campaign() : CampaignData{} {}

    int last() const {

        unsigned tier = 3;

        for (int i = 0; i < StoryCount; ++i) {
            if (!(completed & (1u << i)))
                return i;

            tier = std::min<unsigned>(tier, medals[i]);
        }

        return StoryCount - 1 + tier;
    }

    int resume() const {

        const int end = last();

        for (int i = 0; i < end; ++i)
            if (!(completed & (1u << i)))
                return i;

        return end;
    }

    bool valid() const {

        if ((upgrades & ~CraftUpgrades) || completed >> (last() + 1))
            return false;

        for (int i = 0; i < MissionCount; ++i)
            if (medals[i] > 3 || (medals[i] && !(completed & (1u << i))))
                return false;

        return true;
    }

    bool load() {

        FILE *f = std::fopen(path, "r");

        if (!f)
            return writable = errno == ENOENT;

        Campaign data;
        char awards[MissionCount + 1]{}, extra;
        const int fields = std::fscanf(f, "RS3D 1 %5x %5x %19[0-3] %c", &data.completed, &data.upgrades, awards, &extra);
        const bool ok = fields == 3 && std::strlen(awards) == MissionCount && !std::ferror(f);
        std::fclose(f);

        if (!ok)
            return writable = false;

        for (int i = 0; i < MissionCount; ++i)
            data.medals[i] = awards[i] - '0';

        if (!data.valid())
            return writable = false;

        *this = data;
        return true;
    }

    bool store() const {

        if (!writable || !valid())
            return false;

        FILE *f = std::fopen(temp, "w");

        if (!f)
            return false;

        char awards[MissionCount + 1]{};

        for (int i = 0; i < MissionCount; ++i)
            awards[i] = '0' + medals[i];

        bool ok = std::fprintf(f, "RS3D 1 %05x %05x %s\n", completed, upgrades, awards) > 0 &&
                  !std::fflush(f) && !fsync(fileno(f));

        if (std::fclose(f) || !ok || std::rename(temp, path)) {
            std::remove(temp);
            return false;
        }

        return true;
    }
};
