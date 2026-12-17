/* Stub for compile-testing page templates and firmware helpers without ESP-IDF */
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
#ifndef CONFIG_ETH_UPLINK
#define CONFIG_ETH_UPLINK 0
#endif
#ifndef AP_MAX_CONNECTIONS
#define AP_MAX_CONNECTIONS 8
#endif
#define PARAM_NAMESPACE "esp32_nat"
esp_err_t set_config_param_blob(const char *key, const void *data, size_t len);
