#pragma once
#include <stdint.h>
typedef struct { uint32_t addr; } ip4_addr_t;
#define IPSTR "%d.%d.%d.%d"
#define IP2STR(a) ((int)((a)->addr & 0xff)), ((int)(((a)->addr >> 8) & 0xff)), \
                  ((int)(((a)->addr >> 16) & 0xff)), ((int)(((a)->addr >> 24) & 0xff))
static inline int ip4addr_aton(const char *s, ip4_addr_t *out) {
    unsigned a, b, c, d; char extra;
    if (sscanf(s, "%u.%u.%u.%u%c", &a, &b, &c, &d, &extra) != 4) return 0;
    if (a > 255 || b > 255 || c > 255 || d > 255) return 0;
    out->addr = (uint32_t)(a | (b << 8) | (c << 16) | (d << 24));
    return 1;
}
