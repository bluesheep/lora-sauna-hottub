#include "net.h"
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include <time.h>
#include "settings.h"

const char* const TZ_LONDON = "GMT0BST,M3.5.0/1,M10.5.0";
const uint32_t JOIN_TIMEOUT_MS = 2 * 60 * 1000;
const uint32_t SETUP_RETRY_MS = 5 * 60 * 1000;
const uint32_t AP_LINGER_MS = 2 * 60 * 1000;  // so the phone can read where the hub went

static DNSServer dns;
static bool apOn = false;
static bool joined = false;
static bool mdnsOn = false;
static uint32_t downSince = 0;  // millis() the link went down, or the last join was asked for
static uint32_t joinedAt = 0;
static uint32_t lastTry = 0;

static void tryJoin() {
  if (cfg.ssid.isEmpty()) return;
  Serial.printf("wifi: joining %s\n", cfg.ssid.c_str());
  WiFi.begin(cfg.ssid.c_str(), cfg.wifiPass.c_str());
  lastTry = millis();
}

static void startAp() {
  Serial.printf("wifi: opening %s\n", SETUP_SSID);
  // Constant retries would drag the setup network's channel about; retry on a timer instead.
  WiFi.setAutoReconnect(false);
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(SETUP_SSID);
  dns.start(53, "*", WiFi.softAPIP());  // every name resolves to the hub: the captive portal
  apOn = true;
  lastTry = millis();
}

static void stopAp() {
  Serial.printf("wifi: closing %s\n", SETUP_SSID);
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  apOn = false;
}

void netBegin() {
  WiFi.persistent(false);  // credentials live in the hub's own settings
  WiFi.setHostname(HUB_HOSTNAME);
  WiFi.mode(WIFI_STA);
  configTzTime(TZ_LONDON, "pool.ntp.org", "time.google.com");
  downSince = millis();
  if (cfg.ssid.isEmpty()) startAp();
  else tryJoin();
}

void netJoin() {
  WiFi.disconnect();
  downSince = millis();
  tryJoin();
}

void netLoop() {
  uint32_t now = millis();
  bool up = WiFi.status() == WL_CONNECTED;
  if (up && !joined) {
    joined = true;
    joinedAt = now;
    WiFi.setAutoReconnect(true);
    Serial.printf("wifi: joined %s as %s\n", cfg.ssid.c_str(), WiFi.localIP().toString().c_str());
    if (!mdnsOn && MDNS.begin(HUB_HOSTNAME)) {
      MDNS.addService("http", "tcp", 80);
      mdnsOn = true;
    }
  } else if (!up && joined) {
    joined = false;
    downSince = now;
    Serial.println("wifi: link lost");
  }

  if (apOn) {
    dns.processNextRequest();
    if (joined && now - joinedAt > AP_LINGER_MS) stopAp();
    else if (!joined && now - lastTry > SETUP_RETRY_MS && WiFi.softAPgetStationNum() == 0) tryJoin();
  } else if (!joined && now - downSince > JOIN_TIMEOUT_MS) {
    startAp();
  }
}

bool netSetupMode() { return apOn; }

String netAddress() { return joined ? WiFi.localIP().toString() : ""; }

bool clockSet() { return time(nullptr) > 1700000000; }
