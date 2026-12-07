// discover.c — phase 1, blind ARP sweep /24.
// No target list. Gateway known. Self filtered. De-dup everything.

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <errno.h>
#include <time.h>
#include <pthread.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <netinet/if_ether.h>
#include <linux/if_packet.h>
#include <linux/if_arp.h>
#include <sys/time.h>

#include "../config.h"

static const char *GATEWAY_IP = "192.168.181.1";

typedef struct {
    char ip[INET_ADDRSTRLEN];
    uint8_t mac[6];
    int arp_live;
    int ssh_open;
} host_t;

static host_t  g_hosts[300];
static size_t  g_host_count = 0;
static uint32_t g_self_ip = 0;
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;

// FNV-1a de-dup
#define DEDUP_MAX 512
static uint64_t g_seen[DEDUP_MAX];
static size_t   g_seen_n = 0;

static uint64_t fnv1a(const char *s) {
    uint64_t h = 1469598103934665603ULL;
    for (; *s; s++) { h ^= (uint8_t)*s; h *= 1099511628211ULL; }
    return h;
}

static int seen_or_add(const char *ip) {
    uint64_t h = fnv1a(ip);
    pthread_mutex_lock(&g_lock);
    for (size_t i = 0; i < g_seen_n; i++)
        if (g_seen[i] == h) { pthread_mutex_unlock(&g_lock); return 1; }
    if (g_seen_n < DEDUP_MAX) g_seen[g_seen_n++] = h;
    pthread_mutex_unlock(&g_lock);
    return 0;
}

// ---------- ARP ----------
static int open_arp_socket(const char *ifname) {
    int fd = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ARP));
    if (fd < 0) return -1;
    struct sockaddr_ll sll = {0};
    sll.sll_family   = AF_PACKET;
    sll.sll_protocol = htons(ETH_P_ARP);
    sll.sll_ifindex  = (int)if_nametoindex(ifname);
    if (!sll.sll_ifindex) { close(fd); return -1; }
    if (bind(fd, (struct sockaddr *)&sll, sizeof(sll)) < 0) { close(fd); return -1; }
    return fd;
}

static int get_iface_ipv4(const char *ifname, uint32_t *ip_out) {
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) return -1;
    struct ifreq ifr = {0};
    strncpy(ifr.ifr_name, ifname, IFNAMSIZ - 1);
    if (ioctl(fd, SIOCGIFADDR, &ifr) < 0) { close(fd); return -1; }
    *ip_out = ((struct sockaddr_in *)&ifr.ifr_addr)->sin_addr.s_addr;
    close(fd);
    return 0;
}

static int get_iface_mac(const char *ifname, uint8_t mac[6]) {
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) return -1;
    struct ifreq ifr = {0};
    strncpy(ifr.ifr_name, ifname, IFNAMSIZ - 1);
    if (ioctl(fd, SIOCGIFHWADDR, &ifr) < 0) { close(fd); return -1; }
    memcpy(mac, ifr.ifr_hwaddr.sa_data, 6);
    close(fd);
    return 0;
}

static void send_arp_request(int fd, const char *ifname,
                             const uint8_t src_mac[6], uint32_t src_ip,
                             uint32_t target_ip) {
    uint8_t buf[42] = {0};
    struct ethhdr *eth = (struct ethhdr *)buf;
    struct ether_arp *arp = (struct ether_arp *)(buf + sizeof(struct ethhdr));

    memset(eth->h_dest, 0xff, 6);
    memcpy(eth->h_source, src_mac, 6);
    eth->h_proto = htons(ETH_P_ARP);

    arp->arp_hrd = htons(ARPHRD_ETHER);
    arp->arp_pro = htons(ETH_P_IP);
    arp->arp_hln = 6;
    arp->arp_pln = 4;
    arp->arp_op  = htons(ARPOP_REQUEST);

    memcpy(arp->arp_sha, src_mac, 6);
    memcpy(arp->arp_spa, &src_ip, 4);
    memset(arp->arp_tha, 0, 6);
    memcpy(arp->arp_tpa, &target_ip, 4);

    struct sockaddr_ll sll = {0};
    sll.sll_family  = AF_PACKET;
    sll.sll_ifindex = (int)if_nametoindex(ifname);
    sll.sll_halen   = 6;
    memset(sll.sll_addr, 0xff, 6);
    sendto(fd, buf, sizeof(buf), 0, (struct sockaddr *)&sll, sizeof(sll));
}

