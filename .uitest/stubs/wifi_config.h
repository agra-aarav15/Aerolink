/* Stub for compile-testing page templates and firmware helpers without ESP-IDF */
#pragma once
#include <stdint.h>
#ifndef WIFI_HAS_5GHZ
#define WIFI_HAS_5GHZ 1
#endif
extern uint32_t my_ap_ip;
extern uint32_t my_ip;
