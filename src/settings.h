// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Arduino.h>

struct Settings {
  // Headwind-Kopplung
  String hwMac;            // leer = nicht gekoppelt
  uint8_t hwAddrType = 0;
  // Konfig (über HA änderbar)
  uint8_t encAccel = 50;       // 0..100
  uint8_t dispBrightness = 80; // 0..100 %
  uint8_t ledBrightness = 30;  // 0..100 %
  uint16_t dispTimeout = 0;    // s, 0 = aus
  // Zustand
  uint8_t lastSpeed = 30;      // letzte Speed > 0, für "An"
};

namespace settings {
void load();
void save();          // schreibt nur geänderte Werte (Preferences vergleicht nicht selbst)
void clearAll();
Settings &get();
}  // namespace settings
