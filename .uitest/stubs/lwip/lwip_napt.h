/* Minimal lwIP NAPT stub for host tests of port forwarding (main/portmap.c). */
#pragma once
#include <stdint.h>

typedef uint8_t u8_t;
typedef uint16_t u16_t;
typedef uint32_t u32_t;

#ifndef IP_PORTMAP_MAX
#define IP_PORTMAP_MAX 16
#endif

void ip_portmap_add(u8_t proto, uint32_t ip, u16_t mport, uint32_t daddr, u16_t dport);
void ip_portmap_remove(u8_t proto, u16_t mport);
