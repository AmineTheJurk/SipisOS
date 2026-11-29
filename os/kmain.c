#include <stddef.h>
#include "tui.h"

void hw_set_memory(uint32_t mib);

void *memcpy(void *d, const void *s, size_t n)
{
    char *dp = d;
    const char *sp = s;
    while (n--)
        *dp++ = *sp++;
    return d;
}

void *memmove(void *d, const void *s, size_t n)
{
    char *dp = d;
    const char *sp = s;
    if (dp <= sp)
        return memcpy(d, s, n);
    while (n--)
        dp[n] = sp[n];
    return d;
}

void *memset(void *d, int c, size_t n)
{
    char *dp = d;
    while (n--)
        *dp++ = c;
    return d;
}

void kmain(uint32_t magic, const uint32_t *mbi)
{
    /* mbi[2] is the KiB of memory above 1 MiB, valid if flag bit 0 is set */
    if (magic == 0x2BADB002 && (mbi[0] & 1))
        hw_set_memory(mbi[2] / 1024 + 1);
    os_run();
}
