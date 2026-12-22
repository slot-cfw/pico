#include "request.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

static const char *const names[] = { "", "restart", "state_failed" };

static FILE *open_request(const char *root, const char *mode)
{
    char path[320];
    snprintf(path, sizeof(path), "%s/%s", root, REQUEST_FILE);
    return fopen(path, mode);
}

bool request_put(const char *root, request_t request)
{
    char data[REQUEST_SIZE] = { 0 };
    strcpy(data, names[request]);
    FILE *file = open_request(root, "r+b");
    if (!file)
    {
        char folder[320];
        snprintf(folder, sizeof(folder), "%s/_slot", root);
        mkdir(folder, 0777);
        file = open_request(root, "wb");
    }
    if (!file)
        return false;
    bool written = fwrite(data, 1, sizeof(data), file) == sizeof(data);
    return fclose(file) == 0 && written;
}

bool request_prepare(const char *root)
{
    return request_put(root, REQUEST_NONE);
}

request_t request_take(const char *root)
{
    char data[REQUEST_SIZE];
    FILE *file = open_request(root, "rb");
    if (!file)
        return REQUEST_NONE;
    bool whole = fread(data, 1, sizeof(data), file) == sizeof(data);
    fclose(file);
    if (!whole || !memchr(data, 0, sizeof(data)))
        return REQUEST_NONE;
    for (request_t request = REQUEST_RESTART; request <= REQUEST_STATE_FAILED; request++)
        if (strcmp(data, names[request]) == 0)
            return request_prepare(root) ? request : REQUEST_NONE;
    return REQUEST_NONE;
}
