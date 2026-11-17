// Display (U8g2) + RGB-Status-LED
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Arduino.h>
#include "aux_buttons.h"
#include "headwind.h"

struct UiModel {
  uint8_t target = 0;            // Soll (Encoder/HA)
  HwStatus hw;
  bool zigbeeConnected = false;
  bool infoPage = false;
  HwDeviceInfo info;
  String hwAddr;
  AuxView aux[AUX_COUNT];
};

namespace ui {
void begin();
void splash(const char *line1, const char *line2 = nullptr);
void bootHold(uint32_t heldMs);              // Fortschritt beim Halten des Tasters beim Booten
void render(const UiModel &m);               // zeichnet nur, wenn sich etwas geändert hat
void setBrightness(uint8_t percent);
void setLedBrightness(uint8_t percent);
void wake();                                  // Display an + Timeout neu starten
void tick(uint16_t timeoutS);                 // Display-Timeout
bool isAsleep();
void led(const UiModel &m);
}  // namespace ui
