// Headwind Zigbee Remote – ESP32-C6
// BLE-Fernbedienung für den Wahoo KICKR Headwind + Zigbee End Device für Zigbee2MQTT.
// Abgeleitet von https://gitlab.com/cyc1ingsir/headwind-ble-remote (GPL-3.0)
// SPDX-License-Identifier: GPL-3.0-or-later
#include <Arduino.h>
#include <OneButton.h>

#include "aux_buttons.h"
#include "config.h"
#include "encoder.h"
#include "headwind.h"
#include "settings.h"
#include "ui.h"
#include "zigbee_iface.h"

namespace {

OneButton button(PIN_ENC_SW, true, true);
UiModel model;

uint8_t target = 0;
bool targetSendPending = false;
bool speedReportPending = false;
uint32_t lastEncoderMs = 0;
uint32_t lastSpeedSendMs = 0;

uint32_t lastHwSeq = 0;
HwState lastHwState = HwState::Unpaired;
HeadwindMode lastMode = HeadwindMode::Unknown;
int lastReportedSpeed = -1;
bool lastZbConnected = false;
bool repairActive = false;
uint32_t lastRssiReport = 0;

bool settingsDirty = false;
uint32_t settingsDirtyMs = 0;

void markDirty() {
  settingsDirty = true;
  settingsDirtyMs = millis();
}

bool fanIsOn(const HwStatus &h) {
  return h.state == HwState::Connected && h.mode != HeadwindMode::Off && h.mode != HeadwindMode::Unknown;
}

void applyTarget(uint8_t v, bool fromUser) {
  target = v;
  targetSendPending = true;
  if (v > 0 && settings::get().lastSpeed != v) {
    settings::get().lastSpeed = v;
    markDirty();
  }
  if (fromUser) {
    lastEncoderMs = millis();
    speedReportPending = true;
  }
}

void fanOn() {
  uint8_t v = settings::get().lastSpeed ? settings::get().lastSpeed : 30;
  target = v;
  headwind::setSpeed(v);  // setzt MANUAL + Speed
  speedReportPending = true;
}

void fanOff() { headwind::setMode(HeadwindMode::Off); }

// ---- Taster ----------------------------------------------------------------
void onClick() {
  if (ui::isAsleep()) { ui::wake(); return; }
  ui::wake();
  model.infoPage = !model.infoPage;
}

void onLongPress() {
  if (ui::isAsleep()) { ui::wake(); return; }
  ui::wake();
  if (fanIsOn(headwind::status())) fanOff(); else fanOn();
}

// ---- Zusatztasten -> HA ------------------------------------------------------
void onAuxAction(uint8_t idx, AuxAction a) {
  ui::wake();
  model.infoPage = false;
  log_i("Zusatztaste %u: Aktion %u", idx + 1, (unsigned)a);
  zb::reportAuxAction(idx, a);
}

// ---- Boot-Taster: Kopplung / Factory-Reset ---------------------------------
enum class BootAction { None, Pair, Reset };

BootAction checkBootButton() {
  pinMode(PIN_ENC_SW, INPUT_PULLUP);
  delay(20);
  if (digitalRead(PIN_ENC_SW) != LOW) return BootAction::None;
  uint32_t t0 = millis();
  while (digitalRead(PIN_ENC_SW) == LOW) {
    ui::bootHold(millis() - t0);
    delay(50);
    if (millis() - t0 > BOOT_RESET_HOLD_MS + 500) break;
  }
  uint32_t held = millis() - t0;
  if (held >= BOOT_RESET_HOLD_MS) return BootAction::Reset;
  if (held >= BOOT_PAIR_HOLD_MS) return BootAction::Pair;
  return BootAction::None;
}

// ---- Zigbee -> Gerät -------------------------------------------------------
void handleZigbee() {
  ZbEvent e;
  Settings &s = settings::get();
  while (zb::poll(e)) {
    log_i("ZB evt %u = %.1f", (unsigned)e.type, e.value);
    ui::wake();
    uint32_t v = e.value < 0 ? 0 : (uint32_t)lroundf(e.value);
    switch (e.type) {
      case ZbEvt::Speed:
        applyTarget(min<uint32_t>(v, 100), false);
        lastReportedSpeed = target;  // kommt aus HA, kein Rück-Report nötig
        break;
      case ZbEvt::Fan: v ? fanOn() : fanOff(); break;
      case ZbEvt::EncAccel: s.encAccel = min<uint32_t>(v, 100); markDirty(); break;
      case ZbEvt::DispBrightness:
        s.dispBrightness = min<uint32_t>(v, 100);
        ui::setBrightness(s.dispBrightness);
        markDirty();
        break;
      case ZbEvt::LedBrightness:
        s.ledBrightness = min<uint32_t>(v, 100);
        ui::setLedBrightness(s.ledBrightness);
        aux::setLedBrightness(s.ledBrightness);
        markDirty();
        break;
      case ZbEvt::DispTimeout: s.dispTimeout = min<uint32_t>(v, 3600); markDirty(); break;
      case ZbEvt::Repair:
        repairActive = true;
        headwind::startPairing();
        break;
      case ZbEvt::AuxState: aux::confirm(e.aux, v != 0); break;
    }
  }
}

void reportAll(const HwStatus &h) {
  Settings &s = settings::get();
  zb::reportConfig(s.encAccel, s.dispBrightness, s.ledBrightness, s.dispTimeout);
  zb::reportConnected(h.state == HwState::Connected);
  zb::reportMode(h.mode);
  zb::reportFan(fanIsOn(h));
  zb::reportSpeed(target);
  zb::reportRepair(repairActive);
  lastReportedSpeed = target;
  // HA um den aktuellen Status der Zusatzlüfter bitten (Blueprint antwortet auf "sync")
  for (uint8_t i = 0; i < AUX_COUNT; i++) zb::reportAuxAction(i, AuxAction::Sync);
  if (h.state == HwState::Connected) zb::reportRssi(h.rssi);
}

// ---- Headwind-Status -> UI/Zigbee ------------------------------------------
void syncHeadwind() {
  uint32_t now = millis();
  HwStatus h = headwind::status();

  if (h.state != lastHwState) {
    bool wasConn = lastHwState == HwState::Connected;
    bool isConn = h.state == HwState::Connected;
    if (wasConn != isConn) {
      zb::reportConnected(isConn);
      zb::reportFan(fanIsOn(h));
      if (isConn) {
        model.info = headwind::deviceInfo();
        // Nach Connect: Soll = Ist übernehmen, Lüfter NICHT anfassen
        target = h.speed;
        speedReportPending = true;
        zb::reportRssi(h.rssi);
      }
    }
    if (lastHwState == HwState::Pairing && repairActive) {
      repairActive = false;
      zb::reportRepair(false);
    }
    model.hwAddr = headwind::address();
    ui::wake();
    lastHwState = h.state;
  }

  if (h.statusSeq != lastHwSeq) {
    lastHwSeq = h.statusSeq;
    // Externe Änderung (Wahoo-App, HR/Speed-Modus) übernehmen, solange der Encoder ruht
    if (!targetSendPending && now - lastEncoderMs > ENCODER_HOLD_SYNC_MS && h.speed != target) {
      target = h.speed;
      speedReportPending = true;
    }
    if (h.mode != lastMode) {
      lastMode = h.mode;
      zb::reportMode(h.mode);
      zb::reportFan(fanIsOn(h));
    }
  }

  if (h.state == HwState::Connected && now - lastRssiReport > RSSI_REPORT_MS) {
    lastRssiReport = now;
    zb::reportRssi(h.rssi);
  }

  model.hw = h;
}

}  // namespace

