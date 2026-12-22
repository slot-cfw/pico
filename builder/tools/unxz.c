#include <stddef.h>
#include <stdint.h>
#include "xz.h"
static unsigned char arena[65536] __attribute__((aligned(16)));
static size_t used;
void *malloc(size_t size)
{
    size = (size + 15) & ~(size_t)15;
    if (size > sizeof(arena) - used) return NULL;
    used += size;
    return arena + used - size;
}
void free(void *p) {}
int memcmp(const void *a, const void *b, size_t n)
{
    const unsigned char *x = a, *y = b;
    for (; n; n--, x++, y++) if (*x != *y) return *x - *y;
    return 0;
}
void *memcpy(void *d, const void *s, size_t n)
{
    unsigned char *x = d;
    const unsigned char *y = s;
    while (n--) *x++ = *y++;
    return d;
}
void *memmove(void *d, const void *s, size_t n)
{
    unsigned char *x = d;
    const unsigned char *y = s;
    if (x < y) return memcpy(d, s, n);
    while (n--) x[n] = y[n];
    return d;
}
void *memset(void *d, int c, size_t n)
{
    unsigned char *x = d;
    while (n--) *x++ = c;
    return d;
}
__attribute__((export_name("unxz"))) uint32_t unxz(const uint8_t *in, uint32_t in_size, uint8_t *out, uint32_t out_size)
{
    struct xz_buf b = { .in = in, .in_size = in_size, .out = out, .out_size = out_size };
    used = 0;
    xz_crc32_init();
    struct xz_dec *s = xz_dec_init(XZ_SINGLE, 0);
    return s && xz_dec_run(s, &b) == XZ_STREAM_END ? b.out_pos : 0;
}
