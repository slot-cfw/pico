#include "check.h"
#include "store.h"

#define SWITCHES "save_on_eject_nds=off\nsave_on_eject_gbc=off\nsave_on_eject_gb=off\n"

static bool saves_ds(const char *root)
{
    settings_t settings;
    settings_read(root, &settings);
    return settings.save_on_eject[SYSTEM_NDS];
}

static void keeps_lines_it_does_not_know(void)
{
    const char *root = temp_root();
    put_text(root, "_slot/settings.txt", "eject_gba=on\r\nsave_on_eject_nds=on\nlast");
    CHECK(saves_ds(root));
    settings_t settings = { 0 };
    CHECK(settings_write(root, &settings));
    CHECK(has_text(root, "_slot/settings.txt", "eject_gba=on\nlast\n" SWITCHES));
    remove_tree(root);
}

static void survives_power_loss_while_writing(void)
{
    const char *root = temp_root();
    put_text(root, "_slot/settings.txt", "save_on_eject_nds=on\n");
    put_text(root, "_slot/settings.txt.new", "save");
    CHECK(saves_ds(root));
    unlink(in_root(root, "_slot/settings.txt"));
    put_text(root, "_slot/settings.txt.new", "save_on_eject_nds=on\n");
    CHECK(saves_ds(root));
    settings_t settings = { 0 };
    CHECK(settings_write(root, &settings));
    CHECK(!saves_ds(root));
    CHECK(access(in_root(root, "_slot/settings.txt.new"), F_OK) != 0);
    remove_tree(root);
}

static void switches_have_the_agreed_defaults(void)
{
    const char *root = temp_root();
    settings_t settings;
    settings_read(root, &settings);
    CHECK(!settings.save_on_eject[SYSTEM_NDS]);
    CHECK(settings.save_on_eject[SYSTEM_GBC] && settings.save_on_eject[SYSTEM_GB]);
    put_text(root, "_slot/settings.txt", "save_on_eject_nds=maybe\nsave_on_eject_gb=\n");
    settings_read(root, &settings);
    CHECK(settings.save_on_eject[SYSTEM_GB]);
    remove_tree(root);
}

static void switches_survive_a_round_trip(void)
{
    const char *root = temp_root();
    settings_t settings = { .save_on_eject = { [SYSTEM_NDS] = true } };
    CHECK(settings_write(root, &settings) && settings_write(root, &settings));
    settings_t read;
    settings_read(root, &read);
    CHECK(read.save_on_eject[SYSTEM_NDS]);
    CHECK(!read.save_on_eject[SYSTEM_GBC] && !read.save_on_eject[SYSTEM_GB]);
    CHECK(has_text(root, "_slot/settings.txt", "save_on_eject_nds=on\nsave_on_eject_gbc=off\nsave_on_eject_gb=off\n"));
    remove_tree(root);
}

static void lost_writes_keep_the_old_settings(void)
{
    const char *root = temp_root();
    put_text(root, "_slot/settings.txt", "save_on_eject_nds=on\n");
    CHECK(symlink("/dev/null", in_root(root, "_slot/settings.txt.new")) == 0);
    settings_t settings = { 0 };
    CHECK(!settings_write(root, &settings));
    CHECK(saves_ds(root));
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
    lost_writes_keep_the_old_settings();
    last_game_round_trips();
    rejects_a_damaged_last_game();
    told_is_remembered_per_game();
    return 0;
}
