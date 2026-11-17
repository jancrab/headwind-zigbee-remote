// Zusatztasten (z. B. Sitz- und Beinlüfter) – schalten über Home Assistant, Status kommt von HA zurück.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Arduino.h>
#include "config.h"

struct AuxView {
  bool known = false;    // HA hat schon mindestens einmal einen Status geschickt
  bool on = false;       // angezeigter Zustand (bei pending: der erwartete)
  bool pending = false;  // gedrückt, HA-Bestätigung steht aus
};

namespace aux {
// onAction wird im Loop-Kontext aufgerufen (Single/Double/Hold)
void begin(void (*onAction)(uint8_t idx, AuxAction action));
void tick();                              // Tasten + Timeout + LEDs
void confirm(uint8_t idx, bool on);       // Status von HA
AuxView view(uint8_t idx);
void setLedBrightness(uint8_t percent);
}  // namespace aux
