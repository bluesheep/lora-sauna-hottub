// Hub settings, kept in NVS (Preferences) and edited on the settings page.
// Nothing here is compiled in: Wi-Fi, the admin password and the Telegram bot
// are all entered at runtime (docs/05-firmware.md).
#pragma once
#include <Arduino.h>

struct Settings {
  String ssid, wifiPass;
  String adminPass;  // empty until first setup; then the settings page asks for it
  String botToken, chatId;
  float hottubReadyC = 40;
  float saunaReadyC = 80;
  float rearmC = 2;  // a ready alert re-arms once it falls this far below
  bool alertStart = true, alertReady = true, alertEnd = true, alertBattery = true;
};

extern Settings cfg;

void loadSettings();
void saveSettings();
