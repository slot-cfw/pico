#include "motion.h"
#include "shelf.h"

static void select_system(system_id_t system)
{
    set_library(3, 3, 0, 0);
    carousel.system = system;
    carousel.at[system] = 1;
}

static bool same(place_t a, place_t b)
{
    return a.shown == b.shown && a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h && a.level == b.level;
}

static void lengths_match_slot(void)
{
    int frames[2][2] = { { 125, 129 }, { 44, 48 } };
    int sounds[2][2] = { { 76, 35 }, { 21, 21 } };
    for (int system = SYSTEM_NDS; system <= SYSTEM_GBA; system++)
        for (int motion = MOTION_INSERT; motion <= MOTION_EJECT; motion++)
        {
            CHECK(motion_frames(motion, system) == frames[system][motion - 1]);
            CHECK(motion_sound_frame(motion, system) == sounds[system][motion - 1]);
        }
}

static void the_shelf_is_centered(void)
{
    select_system(SYSTEM_GBA);
    place_t middle = motion_bottom(&carousel, 0);
    CHECK(middle.shown && middle.w == 144 && middle.h == 85);
    CHECK(middle.x == 56 && middle.y + middle.h == 138 && middle.level == LEVEL_FULL);
    place_t right = motion_bottom(&carousel, 1);
    CHECK(right.shown && right.w == 112 && right.h == 66 && right.y + right.h == 138);
    CHECK(right.x + right.w / 2 == 128 + 144);
    CHECK(!motion_bottom(&carousel, 2).shown);
    CHECK(!motion_top(&carousel).shown);
}

static void a_cart_drops_into_the_slot_and_back(void)
{
    select_system(SYSTEM_GBA);
    place_t rest = motion_bottom(&carousel, 0);
    carousel_start_motion(&carousel, MOTION_INSERT);
    CHECK(same(motion_bottom(&carousel, 0), rest));
    int foot = rest.y + rest.h;
    while (carousel_step(&carousel, 1))
    {
        place_t now = motion_bottom(&carousel, 0);
        CHECK(now.shown && now.y + now.h >= foot - 1);
        CHECK(!motion_top(&carousel).shown);
        foot = now.y + now.h;
    }
    place_t seated = motion_bottom(&carousel, 0);
    CHECK(seated.y == 170 && seated.w == 96 && seated.h == 56 && seated.x == 80);
    CHECK(!motion_bottom(&carousel, 1).shown);
    carousel_start_motion(&carousel, MOTION_EJECT);
    CHECK(same(motion_bottom(&carousel, 0), seated));
    while (carousel_step(&carousel, 1))
        ;
    CHECK(carousel.motion == MOTION_NONE && same(motion_bottom(&carousel, 0), rest));
}

static void a_ds_card_flies_to_the_top(void)
{
    select_system(SYSTEM_NDS);
    place_t rest = motion_bottom(&carousel, 0);
    carousel_start_motion(&carousel, MOTION_INSERT);
    CHECK(same(motion_bottom(&carousel, 0), rest) && !motion_top(&carousel).shown);
    bool flew = false;
    place_t before = { 0 };
    while (carousel_step(&carousel, 1))
    {
        place_t now = motion_top(&carousel);
        CHECK(!(now.shown && motion_bottom(&carousel, 0).shown));
        CHECK(!flew || now.shown);
        if (flew)
            CHECK(abs(now.y - before.y) < 80);
        flew |= now.shown;
        before = now;
    }
    place_t seated = motion_top(&carousel);
    CHECK(seated.shown && seated.w == 53 && seated.h == 56 && seated.y == 170);
    CHECK(!motion_bottom(&carousel, -1).shown && !motion_bottom(&carousel, 1).shown);
    carousel_start_motion(&carousel, MOTION_EJECT);
    CHECK(same(motion_top(&carousel), seated));
    while (carousel_step(&carousel, 1))
        CHECK(!(motion_top(&carousel).shown && motion_bottom(&carousel, 0).shown));
    CHECK(!motion_top(&carousel).shown && same(motion_bottom(&carousel, 0), rest));
}

static void slides_change_size_smoothly(void)
{
    select_system(SYSTEM_GBA);
    int before = 0;
    for (int slide = CART_UNIT; slide >= 0; slide -= 16)
    {
        carousel.slide = slide;
        place_t now = motion_bottom(&carousel, 0);
        CHECK(now.w >= before && now.w >= 112 && now.w <= 144);
        before = now.w;
    }
    CHECK(before == 144);
}

static void late_frames_do_not_stretch_a_motion(void)
{
    select_system(SYSTEM_GBA);
    carousel_start_motion(&carousel, MOTION_EJECT);
    int steps = 0;
    while (carousel_step(&carousel, 7))
        steps++;
    CHECK(steps == 6 && carousel.motion == MOTION_NONE);
}

int main(void)
{
    lengths_match_slot();
    the_shelf_is_centered();
    a_cart_drops_into_the_slot_and_back();
    a_ds_card_flies_to_the_top();
    slides_change_size_smoothly();
    late_frames_do_not_stretch_a_motion();
    return 0;
}
