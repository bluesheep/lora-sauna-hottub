// Telegram alerts (docs/05-firmware.md). Alerts go on a queue and a background
// task sends them, so a slow HTTPS call never holds up LoRa reception. Failed
// sends retry with back-off; an alert still unsent after 30 min is dropped,
// since "Sauna ready" hours late would mislead.
#pragma once
#include <Arduino.h>

void telegramBegin();
// Queue an alert for the saved bot and chat. Logged only if no bot is set up.
void telegramAlert(const String& text);
// Send at once and wait, for the settings page. Returns "" or why it failed.
String telegramSendNow(const String& token, const String& chat, const String& text);
// Chats that have messaged the bot, as a JSON array [{"id":"123","name":"Sam"}].
// err is set if Telegram could not be asked.
String telegramFindChats(const String& token, String& err);
// The last send's outcome, for the status page: "Sent 14:02", "Failed: ...".
String telegramStatus();
// Escapes a string for use inside JSON quotes.
String jsonEscape(const String& s);
