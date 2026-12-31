// The hub's web pages (docs/05-firmware.md). The status page and its data are
// open to anyone on the LAN; the settings page and its actions ask for the admin
// password (user name "admin") once one is set.
#pragma once
#include <stdint.h>

void webBegin();
void webLoop();
// Lets firmware be uploaded without the admin password for the next 10 min.
void webAllowUpdate();
uint32_t webUpdateSecondsLeft();  // 0 = not allowed
