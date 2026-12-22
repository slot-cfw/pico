#include "check.h"
#include "prelaunch.h"

#define SAVE "Games/GB/Red (USA).sav"
#define NEWEST "_slot/backups/GB/Red (USA).sav"
#define PREVIOUS "_slot/backups/GB/Red (USA).previous.sav"
#define FRESH "_slot/backups/GB/Red (USA).sav.new"

static game_t red(const char *root)
{
    static char path[1024];
    snprintf(path, sizeof(path), "%s/Games/GB/Red (USA).gb", root);
    return (game_t){ .system = SYSTEM_GB, .path = path, .stem = "Red (USA)", .title = "Red" };
}

static void no_save_needs_no_backup(void)
{
    const char *root = temp_root();
    game_t game = red(root);
    CHECK(backup_save(root, &game) == BACKUP_NONE_NEEDED);
    CHECK(access(in_root(root, "_slot/backups"), F_OK) != 0);
    remove_tree(root);
}

static void keeps_the_latest_different_copy(void)
{
    const char *root = temp_root();
    game_t game = red(root);
    const char *saves[] = { "one", "one", "two", "two" };
    for (int i = 0; i < 4; i++)
    {
        put_text(root, SAVE, saves[i]);
        struct stat before;
        struct stat after;
        CHECK(stat(in_root(root, SAVE), &before) == 0);
        CHECK(backup_save(root, &game) == (i % 2 ? BACKUP_NONE_NEEDED : BACKUP_DONE));
        CHECK(stat(in_root(root, SAVE), &after) == 0);
        CHECK(before.st_mtimespec.tv_nsec == after.st_mtimespec.tv_nsec);
        CHECK(before.st_ino == after.st_ino);
        CHECK(has_text(root, SAVE, saves[i]));
        CHECK(has_text(root, NEWEST, saves[i]));
    }
    CHECK(has_text(root, PREVIOUS, "one"));
    remove_tree(root);
}

static void copies_large_saves_exactly(void)
{
    const char *root = temp_root();
    game_t game = red(root);
    size_t size = 512 * 1024 + 7;
    unsigned char *data = malloc(size);
    unsigned char *copy = malloc(size);
    for (size_t i = 0; i < size; i++)
        data[i] = (i * 31) >> 3;
    put_bytes(root, SAVE, data, size);
    CHECK(backup_save(root, &game) == BACKUP_DONE);
    FILE *file = fopen(in_root(root, NEWEST), "rb");
    CHECK(file && fread(copy, 1, size, file) == size && fgetc(file) == EOF);
    fclose(file);
    CHECK(memcmp(data, copy, size) == 0);
    data[size - 1] ^= 1;
    put_bytes(root, SAVE, data, size);
    CHECK(backup_save(root, &game) == BACKUP_DONE);
    free(data);
    free(copy);
    remove_tree(root);
}

static void failed_backup_keeps_the_old_one(void)
{
    const char *root = temp_root();
    game_t game = red(root);
    put_text(root, NEWEST, "one");
    put_text(root, SAVE, "two");
    put_text(root, FRESH "/in the way", "");
    CHECK(backup_save(root, &game) == BACKUP_FAILED);
    CHECK(has_text(root, NEWEST, "one"));
    CHECK(has_text(root, SAVE, "two"));
    remove_tree(root);
}

static void failed_copy_leaves_nothing_behind(void)
{
    const char *root = temp_root();
    game_t game = red(root);
    put_text(root, NEWEST, "one");
    put_text(root, SAVE, "two");
    CHECK(symlink("/dev/null", in_root(root, FRESH)) == 0);
    CHECK(backup_save(root, &game) == BACKUP_FAILED);
    CHECK(has_text(root, NEWEST, "one"));
    struct stat info;
    CHECK(lstat(in_root(root, FRESH), &info) != 0);
    remove_tree(root);
}

static void half_written_backup_is_not_trusted(void)
{
    const char *root = temp_root();
    game_t game = red(root);
    put_text(root, SAVE, "whole save");
    put_text(root, FRESH, "who");
    CHECK(backup_save(root, &game) == BACKUP_DONE);
    CHECK(has_text(root, NEWEST, "whole save"));
    CHECK(access(in_root(root, FRESH), F_OK) != 0);
    CHECK(access(in_root(root, PREVIOUS), F_OK) != 0);
    remove_tree(root);
}

static void lost_newest_does_not_replace_previous(void)
{
    const char *root = temp_root();
    game_t game = red(root);
    put_text(root, SAVE, "two");
    put_text(root, PREVIOUS, "one");
    CHECK(backup_save(root, &game) == BACKUP_DONE);
    CHECK(has_text(root, NEWEST, "two"));
    CHECK(has_text(root, PREVIOUS, "one"));
    remove_tree(root);
}

static void names_the_missing_file(void)
{
    const char *root = temp_root();
    const char *files[] = {
        "_pico/picoLoader9.bin", "_pico/picoLoader7.bin", "_slot/menu/picoLoader9.bin",
        "_slot/menu/picoLoader7.bin", "_slot/GBARunner3.nds", "_slot/gameyob.nds", "_gba/bios.bin",
    };
    for (int i = 0; i < 7; i++)
        put_text(root, files[i], "x");
    for (int system = 0; system < SYSTEM_COUNT; system++)
        CHECK(!missing_part(root, system));
    unlink(in_root(root, "_gba/bios.bin"));
    CHECK(strcmp(missing_part(root, SYSTEM_GBA), "_gba/bios.bin") == 0);
    CHECK(!missing_part(root, SYSTEM_GB));
    unlink(in_root(root, "_slot/gameyob.nds"));
    CHECK(strcmp(missing_part(root, SYSTEM_GBC), "_slot/gameyob.nds") == 0);
    unlink(in_root(root, "_slot/menu/picoLoader7.bin"));
    CHECK(strcmp(missing_part(root, SYSTEM_NDS), "_slot/menu/picoLoader7.bin") == 0);
    unlink(in_root(root, "_pico/picoLoader9.bin"));
    for (int system = 0; system < SYSTEM_COUNT; system++)
        CHECK(strcmp(missing_part(root, system), "_pico/picoLoader9.bin") == 0);
    remove_tree(root);
}

static bool ejects(const char *root, const char *code, int unit)
{
    char header[512] = { 0 };
    memcpy(header + 0x0c, code, 4);
    header[0x12] = unit;
    put_bytes(root, "rom.nds", header, sizeof(header));
    return ds_can_eject(in_root(root, "rom.nds"));
}

static void knows_which_ds_games_eject(void)
{
    const char *root = temp_root();
    CHECK(ejects(root, "ARDE", 0));
    CHECK(!ejects(root, "ARDE", 2));
    CHECK(!ejects(root, "ARDE", 3));
    CHECK(!ejects(root, "UORE", 0));
    CHECK(!ejects(root, "BO5E", 0));
    put_text(root, "rom.nds", "0123456789");
    CHECK(!ds_can_eject(in_root(root, "rom.nds")));
    CHECK(!ds_can_eject(in_root(root, "none.nds")));
    remove_tree(root);
}

int main(void)
{
    no_save_needs_no_backup();
    keeps_the_latest_different_copy();
    copies_large_saves_exactly();
    failed_backup_keeps_the_old_one();
    failed_copy_leaves_nothing_behind();
    half_written_backup_is_not_trusted();
    lost_newest_does_not_replace_previous();
    names_the_missing_file();
    knows_which_ds_games_eject();
    return 0;
}
