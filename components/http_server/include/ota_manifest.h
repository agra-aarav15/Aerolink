/* OTA firmware image header check used by the /api/ota-upload endpoint.
 *
 * The image header carries the firmware magic byte and chip id. The HTTP
 * handler reads the first upload chunk and validates these fields before
 * accepting the rest of the firmware.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OTA_MANIFEST_MAGIC 0xE9
#define OTA_MANIFEST_CHIP_ID_OFFSET 12
#define OTA_MANIFEST_MIN_BYTES 14

typedef enum {
    OTA_MANIFEST_OK = 0,
    OTA_MANIFEST_TOO_SMALL,
    OTA_MANIFEST_BAD_MAGIC,
    OTA_MANIFEST_WRONG_CHIP,
} ota_manifest_result_t;

ota_manifest_result_t ota_manifest_check(const uint8_t *data, size_t len,
                                         uint16_t expected_chip_id,
                                         uint16_t *found_chip_id);

#ifdef __cplusplus
}
#endif
