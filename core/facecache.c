#include "facecache.h"

#include <stdlib.h>
#include <string.h>

static held_face_t *find(face_cache_t *cache, const game_t *game)
{
    for (int i = 0; i < HELD_FACES; i++)
        if (cache->held[i].game == game)
            return &cache->held[i];
    return NULL;
}

const face_t *face_cache_get(void *context, const game_t *game)
{
    face_cache_t *cache = context;
    held_face_t *held = find(cache, game);
    if (!held || !held->face.memory)
        return &cache->plain[game->system];
    held->used = ++cache->clock;
    return &held->face;
}

const art_t *face_cache_art(void *context, const game_t *game)
{
    face_cache_t *cache = context;
    return cache->art_game == game && cache->art_found ? &cache->art : NULL;
}

static void load(face_cache_t *cache, const game_t *game)
{
    held_face_t *slot = cache->held;
    for (int i = 1; i < HELD_FACES; i++)
        if (cache->held[i].used < slot->used)
            slot = &cache->held[i];
    face_free(&slot->face);
    slot->game = game;
    slot->used = ++cache->clock;
    if (face_load(cache->root, game, &slot->face))
        return;
    banner_t *banner = game->system == SYSTEM_NDS ? malloc(sizeof(*banner)) : NULL;
    if (banner)
        banner_read(game->path, banner);
    face_plain(&cache->plain[game->system], cache->fonts, game, banner, &slot->face);
    free(banner);
}

bool face_cache_load_next(face_cache_t *cache, const carousel_t *carousel)
{
    static const int order[] = { 0, 1, -1, 2, -2 };
    const game_t *missing = NULL;
    for (size_t i = 0; i < sizeof(order) / sizeof(order[0]); i++)
    {
        const game_t *game = carousel_game(carousel, order[i]);
        held_face_t *held = game ? find(cache, game) : NULL;
        if (held)
            held->used = ++cache->clock;
        else if (game && !missing)
            missing = game;
    }
    if (missing)
        load(cache, missing);
    return missing != NULL;
}

bool art_cache_load(face_cache_t *cache, const carousel_t *carousel)
{
    const game_t *game = carousel_game(carousel, 0);
    if (!game || carousel->slide != 0 || cache->art_game == game)
        return false;
    art_free(&cache->art);
    cache->art_game = game;
    cache->art_found = art_load(cache->root, game, &cache->art);
    return true;
}

void face_cache_clear(face_cache_t *cache)
{
    for (int i = 0; i < HELD_FACES; i++)
        face_free(&cache->held[i].face);
    memset(cache->held, 0, sizeof(cache->held));
    art_free(&cache->art);
    cache->art_game = NULL;
    cache->art_found = false;
}
