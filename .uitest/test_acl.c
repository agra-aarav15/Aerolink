/* Unit tests for the firmware ACL firewall rules (components/acl/acl.c).
 *
 * Compiles the real acl.c against small stub headers in .uitest/stubs so the
 * rule parsing, matching and statistics run on a normal host without ESP-IDF.
 *
 * Build + run:
 *   gcc -Wall -Werror -Icomponents/acl/include -I.uitest/stubs .uitest/test_acl.c -o test_acl && ./test_acl
 */
#include <stdio.h>
#include <string.h>

#include "acl.h"
#include "../components/acl/acl.c"

static int failures = 0;

#define CHECK(cond) do { \
    if (!(cond)) { \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        failures++; \
    } \
} while (0)

static uint8_t frame[128];
static struct pbuf pb;

/* Build an Ethernet + IPv4 (+ TCP or UDP) frame and point pb at it. */
static struct pbuf *make_packet(uint32_t src_host, uint32_t dst_host,
                                uint8_t proto, uint16_t sport, uint16_t dport)
{
    memset(frame, 0, sizeof(frame));
    memset(&pb, 0, sizeof(pb));

    /* Ethernet header: EtherType IPv4 (0x0800) at bytes 12..13 */
    frame[12] = 0x08;
    frame[13] = 0x00;

    struct ip_hdr *ip = (struct ip_hdr *)(frame + 14);
    ip->_v_hl = 0x45; /* IPv4, 5-word header */
    ip->_proto = proto;
    ip->src.addr = htonl(src_host);
    ip->dest.addr = htonl(dst_host);

    uint16_t total = 14 + sizeof(struct ip_hdr);
    if (proto == ACL_PROTO_TCP) {
        struct tcp_hdr *tcp = (struct tcp_hdr *)(frame + 14 + sizeof(struct ip_hdr));
        tcp->src = htons(sport);
        tcp->dest = htons(dport);
        total += sizeof(struct tcp_hdr);
    } else if (proto == ACL_PROTO_UDP) {
        struct udp_hdr *udp = (struct udp_hdr *)(frame + 14 + sizeof(struct ip_hdr));
        udp->src = htons(sport);
        udp->dest = htons(dport);
        total += sizeof(struct udp_hdr);
    }

    pb.payload = frame;
    pb.len = total;
    return &pb;
}

int main(void)
{
    const uint32_t subnet = 0xC0A80400; /* 192.168.4.0 */
    const uint32_t mask24 = 0xFFFFFF00; /* 255.255.255.0 */
    const uint32_t client = 0xC0A80432; /* 192.168.4.50 */
    const uint32_t esp    = 0xC0A80401; /* 192.168.4.1 */

    acl_init();
    CHECK(acl_is_empty(ACL_TO_ESP));
    CHECK(acl_get_count(ACL_TO_ESP) == 0);

    /* Rule 0: deny TCP from the 192.168.4.0/24 client subnet to ESP port 23 (telnet). */
    CHECK(acl_add(ACL_TO_ESP, htonl(subnet), htonl(mask24), 0, 0,
                  ACL_PROTO_TCP, 0, 23, ACL_DENY));
    CHECK(acl_get_count(ACL_TO_ESP) == 1);
    CHECK(!acl_is_empty(ACL_TO_ESP));

    /* Matching packet is denied and counted. */
    CHECK(acl_check_packet(ACL_TO_ESP,
                           make_packet(client, esp, ACL_PROTO_TCP, 40000, 23)) == ACL_DENY);
    CHECK(acl_get_stats(ACL_TO_ESP)->packets_denied == 1);
    CHECK(acl_get_rules(ACL_TO_ESP)[0].hit_count == 1);

    /* Same client, port 80: no rule matches, so the packet is allowed by default. */
    CHECK(acl_check_packet(ACL_TO_ESP,
                           make_packet(client, esp, ACL_PROTO_TCP, 40000, 80)) == ACL_NO_MATCH);
    CHECK(acl_get_stats(ACL_TO_ESP)->packets_nomatch == 1);

    /* Client outside the subnet is not matched. */
    CHECK(acl_check_packet(ACL_TO_ESP,
                           make_packet(0x0A000001, esp, ACL_PROTO_TCP, 40000, 23)) == ACL_NO_MATCH);

    /* A UDP packet on port 23 does not match a TCP-only rule. */
    CHECK(acl_check_packet(ACL_TO_ESP,
                           make_packet(client, esp, ACL_PROTO_UDP, 40000, 23)) == ACL_NO_MATCH);
    CHECK(acl_get_stats(ACL_TO_ESP)->packets_denied == 1);

    /* Rule 1: explicitly allow HTTP from any client to the ESP, with monitor flag. */
    CHECK(acl_add(ACL_TO_ESP, 0, 0, htonl(esp), htonl(0xFFFFFFFF),
                  ACL_PROTO_TCP, 0, 80, ACL_ALLOW | ACL_MONITOR));
    CHECK(acl_check_packet(ACL_TO_ESP,
                           make_packet(client, esp, ACL_PROTO_TCP, 40000, 80))
          == (ACL_ALLOW | ACL_MONITOR));
    CHECK(acl_get_stats(ACL_TO_ESP)->packets_allowed == 1);

    /* ICMP never matches a rule with a port filter. */
    CHECK(acl_check_packet(ACL_TO_ESP,
                           make_packet(client, esp, ACL_PROTO_ICMP, 0, 0)) == ACL_NO_MATCH);

    /* Invalid list index is rejected. */
    CHECK(!acl_add(MAX_ACL_LISTS, 0, 0, 0, 0, 0, 0, 0, ACL_ALLOW));
    CHECK(acl_check_packet(MAX_ACL_LISTS,
                           make_packet(client, esp, ACL_PROTO_TCP, 1, 23)) == ACL_NO_MATCH);

    /* Delete rule 0: remaining rule shifts up and the count drops. */
    CHECK(acl_delete(ACL_TO_ESP, 0));
    CHECK(acl_get_count(ACL_TO_ESP) == 1);
    CHECK(acl_get_rules(ACL_TO_ESP)[0].d_port == 80);
    CHECK(acl_check_packet(ACL_TO_ESP,
                           make_packet(client, esp, ACL_PROTO_TCP, 40000, 23)) == ACL_NO_MATCH);

    acl_clear(ACL_TO_ESP);
    CHECK(acl_is_empty(ACL_TO_ESP));

    if (failures) {
        printf("%d ACL test(s) failed\n", failures);
        return 1;
    }
    printf("ACL tests passed\n");
    return 0;
}
