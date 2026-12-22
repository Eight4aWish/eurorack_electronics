# p4_ota (parked, not working yet)

Over-the-air updates for the P4 apps, so new firmware needn't go over the USB-C lead. Parked by David on 2026-12-22
("we will use usbc"); nothing uses it yet. USB-C flashing is the way for now.

What it does, once it works: joins Wi-Fi through the board's ESP32-C6 (esp_hosted over SDIO), answers at
`health.local`, takes a new app image by HTTP POST to `/update` (with the `X-OTA-Key` header from `secrets.h`,
gitignored; template `secrets.h.example`), and keeps an update only once its own server is up again, so an update is
kept only if it can take the next one. `secrets.h` holds a list of networks, tried in order: David's are PLUSNET-KZC3HT
(preferred) then BAGHURST2 (fallback). It moves on when a network isn't found or fails three times, starts from the
top again after a restart, and skips an entry with no password. It sets the country to GB. `firmware/tools/p4_ota.sh` sends a build from the Mac. An app needs the
two-slot partition table (`ota_0`, `ota_1`, 12 MB each, plus `otadata`) and `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE`,
flashed once over USB.

**Where it stopped (2026-12-22, the P4 off Health, on USB-C):**
- The C6 starts, and control messages pass both ways: it sees David's 2.4 GHz network (channel 1, about -54 dBm,
  WPA2), joins it within about 3 s, and reports disconnects. But no IP address ever arrives (60 s watched): network
  traffic doesn't get through.
- The C6 runs Waveshare's factory firmware, which reports esp_hosted version 0.0.0. esp_hosted 3.1.0 (host) said
  "major version mismatch — OTA coprocessor from host"; 2.12.0 said "Upgrade co-proc to avoid RPC timeouts". Both gave
  the same result. Waveshare's factory P4 app (esp-brookesia, built 2026-06-04 with ESP-IDF 5.5.4; backup in
  `~/esp/backups/`) was built with an older host whose version isn't known.
- **Not the region.** David's networks were on 2.4 GHz channels 1 (BAGHURST2, about -54 dBm at the bench) and 11
  (PLUSNET-KZC3HT, -68), both inside ESP-IDF's default world-safe range (1-11). It now sets
  the country to GB anyway, as ClkLinkRec does, so a router that moves to channel 12 or 13 stays easy to join
  (compiled, not yet run).
- **Next, if picked up:** update the C6 to esp_hosted slave firmware matching the host (esp_hosted can do this from
  the P4 over SDIO; the C6's UART pads, IO9/GND/RXD/TXD by the USB socket, are the way back if that fails), or find
  the host version Waveshare used.
