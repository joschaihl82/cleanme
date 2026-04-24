#include <stdio.h>
#include <stdlib.h>

void log(const char *message) {
    printf("\n--- %s ---\n", message);
}

int main() {
    log("Systempakete aktualisieren und Sicherheitswerkzeuge installieren");
    system("apt-get update -y");
    system("apt-get install -y ufw apparmor apparmor-utils iw fail2ban unattended-upgrades lynis");

    log("AppArmor aktivieren und Profile verschärfen");
    system("systemctl enable --now apparmor");
    system("aa-status --loaded-profiles | grep -E '^\\s+\\*' | awk '{print $2}' | xargs -r -n1 aa-enforce");

    log("UFW zurücksetzen und restriktive Regeln setzen");
    system("ufw --force reset");
    system("ufw default deny incoming");
    system("ufw default deny outgoing");

    log("WLAN-Schnittstelle automatisch erkennen");
    system("WIRELESS_IF=$(iw dev | awk '/Interface/ {print $2; exit}')");

    log("UFW-Regeln setzen für essentielle Dienste");
    system("ufw allow in on lo");
    system("ufw allow out on lo");
    system("ufw allow out proto udp to 255.255.255.255 port 67");
    system("ufw allow in proto udp from any port 67 to any port 68");
    system("ufw allow out proto udp to any port 53");
    system("ufw allow out proto tcp to any port 53");
    system("ufw allow out proto udp to any port 123");
    system("ufw allow 22/tcp");

    log("UFW aktivieren");
    system("ufw logging on");
    system("ufw --force enable");

    log("Kernel-Härtung anwenden");
    system("echo 'kernel.kptr_restrict = 2\n"
           "kernel.dmesg_restrict = 1\n"
           "net.ipv4.conf.all.rp_filter = 1\n"
           "net.ipv4.conf.default.rp_filter = 1\n"
           "net.ipv4.conf.all.accept_redirects = 0\n"
           "net.ipv4.conf.default.accept_redirects = 0\n"
           "net.ipv4.conf.all.send_redirects = 0\n"
           "net.ipv4.conf.default.send_redirects = 0\n"
           "net.ipv4.icmp_echo_ignore_broadcasts = 1\n"
           "net.ipv4.icmp_ignore_bogus_error_responses = 1' > /etc/sysctl.d/99-paranoid.conf");
    system("sysctl --system");

    log("Fail2Ban aktivieren");
    system("systemctl enable --now fail2ban");

    log("Automatische Sicherheitsupdates aktivieren");
    system("dpkg-reconfigure -f noninteractive unattended-upgrades");

    log("Lynis installiert. Starte manuell mit: lynis audit system");

    log("AppArmor Status");
    system("aa-status");

    printf("\n✅ Paranoide Absicherung abgeschlossen. System ist maximal restriktiv konfiguriert.\n");
    printf("🔒 SSH, DNS, DHCP und NTP sind erlaubt. Alles andere ist blockiert.\n");
    printf("📋 Für weitere Dienste (z. B. HTTPS): ufw allow out 443/tcp\n");
    printf("🧪 Sicherheits-Audit: lynis audit system\n");

    return 0;
}

