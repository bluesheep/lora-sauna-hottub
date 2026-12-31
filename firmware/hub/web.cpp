#include "web.h"
#include <Update.h>
#include <WebServer.h>
#include <WiFi.h>
#include <limits.h>
#include <time.h>
#include "history.h"
#include "hub.h"
#include "net.h"
#include "pages.h"
#include "settings.h"
#include "telegram.h"

static WebServer server(80);

const uint32_t UPDATE_WINDOW_MS = 10 * 60 * 1000;
static bool updateOpen = false;
static uint32_t updateOpenedAt;

static const char* b(bool v) { return v ? "true" : "false"; }

static void sendJson(const String& body, int code = 200) {
  server.send(code, "application/json", body);
}

static void sendResult(bool ok, const String& msg) {
  sendJson("{\"ok\":" + String(b(ok)) + ",\"msg\":\"" + jsonEscape(msg) + "\"}", ok ? 200 : 400);
}

static bool allowed() {
  if (cfg.adminPass.isEmpty() || server.authenticate("admin", cfg.adminPass.c_str())) return true;
  server.requestAuthentication(BASIC_AUTH, "LoRa hub");
  return false;
}

// During setup, phones probe a known address to spot a captive portal. Send
// anything not addressed to the hub itself to the settings page.
static bool captive() {
  if (!netSetupMode()) return false;
  String host = server.hostHeader();
  String ap = WiFi.softAPIP().toString();
  if (host == ap || host.startsWith(HUB_HOSTNAME) || host == netAddress()) return false;
  server.sendHeader("Location", "http://" + ap + "/settings");
  server.send(302, "text/plain", "");
  return true;
}

static String tempJson(int16_t cC) { return cC == INT16_MIN ? "null" : String(cC / 100.0f, 2); }

static void handleRoot() {
  if (captive()) return;
  if (cfg.ssid.isEmpty()) {
    server.sendHeader("Location", "/settings");
    server.send(302, "text/plain", "");
    return;
  }
  server.send_P(200, "text/html", STATUS_HTML);
}

static void handleSettingsPage() {
  if (captive() || !allowed()) return;
  server.send_P(200, "text/html", SETTINGS_HTML);
}

// "predict" and, when it is "ok", "eta" in seconds from now.
static String predictJson(const Tracked& t) {
  if (!t.on || t.n.id == NODE_DISPLAY) return "\"predict\":null,\"eta\":null";
  uint32_t s = 0;
  switch (readyIn(t.n.id, s)) {
    case PREDICT_OK: return "\"predict\":\"ok\",\"eta\":" + String(s);
    case PREDICT_FLAT: return "\"predict\":\"flat\",\"eta\":null";
    default: return "\"predict\":\"wait\",\"eta\":null";
  }
}

static void handleStatus() {
  uint32_t ms = millis();
  char buf[640];
  snprintf(buf, sizeof buf,
           "{\"time\":%lu,\"uptime\":%lu,\"build\":\"" __DATE__ " " __TIME__ "\",\"wifi\":{\"ssid\":\"%s\",\"ip\":\"%s\",\"rssi\":%d,"
           "\"setup\":%s},\"telegram\":{\"set\":%s,\"status\":\"%s\"},"
           "\"storage\":{\"used\":%u,\"total\":%u},\"updateSeconds\":%lu,\"nodes\":[",
           clockSet() ? (unsigned long)time(nullptr) : 0UL, (unsigned long)(ms / 1000),
           jsonEscape(cfg.ssid).c_str(), netAddress().c_str(), (int)WiFi.RSSI(), b(netSetupMode()),
           b(!cfg.botToken.isEmpty() && !cfg.chatId.isEmpty()), jsonEscape(telegramStatus()).c_str(),
           historyUsedBytes(), historyTotalBytes(), (unsigned long)webUpdateSecondsLeft());
  String j = buf;
  for (int i = 0; i < TRACKED; i++) {
    const Tracked& t = tracked[i];
    const lora_frame_t& f = t.n.f;
    snprintf(buf, sizeof buf,
             "%s{\"id\":%u,\"name\":\"%s\",\"readyC\":%.1f,\"heard\":%s,\"ago\":%lu,\"on\":%s,"
             "\"temp\":%s,\"batt\":%.3f,\"flags\":%u,\"fault\":%u,\"hoursLeft\":%u,\"rssi\":%.0f,"
             "\"snr\":%.1f,\"since\":%lu,\"readyAt\":%lu,\"startC\":%s,\"peak\":%s,\"frames\":%u,"
             "\"missed\":%u,%s}",
             i ? "," : "", t.n.id, t.n.name, readyC(t.n.id), b(t.n.heard),
             (unsigned long)(t.n.heard ? (ms - t.n.at) / 1000 : 0), b(t.on),
             t.n.heard ? tempJson(f.temp_cC).c_str() : "null", f.batt_mV / 1000.0f, f.flags,
             f.fault, f.session_h, t.rssi, t.snr, (unsigned long)t.s.start,
             (unsigned long)t.s.readyAt, t.on ? tempJson(t.s.startC).c_str() : "null",
             t.on ? tempJson(t.s.peakC).c_str() : "null", t.s.frames, t.s.missed,
             predictJson(t).c_str());
    j += buf;
  }
  sendJson(j + "]}");
}

