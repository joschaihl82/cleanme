#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/netfilter.h>
#include <linux/netfilter_ipv4.h>
#include <linux/ip.h>
#include <linux/tcp.h>
#include <linux/udp.h>
#include <linux/if.h>
#include <linux/string.h>
#include <linux/skbuff.h>
#include <net/sock.h> // Für init_net

MODULE_LICENSE("GPL");
MODULE_AUTHOR("AI Assistant");
MODULE_DESCRIPTION("Netfilter Firewall fuer wlp0s20f3 (HTTP/S/DNS). Alle anderen Interfaces werden geblockt.");

#define TARGET_IFACE "wlp0s20f3"

// Definition für UDP-Header
struct udph {
    __be16 source;
    __be16 dest;
    __be16 len;
    __sum16 check;
};

// Deklaration der Hook-Struktur
static struct nf_hook_ops nf_hook_ops_target;

// --- Kern-Filterfunktion ---
static unsigned int nf_hook_function(void *priv, struct sk_buff *skb,
                                     const struct nf_hook_state *state)
{
    struct iphdr *iph;
    struct tcphdr *tcph;
    struct udph *udph;
    unsigned short dest_port;
    unsigned int ip_hdr_len;

    // 1. Initialprüfung und nur für ausgehenden Verkehr (POST_ROUTING)
    if (!skb || !state->out)
        return NF_ACCEPT;
    
    // 2. 🚨 INTERFACE-SPERRUNG: Blockiert alle Interfaces außer TARGET_IFACE.
    if (strcmp(state->out->name, TARGET_IFACE) != 0) {
        
        // Loopback ('lo') ist NICHT mehr explizit erlaubt und wird blockiert.
        
        printk(KERN_INFO "FIREWALL: Blockiere Verkehr von unbekanntem Interface %s.\n", state->out->name);
        return NF_DROP; // Paket wird sofort verworfen.
    }
    
    // AB HIER: Der Verkehr ist auf dem erlaubten TARGET_IFACE.
    
    // 3. IP-Header auslesen
    iph = ip_hdr(skb);
    if (!iph)
        return NF_ACCEPT;
    
    ip_hdr_len = iph->ihl * 4;

    // 4. TCP-Paket (Erlaube nur HTTP/S)
    if (iph->protocol == IPPROTO_TCP) {
        // Sicherheitsprüfung, ob der Header im Paket ist
        if (skb_transport_header(skb) + sizeof(*tcph) > skb_tail_pointer(skb))
            return NF_DROP;

        tcph = (struct tcphdr *)(skb_network_header(skb) + ip_hdr_len);
        dest_port = ntohs(tcph->dest);

        if (dest_port == 80 || dest_port == 443) {
            return NF_ACCEPT; // Erlaube HTTP und HTTPS
        }
        printk(KERN_INFO "FIREWALL (%s): Blockiere TCP Port %u.\n", TARGET_IFACE, dest_port);
        return NF_DROP; // Blockiere alle anderen TCP-Ports
    }

    // 5. UDP-Paket (Erlaube nur DNS)
    if (iph->protocol == IPPROTO_UDP) {
        // Sicherheitsprüfung, ob der Header im Paket ist
        if (skb_transport_header(skb) + sizeof(*udph) > skb_tail_pointer(skb))
            return NF_DROP;

        udph = (struct udph *)(skb_network_header(skb) + ip_hdr_len);
        dest_port = ntohs(udph->dest);

        if (dest_port == 53) {
            return NF_ACCEPT; // Erlaube DNS
        }
        printk(KERN_INFO "FIREWALL (%s): Blockiere UDP Port %u.\n", TARGET_IFACE, dest_port);
        return NF_DROP; // Blockiere alle anderen UDP-Ports
    }
    
    // 6. Blockiere alle anderen Protokolle (z.B. ICMP, IGMP) auf dem TARGET_IFACE
    printk(KERN_INFO "FIREWALL (%s): Blockiere Protokoll %u.\n", TARGET_IFACE, iph->protocol);
    return NF_DROP;
}

// --- Modul-Initialisierung ---
static int __init netfilter_firewall_init(void)
{
    // Konfigurieren des Netfilter Hook
    nf_hook_ops_target.hook     = nf_hook_function;
    nf_hook_ops_target.pf       = NFPROTO_IPV4;
    nf_hook_ops_target.hooknum  = NF_INET_POST_ROUTING; // Für ausgehenden Verkehr
    nf_hook_ops_target.priority = NF_IP_PRI_FIRST;

    int ret = nf_register_net_hook(&init_net, &nf_hook_ops_target);
    if (ret < 0) {
        printk(KERN_ERR "FIREWALL: Fehler beim Registrieren des Hook. Code: %d\n", ret);
        return ret;
    }
    printk(KERN_INFO "FIREWALL: Kernel-Modul geladen. Filterung auf %s ist aktiv. Alle anderen Interfaces blockiert.\n", TARGET_IFACE);
    return 0;
}

// --- Modul-Aufräumen ---
static void __exit netfilter_firewall_exit(void)
{
    nf_unregister_net_hook(&init_net, &nf_hook_ops_target);
    printk(KERN_INFO "FIREWALL: Kernel-Modul entladen. Filterung beendet.\n");
}

module_init(netfilter_firewall_init);
module_exit(netfilter_firewall_exit);
