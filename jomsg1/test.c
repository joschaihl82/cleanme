#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/time.h>
#include <errno.h>

// timeout in seconds for socket send/recv operations
#define TIMEOUT_SECONDS 1

typedef struct {
    char host[256];
    int port;
} server_info;

int test_connection(const char *hostname, int port) {
    int sockfd;
    struct addrinfo hints, *servinfo, *p;
    int rv;
    char port_str[6]; // enough for ports up to 65535 + NUL

    snprintf(port_str, sizeof(port_str), "%d", port);

    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_UNSPEC;     // IPv4 or IPv6
    hints.ai_socktype = SOCK_STREAM; // TCP stream socket

    if ((rv = getaddrinfo(hostname, port_str, &hints, &servinfo)) != 0) {
        fprintf(stderr, "getaddrinfo(%s:%s) failed: %s\n", hostname, port_str, gai_strerror(rv));
        return 0;
    }

    for (p = servinfo; p != NULL; p = p->ai_next) {
        sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (sockfd == -1) {
            continue;
        }

        struct timeval timeout;
        timeout.tv_sec = TIMEOUT_SECONDS;
        timeout.tv_usec = 0;

        // set send/receive timeouts
        setsockopt(sockfd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
        setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

        if (connect(sockfd, p->ai_addr, p->ai_addrlen) != -1) {
            close(sockfd);
            freeaddrinfo(servinfo);
            return 1; // success
        }

        // optional: print why connect failed for debugging
        // fprintf(stderr, "connect to %s:%d failed: %s\n", hostname, port, strerror(errno));

        close(sockfd);
    }

    freeaddrinfo(servinfo);
    return 0; // failure
}

const char *server_list_str[] = {
    "01337.io:5222", "01337.ru:5222", "0day.im:5222", "0day.la:5222", "0nl1ne.at:5222", "4nuts.de:5222", "5222.de:5222", "07f.de:5222", "aegir.tech:5222", "agilim.de:5222", "anoxinon.me:5222", "aszlig.net:5222", "bitquell.de:5222", "blah.im:5222", "boese-ban.de:5222", "chat.sum7.eu:5222", "chatpointcharly.de:5222", "chatterboxtown.us:5222", "ch3kr.net:5222", "climm.org:5222", "coniuncte.de:5222", "conversations.im:5222", "crab.im:5222", "cypherpunks.it:5222", "deshalbfrei.org:5222", "dismail.de:5222", "draugr.de:5222", "egbers.info:5222", "fnord.im:5222", "freifunk.im:5222", "fritz-elfert.de:5222", "hell.la:5222", "hookipa.net:5222", "hot-chilli.eu:5222", "hot-chilli.net:5222", "im.hot-chilli.eu:5222", "im.hot-chilli.net:5222", "ignite-realtime.org:5222", "jab.im:5222", "jabb3r.de:5222", "jabb3r.org:5222", "jabber-br.org:5222", "jabber-hosting.de:5222", "jabber.de:5222", "jabber.hot-chilli.eu:5222", "jabber.hot-chilli.net:5222", "jabber.tcpreset.net:5222", "jabber.today:5222", "jabber.uk:5222", "jabbers.one:5222", "jabberwiki.de:5222", "jabbxi.de:5222", "jabjab.de:5222", "laberzentrale.de:5222", "magicbroccoli.de:5222", "monocles.de:5222", "nixnet.services:5222", "pimux.de:5222", "rows.im:5222", "schwatzi.de:5222", "steinzimmer.de:5222", "trashserver.net:5222", "ybgood.de:5222", "yax.im:5222", "xmpp.de:5222", "xmpp-hosting.de:5222", "xmpp.is:5222", "zom.im:5222", "jabber.calyxinstitute.org:5222", "chat.between-us.online:5222", "jabber.fischeremail.de:5222", "jabber.juze-cr.de:5222", "jabber.luks.uni-hannover.de:5222", "jabber.strato.de:5222", "jabber-germany.de:5222", "chat.diginex.eu:5222", "jabber.ccc.de:5222", "jabber.metal-crew.de:5222", "jabber.fritz-elfert.de:5222", "jabber.nerdica.net:5222", "jabber.windfluechter.org:5222", "xmpp.social:5222", "ubuntu-jabber.net:5222", "verdammung.org:5222", "xabber.de:5222", "planetjabber.de:5222", "jabberforum.de:5222", "pad7.de:5222", "bangpath.net:5222", "nerdculture.de:5222", "nerdwind.de:5222", "jabber.hot-chilli.im:5222", "openim.de:5222", "openim.eu:5222", "xmpp.online:5222", "jabber.lisp.de:5222", "jabber.schuetz-net.de:5222", "jabber.debin.net:5222", "jabber.systemli.org:5222", "tchncs.de:5222", "wiuwiu.de:5222", "bommboo.de:5222", "worlio.com:5222", "jabber.jitsi.net:5222", "jabber.kjs.net:5222", "xmpp.tk:5222", "xmpp.zone:5222", "xmpp.earth:5222", "xmpp.eco.br:5222", "xmpp.party:5222", "xmpp.sh:5222"
};
const int num_servers = sizeof(server_list_str) / sizeof(server_list_str[0]);

int main(void) {
    server_info servers[num_servers];
    int i;

    for (i = 0; i < num_servers; i++) {
        char *temp = strdup(server_list_str[i]);
        if (!temp) {
            fprintf(stderr, "strdup failed\n");
            return 1;
        }
        char *colon = strchr(temp, ':');
        if (colon != NULL) {
            *colon = '\0';
            strncpy(servers[i].host, temp, sizeof(servers[i].host) - 1);
            servers[i].host[sizeof(servers[i].host) - 1] = '\0';
            servers[i].port = atoi(colon + 1);
        } else {
            strncpy(servers[i].host, temp, sizeof(servers[i].host) - 1);
            servers[i].host[sizeof(servers[i].host) - 1] = '\0';
            servers[i].port = 5222;
        }
        free(temp);
    }

    printf("testing %d xmpp servers...\n", num_servers);
    printf("only working (listening on port 5222) servers will be listed.\n\n");

    printf("working servers:\n");
    printf("------------------------\n");

    for (i = 0; i < num_servers; i++) {
        if (test_connection(servers[i].host, servers[i].port)) {
            printf("%s:%d\n", servers[i].host, servers[i].port);
        }
    }

    printf("------------------------\n");
    printf("test complete.\n");

    return 0;
}