// ?hours=N. At most one row per unit per step, so a long span stays small;
// session-ending rows are always kept. Rows are [time, node, temp cC, mV, flags].
static void handleHistory() {
  uint32_t hours = constrain(server.arg("hours").toInt(), 1, 24 * 400);
  uint32_t now = time(nullptr);
  uint32_t from = now > hours * 3600 ? now - hours * 3600 : 0;
  uint32_t step = max<uint32_t>(60, hours * 3600 / 1440);
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", "");
  String chunk = "{\"now\":" + String(clockSet() ? now : 0) + ",\"from\":" + String(from) +
                 ",\"step\":" + String(step) + ",\"rows\":[";
  uint32_t lastT[TRACKED + 1] = {};
  bool first = true;
  historyEach(from, [&](const Sample& s) {
    if (s.node < 1 || s.node > TRACKED) return;
    // Loggers send a little under every 60 s, so allow a tenth of a step early.
    if (s.t - lastT[s.node] < step - step / 10 && !(s.flags & FLAG_SESSION_END)) return;
    lastT[s.node] = s.t;
    char row[56];
    snprintf(row, sizeof row, "%s[%lu,%u,%s,%u,%u]", first ? "" : ",", (unsigned long)s.t, s.node,
             s.temp_cC == INT16_MIN ? "null" : String(s.temp_cC).c_str(), s.batt_mV, s.flags);
    first = false;
    chunk += row;
    if (chunk.length() > 1400) {
      server.sendContent(chunk);
      chunk = "";
    }
  });
  server.sendContent(chunk + "]}");
  server.sendContent("");
}

// Every reading as a spreadsheet; ?days=N for the last N days only.
static void handleCsv() {
  uint32_t now = time(nullptr);
  uint32_t days = server.hasArg("days") ? constrain(server.arg("days").toInt(), 1, 3650) : 0;
  uint32_t from = days && now > days * 86400 ? now - days * 86400 : 0;
  server.sendHeader("Content-Disposition", "attachment; filename=lora-history.csv");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/csv", "");
  String chunk = "time,unit,temp_c,battery_v,flags,rssi_dbm,snr_db\n";
  historyEach(from, [&](const Sample& s) {
    if (s.node < 1 || s.node > TRACKED) return;
    time_t t = s.t;
    struct tm tm;
    localtime_r(&t, &tm);
    char when[24], row[96];
    strftime(when, sizeof when, "%Y-%m-%d %H:%M:%S", &tm);
    snprintf(row, sizeof row, "%s,%s,%s,%.3f,%u,%d,%d\n", when, tracked[s.node - 1].n.name,
             s.temp_cC == INT16_MIN ? "" : String(s.temp_cC / 100.0f, 2).c_str(),
             s.batt_mV / 1000.0f, s.flags, s.rssi, s.snr);
    chunk += row;
    if (chunk.length() > 1400) {
      server.sendContent(chunk);
      chunk = "";
    }
  });
  server.sendContent(chunk);
  server.sendContent("");
}

static void handleSessions() {
  String j = "[";
  historyEachSession(50, [&](const SessionRec& r) {
    char row[256];
    snprintf(row, sizeof row,
             "%s{\"node\":%u,\"start\":%lu,\"end\":%lu,\"readyAt\":%lu,\"reason\":\"%s\","
             "\"startC\":%s,\"peak\":%s,\"startV\":%.3f,\"endV\":%.3f,\"frames\":%u,\"missed\":%u}",
             j.length() > 1 ? "," : "", r.node, (unsigned long)r.start, (unsigned long)r.end,
             (unsigned long)r.readyAt, r.endReason == END_LOST ? "lost" : "off",
             tempJson(r.startC).c_str(), tempJson(r.peakC).c_str(), r.startMv / 1000.0f,
             r.endMv / 1000.0f, r.frames, r.missed);
    j += row;
  });
  sendJson(j + "]");
}

