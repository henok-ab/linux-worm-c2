# modules/discover.py — phase 1, TCP-probe mode (WSL seed)
# No ARP. No cap needed. Targets come from config.LAB_TARGETS.

import socket
import config

_hosts: list[dict] = []


def probe_ssh(ip, port=22, timeout_s=0.8):
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.settimeout(timeout_s)
    try:
        s.connect((ip, port))
        s.settimeout(0.5)
        banner = b""
        try:
            banner = s.recv(64)
        except socket.timeout:
            pass
        s.close()
        return banner.startswith(b"SSH-")
    except (socket.timeout, ConnectionRefusedError, OSError):
        return False


def run(iface=None):
    """iface ignored — TCP mode does not need an interface."""
    global _hosts
    print(f"[discover] mode=tcp-probe targets={len(config.LAB_TARGETS)}")

    _hosts = []
    for ip in config.LAB_TARGETS:
        ssh_open = probe_ssh(ip, config.SSH_PORT, config.SCAN_TIMEOUT_MS / 1000.0)
        _hosts.append({
            "ip": ip,
            "mac": "",                    # no ARP in tcp mode
            "arp_live": False,            # no ARP in tcp mode
            "ssh_open": 1 if ssh_open else 0,
        })
        print(f"[discover] {ip} ssh22={'open' if ssh_open else 'closed'}")

    live = [h for h in _hosts if h["ssh_open"]]
    print(f"[discover] ssh-open set ({len(live)}):")
    for h in live:
        print(f"  {h['ip']}")
    return _hosts


def hosts() -> list[dict]:
    return _hosts