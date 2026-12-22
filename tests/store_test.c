#include "check.h"
#include "store.h"

#define SWITCHES "save_on_eject_gbc=off\nsave_on_eject_gb=off\nnds_states=off\nscreen_size=original\n"

static bool saves_gb(const char *root)
{
    settings_t settings;
    settings_read(root, &settings);
    return settings.save_on_eject[SYSTEM_GB];
}

static void keeps_lines_it_does_not_know(void)
{
    const char *root = temp_root();
    put_text(root, "_slot/settings.txt", "eject_gba=on\r\nsave_on_eject_gb=off\nlast");
    CHECK(!saves_gb(root));
    settings_t settings = { 0 };
    CHECK(settings_write(root, &settings));
    CHECK(has_text(root, "_slot/settings.txt", "eject_gba=on\nlast\n" SWITCHES));
    remove_tree(root);
}

static void survives_power_loss_while_writing(void)
{
    const char *root = temp_root();
    put_text(root, "_slot/settings.txt", "save_on_eject_gb=off\n");
    put_text(root, "_slot/settings.txt.new", "save");
    CHECK(!saves_gb(root));
    unlink(in_root(root, "_slot/settings.txt"));
    put_text(root, "_slot/settings.txt.new", "save_on_eject_gb=off\n");
    CHECK(!saves_gb(root));
    settings_t settings = { .save_on_eject = { [SYSTEM_GB] = true } };
    CHECK(settings_write(root, &settings));
    CHECK(saves_gb(root));
    CHECK(access(in_root(root, "_slot/settings.txt.new"), F_OK) != 0);
    remove_tree(root);
}

static void switches_have_the_agreed_defaults(void)
{
    const char *root = temp_root();
    settings_t settings;
    settings_read(root, &settings);
    CHECK(settings.save_on_eject[SYSTEM_GBC] && settings.save_on_eject[SYSTEM_GB]);
    put_text(root, "_slot/settings.txt", "save_on_eject_gbc=maybe\nsave_on_eject_gb=\n");
    settings_read(root, &settings);
    CHECK(settings.save_on_eject[SYSTEM_GBC] && settings.save_on_eject[SYSTEM_GB]);
    remove_tree(root);
}

static void switches_survive_a_round_trip(void)
{
    const char *root = temp_root();
    settings_t settings = { .save_on_eject = { [SYSTEM_GBC] = true } };
    CHECK(settings_write(root, &settings) && settings_write(root, &settings));
    settings_t read;
    settings_read(root, &read);
    CHECK(read.save_on_eject[SYSTEM_GBC] && !read.save_on_eject[SYSTEM_GB]);
    CHECK(has_text(root, "_slot/settings.txt", "save_on_eject_gbc=on\nsave_on_eject_gb=off\nnds_states=off\nscreen_size=original\n"));
    remove_tree(root);
}

static void nds_states_are_off_until_chosen(void)
{
    const char *root = temp_root();
    settings_t settings;
    settings_read(root, &settings);
    CHECK(!settings.nds_states);
    settings.nds_states = true;
    CHECK(settings_write(root, &settings));
    settings_t read;
    settings_read(root, &read);
    CHECK(read.nds_states);
    remove_tree(root);
}

static void screen_size_is_large_until_chosen(void)
{
    const char *root = temp_root();
    settings_t settings;
    settings_read(root, &settings);
    CHECK(settings.screen_size == SCREEN_LARGE);
    for (int size = 0; size < SCREEN_SIZE_COUNT; size++)
    {
        settings.screen_size = size;
        CHECK(settings_write(root, &settings));
        settings_t read;
        settings_read(root, &read);
        CHECK(read.screen_size == (screen_size_t)size);
    }
    put_text(root, "_slot/settings.txt", "screen_size=huge\n");
    settings_read(root, &settings);
    CHECK(settings.screen_size == SCREEN_LARGE);
    remove_tree(root);
}

static void lost_writes_keep_the_old_settings(void)
{
    const char *root = temp_root();
    put_text(root, "_slot/settings.txt", "save_on_eject_gb=off\n");
    CHECK(symlink("/dev/null", in_root(root, "_slot/settings.txt.new")) == 0);
    settings_t settings = { .save_on_eject = { [SYSTEM_GB] = true } };
    CHECK(!settings_write(root, &settings));
    CHECK(!saves_gb(root));
    struct stat info;
    CHECK(lstat(in_root(root, "_slot/settings.txt.new"), &info) != 0);
    remove_tree(root);
}

static void last_game_round_trips(void)
{
    const char *root = temp_root();
    last_game_t wrote = { .seated = true, .system = SYSTEM_GB, .path = "Games/GB/Pok\xc3\xa9mon = Red.gb" };
    CHECK(last_game_write(root, &wrote));
    last_game_t last;
    CHECK(last_game_read(root, &last));
    CHECK(last.seated && last.system == SYSTEM_GB && strcmp(last.path, wrote.path) == 0);
    wrote.seated = false;
    CHECK(last_game_write(root, &wrote));
    CHECK(last_game_read(root, &last) && !last.seated);
    remove_tree(root);
}

static void rejects_a_damaged_last_game(void)
{
    const char *root = temp_root();
    last_game_t last;
    CHECK(!last_game_read(root, &last));
    put_text(root, "_slot/last.txt", "seated=1\nsystem=ZZZ\npath=Games/GB/a.gb\n");
    CHECK(!last_game_read(root, &last));
    put_text(root, "_slot/last.txt", "seated=1\nsystem=GB\n");
    CHECK(!last_game_read(root, &last));
    char data[600];
    memset(data, 'a', sizeof(data));
    memcpy(data, "system=GB\npath=", 15);
    put_bytes(root, "_slot/last.txt", data, sizeof(data));
    CHECK(!last_game_read(root, &last));
    remove_tree(root);
}

static void told_is_remembered_per_game(void)
{
    const char *root = temp_root();
    CHECK(!was_told(root, "Games/NDS/a.nds"));
    CHECK(mark_told(root, "Games/NDS/a.nds"));
    CHECK(mark_told(root, "Games/NDS/b.nds"));
    CHECK(was_told(root, "Games/NDS/a.nds"));
    CHECK(was_told(root, "Games/NDS/b.nds"));
    CHECK(!was_told(root, "Games/NDS/a"));
    CHECK(!was_told(root, "Games/NDS/c.nds"));
    remove_tree(root);
}

int main(void)
{
    keeps_lines_it_does_not_know();
    survives_power_loss_while_writing();
    switches_have_the_agreed_defaults();
    switches_survive_a_round_trip();
    nds_states_are_off_until_chosen();
    screen_size_is_large_until_chosen();
    lost_writes_keep_the_old_settings();
    last_game_round_trips();
    rejects_a_damaged_last_game();
    told_is_remembered_per_game();
    return 0;
}
