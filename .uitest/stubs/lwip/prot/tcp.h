#pragma once
#include "lwip/pbuf.h"
struct tcp_hdr {
    u16_t src;
    u16_t dest;
    u16_t seqno[2];
    u16_t ackno[2];
    u16_t wnd;
    u16_t chksum;
    u16_t urgp;
};