static void drain_arp_replies(int fd, int ms) {
    struct timeval tv = { ms / 1000, (ms % 1000) * 1000 };
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    uint8_t buf[128];
    time_t deadline = time(NULL) + (ms / 1000) + 1;

    while (time(NULL) <= deadline) {
        ssize_t n = recv(fd, buf, sizeof(buf), 0);
        if (n < (ssize_t)(sizeof(struct ethhdr) + sizeof(struct ether_arp))) break;

        struct ether_arp *arp = (struct ether_arp *)(buf + sizeof(struct ethhdr));
        if (ntohs(arp->arp_op) != ARPOP_REPLY) continue;

        uint32_t spa = 0;
        memcpy(&spa, arp->arp_spa, 4);

        if (spa == g_self_ip) continue;             // skip self
        char ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &spa, ip, sizeof(ip));
        if (strcmp(ip, GATEWAY_IP) == 0) continue; // skip gateway
        if (seen_or_add(ip)) continue;

        pthread_mutex_lock(&g_lock);
        if (g_host_count < sizeof(g_hosts)/sizeof(g_hosts[0])) {
            host_t *h = &g_hosts[g_host_count++];
            snprintf(h->ip, sizeof(h->ip), "%s", ip);
            memcpy(h->mac, arp->arp_sha, 6);
            h->arp_live = 1;
            h->ssh_open = -1;
        }
        pthread_mutex_unlock(&g_lock);
    }
}

// ---------- SSH probe ----------
typedef struct { char ip[INET_ADDRSTRLEN]; int result; } probe_arg_t;

static void *probe_22(void *arg) {
    probe_arg_t *p = (probe_arg_t *)arg;
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) { p->result = 0; return NULL; }

    struct timeval tv = { SCAN_TIMEOUT_MS / 1000,
                          (SCAN_TIMEOUT_MS % 1000) * 1000 };
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    struct sockaddr_in sa = {0};
    sa.sin_family = AF_INET;
    sa.sin_port   = htons(SSH_PORT);
    inet_pton(AF_INET, p->ip, &sa.sin_addr);

    int r = connect(fd, (struct sockaddr *)&sa, sizeof(sa));
    if (r == 0) {
        char banner[64] = {0};
        recv(fd, banner, sizeof(banner) - 1, 0);
        p->result = 1;
    } else {
        p->result = 0;
    }
    close(fd);
    return NULL;
}

// ---------- driver ----------
int discover_run(const char *ifname) {
    printf("[discover] iface=%s gateway=%s subnet=blind /24\n",
           ifname, GATEWAY_IP);

    if (get_iface_ipv4(ifname, &g_self_ip) < 0) {
        fprintf(stderr, "[discover] no ipv4 on %s\n", ifname); return -1;
    }
    uint8_t src_mac[6];
    if (get_iface_mac(ifname, src_mac) < 0) {
        fprintf(stderr, "[discover] no mac on %s\n", ifname); return -1;
    }

    char self_s[INET_ADDRSTRLEN] = {0};
    inet_ntop(AF_INET, &g_self_ip, self_s, sizeof(self_s));
    printf("[discover] self=%s\n", self_s);
    seen_or_add(self_s);
    seen_or_add(GATEWAY_IP);

    int fd = open_arp_socket(ifname);
    if (fd < 0) {
        fprintf(stderr, "[discover] raw socket failed (need root/CAP_NET_RAW)\n");
        return -1;
    }

    // sweep full /24
    uint32_t base = ntohl(g_self_ip) & 0xFFFFFF00u;
    for (uint32_t h = 1; h < 255; h++) {
        uint32_t tip = htonl(base | h);
        send_arp_request(fd, ifname, src_mac, g_self_ip, tip);
        usleep(1000);   // 1 ms pace — 255 hosts in ~255 ms
    }
    drain_arp_replies(fd, 2000);   // collect for 2 s
    close(fd);

    // probe :22 on every live host
    for (size_t i = 0; i < g_host_count; i++) {
        probe_arg_t *arg = calloc(1, sizeof(*arg));
        snprintf(arg->ip, sizeof(arg->ip), "%s", g_hosts[i].ip);

        pthread_t th;
        pthread_create(&th, NULL, probe_22, arg);
        pthread_join(th, NULL);

        g_hosts[i].ssh_open = arg->result;
        free(arg);
    }

    printf("[discover] live hosts:\n");
    printf("  %-16s %-17s %-5s %-6s\n", "ip", "mac", "arp", "ssh22");
    for (size_t i = 0; i < g_host_count; i++) {
        char mac[18];
        snprintf(mac, sizeof(mac), "%02x:%02x:%02x:%02x:%02x:%02x",
                 g_hosts[i].mac[0], g_hosts[i].mac[1], g_hosts[i].mac[2],
                 g_hosts[i].mac[3], g_hosts[i].mac[4], g_hosts[i].mac[5]);
        printf("  %-16s %-17s %-5d %-6d\n",
               g_hosts[i].ip, mac, g_hosts[i].arp_live, g_hosts[i].ssh_open);
    }

    printf("[discover] ssh-open set:\n");
    for (size_t i = 0; i < g_host_count; i++)
        if (g_hosts[i].ssh_open == 1) printf("  %s\n", g_hosts[i].ip);

    return 0;
}