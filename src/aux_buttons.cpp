// SPDX-License-Identifier: GPL-3.0-or-later
#include "aux_buttons.h"

#include <OneButton.h>

namespace {

struct Aux {
  OneButton btn;
  bool known = false;
  bool confirmed = false;   // letzter Zustand von HA
  bool pending = false;
  uint32_t pendingSince = 0;
};

Aux aux_[AUX_COUNT];
void (*actionCb)(uint8_t, AuxAction) = nullptr;
uint8_t ledScale = 77;

void fire(uint8_t i, AuxAction a) {
  if (a == AuxAction::Single) {
    // Optimistisch umschalten, HA bestätigt per confirm()
    aux_[i].pending = true;
    aux_[i].pendingSince = millis();
  }
  if (actionCb) actionCb(i, a);
}

// OneButton erlaubt Callbacks mit Parameter -> Index als void*
void onClick(void *p) { fire((uint8_t)(uintptr_t)p, AuxAction::Single); }
void onDouble(void *p) { fire((uint8_t)(uintptr_t)p, AuxAction::Double); }
void onHold(void *p) { fire((uint8_t)(uintptr_t)p, AuxAction::Hold); }

bool shownOn(const Aux &a) { return a.pending ? !a.confirmed : a.confirmed; }

void updateLed(uint8_t i) {
  if (PIN_AUX_LED[i] < 0) return;
  const Aux &a = aux_[i];
  uint8_t duty = 0;
  if (a.pending)
    duty = ((millis() / 120) & 1) ? ledScale : 0;   // schnelles Blinken bis HA bestätigt
  else if (a.known && a.confirmed)
    duty = ledScale;
  ledcWrite(PIN_AUX_LED[i], duty);
}

}  // namespace

namespace aux {

void begin(void (*onAction)(uint8_t, AuxAction)) {
  actionCb = onAction;
  for (uint8_t i = 0; i < AUX_COUNT; i++) {
    aux_[i].btn.setup(PIN_AUX_BTN[i], INPUT_PULLUP, true);
    aux_[i].btn.setPressMs(AUX_HOLD_MS);
    aux_[i].btn.setClickMs(AUX_CLICK_MS);
    aux_[i].btn.attachClick(onClick, (void *)(uintptr_t)i);
    aux_[i].btn.attachDoubleClick(onDouble, (void *)(uintptr_t)i);
    aux_[i].btn.attachLongPressStart(onHold, (void *)(uintptr_t)i);
    if (PIN_AUX_LED[i] >= 0) ledcAttach(PIN_AUX_LED[i], 5000, 8);
  }
}

void tick() {
  uint32_t now = millis();
  for (uint8_t i = 0; i < AUX_COUNT; i++) {
    Aux &a = aux_[i];
    a.btn.tick();
    if (a.pending && now - a.pendingSince > AUX_PENDING_TIMEOUT_MS) {
      log_w("Zusatztaste %u: keine Bestätigung von HA, Anzeige zurück", i + 1);
      a.pending = false;
    }
    updateLed(i);
  }
}

void confirm(uint8_t idx, bool on) {
  if (idx >= AUX_COUNT) return;
  aux_[idx].known = true;
  aux_[idx].confirmed = on;
  aux_[idx].pending = false;
}

AuxView view(uint8_t idx) {
  AuxView v;
  if (idx >= AUX_COUNT) return v;
  const Aux &a = aux_[idx];
  v.known = a.known;
  v.pending = a.pending;
  v.on = shownOn(a);
  return v;
}

void setLedBrightness(uint8_t percent) { ledScale = (uint16_t)percent * 255 / 100; }

}  // namespace aux
