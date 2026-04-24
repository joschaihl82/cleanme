#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <netinet/tcp.h>
#include <netinet/udp.h>
#include <arpa/inet.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>

#define BUF_SIZE 65536 

// Ziel-Interface für die Filterung (hartkodiert, da es ohne Kernel-API nicht im Payload ist)
#define TARGET_INTERFACE "wlp0s20f3" 
// HINWEIS: Raw Sockets können oft nicht nach ausgehendem Interface filtern!
// Dieser Filter ist nur logisch!

void prozessiere_paket(unsigned char* buffer, int size) {
    // Wenn das Paket zu klein ist, ignorieren
    if (size < sizeof(struct iphdr)) return;

    struct iphdr *iph = (struct iphdr*)buffer; 
    unsigned int ip_header_len = iph->ihl * 4;
    u_int16_t dest_port = 0;
    int accepted = 0;

    // Wir interessieren uns nur für TCP und UDP
    if (iph->protocol == IPPROTO_TCP) {
        if (size < ip_header_len + sizeof(struct tcphdr)) return;
        struct tcphdr *tcph = (struct tcphdr*)(buffer + ip_header_len);
        dest_port = ntohs(tcph->dest);
        
        if (dest_port == 80 || dest_port == 443) {
            accepted = 1;
        }

    } else if (iph->protocol == IPPROTO_UDP) {
        if (size < ip_header_len + sizeof(struct udphdr)) return;
        struct udphdr *udph = (struct udphdr *)(buffer + ip_header_len);
        dest_port = ntohs(udph->dest);
        
        if (dest_port == 53) {
            accepted = 1;
        }
    }

    if (accepted) {
        printf("[AKZEPTIERT] %s -> %s | Port: %u | Protokoll: %s\n", 
               inet_ntoa(*(struct in_addr*)&iph->saddr),
               inet_ntoa(*(struct in_addr*)&iph->daddr),
               dest_port,
               (iph->protocol == IPPROTO_TCP) ? "TCP" : "UDP");
    } else if (dest_port != 0) {
        printf("[BLOCKIERT]  %s -> %s | Port: %u | Protokoll: %s\n", 
               inet_ntoa(*(struct in_addr*)&iph->saddr),
               inet_ntoa(*(struct in_addr*)&iph->daddr),
               dest_port,
               (iph->protocol == IPPROTO_TCP) ? "TCP" : "UDP");
    }
}

int main(int argc, char **argv) {
    int sock_raw;
    int size;
    unsigned char *buffer = (unsigned char *)malloc(BUF_SIZE);

    // Erstellt einen Raw Socket, um alle eingehenden IP-Pakete zu lesen
    // Root-Rechte erforderlich!
    sock_raw = socket(AF_INET, SOCK_RAW, IPPROTO_IP);
    if (sock_raw < 0) {
        perror("Fehler beim Erstellen des Raw Sockets (Root-Rechte benötigt)");
        free(buffer);
        return 1;
    }

    printf("Raw Socket Sniffer gestartet. Logische Filterung aktiv.\n");
    printf("WARNUNG: Dieses Programm blockiert den Kernel-Stack NICHT aktiv.\n");

    while (1) {
        size = recvfrom(sock_raw, buffer, BUF_SIZE, 0, NULL, NULL);
        if (size < 0) {
            if (errno == EINTR) continue; // Bei Interrupt weitermachen
            perror("Fehler beim Empfangen des Pakets");
            break;
        }
        prozessiere_paket(buffer, size);
    }

    close(sock_raw);
    free(buffer);
    return 0;
}

