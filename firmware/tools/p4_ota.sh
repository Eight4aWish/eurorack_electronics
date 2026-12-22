#!/bin/sh
# Send a P4 app to the board over Wi-Fi, then show what it is running.
#   firmware/tools/p4_ota.sh firmware/p4_gesture/build_dark/p4_gesture.bin [host]
# The host defaults to health.local. The key comes from firmware/components/p4_ota/secrets.h (gitignored).
set -e
BIN=${1:?usage: p4_ota.sh path/to/app.bin [host]}
HOST=${2:-health.local}
SECRETS="$(dirname "$0")/../components/p4_ota/secrets.h"
KEY=$(sed -n 's/^#define P4_OTA_KEY *"\(.*\)"/\1/p' "$SECRETS")
[ -n "$KEY" ] || { echo "no P4_OTA_KEY in $SECRETS"; exit 1; }
echo "sending $(basename "$BIN") ($(wc -c < "$BIN" | tr -d ' ') bytes) to $HOST"
curl -sS --fail-with-body --max-time 300 -H "X-OTA-Key: $KEY" -H "Content-Type: application/octet-stream" \
     --data-binary @"$BIN" "http://$HOST/update"
echo "waiting for it to restart and rejoin Wi-Fi"
i=0
until curl -sS --max-time 3 "http://$HOST/" 2>/dev/null; do
    i=$((i + 1)); [ $i -lt 30 ] || { echo "no answer after 60 s: restart it by hand; if it still doesn't answer, a power cycle goes back to the previous app"; exit 1; }
    sleep 2
done
