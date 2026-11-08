# discover.py — phase 1, blind ARP sweep /24 + TCP probe :22
import ipaddress
import socket
from scapy.all import ARP, Ether, srp, conf

import config

_seen: set[str] = set()
_hosts: list[dict] = []


def _self_ip(iface: str) -> str:
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        # no traffic, just resolves route iface
        s.connect(("8.8.8.8", 80))
        return s.getsockname()[0]
    finally:
        s.close()


def arp_sweep(iface: str, timeout_s: int = 2) -> list[dict]:
    """Full /24 ARP sweep. Returns live neighbors except gateway + self."""
    self_ip = _self_ip(iface)
    net = ipaddress.ip_network(f"{self_ip}/24", strict=False)

    _seen.add(self_ip)
    _seen.add(config.LAB_GATEWAY)

    print(f"[discover] self={self_ip} gw={config.LAB_GATEWAY} iface={iface}")

    pkt = Ether(dst="ff:ff:ff:ff:ff:ff") / ARP(pdst=str(net))
    answered, _ = srp(pkt, iface=iface, timeout=timeout_s, verbose=False)

    for _, rcv in answered:
        ip = rcv.psrc
        mac = rcv.hwsrc
        if ip in _seen:
            continue
        _seen.add(ip)
        _hosts.append({"ip": ip, "mac": mac, "arp_live": True, "ssh_open": None})

    return _hosts


def probe_ssh(ip: str, port: int = config.SSH_PORT,
              timeout_s: float = config.SCAN_TIMEOUT_MS / 1000.0) -> bool:
    try:
        with socket.create_connection((ip, port), timeout=timeout_s) as s:
            s.settimeout(timeout_s)
            try:
                s.recv(64)  # banner
            except Exception:
                pass
            return True
    except Exception:
        return False


def run(iface: str = config.LAB_IFACE) -> list[dict]:
    hosts = arp_sweep(iface)

    for h in hosts:
        h["ssh_open"] = probe_ssh(h["ip"])

    print("[discover] live hosts:")
    print(f"  {'ip':<16} {'mac':<18} {'arp':<5} {'ssh22':<6}")
    for h in hosts:
        print(f"  {h['ip']:<16} {h['mac']:<18} {int(h['arp_live']):<5} {int(h['ssh_open']):<6}")

    print("[discover] ssh-open set:")
    for h in hosts:
        if h["ssh_open"]:
            print(f"  {h['ip']}")

    return hosts


def hosts() -> list[dict]:
    return _hosts