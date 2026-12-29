#include "telegram.h"
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <WiFi.h>
#include <time.h>
#include "settings.h"

struct Alert {
  char token[80];
  char chat[32];
  char text[256];
  uint32_t queuedAt;
};

const int QUEUE_LEN = 8;
const uint32_t GIVE_UP_MS = 30 * 60 * 1000;
const uint32_t FIRST_RETRY_MS = 5000, MAX_RETRY_MS = 5 * 60 * 1000;

static QueueHandle_t queue;
static portMUX_TYPE statusLock = portMUX_INITIALIZER_UNLOCKED;
static char status[96] = "Nothing sent yet";

static void setStatus(const char* fmt, ...) {
  char buf[sizeof status];
  va_list args;
  va_start(args, fmt);
  vsnprintf(buf, sizeof buf, fmt, args);
  va_end(args);
  portENTER_CRITICAL(&statusLock);
  memcpy(status, buf, sizeof status);
  portEXIT_CRITICAL(&statusLock);
}

String telegramStatus() {
  char buf[sizeof status];
  portENTER_CRITICAL(&statusLock);
  memcpy(buf, status, sizeof buf);
  portEXIT_CRITICAL(&statusLock);
  return buf;
}

String jsonEscape(const String& s) {
  String out;
  out.reserve(s.length() + 8);
  for (char c : s) {
    if (c == '"' || c == '\\') {
      out += '\\';
      out += c;
    } else if (c == '\n') out += "\\n";
    else if ((uint8_t)c < 0x20) out += ' ';
    else out += c;
  }
  return out;
}

// A string field's raw JSON text, from the first "key":"..." in json.
static String field(const String& json, const char* key) {
  String pat = String("\"") + key + "\":\"";
  int i = json.indexOf(pat);
  if (i < 0) return "";
  i += pat.length();
  int end = i;
  while (end < (int)json.length() && !(json[end] == '"' && json[end - 1] != '\\')) end++;
  return json.substring(i, end);
}

// Calls a Bot API method. Returns the HTTP status, or a negative HTTPClient error.
static int call(const String& token, const char* method, const String& body, String& response) {
  NetworkClientSecure tls;
  tls.useBuiltinCACertBundle();
  HTTPClient http;
  http.setTimeout(10000);
  if (!http.begin(tls, "https://api.telegram.org/bot" + token + "/" + method)) {
    response = "bad URL";
    return -1;
  }
  http.addHeader("Content-Type", "application/json");
  int code = http.POST(body);
  response = code > 0 ? http.getString() : HTTPClient::errorToString(code);
  http.end();
  return code;
}

static int send(const String& token, const String& chat, const String& text, String& err) {
  if (WiFi.status() != WL_CONNECTED) {
    err = "not connected to Wi-Fi";
    return -1;
  }
  String resp;
  int code = call(token, "sendMessage",
                  "{\"chat_id\":\"" + jsonEscape(chat) + "\",\"text\":\"" + jsonEscape(text) + "\"}",
                  resp);
  if (code == 200) err = "";
  else if (code > 0) err = String(code) + " " + field(resp, "description");
  else err = resp;
  return code;
}

static void task(void*) {
  Alert a;
  uint32_t retryMs = FIRST_RETRY_MS;
  for (;;) {
    xQueuePeek(queue, &a, portMAX_DELAY);
    if (millis() - a.queuedAt > GIVE_UP_MS) {
      xQueueReceive(queue, &a, 0);
      setStatus("Dropped after 30 min: %.40s", a.text);
      retryMs = FIRST_RETRY_MS;
      continue;
    }
    String err;
    int code = send(a.token, a.chat, a.text, err);
    // 400 bad chat, 401 bad token, 403 blocked, 404 no such bot: retrying won't help.
    bool final = code == 200 || (code >= 400 && code < 410);
    if (final) {
      xQueueReceive(queue, &a, 0);
      retryMs = FIRST_RETRY_MS;
      time_t now = time(nullptr);
      struct tm tm;
      localtime_r(&now, &tm);
      if (code == 200) setStatus("Sent %02d:%02d", tm.tm_hour, tm.tm_min);
      else setStatus("Failed: %s", err.c_str());
      Serial.printf("telegram: %s\n", code == 200 ? "sent" : err.c_str());
    } else {
      setStatus("Retrying: %s", err.c_str());
      vTaskDelay(pdMS_TO_TICKS(retryMs));
      retryMs = min(retryMs * 2, MAX_RETRY_MS);
    }
  }
}

void telegramBegin() {
  queue = xQueueCreate(QUEUE_LEN, sizeof(Alert));
  xTaskCreate(task, "telegram", 10240, nullptr, 1, nullptr);
}

void telegramAlert(const String& text) {
  Serial.printf("alert: %s\n", text.c_str());
  if (cfg.botToken.isEmpty() || cfg.chatId.isEmpty()) return;
  Alert a = {};
  strlcpy(a.token, cfg.botToken.c_str(), sizeof a.token);
  strlcpy(a.chat, cfg.chatId.c_str(), sizeof a.chat);
  strlcpy(a.text, text.c_str(), sizeof a.text);
  a.queuedAt = millis();
  if (xQueueSend(queue, &a, 0) != pdTRUE) setStatus("Queue full, alert dropped");
}

String telegramSendNow(const String& token, const String& chat, const String& text) {
  String err;
  if (send(token, chat, text, err) == 200) setStatus("Test sent");
  return err;
}

String telegramFindChats(const String& token, String& err) {
  String resp;
  int code = call(token, "getUpdates", "{}", resp);
  if (code != 200) {
    err = code > 0 ? String(code) + " " + field(resp, "description") : resp;
    return "[]";
  }
  // Each update carries "chat":{"id":123,"first_name":"Sam",...}, or "title" for a group.
  String out = "[";
  const String pat = "\"chat\":{\"id\":";
  for (int i = resp.indexOf(pat); i >= 0; i = resp.indexOf(pat, i)) {
    i += pat.length();
    int end = i;
    while (end < (int)resp.length() && (isdigit(resp[end]) || resp[end] == '-')) end++;
    String id = resp.substring(i, end);
    if (id.isEmpty() || out.indexOf("\"" + id + "\"") >= 0) continue;
    String chat = resp.substring(end, resp.indexOf('}', end));
    String name = field(chat, "first_name");
    if (name.isEmpty()) name = field(chat, "title");
    if (out.length() > 1) out += ",";
    out += "{\"id\":\"" + id + "\",\"name\":\"" + name + "\"}";
  }
  return out + "]";
}
