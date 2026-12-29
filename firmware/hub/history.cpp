#include "history.h"
#include <LittleFS.h>
#include <algorithm>
#include <time.h>
#include <vector>

const char* const DAY_DIR = "/r";
const char* const SESSIONS = "/sessions.bin";
const size_t PRUNE_AT_PCT = 85, PRUNE_TO_PCT = 75;
const size_t SESSIONS_MAX = 2000;  // trimmed to the newest half past this

static uint32_t lastDay = 0;

static String dayFile(uint32_t t) {
  time_t tt = t;
  struct tm tm;
  gmtime_r(&tt, &tm);
  char name[32];
  snprintf(name, sizeof name, "%s/%04d%02d%02d.bin", DAY_DIR, tm.tm_year + 1900, tm.tm_mon + 1,
           tm.tm_mday);
  return name;
}

// Day files, oldest first. Names sort by date.
static std::vector<String> dayFiles() {
  std::vector<String> names;
  File dir = LittleFS.open(DAY_DIR);
  for (File f = dir.openNextFile(); f; f = dir.openNextFile())
    names.push_back(String(DAY_DIR) + "/" + f.name());
  std::sort(names.begin(), names.end());
  return names;
}

static void prune() {
  if (historyUsedBytes() * 100 < historyTotalBytes() * PRUNE_AT_PCT) return;
  std::vector<String> days = dayFiles();
  for (size_t i = 0; i + 1 < days.size(); i++) {  // never the day being written
    if (historyUsedBytes() * 100 < historyTotalBytes() * PRUNE_TO_PCT) break;
    Serial.printf("history: deleting %s\n", days[i].c_str());
    LittleFS.remove(days[i]);
  }
}

static void trimSessions() {
  File f = LittleFS.open(SESSIONS, "r");
  if (!f || f.size() <= SESSIONS_MAX * sizeof(SessionRec)) return;
  size_t keep = SESSIONS_MAX / 2 * sizeof(SessionRec);
  std::vector<uint8_t> tail(keep);
  f.seek(f.size() - keep);
  f.read(tail.data(), keep);
  f.close();
  f = LittleFS.open(SESSIONS, "w");
  f.write(tail.data(), keep);
}

bool historyBegin() {
  if (!LittleFS.begin(true)) {  // formats the partition on first boot
    Serial.println("history: LittleFS failed");
    return false;
  }
  if (!LittleFS.exists(DAY_DIR)) LittleFS.mkdir(DAY_DIR);
  Serial.printf("history: %u of %u KB used\n", historyUsedBytes() / 1024,
                historyTotalBytes() / 1024);
  return true;
}

void historyAdd(const Sample& s) {
  uint32_t day = s.t / 86400;
  if (day != lastDay) {
    lastDay = day;
    prune();
  }
  File f = LittleFS.open(dayFile(s.t), "a");
  if (!f || f.write((const uint8_t*)&s, sizeof s) != sizeof s) Serial.println("history: write failed");
}

void historyAddSession(const SessionRec& r) {
  File f = LittleFS.open(SESSIONS, "a");
  if (!f || f.write((const uint8_t*)&r, sizeof r) != sizeof r) Serial.println("history: session write failed");
  f.close();
  trimSessions();
}

void historyEach(uint32_t from, const std::function<void(const Sample&)>& fn) {
  String first = dayFile(from);
  Sample buf[64];
  for (const String& name : dayFiles()) {
    if (name < first) continue;
    File f = LittleFS.open(name, "r");
    size_t got;
    while ((got = f.read((uint8_t*)buf, sizeof buf)) >= sizeof(Sample))
      for (size_t i = 0; i < got / sizeof(Sample); i++)
        if (buf[i].t >= from) fn(buf[i]);
  }
}

void historyEachSession(int max, const std::function<void(const SessionRec&)>& fn) {
  File f = LittleFS.open(SESSIONS, "r");
  if (!f) return;
  int count = f.size() / sizeof(SessionRec);
  SessionRec r;
  for (int i = count - 1; i >= 0 && count - i <= max; i--) {
    f.seek(i * sizeof r);
    if (f.read((uint8_t*)&r, sizeof r) == sizeof r) fn(r);
  }
}

size_t historyUsedBytes() { return LittleFS.usedBytes(); }
size_t historyTotalBytes() { return LittleFS.totalBytes(); }
