/* Unit tests for the firmware port forwarding (routing) table (main/portmap.c).
 *
 * Compiles the real portmap.c against small stub headers in .uitest/stubs
 * so add/delete/apply/clear of the NAPT port map run on a normal host
 * without ESP-IDF.
 *
 * Build + run:
 *   gcc -Iinclude -I.uitest/stubs .uitest/test_routing.c -o test_routing && ./test_routing
 */
#include <stdio.h>
#include <string.h>

#include "esp_err.h"
#include "lwip/lwip_napt.h"
#include "portmap.h"
#include "wifi_config.h"
#include "vpn_config.h"
#include "dhcp_reservations.h"

struct portmap_table_entry portmap_tab[IP_PORTMAP_MAX];
uint32_t my_ip = 0;
uint32_t my_ap_ip = 0;
uint32_t vpn_tunnel_ip = 0;

static int save_calls = 0;
static int add_calls = 0;
static int remove_calls = 0;

struct napt_add_call { u8_t proto; uint32_t ip; u16_t mport; uint32_t daddr; u16_t dport; };
struct napt_remove_call { u8_t proto; u16_t mport; };
static struct napt_add_call adds[64];
static struct napt_remove_call removes[64];

esp_err_t set_config_param_blob(const char *key, const void *data, size_t len) {
    (void)key; (void)data; (void)len;
    save_calls++;
    return ESP_OK;
}

void ip_portmap_add(u8_t proto, uint32_t ip, u16_t mport, uint32_t daddr, u16_t dport) {
    if (add_calls < (int)(sizeof(adds) / sizeof(adds[0]))) {
        adds[add_calls].proto = proto;
        adds[add_calls].ip = ip;
        adds[add_calls].mport = mport;
        adds[add_calls].daddr = daddr;
        adds[add_calls].dport = dport;
    }
    add_calls++;
}

void ip_portmap_remove(u8_t proto, u16_t mport) {
    if (remove_calls < (int)(sizeof(removes) / sizeof(removes[0]))) {
        removes[remove_calls].proto = proto;
        removes[remove_calls].mport = mport;
    }
    remove_calls++;
}

const char *lookup_device_name_by_ip(uint32_t ip) {
    (void)ip;
    return NULL;
}

#include "../main/portmap.c"

static int failures = 0;

#define CHECK(cond) do { \
    if (!(cond)) { \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        failures++; \
    } \
} while (0)

int main(void) {
    const uint32_t lan_ip = 0xC0A80432; /* 192.168.4.50 */
    const uint32_t vpn_ip = 0x0A000002; /* 10.0.0.2 */

    memset(portmap_tab, 0, sizeof(portmap_tab));
    my_ip = 0xC0A80401;
    vpn_tunnel_ip = 0;

    /* Empty table: applying or deleting does nothing. */
    CHECK(apply_portmap_tab() == ESP_OK);
    CHECK(add_calls == 0);
    CHECK(delete_portmap_tab() == ESP_OK);
    CHECK(remove_calls == 0);

    /* Add an uplink port forward: saved to NVS and installed in NAPT. */
    CHECK(add_portmap(PROTO_TCP, 8080, lan_ip, 80, 0) == ESP_OK);
    CHECK(save_calls == 1);
    CHECK(add_calls == 1);
    CHECK(adds[0].proto == PROTO_TCP);
    CHECK(adds[0].ip == my_ip);
    CHECK(adds[0].mport == 8080);
    CHECK(adds[0].daddr == lan_ip);
    CHECK(adds[0].dport == 80);
    CHECK(portmap_tab[0].valid);
    CHECK(portmap_tab[0].proto == PROTO_TCP);
    CHECK(portmap_tab[0].iface == 0);

    /* A VPN-bound entry is saved but skipped while the tunnel has no IP. */
    save_calls = 0;
    add_calls = 0;
    CHECK(add_portmap(PROTO_UDP, 5353, lan_ip, 53, 1) == ESP_OK);
    CHECK(save_calls == 1);
    CHECK(add_calls == 0);
    CHECK(portmap_tab[1].valid);
    CHECK(portmap_tab[1].iface == 1);

    /* apply_portmap_tab installs the uplink entry and skips the VPN one. */
    CHECK(apply_portmap_tab() == ESP_OK);
    CHECK(add_calls == 1);
    CHECK(adds[0].proto == PROTO_TCP);
    CHECK(adds[0].mport == 8080);

    /* Once the tunnel is up, apply installs the VPN entry bound to its IP. */
    vpn_tunnel_ip = vpn_ip;
    add_calls = 0;
    CHECK(apply_portmap_tab() == ESP_OK);
    CHECK(add_calls == 2);
    CHECK(adds[1].proto == PROTO_UDP);
    CHECK(adds[1].ip == vpn_ip);
    CHECK(adds[1].mport == 5353);
    CHECK(adds[1].daddr == lan_ip);
    CHECK(adds[1].dport == 53);

    /* Deleting a missing mapping is a no-op; a real one persists and removes. */
    remove_calls = 0;
    save_calls = 0;
    CHECK(del_portmap(PROTO_TCP, 9999) == ESP_OK);
    CHECK(remove_calls == 0);
    CHECK(save_calls == 0);

    CHECK(del_portmap(PROTO_TCP, 8080) == ESP_OK);
    CHECK(remove_calls == 1);
    CHECK(removes[0].proto == PROTO_TCP);
    CHECK(removes[0].mport == 8080);
    CHECK(save_calls == 1);
    CHECK(!portmap_tab[0].valid);
    CHECK(portmap_tab[1].valid);

    /* delete_portmap_tab removes the remaining valid mapping from NAPT. */
    remove_calls = 0;
    CHECK(delete_portmap_tab() == ESP_OK);
    CHECK(remove_calls == 1);
    CHECK(removes[0].proto == PROTO_UDP);
    CHECK(removes[0].mport == 5353);

    /* clear_all_portmaps removes valid entries, clears the table and saves. */
    remove_calls = 0;
    save_calls = 0;
    CHECK(clear_all_portmaps() == ESP_OK);
    CHECK(remove_calls == 1);
    CHECK(save_calls == 1);
    CHECK(!portmap_tab[1].valid);

    /* Fill the table; the next add reports no memory. */
    for (int i = 0; i < IP_PORTMAP_MAX; i++) {
        CHECK(add_portmap(PROTO_TCP, (u16_t)(1000 + i), lan_ip, (u16_t)(2000 + i), 0) == ESP_OK);
    }
    CHECK(add_portmap(PROTO_TCP, 8080, lan_ip, 80, 0) == ESP_ERR_NO_MEM);

    memset(portmap_tab, 0, sizeof(portmap_tab));
    if (failures == 0) {
        printf("Routing port-map tests passed\n");
        return 0;
    }
    printf("%d routing port-map test(s) failed\n", failures);
    return 1;
}
