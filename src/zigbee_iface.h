// Zigbee End Device – Endpoints laut CLAUDE.md Abschnitt 7
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Arduino.h>
#include "config.h"

enum class ZbEvt : uint8_t {
  Speed,          // value 0..100
  Fan,            // value 0/1
  EncAccel,
  DispBrightness,
  LedBrightness,
  DispTimeout,
  Repair,         // value 1
};

struct ZbEvent {
  ZbEvt type;
  float value;
};

namespace zb {
void begin(bool eraseNetwork);     // startet Zigbee im Hintergrund-Task, blockiert nicht
bool connected();
bool poll(ZbEvent &e);             // Befehle aus HA abholen (Main-Loop)

// Zustand nach HA melden (setzt Attribut + sendet Report)
void reportSpeed(uint8_t speed);
void reportFan(bool on);
void reportConnected(bool connected);
void reportMode(HeadwindMode mode);
void reportRssi(int8_t rssi);
void reportRepair(bool active);
void reportConfig(uint8_t encAccel, uint8_t dispBright, uint8_t ledBright, uint16_t dispTimeout);
}  // namespace zb
