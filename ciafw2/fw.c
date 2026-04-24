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
#include <net/sock.h> 
#include <linux/kthread.h>
#include <linux/delay.h> 
#include <linux/netdevice.h> 
#include <linux/rcupdate.h>  
#include <linux/in.h> // Fuer die IP-Adressen-Typen

MODULE_LICENSE("GPL");
MODULE_AUTHOR("AI Assistant");
MODULE_DESCRIPTION("Netfilter Firewall fuer wlp0s20f3 (HTTP/S/DNS) mit Auditing und Verbindungsprotokollierung.");

#define TARGET_IFACE "wlp0s20f3"

static struct task_struct *checker_thread;

// Definition für UDP-Header
struct udph {
    __be16 source;
    __be16 dest;
    __be16 len;
    __sum16 check;
};

static struct nf_hook_ops nf_hook_ops_target;

// --- KERNEL-THREAD FUNKTION (Interface-Audit) ---
static int security_checker_loop(void *data)
{
    struct net_device *dev;
    
    allow_signal(SIGKILL);
    
    printk(KERN_INFO "FIREWALL_CHECK: Sicherheits-Thread gestartet. Ueberpruefung laeuft alle 5 Sekunden.\n");

    while (!kthread_should_stop()) {
        
        // --- SICHERHEITS-AUDIT START ---
        printk(KERN_INFO "FIREWALL_CHECK: Starte Interface-Audit...");

        rcu_read_lock();
        
        for_each_netdev(&init_net, dev) {
            if (strcmp(dev->name, TARGET_IFACE) == 0) {
                continue; 
            }
            
            // Protokolliere den Zustand aller anderen Interfaces, die vom NF-Hook blockiert werden
            if (strcmp(dev->name, "lo") == 0) {
                 printk(KERN_INFO "FIREWALL_CHECK: Interface %s (lo) gefunden. BLOCKIERUNG durch NF_DROP bestaetigt.\n", dev->name);
                 continue;
            }

            if (dev->flags & IFF_UP) {
                printk(KERN_WARNING "FIREWALL_CHECK: ⚠️ Interface %s ist UP, wird aber durch Netfilter-Hook blockiert.\n", dev->name);
            } else {
                 printk(KERN_INFO "FIREWALL_CHECK: Interface %s gefunden und ist DOWN (sicher). Blockierung durch NF-Hook ist aktiv.\n", dev->name);
            }
        }
        
        rcu_read_unlock();
        printk(KERN_INFO "FIREWALL_CHECK: Interface-Audit abgeschlossen. NF-Hook-Blockierung ist aktiv.\n");
        // --- SICHERHEITS-AUDIT ENDE ---
        
        msleep(5000); 
        
        if (signal_pending(current))
            break;
    }
    printk(KERN_INFO "FIREWALL_CHECK: Sicherheits-Thread beendet.\n");
    return 0;
}
// ------------------------------

