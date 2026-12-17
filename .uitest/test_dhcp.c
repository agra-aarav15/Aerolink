/* Unit tests for the firmware DHCP reservation table and pool calculation
 * (main/dhcp_manager.c).
 *
 * Compiles the real dhcp_manager.c against small stub headers in .uitest/stubs
 * so reservation lookup, blocking, pool sizing and persistence calls run on a
 * normal host without ESP-IDF.
 *
 * Build + run:
 *   gcc -Iinclude -Icomponents/acl/include -I.uitest/stubs .uitest/test_dhcp.c -o test_dhcp && ./test_dhcp
 */
#include <stdio.h>
#include <string.h>

#include "esp_err.h"
#include "dhcp_reservations.h"

struct dhcp_reservation_entry dhcp_reservations[MAX_DHCP_RESERVATIONS];
uint32_t my_ap_ip = 0;
uint32_t my_ip = 0;

static int save_calls = 0;

esp_err_t set_config_param_blob(const char *key, const void *data, size_t len) {
    (void)key; (void)data; (void)len;
    save_calls++;
    return ESP_OK;
}

int dhcps_get_active_leases(dhcp_lease_info_t *leases, int max_leases) {
    (void)leases; (void)max_leases;
    return 0;
}

#include "../main/dhcp_manager.c"

static int failures = 0;

#define CHECK(cond) do { \
    if (!(cond)) { \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        failures++; \
    } \
} while (0)

int main(void) {
    uint32_t start, end;
    const uint8_t mac_a[6] = { 0xaa, 0xbb, 0xcc, 0x00, 0x00, 0x01 };
    const uint8_t mac_b[6] = { 0xaa, 0xbb, 0xcc, 0x00, 0x00, 0x02 };
    const uint8_t mac_c[6] = { 0xaa, 0xbb, 0xcc, 0x00, 0x00, 0x03 };
    const uint32_t ip_a = htonl(0xC0A8040A); /* 192.168.4.10 */
    const uint32_t ip_b = htonl(0xC0A8040B); /* 192.168.4.11 */

    /* Pool range: 192.168.4.1 server -> .2 .. .101 (capped at 100 leases). */
    get_dhcp_pool_range(htonl(0xC0A80401), &start, &end);
    CHECK(ntohl(start) == 0xC0A80402);
    CHECK(ntohl(end) == 0xC0A80465);
    CHECK(ntohl(end) - ntohl(start) + 1 == 100);

    /* Pool range when the server IP is high in the subnet: .1 .. .100. */
    get_dhcp_pool_range(htonl(0xC0A804C8), &start, &end);
    CHECK(ntohl(start) == 0xC0A80401);
    CHECK(ntohl(end) == 0xC0A80464);

    /* Empty table: no reservations, nothing blocked. */
    CHECK(lookup_dhcp_reservation(mac_a) == 0);
    CHECK(!is_mac_blocked(mac_a));
    CHECK(!is_ip_reserved_for_other(ip_a, mac_a));
    CHECK(lookup_device_name_by_ip(ip_a) == NULL);

    /* Add a lease reservation and read it back. */
    CHECK(add_dhcp_reservation(mac_a, ip_a, "Laptop") == ESP_OK);
    CHECK(save_calls == 1);
    CHECK(lookup_dhcp_reservation(mac_a) == ip_a);
    CHECK(lookup_dhcp_reservation(mac_b) == 0);
    CHECK(strcmp(lookup_device_name_by_ip(ip_a), "Laptop") == 0);
    CHECK(strcmp(lookup_device_name_by_mac(mac_a), "Laptop") == 0);
    CHECK(is_ip_reserved_for_other(ip_a, mac_b));
    CHECK(!is_ip_reserved_for_other(ip_a, mac_a));
    CHECK(!is_ip_reserved_for_other(0, mac_b));

    /* Name lookup is case-insensitive and writes the reserved IP. */
    uint32_t resolved = 0;
    CHECK(resolve_device_name_to_ip("laptop", &resolved));
    CHECK(resolved == ip_a);
    CHECK(!resolve_device_name_to_ip("Phone", &resolved));
    CHECK(!resolve_device_name_to_ip(NULL, &resolved));

    /* A reservation with IP 0 blocks that MAC. */
    CHECK(add_dhcp_reservation(mac_b, 0, "Blocked") == ESP_OK);
    CHECK(is_mac_blocked(mac_b));
    CHECK(lookup_dhcp_reservation(mac_b) == 0);
    CHECK(!is_mac_blocked(mac_a));

    /* Adding the same MAC updates the existing entry instead of using a new slot. */
    CHECK(add_dhcp_reservation(mac_a, ip_b, "Laptop-2") == ESP_OK);
    CHECK(lookup_dhcp_reservation(mac_a) == ip_b);
    CHECK(strcmp(lookup_device_name_by_mac(mac_a), "Laptop-2") == 0);
    CHECK(lookup_device_name_by_ip(ip_a) == NULL);
    CHECK(!is_ip_reserved_for_other(ip_a, mac_b));

    /* Delete a reservation. */
    uint8_t before = 0;
    for (int i = 0; i < MAX_DHCP_RESERVATIONS; i++) before += dhcp_reservations[i].valid ? 1 : 0;
    CHECK(before == 2);
    CHECK(del_dhcp_reservation(mac_b) == ESP_OK);
    CHECK(!is_mac_blocked(mac_b));
    CHECK(lookup_dhcp_reservation(mac_b) == 0);

    /* Fill the table; the next add reports no memory. */
    for (int i = 0; i < MAX_DHCP_RESERVATIONS; i++) {
        if (!dhcp_reservations[i].valid) {
            uint8_t mac[6] = { 0x10, 0x20, 0x30, 0x40, 0x50, (uint8_t)i };
            CHECK(add_dhcp_reservation(mac, htonl(0xC0A80500 + i), NULL) == ESP_OK);
        }
    }
    CHECK(add_dhcp_reservation(mac_c, ip_a, "Overflow") == ESP_ERR_NO_MEM);
    CHECK(lookup_dhcp_reservation(mac_c) == 0);

    /* Clear all entries and confirm persistence was requested. */
    save_calls = 0;
    CHECK(clear_all_dhcp_reservations() == ESP_OK);
    CHECK(save_calls == 1);
    for (int i = 0; i < MAX_DHCP_RESERVATIONS; i++) {
        CHECK(!dhcp_reservations[i].valid);
    }
    CHECK(lookup_dhcp_reservation(mac_a) == 0);
    CHECK(!is_mac_blocked(mac_a));

    if (failures == 0) {
        printf("DHCP reservation tests passed\n");
        return 0;
    }
    printf("%d DHCP reservation test(s) failed\n", failures);
    return 1;
}
