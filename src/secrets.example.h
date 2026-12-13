// Build-time credentials for ADVhome.
//
// Copy this file to src/secrets.h and fill in your values. src/secrets.h is
// git-ignored, so it never gets committed. On boot, every non-empty value here
// overrides what is stored on the device (and is written to flash only when it
// differs). Leave a value empty to use the on-device setup flow for it instead.
// The firmware also builds without src/secrets.h.
#pragma once

#define SECRET_WIFI_SSID ""
#define SECRET_WIFI_PASSWORD ""
#define SECRET_HA_URL "http://homeassistant.local:8123"
#define SECRET_HA_TOKEN ""
