#include "check.h"
#include "statefile.h"

static state_extra_t extra;
static state_extra_t back;

static bool save(const char *path, const char *text)
{
    FILE *file = state_begin(path);
    CHECK(file);
    fputs(text, file);
    return state_finish(file, path, &extra);
}

static bool starts_with(const char *path, const char *text)
{
    char data[16] = { 0 };
    FILE *file = fopen(path, "rb");
    if (!file)
        return false;
    CHECK(fread(data, 1, strlen(text), file) == strlen(text));
    fclose(file);
    return strcmp(data, text) == 0;
}

static void the_picture_and_date_come_back(const char *path)
{
    CHECK(!state_exists(path) && !state_extra_read(path, &back));
    CHECK(save(path, "one") && state_exists(path));
    memset(&back, 0, sizeof(back));
    CHECK(state_extra_read(path, &back) && memcmp(&back, &extra, sizeof(extra)) == 0);
    CHECK(starts_with(path, "one"));
    CHECK(save(path, "two") && starts_with(path, "two"));
}

static void a_state_without_an_ending_has_no_extra(const char *root)
{
    put_text(root, "old", "a state from before");
    CHECK(state_exists(in_root(root, "old")) && !state_extra_read(in_root(root, "old"), &back));
}

static void a_failed_write_keeps_the_old_state(const char *root, const char *path)
{
    CHECK(save(path, "two"));
    put_text(root, "empty", "");
    FILE *file = fopen(in_root(root, "empty"), "rb");
    put_text(root, "a.ys0.new", "half");
    CHECK(!state_finish(file, path, &extra));
    CHECK(starts_with(path, "two") && access(in_root(root, "a.ys0.new"), F_OK) != 0);
}

static void a_finished_state_survives_power_loss(const char *root, const char *path)
{
    CHECK(save(path, "two"));
    CHECK(rename(path, in_root(root, "a.ys0.new")) == 0);
    CHECK(state_exists(path) && starts_with(path, "two"));
    unlink(path);
    put_text(root, "a.ys0.new", "half a state");
    CHECK(!state_exists(path));
}

static void setting_aside_keeps_the_bytes(const char *root, const char *path)
{
    CHECK(save(path, "two"));
    put_text(root, "a.ys0.bad", "older");
    CHECK(state_set_aside(path) && !state_exists(path));
    CHECK(starts_with(in_root(root, "a.ys0.bad"), "two"));
}

int main(void)
{
    const char *root = temp_root();
    char path[128];
    snprintf(path, sizeof(path), "%s/a.ys0", root);
    extra = (state_extra_t){ .year = 26, .month = 12, .day = 21, .hour = 14, .minute = 5 };
    for (int i = 0; i < 64 * 48; i++)
        extra.picture[i] = i * 7;
    the_picture_and_date_come_back(path);
    a_state_without_an_ending_has_no_extra(root);
    a_failed_write_keeps_the_old_state(root, path);
    a_finished_state_survives_power_loss(root, path);
    setting_aside_keeps_the_bytes(root, path);
    remove_tree(root);
    return 0;
}