void setup() {
  Serial.begin(115200);
  for (uint32_t t = millis(); !Serial && millis() - t < 3000;) delay(10);  // USB-CDC-Host abwarten (Boot-Log)
  log_i("Headwind Zigbee Remote %s", FW_VERSION);

  settings::load();
  ui::begin();
  ui::setBrightness(settings::get().dispBrightness);
  ui::setLedBrightness(settings::get().ledBrightness);
  ui::splash("v" FW_VERSION);

  BootAction boot = checkBootButton();
  bool eraseZigbee = false;
  if (boot == BootAction::Reset) {
    log_w("Factory-Reset");
    ui::splash("Factory-Reset", "NVS + Zigbee");
    settings::clearAll();
    ui::setBrightness(settings::get().dispBrightness);
    eraseZigbee = true;
    delay(1500);
  } else if (boot == BootAction::Pair) {
    ui::splash("Kopplungsmodus");
  }

  encoder::begin();
  button.setPressMs(1500);
  button.attachClick(onClick);
  button.attachLongPressStart(onLongPress);
  aux::begin(onAuxAction);
  aux::setLedBrightness(settings::get().ledBrightness);

  target = settings::get().lastSpeed;  // nur Anzeige bis zum ersten Status
  zb::begin(eraseZigbee);
  headwind::begin(boot == BootAction::Pair, zb::connected);
  reportAll(headwind::status());
}

void loop() {
  uint32_t now = millis();
  Settings &s = settings::get();

  button.tick();
  aux::tick();

  int32_t steps = encoder::takeSteps(s.encAccel);
  if (steps) {
    if (ui::isAsleep()) {
      ui::wake();  // erste Drehung weckt nur
    } else {
      ui::wake();
      model.infoPage = false;
      int32_t v = constrain((int32_t)target + steps, 0, 100);
      if (v != target) applyTarget((uint8_t)v, true);
    }
  }

  if (targetSendPending && now - lastSpeedSendMs >= SPEED_SEND_INTERVAL_MS) {
    targetSendPending = false;
    lastSpeedSendMs = now;
    if (headwind::status().state == HwState::Connected) headwind::setSpeed(target);
  }

  handleZigbee();
  syncHeadwind();

  bool zbc = zb::connected();
  if (zbc && !lastZbConnected) reportAll(model.hw);  // nach (Re-)Join alles einmal melden
  lastZbConnected = zbc;

  if (speedReportPending && now - lastEncoderMs > SPEED_REPORT_DEBOUNCE_MS && target != lastReportedSpeed) {
    speedReportPending = false;
    lastReportedSpeed = target;
    zb::reportSpeed(target);
  } else if (speedReportPending && target == lastReportedSpeed) {
    speedReportPending = false;
  }

  if (settingsDirty && now - settingsDirtyMs > 5000) {  // Flash schonen
    settingsDirty = false;
    settings::save();
  }

  model.target = target;
  model.zigbeeConnected = zbc;
  for (uint8_t i = 0; i < AUX_COUNT; i++) model.aux[i] = aux::view(i);
  ui::tick(s.dispTimeout);
  ui::render(model);
  ui::led(model);
  delay(5);
}
