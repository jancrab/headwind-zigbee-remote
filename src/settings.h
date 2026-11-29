// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Arduino.h>

struct Settings {
  // Headwind-Kopplung
  String hwMac;            // leer = nicht gekoppelt
  uint8_t hwAddrType = 0;
  // Konfig (über HA änderbar)
  uint8_t ledBrightness = 30;  // 0..100 %
  // Zustand
  uint8_t lastSpeed = 50;      // letzte Speed > 0, für "An"
};

namespace settings {
void load();
void save();          // schreibt nur geänderte Werte (Preferences vergleicht nicht selbst)
void clearAll();
Settings &get();
}  // namespace settings
