#include <stddef.h>
#include <stdint.h>
#include "plugin-api.h"
static enum ld_plugin_status claim(const struct ld_plugin_input_file *file, int *claimed)
{
    *claimed = 0;
    return LDPS_OK;
}
static enum ld_plugin_status onload(struct ld_plugin_tv *tv)
{
    for (; tv->tv_tag != LDPT_NULL; tv++)
        if (tv->tv_tag == LDPT_REGISTER_CLAIM_FILE_HOOK)
            return tv->tv_u.tv_register_claim_file(claim);
    return LDPS_ERR;
}
void *dlopen(const char *name, int flags) { return (void *)1; }
void *dlsym(void *handle, const char *name) { return (void *)onload; }
int dlclose(void *handle) { return 0; }
