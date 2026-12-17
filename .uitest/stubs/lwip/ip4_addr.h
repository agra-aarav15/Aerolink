#pragma once
#include <stdint.h>
typedef struct { uint32_t addr; } ip4_addr_t;
static inline uint32_t htonl(uint32_t x) {
    return ((x & 0x000000FFu) << 24) | ((x & 0x0000FF00u) << 8) |
           ((x & 0x00FF0000u) >> 8) | ((x & 0xFF000000u) >> 24);
}
static inline uint32_t ntohl(uint32_t x) { return htonl(x); }
#define IPSTR "%u.%u.%u.%u"
#define IP2STR(ipaddr) \
    (unsigned)((ipaddr)->addr & 0xff), (unsigned)(((ipaddr)->addr >> 8) & 0xff), \
    (unsigned)(((ipaddr)->addr >> 16) & 0xff), (unsigned)(((ipaddr)->addr >> 24) & 0xff)
