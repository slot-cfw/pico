#include "check.h"
#include "store.h"

#define SWITCHES "confirm_load=off\nsave_on_eject_nds=off\nsave_on_eject_gbc=off\nsave_on_eject_gb=off\n"

static volume_t read_volume(const char *root)
{
    settings_t settings;
    settings_read(root, &settings);
    return settings.volume;
}

static void defaults_to_high(void)
{
    const char *root = temp_root();
    CHECK(read_volume(root) == VOLUME_HIGH);
    put_text(root, "_slot/settings.txt", "volume=loud\n");
    CHECK(read_volume(root) == VOLUME_HIGH);
    put_text(root, "_slot/settings.txt", "");
    CHECK(read_volume(root) == VOLUME_HIGH);
    remove_tree(root);
}

static void round_trips_every_volume(void)
{
    const char *root = temp_root();
    for (int volume = 0; volume < VOLUME_COUNT; volume++)
    {
        settings_t settings = { .volume = volume };
        CHECK(settings_write(root, &settings));
        CHECK((int)read_volume(root) == volume);
    }
    CHECK(has_text(root, "_slot/settings.txt", "volume=high\n" SWITCHES));
    remove_tree(root);
}

static void keeps_lines_it_does_not_know(void)
{
    const char *root = temp_root();
    put_text(root, "_slot/settings.txt", "eject_gba=on\r\nvolume=low\nlast");
    CHECK(read_volume(root) == VOLUME_LOW);
    settings_t settings = { .volume = VOLUME_OFF };
    CHECK(settings_write(root, &settings));
    CHECK(has_text(root, "_slot/settings.txt", "eject_gba=on\nlast\nvolume=off\n" SWITCHES));
    remove_tree(root);
}

static void survives_power_loss_while_writing(void)
{
    const char *root = temp_root();
    put_text(root, "_slot/settings.txt", "volume=low\n");
    put_text(root, "_slot/settings.txt.new", "volu");
    CHECK(read_volume(root) == VOLUME_LOW);
    unlink(in_root(root, "_slot/settings.txt"));
    put_text(root, "_slot/settings.txt.new", "volume=medium\n");
    CHECK(read_volume(root) == VOLUME_MEDIUM);
    settings_t settings = { .volume = VOLUME_OFF };
    CHECK(settings_write(root, &settings));
    CHECK(read_volume(root) == VOLUME_OFF);
    CHECK(access(in_root(root, "_slot/settings.txt.new"), F_OK) != 0);
    remove_tree(root);
}

static void switches_have_the_agreed_defaults(void)
{
    const char *root = temp_root();
    settings_t settings;
    settings_read(root, &settings);
    CHECK(settings.confirm_load && !settings.save_on_eject[SYSTEM_NDS]);
    CHECK(settings.save_on_eject[SYSTEM_GBC] && settings.save_on_eject[SYSTEM_GB]);
    put_text(root, "_slot/settings.txt", "confirm_load=maybe\nsave_on_eject_gb=\n");
    settings_read(root, &settings);
    CHECK(settings.confirm_load && settings.save_on_eject[SYSTEM_GB]);
    remove_tree(root);
}

static void switches_survive_a_round_trip(void)
{
    const char *root = temp_root();
    settings_t settings = { .volume = VOLUME_LOW, .save_on_eject = { [SYSTEM_NDS] = true } };
    CHECK(settings_write(root, &settings) && settings_write(root, &settings));
    settings_t read;
    settings_read(root, &read);
    CHECK(read.volume == VOLUME_LOW && !read.confirm_load && read.save_on_eject[SYSTEM_NDS]);
    CHECK(!read.save_on_eject[SYSTEM_GBC] && !read.save_on_eject[SYSTEM_GB]);
    CHECK(has_text(root, "_slot/settings.txt", "volume=low\nconfirm_load=off\nsave_on_eject_nds=on\nsave_on_eject_gbc=off\nsave_on_eject_gb=off\n"));
    remove_tree(root);
}

static void lost_writes_keep_the_old_settings(void)
{
    const char *root = temp_root();
    put_text(root, "_slot/settings.txt", "volume=low\n");
    CHECK(symlink("/dev/null", in_root(root, "_slot/settings.txt.new")) == 0);
    settings_t settings = { .volume = VOLUME_OFF };
    CHECK(!settings_write(root, &settings));
    CHECK(read_volume(root) == VOLUME_LOW);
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
    defaults_to_high();
    round_trips_every_volume();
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
