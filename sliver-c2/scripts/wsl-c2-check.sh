#!/usr/bin/env bash
# verify sliver-server is up in WSL and reachable
set -euo pipefail
echo "[+] wsl ip:"
ip -4 addr show eth0 | awk '/inet /{print $2}'
echo "[+] sliver-server status:"
pgrep -a sliver-server || echo "[-] sliver-server not running — start it: sliver-server"
echo "[+] ports listening on 443:"
ss -ltnp 2>/dev/null | grep ':443' || echo "[-] nothing on :443"
echo "[+] test local beacon reach:"
timeout 2 bash -c 'echo > /dev/tcp/127.0.0.1/443' 2>/dev/null && echo "[+] :443 open locally" || echo "[-] :443 closed locally"