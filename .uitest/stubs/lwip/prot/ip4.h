#pragma once
#include "lwip/ip4_addr.h"
#include "lwip/pbuf.h"
struct ip_hdr {
    u8_t _v_hl;
    u8_t _tos;
    u16_t _len;
    u16_t _id;
    u16_t _offset;
    u8_t _ttl;
    u8_t _proto;
    u16_t _chksum;
    ip4_addr_t src;
    ip4_addr_t dest;
};
#define IPH_V(hdr) (((hdr)->_v_hl & 0xf0) >> 4)
#define IPH_HL(hdr) ((hdr)->_v_hl & 0x0f)
#define IPH_PROTO(hdr) ((hdr)->_proto)
