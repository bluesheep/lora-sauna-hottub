// Wi-Fi for the hub. Joins the saved network; with none saved, or after 2 min
// unable to join, it opens the setup network LoRa-Hub-Setup with a captive
// portal that lands on the settings page. While in setup it retries the saved
// network every 5 min, and closes the setup network 2 min after joining.
// LoRa reception carries on throughout.
#pragma once
#include <Arduino.h>

const char* const HUB_HOSTNAME = "lora-hub";  // http://lora-hub.local
const char* const SETUP_SSID = "LoRa-Hub-Setup";

void netBegin();
void netLoop();
void netJoin();  // after the Wi-Fi settings change
bool netSetupMode();
// The hub's address on the home network, or "" when not joined.
String netAddress();
// NTP has set the clock.
bool clockSet();