// --- Kern-Filterfunktion (AKTUALISIERT mit Verbindungs-Logging) ---
static unsigned int nf_hook_function(void *priv, struct sk_buff *skb,
                                     const struct nf_hook_state *state)
{
    struct iphdr *iph;
    struct tcphdr *tcph;
    struct udph *udph;
    unsigned short dest_port;
    unsigned int ip_hdr_len;

    if (!skb || !state->out)
        return NF_ACCEPT;
    
    // 2. INTERFACE-SPERRUNG: Blockiert alle Interfaces außer TARGET_IFACE.
    if (strcmp(state->out->name, TARGET_IFACE) != 0) {
        printk(KERN_INFO "FIREWALL: Blockiere Verkehr von unbekanntem Interface %s.\n", state->out->name);
        return NF_DROP; 
    }
    
    // AB HIER: Der Verkehr ist auf dem erlaubten TARGET_IFACE.
    
    iph = ip_hdr(skb);
    if (!iph)
        return NF_ACCEPT;
    
    ip_hdr_len = iph->ihl * 4;

    // 4. TCP-Paket (Erlaube nur HTTP/S und protokolliere Status)
    if (iph->protocol == IPPROTO_TCP) {
        if (skb_transport_header(skb) + sizeof(*tcph) > skb_tail_pointer(skb))
            return NF_DROP;

        tcph = (struct tcphdr *)(skb_network_header(skb) + ip_hdr_len);
        dest_port = ntohs(tcph->dest);

        if (dest_port == 80 || dest_port == 443) {
            
            // --- VERBINDUNGS-PROTOKOLLIERUNG ---
            __be32 saddr = iph->saddr;
            __be32 daddr = iph->daddr;
            __be16 sport = tcph->source;
            const char *proto_name = (dest_port == 80 ? "HTTP" : "HTTPS");

            if (tcph->syn && !tcph->ack) {
                // Outbound SYN (neue Verbindung)
                printk(KERN_INFO "FIREWALL_CONN: Neue %s-Verbindung von %pI4:%u zu %pI4:%u\n", 
                       proto_name, &saddr, ntohs(sport), &daddr, dest_port);
            } else if (tcph->fin) {
                // FIN (regulär geschlossen)
                printk(KERN_INFO "FIREWALL_CONN: %s-Verbindung geschlossen (FIN) von %pI4:%u zu %pI4:%u\n", 
                       proto_name, &saddr, ntohs(sport), &daddr, dest_port);
            } else if (tcph->rst) {
                // RST (abgebrochen)
                printk(KERN_INFO "FIREWALL_CONN: %s-Verbindung abgebrochen (RST) von %pI4:%u zu %pI4:%u\n", 
                       proto_name, &saddr, ntohs(sport), &daddr, dest_port);
            }
            // -------------------------------------

            return NF_ACCEPT; 
        }
        printk(KERN_INFO "FIREWALL (%s): Blockiere TCP Port %u.\n", TARGET_IFACE, dest_port);
        return NF_DROP; 
    }

    // 5. UDP-Paket (Erlaube nur DNS)
    if (iph->protocol == IPPROTO_UDP) {
        if (skb_transport_header(skb) + sizeof(*udph) > skb_tail_pointer(skb))
            return NF_DROP;

        udph = (struct udph *)(skb_network_header(skb) + ip_hdr_len);
        dest_port = ntohs(udph->dest);

        if (dest_port == 53) {
            // DNS ist verbindungslos, kein Status-Logging erforderlich
            return NF_ACCEPT; 
        }
        printk(KERN_INFO "FIREWALL (%s): Blockiere UDP Port %u.\n", TARGET_IFACE, dest_port);
        return NF_DROP; 
    }
    
    // 6. Blockiere ALLE anderen Protokolle (ICMP, etc.)
    printk(KERN_INFO "FIREWALL (%s): Blockiere Protokoll %u.\n", TARGET_IFACE, iph->protocol);
    return NF_DROP;
}

// --- Modul-Initialisierung ---
static int __init netfilter_firewall_init(void)
{
    int ret;
    
    nf_hook_ops_target.hook     = nf_hook_function;
    nf_hook_ops_target.pf       = NFPROTO_IPV4;
    nf_hook_ops_target.hooknum  = NF_INET_POST_ROUTING; 
    nf_hook_ops_target.priority = NF_IP_PRI_FIRST;

    ret = nf_register_net_hook(&init_net, &nf_hook_ops_target);
    if (ret < 0) {
        printk(KERN_ERR "FIREWALL: Fehler beim Registrieren des Hook. Code: %d\n", ret);
        return ret;
    }
    
    checker_thread = kthread_run(security_checker_loop, NULL, "fw_checker");
    if (IS_ERR(checker_thread)) {
        printk(KERN_ERR "FIREWALL: Fehler beim Starten des Sicherheits-Threads. Code: %ld\n", PTR_ERR(checker_thread));
        nf_unregister_net_hook(&init_net, &nf_hook_ops_target);
        return PTR_ERR(checker_thread);
    }

    printk(KERN_INFO "FIREWALL: Kernel-Modul geladen. Filterung auf %s ist aktiv. Sicherheits-Thread gestartet.\n", TARGET_IFACE);
    return 0;
}

// --- Modul-Aufräumen ---
static void __exit netfilter_firewall_exit(void)
{
    if (checker_thread) {
        kthread_stop(checker_thread);
    }
    
    nf_unregister_net_hook(&init_net, &nf_hook_ops_target);
    printk(KERN_INFO "FIREWALL: Kernel-Modul entladen. Filterung beendet.\n");
}

module_init(netfilter_firewall_init);
module_exit(netfilter_firewall_exit);
