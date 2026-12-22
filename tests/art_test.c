#include "skin.h"

static uint8_t *make_art(const uint16_t header[10], size_t *size)
{
    int count = header[2] * header[3] + header[6] * header[7];
    *size = 24 + 2 * count;
    uint8_t *data = calloc(1, *size);
    memcpy(data, "SLA1", 4);
    memcpy(data + 4, header, 20);
    for (int i = 0; i < count; i++)
    {
        uint16_t pixel = i < header[2] * header[3] ? 0x8001 : 0x8002;
        memcpy(data + 24 + i * 2, &pixel, 2);
    }
    return data;
}

static bool loads(const uint16_t header[10], int extra)
{
    const char *root = temp_root();
    game_t game = { .system = SYSTEM_GB, .path = "", .stem = "Red (USA)", .title = "Red" };
    size_t size;
    uint8_t *data = make_art(header, &size);
    put_bytes(root, "_slot/art/GB/Red (USA).sla", data, size + extra);
    art_t art;
    bool ok = art_load(root, &game, &art);
    if (ok)
    {
        CHECK(art.box.w == header[2] && art.logo.h == header[7] && art.column_w == header[9]);
        CHECK(art.box.w == 0 || art.box.pixels[0] == 0x8001);
        CHECK(art.logo.w == 0 || art.logo.pixels[0] == 0x8002);
    }
    art_free(&art);
    free(data);
    remove_tree(root);
    return ok;
}

static void whole_files_load(void)
{
    CHECK(loads((uint16_t[]){ 15, 20, 30, 40, 60, 50, 20, 10, 53, 195 }, 0));
    CHECK(loads((uint16_t[]){ 15, 20, 30, 40, 0, 0, 0, 0, 53, 195 }, 0));
    CHECK(loads((uint16_t[]){ 0, 0, 0, 0, 60, 50, 20, 10, 15, 233 }, 0));
}

static void damaged_files_are_refused(void)
{
    CHECK(!loads((uint16_t[]){ 15, 20, 30, 40, 60, 50, 20, 10, 53, 195 }, -2));
    CHECK(!loads((uint16_t[]){ 15, 20, 30, 40, 60, 50, 20, 10, 53, 195 }, -2420));
    CHECK(!loads((uint16_t[]){ 240, 20, 30, 40, 60, 50, 20, 10, 53, 195 }, 0));
    CHECK(!loads((uint16_t[]){ 15, 180, 30, 40, 60, 50, 20, 10, 53, 195 }, 0));
    CHECK(!loads((uint16_t[]){ 15, 20, 30, 40, 60, 50, 20, 10, 65000, 195 }, 0));
    CHECK(!loads((uint16_t[]){ 0, 0, 0, 0, 0, 0, 0, 0, 0, 256 }, 0));
}

static void a_missing_file_is_no_art(void)
{
    art_t art;
    game_t game = { .system = SYSTEM_GB, .path = "", .stem = "None", .title = "None" };
    CHECK(!art_load("/nowhere", &game, &art));
    art_free(&art);
}

static void damaged_images_are_refused(void)
{
    size_t size;
    image_t image;
    uint8_t *data = file_read("launcher/arm9/data/table.bin", &size);
    CHECK(image_parse(data, size, &image) && image.w == SCREEN_W && image.h == SCREEN_H);
    CHECK(!image_parse(data, size - 1, &image));
    CHECK(!image_parse(data, 3, &image));
    data[0] = 'X';
    CHECK(!image_parse(data, size, &image));
    free(data);
}

int main(void)
{
    whole_files_load();
    damaged_files_are_refused();
    a_missing_file_is_no_art();
    damaged_images_are_refused();
    return 0;
}
