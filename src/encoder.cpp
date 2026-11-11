// SPDX-License-Identifier: GPL-3.0-or-later
#include "encoder.h"
#include "config.h"

namespace {
// Gray-Code-Übergangstabelle: Index = (alt << 2) | neu
constexpr int8_t QDEC[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};

volatile uint8_t lastAB = 0;
volatile int8_t sub = 0;          // Teilschritte innerhalb einer Rastung
volatile int32_t detents = 0;     // ganze Rastungen (vorzeichenbehaftet)
volatile uint32_t lastDetentUs = 0;
volatile uint32_t detentDtUs = 1000000;  // Zeit zwischen den letzten zwei Rastungen
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

void IRAM_ATTR isr() {
  uint8_t ab = (digitalRead(PIN_ENC_CLK) << 1) | digitalRead(PIN_ENC_DT);
  portENTER_CRITICAL_ISR(&mux);
  sub += QDEC[(lastAB << 2) | ab];
  lastAB = ab;
  if (sub >= ENC_STEPS_PER_DETENT || sub <= -(int8_t)ENC_STEPS_PER_DETENT) {
    detents += (sub > 0) ? 1 : -1;
    sub = 0;
    uint32_t now = micros();
    detentDtUs = now - lastDetentUs;
    lastDetentUs = now;
  }
  portEXIT_CRITICAL_ISR(&mux);
}
}  // namespace

namespace encoder {

void begin() {
  pinMode(PIN_ENC_CLK, INPUT_PULLUP);
  pinMode(PIN_ENC_DT, INPUT_PULLUP);
  lastAB = (digitalRead(PIN_ENC_CLK) << 1) | digitalRead(PIN_ENC_DT);
  attachInterrupt(PIN_ENC_CLK, isr, CHANGE);
  attachInterrupt(PIN_ENC_DT, isr, CHANGE);
}

int32_t takeSteps(uint8_t accel) {
  portENTER_CRITICAL(&mux);
  int32_t d = detents;
  uint32_t dt = detentDtUs;
  detents = 0;
  portEXIT_CRITICAL(&mux);
  if (d == 0) return 0;

  // Beschleunigung: unter 120 ms pro Rastung linear steigender Faktor (max. ~1 + accel/10)
  uint32_t dtMs = dt / 1000;
  int32_t mult = 1;
  if (accel > 0 && dtMs < 120) mult = 1 + (int32_t)accel * (120 - dtMs) / 1200;
  return d * mult;
}

}  // namespace encoder