static void handleGetSettings() {
  if (!allowed()) return;
  String hint = cfg.botToken.length() > 8 ? "…" + cfg.botToken.substring(cfg.botToken.length() - 4) : "";
  char buf[512];
  snprintf(buf, sizeof buf,
           "{\"ssid\":\"%s\",\"wifiPassSet\":%s,\"adminPassSet\":%s,\"botTokenSet\":%s,"
           "\"tokenHint\":\"%s\",\"chatId\":\"%s\",\"hottubC\":%.1f,\"saunaC\":%.1f,\"rearmC\":%.1f,"
           "\"aStart\":%s,\"aReady\":%s,\"aEnd\":%s,\"aBatt\":%s,\"setup\":%s}",
           jsonEscape(cfg.ssid).c_str(), b(!cfg.wifiPass.isEmpty()), b(!cfg.adminPass.isEmpty()),
           b(!cfg.botToken.isEmpty()), hint.c_str(), jsonEscape(cfg.chatId).c_str(),
           cfg.hottubReadyC, cfg.saunaReadyC, cfg.rearmC, b(cfg.alertStart), b(cfg.alertReady),
           b(cfg.alertEnd), b(cfg.alertBattery), b(netSetupMode()));
  sendJson(buf);
}

// Blank password and token fields keep what is saved.
static void handleSaveSettings() {
  if (!allowed()) return;
  String ssid = server.arg("ssid"), wifiPass = server.arg("wifiPass");
  String adminPass = server.arg("adminPass"), token = server.arg("botToken");
  String chat = server.arg("chatId");
  ssid.trim();
  token.trim();
  chat.trim();
  float hot = server.arg("hottubC").toFloat(), sauna = server.arg("saunaC").toFloat();
  float rearm = server.arg("rearmC").toFloat();
  if (cfg.adminPass.isEmpty() && adminPass.isEmpty())
    return sendResult(false, "Choose an admin password. You will need it to change settings.");
  if (hot < 10 || hot > 45) return sendResult(false, "Hot tub ready temperature: 10 to 45 °C.");
  if (sauna < 10 || sauna > 110) return sendResult(false, "Sauna ready temperature: 10 to 110 °C.");
  if (rearm < 0.5f || rearm > 20) return sendResult(false, "Re-arm drop: 0.5 to 20 °C.");

  bool wifiChanged = ssid != cfg.ssid || !wifiPass.isEmpty();
  cfg.ssid = ssid;
  if (!wifiPass.isEmpty()) cfg.wifiPass = wifiPass;
  if (!adminPass.isEmpty()) cfg.adminPass = adminPass;
  if (!token.isEmpty()) cfg.botToken = token;
  cfg.chatId = chat;
  cfg.hottubReadyC = hot;
  cfg.saunaReadyC = sauna;
  cfg.rearmC = rearm;
  cfg.alertStart = server.arg("aStart") == "1";
  cfg.alertReady = server.arg("aReady") == "1";
  cfg.alertEnd = server.arg("aEnd") == "1";
  cfg.alertBattery = server.arg("aBatt") == "1";
  saveSettings();
  Serial.println("settings saved");
  sendResult(true, wifiChanged && !ssid.isEmpty() ? "Saved. Joining " + ssid + "…" : String("Saved."));
  if (wifiChanged) netJoin();
}

// The token and chat ID typed on the page, or the saved ones when left blank.
static String formToken() {
  String t = server.arg("botToken");
  t.trim();
  return t.isEmpty() ? cfg.botToken : t;
}

static void handleTest() {
  if (!allowed()) return;
  String token = formToken(), chat = server.arg("chatId");
  chat.trim();
  if (chat.isEmpty()) chat = cfg.chatId;
  if (token.isEmpty() || chat.isEmpty()) return sendResult(false, "Enter the bot token and chat ID first.");
  String text = "LoRa hub test message. Status page: http://" + String(HUB_HOSTNAME) + ".local";
  if (!netAddress().isEmpty()) text += " or http://" + netAddress();
  String err = telegramSendNow(token, chat, text);
  sendResult(err.isEmpty(), err.isEmpty() ? String("Sent. Check Telegram.") : "Telegram said: " + err);
}

static void handleChats() {
  if (!allowed()) return;
  String token = formToken();
  if (token.isEmpty()) return sendResult(false, "Enter the bot token first.");
  String err;
  String chats = telegramFindChats(token, err);
  sendJson("{\"chats\":" + chats + ",\"error\":\"" + jsonEscape(err) + "\"}");
}

// Blocks for about 2 s; a LoRa frame arriving meanwhile waits in the radio.
static void handleScan() {
  if (!allowed()) return;
  int n = WiFi.scanNetworks();
  String j = "[";
  for (int i = 0; i < n; i++) {
    String name = "\"" + jsonEscape(WiFi.SSID(i)) + "\"";
    if (WiFi.SSID(i).isEmpty() || j.indexOf(name) >= 0) continue;
    if (j.length() > 1) j += ",";
    j += name;
  }
  WiFi.scanDelete();
  sendJson(j + "]");
}

