// SPDX-License-Identifier: GPL-3.0-or-later
#include "settings.h"
#include <Preferences.h>

namespace {
Settings s;
Settings saved;
constexpr const char *NS = "hwremote";
}  // namespace

namespace settings {

Settings &get() { return s; }

void load() {
  Preferences p;
  p.begin(NS, true);
  s.hwMac = p.getString("mac", "");
  s.hwAddrType = p.getUChar("atype", 0);
  s.ledBrightness = p.getUChar("lbright", s.ledBrightness);
  s.lastSpeed = p.getUChar("lspeed", s.lastSpeed);
  p.end();
  saved = s;
  log_i("Settings: mac=%s led=%u last=%u", s.hwMac.c_str(), s.ledBrightness, s.lastSpeed);
}

void save() {
  Preferences p;
  p.begin(NS, false);
  if (s.hwMac != saved.hwMac) p.putString("mac", s.hwMac);
  if (s.hwAddrType != saved.hwAddrType) p.putUChar("atype", s.hwAddrType);
  if (s.ledBrightness != saved.ledBrightness) p.putUChar("lbright", s.ledBrightness);
  if (s.lastSpeed != saved.lastSpeed) p.putUChar("lspeed", s.lastSpeed);
  p.end();
  saved = s;
}

void clearAll() {
  Preferences p;
  p.begin(NS, false);
  p.clear();
  p.end();
  s = Settings{};
  saved = s;
}

}  // namespace settings
