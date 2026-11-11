// KY-040 Quadratur-Encoder per ISR mit Beschleunigung
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Arduino.h>

namespace encoder {
void begin();
// Liefert die seit dem letzten Aufruf aufgelaufenen Rastungen, bereits beschleunigt.
// accel: 0 (aus) .. 100 (stark)
int32_t takeSteps(uint8_t accel);
}  // namespace encoder