// Firmware upload. The new image goes to the spare app partition while this one
// keeps running, and the hub switches to it only if it is complete.
// Every hub build holds this text, so a logger's or the display's firmware,
// which would lose this page, is turned away. Its first letter must not recur.
static const char HUB_MARK[] = "lora-hub-firmware";
static size_t markSeen;
static String updateError;
static bool updateDone;

void webAllowUpdate() {
  updateOpen = true;
  updateOpenedAt = millis();
  Serial.println("update: allowed for 10 min");
}

uint32_t webUpdateSecondsLeft() {
  uint32_t open = millis() - updateOpenedAt;
  if (open >= UPDATE_WINDOW_MS) updateOpen = false;
  return updateOpen ? (UPDATE_WINDOW_MS - open + 999) / 1000 : 0;
}

// Why an upload is refused, or "". It needs the admin password or the 10 min
// window. The X-Hub header, which another web site cannot send, stops one using
// a browser on the LAN to upload.
static String updateRefusal() {
  if (server.header("X-Hub").isEmpty()) return "Missing X-Hub header.";
  if (webUpdateSecondsLeft()) return "";
  if (!cfg.adminPass.isEmpty() && server.authenticate("admin", cfg.adminPass.c_str())) return "";
  return "Updates are not allowed now. Double-press PRG on the hub, or use its settings page.";
}

static void handleAllowUpdate() {
  if (!allowed()) return;
  if (cfg.adminPass.isEmpty()) return sendResult(false, "Set an admin password first.");
  if (server.header("X-Hub").isEmpty()) return sendResult(false, "Missing X-Hub header.");
  webAllowUpdate();
  sendResult(true, "Updates allowed for 10 minutes, without the password.");
}

static void handleUpdateData() {
  if (!server.header("Content-Type").startsWith("multipart/form-data")) return;  // no upload() then
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    updateDone = false;
    markSeen = 0;
    updateError = updateRefusal();
    if (updateError.isEmpty() && !Update.begin(UPDATE_SIZE_UNKNOWN)) updateError = Update.errorString();
    Serial.printf("update: %s\n", updateError.isEmpty() ? "receiving" : updateError.c_str());
  } else if (!updateError.isEmpty()) {
    return;
  } else if (up.status == UPLOAD_FILE_WRITE) {
    for (size_t i = 0; i < up.currentSize && markSeen < sizeof HUB_MARK - 1; i++) {
      if (up.buf[i] == HUB_MARK[markSeen]) markSeen++;
      else markSeen = up.buf[i] == HUB_MARK[0];
    }
    if (Update.write(up.buf, up.currentSize) != up.currentSize) updateError = Update.errorString();
  } else if (up.status == UPLOAD_FILE_END) {
    if (markSeen < sizeof HUB_MARK - 1) updateError = "That is not hub firmware.";
    else if (Update.end(true)) updateDone = true;
    else updateError = Update.errorString();
  } else {
    updateError = "The upload was cut off.";
  }
  if (!updateError.isEmpty()) Update.abort();
}

static void handleUpdate() {
  bool done = updateDone;
  String err = updateError;
  updateDone = false;
  updateError = "";
  if (!done && err.isEmpty()) err = updateRefusal();
  if (!done) return sendResult(false, err.isEmpty() ? String("No file received.") : err);
  sendResult(true, "Installed. Restarting…");
  Serial.println("update: installed, restarting");
  delay(1000);
  ESP.restart();
}

void webBegin() {
  static const char* headers[] = {"X-Hub", "Content-Type"};
  server.collectHeaders(headers, 2);
  server.on("/", HTTP_GET, handleRoot);
  server.on("/settings", HTTP_GET, handleSettingsPage);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/history", HTTP_GET, handleHistory);
  server.on("/api/sessions", HTTP_GET, handleSessions);
  server.on("/history.csv", HTTP_GET, handleCsv);
  server.on("/api/settings", HTTP_GET, handleGetSettings);
  server.on("/api/settings", HTTP_POST, handleSaveSettings);
  server.on("/api/test", HTTP_POST, handleTest);
  server.on("/api/chats", HTTP_POST, handleChats);
  server.on("/api/update", HTTP_POST, handleUpdate, handleUpdateData);
  server.on("/api/allow-update", HTTP_POST, handleAllowUpdate);
  server.on("/api/scan", HTTP_GET, handleScan);
  server.onNotFound([] {
    if (!captive()) server.send(404, "text/plain", "Not found");
  });
  server.begin();
}

void webLoop() { server.handleClient(); }
