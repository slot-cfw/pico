#include "motion.h"

#define HOLD 17
#define EJECT_WAIT 21
#define CART_FRAMES 27
#define CARD_FRAMES 108
#define CARD_SECONDS 1.8f
#define SEATED_Y 170
#define SCALE 0.4f
#define PART 52
#define PRESS 10.0f
#define FAR -720.0f
#define NEAR -180.0f
#define PRESS_END (0.25f / CARD_SECONDS)
#define LATCH_END (0.78f / CARD_SECONDS)
#define SPRUNG_END (1.08f / CARD_SECONDS)
#define PUSH_END (1 - 0.53f / CARD_SECONDS)
#define RETURN_START 0.68f
#define RETURN_END 0.88f

typedef struct
{
    int w, h, side_w, side_h, seated_w, seated_h, foot, pitch;
} shape_t;

static const shape_t shapes[SYSTEM_COUNT] = {
    [SYSTEM_NDS] = { 80, 85, 62, 66, 53, 56, 138, 110 },
    [SYSTEM_GBA] = { 144, 85, 112, 66, 96, 56, 138, 144 },
    [SYSTEM_GBC] = { 125, 135, 97, 105, 96, 104, 152, 125 },
    [SYSTEM_GB] = { 125, 135, 97, 105, 96, 104, 152, 125 },
};

static int travel_frames(system_id_t system)
{
    return system == SYSTEM_NDS ? CARD_FRAMES : CART_FRAMES;
}

int motion_frames(motion_t motion, system_id_t system)
{
    return travel_frames(system) + (motion == MOTION_INSERT ? HOLD : EJECT_WAIT);
}

int motion_sound_frame(motion_t motion, system_id_t system)
{
    if (motion == MOTION_INSERT)
        return system == SYSTEM_NDS ? 76 : 21;
    return system == SYSTEM_NDS ? EJECT_WAIT + 14 : EJECT_WAIT;
}

static float clamp(float value)
{
    return value < 0 ? 0 : value > 1 ? 1 : value;
}

static float span(float value, float from, float to)
{
    return clamp((value - from) / (to - from));
}

static float mix(float from, float to, float amount)
{
    return from + (to - from) * amount;
}

static float ease(float u)
{
    u = clamp(u);
    return u * u * u * (u * (6 * u - 15) + 10);
}

static float ease_out(float u)
{
    float left = 1 - u;
    return 1 - left * left * left;
}

static int nearest(float value)
{
    return value < 0 ? (int)(value - 0.5f) : (int)(value + 0.5f);
}

static float progress(const carousel_t *carousel)
{
    int wait = carousel->motion == MOTION_EJECT ? EJECT_WAIT : 0;
    return clamp((float)(carousel->frame - wait) / travel_frames(carousel->system));
}

static place_t placed(float middle, float foot, float w, float h, int level)
{
    place_t place = { .w = nearest(w), .h = nearest(h), .level = level };
    place.x = nearest(middle - place.w / 2.0f);
    place.y = nearest(foot) - place.h;
    place.shown = level > 0 && place.x < SCREEN_W && place.x + place.w > 0 && place.y < SCREEN_H && place.y + place.h > 0;
    return place;
}

static place_t on_shelf(const carousel_t *carousel, int offset, float spread, float lift, int level)
{
    const shape_t *shape = &shapes[carousel->system];
    float at = offset + (float)carousel->slide / CART_UNIT;
    float aside = clamp(at < 0 ? -at : at);
    float middle = MIDDLE_X + at * shape->pitch + (offset < 0 ? -spread : offset > 0 ? spread : 0);
    return placed(middle, shape->foot - lift * (shape->foot + 8), mix(shape->w, shape->side_w, aside), mix(shape->h, shape->side_h, aside), level);
}

static place_t dropping(const carousel_t *carousel, float seat)
{
    const shape_t *shape = &shapes[carousel->system];
    float seated_foot = SEATED_Y + shape->seated_h;
    float catch = (float)(BAND_Y - shape->foot) / (seated_foot - shape->foot);
    float caught = catch + 0.03f;
    float travel;
    if (seat < 0.42f)
        travel = catch * ease(seat / 0.42f);
    else if (seat < 0.62f)
        travel = catch + 0.03f * (seat - 0.42f) / 0.20f;
    else
        travel = caught + (1 - caught) * ease((seat - 0.62f) / 0.38f);
    float shrink = clamp(travel / catch);
    return placed(MIDDLE_X, mix(shape->foot, seated_foot, travel), mix(shape->w, shape->seated_w, shrink), mix(shape->h, shape->seated_h, shrink), LEVEL_FULL);
}

