/* OTA firmware image header check used by the /api/ota-upload endpoint. */
#include "ota_manifest.h"

ota_manifest_result_t ota_manifest_check(const uint8_t *data, size_t len,
                                         uint16_t expected_chip_id,
                                         uint16_t *found_chip_id)
{
    if (found_chip_id != NULL) {
        *found_chip_id = 0;
    }
    if (data == NULL || len < OTA_MANIFEST_MIN_BYTES) {
        return OTA_MANIFEST_TOO_SMALL;
    }
    if (data[0] != OTA_MANIFEST_MAGIC) {
        return OTA_MANIFEST_BAD_MAGIC;
    }
    uint16_t chip_id = (uint16_t)data[OTA_MANIFEST_CHIP_ID_OFFSET] |
                       (uint16_t)((uint16_t)data[OTA_MANIFEST_CHIP_ID_OFFSET + 1] << 8);
    if (found_chip_id != NULL) {
        *found_chip_id = chip_id;
    }
    if (chip_id != expected_chip_id) {
        return OTA_MANIFEST_WRONG_CHIP;
    }
    return OTA_MANIFEST_OK;
}
