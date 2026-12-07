#!/bin/sh
# runs on target, writes proof
echo "$(hostname) pwned $(date -u +%FT%TZ)" >> /tmp/.proof
chmod 777 /tmp/.proof 2>/dev/null