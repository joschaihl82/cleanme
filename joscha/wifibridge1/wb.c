/* wb.c - minimal Linux port using libnl (nl-3, nl-genl-3)
 *
 * Hinweise:
 * - _GNU_SOURCE wird per Buildsystem gesetzt (-D_GNU_SOURCE in wb.pro).
 * - Benötigt libnl-3 und libnl-genl-3 (Entwicklungspakete).
 *
 * Bauen:
 *   qmake6 wb.pro && make
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <net/if.h>
#include <unistd.h>
#include <ctype.h>

#include <netlink/netlink.h>
#include <netlink/msg.h>
#include <netlink/attr.h>
#include <netlink/socket.h>
#include <netlink/cache.h>

#include <netlink/route/link.h>

#include <netlink/genl/genl.h>
#include <netlink/genl/ctrl.h>
#include <linux/nl80211.h>

/* Utility */
static void die(const char *s) {
    perror(s);
    exit(1);
}

/* detect_default_iface via /proc/net/route (Linux-specific, reliable) */
int detect_default_iface(char *out, size_t outlen) {
    FILE *f = fopen("/proc/net/route", "r");
    if (!f) return -1;

    char line[512];
    /* skip header */
    if (!fgets(line, sizeof(line), f)) { fclose(f); return -1; }

    while (fgets(line, sizeof(line), f)) {
        /* Format: Iface\tDestination\tGateway\tFlags\tRefCnt\tUse\tMetric\tMask\t... */
        char ifname[IFNAMSIZ];
        char dest_hex[32];
        int fields = sscanf(line, "%31s\t%31s", ifname, dest_hex);
        if (fields < 2) continue;
        /* Destination "00000000" indicates default route */
        int all_zero = 1;
        for (size_t i = 0; i < strlen(dest_hex); ++i) {
            if (dest_hex[i] != '0') { all_zero = 0; break; }
        }
        if (all_zero) {
            strncpy(out, ifname, outlen - 1);
            out[outlen - 1] = '\0';
            fclose(f);
            return 0;
        }
    }

    fclose(f);
    return -1;
}

/* create bridge via rtnetlink (libnl) */
int create_bridge(const char *brname) {
    struct nl_sock *sk = nl_socket_alloc(); if (!sk) return -1;
    if (nl_connect(sk, NETLINK_ROUTE) < 0) { nl_socket_free(sk); return -1; }

    struct rtnl_link *link = rtnl_link_alloc();
    if (!link) { nl_socket_free(sk); return -1; }

    rtnl_link_set_name(link, brname);
    rtnl_link_set_type(link, "bridge");

    int rc = rtnl_link_add(sk, link, NLM_F_CREATE | NLM_F_EXCL);
    rtnl_link_put(link);
    nl_socket_free(sk);
    return rc == 0 ? 0 : -1;
}

/* set master (add member to bridge) */
int set_master(const char *ifname, const char *brname) {
    struct nl_sock *sk = nl_socket_alloc(); if (!sk) return -1;
    if (nl_connect(sk, NETLINK_ROUTE) < 0) { nl_socket_free(sk); return -1; }

    int ifidx = if_nametoindex(ifname);
    int bridx = if_nametoindex(brname);
    if (!ifidx || !bridx) { nl_socket_free(sk); return -1; }

    struct nl_cache *link_cache = NULL;
    if (rtnl_link_alloc_cache(sk, AF_UNSPEC, &link_cache) < 0) { nl_socket_free(sk); return -1; }

    struct rtnl_link *link = rtnl_link_get(link_cache, ifidx);
    if (!link) { nl_cache_free(link_cache); nl_socket_free(sk); return -1; }

    rtnl_link_set_master(link, bridx);

    int rc = rtnl_link_change(sk, link, link, 0);

    rtnl_link_put(link);
    nl_cache_free(link_cache);
    nl_socket_free(sk);
    return rc == 0 ? 0 : -1;
}

/* create nl80211 interface (VAP) using genl (minimal) */
int create_vap(const char *ifname, int iftype) {
    struct nl_sock *sk = nl_socket_alloc();
    if (!sk) return -1;
    if (genl_connect(sk) < 0) { nl_socket_free(sk); return -1; }

    int driver_id = genl_ctrl_resolve(sk, "nl80211");
    if (driver_id < 0) { nl_socket_free(sk); return -1; }

    struct nl_msg *msg = nlmsg_alloc();
    if (!msg) { nl_socket_free(sk); return -1; }

    genlmsg_put(msg, 0, 0, driver_id, 0, 0, NL80211_CMD_NEW_INTERFACE, 0);
    if (nla_put_u32(msg, NL80211_ATTR_IFTYPE, iftype) < 0) { nlmsg_free(msg); nl_socket_free(sk); return -1; }
    if (nla_put_string(msg, NL80211_ATTR_IFNAME, ifname) < 0) { nlmsg_free(msg); nl_socket_free(sk); return -1; }

    int err = nl_send_auto_complete(sk, msg);
    nlmsg_free(msg);
    if (err < 0) { nl_socket_free(sk); return -1; }

    /* receive ACK / error */
    err = nl_recvmsgs_default(sk);
    nl_socket_free(sk);
    return err == 0 ? 0 : -1;
}

int main(int argc, char **argv) {
    char def[IFNAMSIZ] = {0};
    if (detect_default_iface(def, sizeof(def)) == 0) printf("default iface: %s\n", def);
    else printf("no default iface found\n");

    if (create_bridge("br0") == 0) printf("created bridge br0\n");
    else printf("failed to create bridge br0 (maybe exists or insufficient privileges)\n");

    /* Beispiel: create VAP named vap0 as AP (NL80211_IFTYPE_AP == 3) */
    if (create_vap("vap0", NL80211_IFTYPE_AP) == 0) printf("created vap0\n");
    else printf("failed to create vap0 (driver may not support creating VAPs)\n");

    if (set_master("vap0", "br0") == 0) printf("added vap0 to br0\n");
    else printf("failed to add vap0 to br0 (check interfaces and privileges)\n");

    return 0;
}

