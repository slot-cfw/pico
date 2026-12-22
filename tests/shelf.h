#pragma once

#include "check.h"
#include "carousel.h"

static game_t games[8];
static library_t library;
static carousel_t carousel;

static inline void set_library(int nds, int gba, int gbc, int gb)
{
    static const char *paths[] = {
        "fat:/Games/x/0", "fat:/Games/x/1", "fat:/Games/x/2", "fat:/Games/x/3",
        "fat:/Games/x/4", "fat:/Games/x/5", "fat:/Games/x/6", "fat:/Games/x/7",
    };
    int sizes[] = { nds, gba, gbc, gb };
    memset(&library, 0, sizeof(library));
    library.games = games;
    for (int system = 0; system < SYSTEM_COUNT; system++)
    {
        library.first[system] = library.count;
        library.size[system] = sizes[system];
        for (int i = 0; i < sizes[system]; i++, library.count++)
            games[library.count] = (game_t){ system, paths[library.count], paths[library.count] + 13, "Title" };
    }
    carousel_init(&carousel, &library, NULL);
}
