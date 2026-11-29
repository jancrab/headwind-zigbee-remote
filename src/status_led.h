// Statusanzeige ohne Display: LED im Headwind-Taster + onboard WS2812
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Arduino.h>
#include "headwind.h"

namespace statusled {
void begin();
void setBrightness(uint8_t percent);
// Boot-Taste gehalten: zeigt an, welche Aktion beim Loslassen ausgelöst wird
void bootHold(uint32_t heldMs);
// Bestätigung (z. B. neue Speed-Stufe): LED blinkt n-mal kurz, danach wieder Status
void flash(uint8_t count);
// Laufend aufrufen
void tick(const HwStatus &h);
}  // namespace statusled
