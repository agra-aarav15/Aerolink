/* Unit tests for the firmware OTA image header check (ota_manifest.c).
 *
 * Compiles the real ota_manifest.c against host headers so the magic and
 * chip-id validation used by /api/ota-upload runs without ESP-IDF.
 *
 * Build + run:
 *   gcc -Icomponents/http_server/include -I.uitest/stubs .uitest/test_ota_manifest.c -o test_ota_manifest && ./test_ota_manifest
 */
#include <stdio.h>
#include <string.h>

#include "ota_manifest.h"
#include "../components/http_server/ota_manifest.c"

static int failures = 0;

#define CHECK(cond) do { \
    if (!(cond)) { \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        failures++; \
    } \
} while (0)

int main(void) {
    uint8_t image[OTA_MANIFEST_MIN_BYTES];
    uint16_t chip = 0;

    memset(image, 0, sizeof(image));

    /* Too small: null, empty, and one byte short of the minimum. */
    CHECK(ota_manifest_check(NULL, 0, 0x0009, &chip) == OTA_MANIFEST_TOO_SMALL);
    CHECK(ota_manifest_check(image, 0, 0x0009, &chip) == OTA_MANIFEST_TOO_SMALL);
    CHECK(ota_manifest_check(image, sizeof(image) - 1, 0x0009, &chip) == OTA_MANIFEST_TOO_SMALL);
    CHECK(chip == 0);

    /* Bad magic byte. */
    image[0] = 0x00;
    image[12] = 0x09;
    image[13] = 0x00;
    CHECK(ota_manifest_check(image, sizeof(image), 0x0009, &chip) == OTA_MANIFEST_BAD_MAGIC);
    CHECK(chip == 0);

    /* Matching magic and little-endian chip id (ESP32-S3 = 0x0009). */
    image[0] = OTA_MANIFEST_MAGIC;
    CHECK(ota_manifest_check(image, sizeof(image), 0x0009, &chip) == OTA_MANIFEST_OK);
    CHECK(chip == 0x0009);

    /* Wrong chip id is rejected and the firmware chip id is reported. */
    CHECK(ota_manifest_check(image, sizeof(image), 0x0005, &chip) == OTA_MANIFEST_WRONG_CHIP);
    CHECK(chip == 0x0009);

    /* A full 64-byte header validates the same fields. */
    uint8_t full[64];
    memset(full, 0, sizeof(full));
    full[0] = OTA_MANIFEST_MAGIC;
    full[12] = 0x12;
    full[13] = 0x00;
    CHECK(ota_manifest_check(full, sizeof(full), 0x0012, &chip) == OTA_MANIFEST_OK);
    CHECK(chip == 0x0012);
    CHECK(ota_manifest_check(full, sizeof(full), 0x0009, &chip) == OTA_MANIFEST_WRONG_CHIP);
    CHECK(chip == 0x0012);
    CHECK(ota_manifest_check(full, sizeof(full), 0x0012, NULL) == OTA_MANIFEST_OK);

    if (failures == 0) {
        printf("OTA manifest tests passed\n");
        return 0;
    }
    printf("%d OTA manifest test(s) failed\n", failures);
    return 1;
}
