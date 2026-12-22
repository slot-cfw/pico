#include "facecache.h"

#include <stdlib.h>
#include <string.h>

static held_face_t *find(face_cache_t *cache, const game_t *game, face_size_t size)
{
    int start = size == FACE_SMALL ? 0 : HELD_SMALL;
    int end = size == FACE_SMALL ? HELD_SMALL : HELD_SMALL + HELD_LARGE;
    for (int i = start; i < end; i++)
    {
        if (cache->held[i].game == game)
        {
            cache->held[i].used = ++cache->clock;
            return &cache->held[i];
        }
    }
    return NULL;
}

static held_face_t *oldest(face_cache_t *cache, face_size_t size)
{
    held_face_t *slots = cache->held + (size == FACE_SMALL ? 0 : HELD_SMALL);
    held_face_t *found = slots;
    for (int i = 1; i < (size == FACE_SMALL ? HELD_SMALL : HELD_LARGE); i++)
        if (slots[i].used < found->used)
            found = &slots[i];
    return found;
}

const image_t *face_cache_get(void *context, const game_t *game, face_size_t size)
{
    face_cache_t *cache = context;
    held_face_t *held = find(cache, game, size);
    return held && held->pixels ? &held->image : &cache->plain[game->system][size];
}

static void load(face_cache_t *cache, const game_t *game, face_size_t size)
{
    held_face_t *slot = oldest(cache, size);
    free(slot->pixels);
    slot->game = game;
    slot->used = ++cache->clock;
    slot->pixels = face_load(cache->root, game, size, &slot->image);
    if (slot->pixels)
        return;
    banner_t *banner = game->system == SYSTEM_NDS ? malloc(sizeof(*banner)) : NULL;
    if (banner)
        banner_read(game->path, banner);
    slot->pixels = face_plain(&cache->plain[game->system][size], cache->fonts[size], game, banner, &slot->image);
    free(banner);
}

bool face_cache_load_next(face_cache_t *cache, const carousel_t *carousel)
{
    static const struct
    {
        int offset;
        face_size_t size;
    } order[] = {
        { 0, FACE_SMALL }, { 0, FACE_LARGE }, { 1, FACE_SMALL }, { -1, FACE_SMALL }, { 2, FACE_SMALL }, { -2, FACE_SMALL },
    };
    const game_t *missing = NULL;
    face_size_t size = FACE_SMALL;
    for (size_t i = 0; i < sizeof(order) / sizeof(order[0]); i++)
    {
        const game_t *game = carousel_game(carousel, order[i].offset);
        if (game && !find(cache, game, order[i].size) && !missing)
        {
            missing = game;
            size = order[i].size;
        }
    }
    if (missing)
        load(cache, missing, size);
    return missing != NULL;
}

void face_cache_clear(face_cache_t *cache)
{
    for (int i = 0; i < HELD_SMALL + HELD_LARGE; i++)
        free(cache->held[i].pixels);
    memset(cache->held, 0, sizeof(cache->held));
}
