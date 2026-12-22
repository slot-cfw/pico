#pragma once

#include <stdbool.h>

#define REQUEST_SIZE 512
#define REQUEST_FILE "_slot/request.bin"

typedef enum
{
    REQUEST_NONE,
    REQUEST_RESTART,
    REQUEST_STATE_FAILED,
} request_t;

bool request_prepare(const char *root);
bool request_put(const char *root, request_t request);
request_t request_take(const char *root);
