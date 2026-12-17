#pragma once
#include <stdint.h>
#include <stdio.h>
typedef struct { uint32_t addr; } ip4_addr_t;
#define IPSTR "%u.%u.%u.%u"
#define IP2STR(ipaddr) \
    (unsigned)((ipaddr)->addr & 0xff), (unsigned)(((ipaddr)->addr >> 8) & 0xff), \
    (unsigned)(((ipaddr)->addr >> 16) & 0xff), (unsigned)(((ipaddr)->addr >> 24) & 0xff)
static inline int ip4addr_aton(const char *s, ip4_addr_t *out) {
    unsigned a, b, c, d; char extra;
    if (sscanf(s, "%u.%u.%u.%u%c", &a, &b, &c, &d, &extra) != 4) return 0;
    if (a > 255 || b > 255 || c > 255 || d > 255) return 0;
    out->addr = (uint32_t)(a | (b << 8) | (c << 16) | (d << 24));
    return 1;
}
static inline uint32_t htonl(uint32_t x) {
    return ((x & 0x000000FFu) << 24) | ((x & 0x0000FF00u) << 8) |
           ((x & 0x00FF0000u) >> 8) | ((x & 0xFF000000u) >> 24);
}
static inline uint32_t ntohl(uint32_t x) { return htonl(x); }
