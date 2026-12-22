#include "check.h"
#include "request.h"

static off_t size_of(const char *root)
{
    struct stat info;
    return stat(in_root(root, REQUEST_FILE), &info) == 0 ? info.st_size : -1;
}

static void a_request_is_taken_once(void)
{
    const char *root = temp_root();
    CHECK(request_prepare(root) && request_take(root) == REQUEST_NONE);
    CHECK(request_put(root, REQUEST_RESTART));
    CHECK(request_take(root) == REQUEST_RESTART && request_take(root) == REQUEST_NONE);
    CHECK(request_put(root, REQUEST_STATE_FAILED));
    CHECK(request_take(root) == REQUEST_STATE_FAILED && request_take(root) == REQUEST_NONE);
    CHECK(size_of(root) == REQUEST_SIZE);
    remove_tree(root);
}

static void preparing_clears_an_old_request(void)
{
    const char *root = temp_root();
    CHECK(request_put(root, REQUEST_RESTART) && request_prepare(root));
    CHECK(request_take(root) == REQUEST_NONE && size_of(root) == REQUEST_SIZE);
    remove_tree(root);
}

static void a_missing_or_broken_request_is_none(void)
{
    const char *root = temp_root();
    CHECK(request_take(root) == REQUEST_NONE);
    put_text(root, REQUEST_FILE, "restart");
    CHECK(request_take(root) == REQUEST_NONE);
    char data[REQUEST_SIZE] = "restarted";
    put_bytes(root, REQUEST_FILE, data, sizeof(data));
    CHECK(request_take(root) == REQUEST_NONE);
    memset(data, 0xff, sizeof(data));
    put_bytes(root, REQUEST_FILE, data, sizeof(data));
    CHECK(request_take(root) == REQUEST_NONE);
    remove_tree(root);
}

int main(void)
{
    a_request_is_taken_once();
    preparing_clears_an_old_request();
    a_missing_or_broken_request_is_none();
    return 0;
}
