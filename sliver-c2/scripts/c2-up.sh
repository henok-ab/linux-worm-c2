#!/usr/bin/env bash
# Bring up Sliver C2 in docker.
set -euo pipefail

source .env 2>/dev/null || { echo ".env missing"; exit 1; }

docker compose -f lab/docker-compose.yml up -d

echo "[+] waiting for sliver c2..."
for i in {1..30}; do
  if docker exec worm-c2 sliver-server version >/dev/null 2>&1; then
    echo "[+] c2 up — operator: docker exec -it worm-c2 sliver-server"
    exit 0
  fi
  sleep 1
done
echo "[-] c2 did not come up in 30s"
exit 1