#include "settings.h"
#include <Preferences.h>

Settings cfg;
static Preferences prefs;

void loadSettings() {
  prefs.begin("hub", true);
  cfg.ssid = prefs.getString("ssid", "");
  cfg.wifiPass = prefs.getString("wifiPass", "");
  cfg.adminPass = prefs.getString("adminPass", "");
  cfg.botToken = prefs.getString("botToken", "");
  cfg.chatId = prefs.getString("chatId", "");
  cfg.hottubReadyC = prefs.getFloat("hottubC", 40);
  cfg.saunaReadyC = prefs.getFloat("saunaC", 80);
  cfg.rearmC = prefs.getFloat("rearmC", 2);
  cfg.alertStart = prefs.getBool("aStart", true);
  cfg.alertReady = prefs.getBool("aReady", true);
  cfg.alertEnd = prefs.getBool("aEnd", true);
  cfg.alertBattery = prefs.getBool("aBatt", true);
  prefs.end();
}

void saveSettings() {
  prefs.begin("hub", false);
  prefs.putString("ssid", cfg.ssid);
  prefs.putString("wifiPass", cfg.wifiPass);
  prefs.putString("adminPass", cfg.adminPass);
  prefs.putString("botToken", cfg.botToken);
  prefs.putString("chatId", cfg.chatId);
  prefs.putFloat("hottubC", cfg.hottubReadyC);
  prefs.putFloat("saunaC", cfg.saunaReadyC);
  prefs.putFloat("rearmC", cfg.rearmC);
  prefs.putBool("aStart", cfg.alertStart);
  prefs.putBool("aReady", cfg.alertReady);
  prefs.putBool("aEnd", cfg.alertEnd);
  prefs.putBool("aBatt", cfg.alertBattery);
  prefs.end();
}
