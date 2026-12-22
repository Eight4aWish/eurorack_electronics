#pragma once
#include "esp_err.h"

// Join Wi-Fi through the board's ESP32-C6, answer at <hostname>.local, and take new firmware over HTTP:
//   GET  /        what is running (app, version, build time, partition)
//   POST /update  the new app image (build/<app>.bin), with the X-OTA-Key header from secrets.h
// Runs in its own task, so the caller's start-up isn't held up. An image that arrived by OTA is marked good only
// once this server is up again, so an update is kept only if it can take the next one; until then a power cycle
// goes back to the previous app.
esp_err_t p4_ota_start(const char *hostname);
