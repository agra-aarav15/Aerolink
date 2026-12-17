#pragma once
#include <stdint.h>
#include "esp_err.h"
typedef struct { uint8_t mac[6]; } wifi_sta_info_t;
typedef struct { wifi_sta_info_t sta[8]; int num; } wifi_sta_list_t;
static inline esp_err_t esp_wifi_ap_get_sta_list(wifi_sta_list_t *list) {
    if (list) list->num = 0;
    return ESP_FAIL;
}