static place_t squashed(const carousel_t *carousel, float w, float h, float lift)
{
    const shape_t *shape = &shapes[carousel->system];
    return placed(MIDDLE_X, shape->foot - lift * (shape->foot + 8), shape->w * w, shape->h * h, LEVEL_FULL);
}

static place_t returning(const carousel_t *carousel, float u)
{
    if (u < RETURN_START)
        return (place_t){ 0 };
    if (u < RETURN_END)
        return squashed(carousel, 1, 1, 1 - ease_out(span(u, RETURN_START, RETURN_END)));
    if (u < 0.92f)
    {
        float k = span(u, RETURN_END, 0.92f);
        return squashed(carousel, mix(1, 1.02f, k), mix(1, 0.97f, k), 0);
    }
    if (u < 0.96f)
    {
        float k = span(u, 0.92f, 0.96f);
        return squashed(carousel, mix(1.02f, 1, k), mix(0.97f, 1, k), 0.016f * k);
    }
    return squashed(carousel, 1, 1, 0.016f * (1 - span(u, 0.96f, 1)));
}

static place_t leaving(const carousel_t *carousel, float seat)
{
    if (seat >= 0.26f)
        return (place_t){ 0 };
    float k = seat / 0.26f;
    return on_shelf(carousel, 0, 0, k * k * mix(1, k, 0.2f), LEVEL_FULL);
}

place_t motion_bottom(const carousel_t *carousel, int offset)
{
    if (carousel->motion == MOTION_NONE)
        return on_shelf(carousel, offset, 0, 0, LEVEL_FULL);
    float u = progress(carousel);
    float seat = carousel->motion == MOTION_INSERT ? u : 1 - u;
    if (carousel->system == SYSTEM_NDS)
    {
        if (offset)
            return on_shelf(carousel, offset, ease(seat * CARD_SECONDS / 0.3f) * SCREEN_W, 0, LEVEL_FULL);
        return carousel->motion == MOTION_INSERT ? leaving(carousel, seat) : returning(carousel, u);
    }
    if (offset)
        return on_shelf(carousel, offset, (1 + (offset < 0 ? -offset : offset)) * PART * seat, 0, nearest(LEVEL_FULL * (1 - seat)));
    return dropping(carousel, seat);
}

static place_t card(float drop, float scale)
{
    const shape_t *shape = &shapes[SYSTEM_NDS];
    float middle = SEATED_Y + shape->seated_h / 2.0f + drop * SCALE;
    float h = shape->seated_h * scale;
    place_t place = placed(MIDDLE_X, middle + h / 2, shape->seated_w * scale, h, LEVEL_FULL);
    place.shown = true;
    return place;
}

static place_t arriving(float seat)
{
    if (seat < 0.33f)
        return (place_t){ 0 };
    if (seat < 0.60f)
    {
        float k = ease_out(span(seat, 0.33f, 0.52f));
        return card(mix(FAR, NEAR, k), 1.1f - 0.05f * k);
    }
    if (seat < PUSH_END)
    {
        float k = span(seat, 0.60f, PUSH_END);
        return card(mix(NEAR, PRESS, k * k), 1.05f - 0.05f * k * k);
    }
    float left = 1 - span(seat, 0.95f, 1);
    return card(PRESS * left * left, 1);
}

static place_t springing(float u)
{
    if (u < LATCH_END)
        return card(PRESS * ease(u / PRESS_END), 1);
    if (u >= SPRUNG_END)
        return (place_t){ 0 };
    return card(mix(PRESS, FAR, ease_out(span(u, LATCH_END, SPRUNG_END))), 1);
}

place_t motion_seated(system_id_t system)
{
    const shape_t *shape = &shapes[system];
    return placed(MIDDLE_X, SEATED_Y + shape->seated_h, shape->seated_w, shape->seated_h, LEVEL_FULL);
}

place_t motion_top(const carousel_t *carousel)
{
    if (carousel->system != SYSTEM_NDS || carousel->motion == MOTION_NONE)
        return (place_t){ 0 };
    float u = progress(carousel);
    return carousel->motion == MOTION_INSERT ? arriving(u) : springing(u);
}
