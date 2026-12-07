#!/usr/bin/env bash
# Tear down Sliver C2 and wipe volumes.
set -euo pipefail
docker compose -f lab/docker-compose.yml down -v
echo "[+] c2 down, volumes wiped"