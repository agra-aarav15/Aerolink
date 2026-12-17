#pragma once
#include "lwip/ip4_addr.h"
static inline uint32_t lwip_htonl(uint32_t x) { return ((x & 0xffu) << 24) | ((x & 0xff00u) << 8) | ((x >> 8) & 0xff00u) | ((x >> 24) & 0xffu); }
static inline uint32_t lwip_ntohl(uint32_t x) { return lwip_htonl(x); }
static inline uint16_t lwip_htons(uint16_t x) { return (uint16_t)((x << 8) | (x >> 8)); }
static inline uint16_t lwip_ntohs(uint16_t x) { return lwip_htons(x); }
#define htonl(x) lwip_htonl(x)
#define ntohl(x) lwip_ntohl(x)
#define htons(x) lwip_htons(x)
#define ntohs(x) lwip_ntohs(x)
