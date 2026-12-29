// The hub's web pages (docs/05-firmware.md). The status page and its data are
// open to anyone on the LAN; the settings page and its actions ask for the admin
// password (user name "admin") once one is set.
#pragma once

void webBegin();
void webLoop();
