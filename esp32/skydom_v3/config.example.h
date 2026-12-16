// Skydom - your private settings.
// This file is in .gitignore. NEVER commit it.
#pragma once

// ---------- Wi-Fi ----------
// eduroam will NOT work on the ESP32 (it needs a username login).
#define WIFI_SSID     "your-wifi-name"
#define WIFI_PASSWORD "your-wifi-password"

// ---------- MQTT (CASA broker) ----------
#define MQTT_HOST     "mqtt.cetools.org"
#define MQTT_PORT     1883
#define MQTT_USER     ""
#define MQTT_PASS     ""
// Must match what the AR page subscribes to. Agree this with Aubree.
#define MQTT_PREFIX   "student/CASA0019/skydom"

// ---------- NFC records ----------
// Not fitted. Unused while readSite() reads the toggle. Leave them.
#define UID_QEOP   "04:00:00:00:00:00:00"
#define UID_DOCKS  "04:00:00:00:00:00:00"

// ---------- Flight data relay ----------
// CE-Hub-Student blocks the flight APIs, so the AR page relays them through a
// free Cloudflare Worker (source: ar/proxy-worker.js in the repo). The ESP32
// uses the same one. It tries each API direct first and falls back to this.
#define FLIGHT_PROXY  "https://skydom-flights.namitas-ed.workers.dev/?url="
