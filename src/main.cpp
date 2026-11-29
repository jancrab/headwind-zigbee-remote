// Headwind Zigbee Remote – ESP32-C6, "Fan Control" mit 3 Tasten
// BLE-Fernbedienung für den Wahoo KICKR Headwind + Zigbee End Device für Zigbee2MQTT.
// Taste HEADWIND schaltet den Headwind direkt per BLE, SEAT/FEET schalten über Home Assistant.
// Abgeleitet von https://gitlab.com/cyc1ingsir/headwind-ble-remote (GPL-3.0)
// SPDX-License-Identifier: GPL-3.0-or-later
#include <Arduino.h>
#include <OneButton.h>

#include "aux_buttons.h"
#include "config.h"
#include "headwind.h"
#include "settings.h"
#include "status_led.h"
#include "zigbee_iface.h"

namespace {

OneButton hwButton;

uint8_t target = 0;
bool targetSendPending = false;
bool speedReportPending = false;
uint32_t lastLocalCmdMs = 0;
uint32_t lastSpeedSendMs = 0;

uint32_t lastHwSeq = 0;
HwState lastHwState = HwState::Unpaired;
HeadwindMode lastMode = HeadwindMode::Unknown;
int lastReportedSpeed = -1;
bool lastZbConnected = false;
bool repairActive = false;
uint32_t lastRssiReport = 0;
HwStatus hw;

bool settingsDirty = false;
uint32_t settingsDirtyMs = 0;

void markDirty() {
  settingsDirty = true;
  settingsDirtyMs = millis();
}

bool fanIsOn(const HwStatus &h) {
  return h.state == HwState::Connected && h.mode != HeadwindMode::Off && h.mode != HeadwindMode::Unknown;
}

void rememberSpeed(uint8_t v) {
  if (v > 0 && settings::get().lastSpeed != v) {
    settings::get().lastSpeed = v;
    markDirty();
  }
}

void applyTarget(uint8_t v) {
  target = v;
  targetSendPending = true;
  lastLocalCmdMs = millis();
  rememberSpeed(v);
}

void fanOn() {
  uint8_t v = settings::get().lastSpeed ? settings::get().lastSpeed : 50;
  target = v;
  lastLocalCmdMs = millis();
  headwind::setSpeed(v);  // setzt MANUAL + Speed
  speedReportPending = true;
}

void fanOff() {
  lastLocalCmdMs = millis();
  headwind::setMode(HeadwindMode::Off);
}

// ---- Headwind-Taste --------------------------------------------------------
void onHwClick() {
  if (hw.state != HwState::Connected) { statusled::flash(1); return; }
  if (fanIsOn(hw)) fanOff(); else fanOn();
}

// Doppelklick: nächste Stufe 25 → 50 → 75 → 100 → 25 (schaltet bei Bedarf ein)
void onHwDouble() {
  if (hw.state != HwState::Connected) { statusled::flash(1); return; }
  uint8_t cur = fanIsOn(hw) ? target : 0;
  uint8_t next = (cur / HW_SPEED_STEP + 1) * HW_SPEED_STEP;
  if (next > 100) next = HW_SPEED_STEP;
  applyTarget(next);
  speedReportPending = true;
  statusled::flash(next / HW_SPEED_STEP);  // 1–4× blinken = Stufe
  log_i("Headwind-Taste: Stufe %u %%", next);
}

// ---- Zusatztasten -> HA ------------------------------------------------------
void onAuxAction(uint8_t idx, AuxAction a) {
  log_i("Taste %s: Aktion %u", idx == 0 ? "SEAT" : "FEET", (unsigned)a);
  zb::reportAuxAction(idx, a);
}

// ---- Boot-Taste (HEADWIND): Kopplung / Factory-Reset -------------------------
enum class BootAction { None, Pair, Reset };

BootAction checkBootButton() {
  pinMode(PIN_HW_BTN, INPUT_PULLUP);
  delay(20);
  if (digitalRead(PIN_HW_BTN) != LOW) return BootAction::None;
  uint32_t t0 = millis();
  while (digitalRead(PIN_HW_BTN) == LOW) {
    statusled::bootHold(millis() - t0);
    delay(20);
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
    uint32_t v = e.value < 0 ? 0 : (uint32_t)lroundf(e.value);
    switch (e.type) {
      case ZbEvt::Speed:
        applyTarget(min<uint32_t>(v, 100));
        lastReportedSpeed = target;  // kommt aus HA, kein Rück-Report nötig
        break;
      case ZbEvt::Fan: v ? fanOn() : fanOff(); break;
      case ZbEvt::LedBrightness:
        s.ledBrightness = min<uint32_t>(v, 100);
        statusled::setBrightness(s.ledBrightness);
        aux::setLedBrightness(s.ledBrightness);
        markDirty();
        break;
      case ZbEvt::Repair:
        repairActive = true;
        headwind::startPairing();
        break;
      case ZbEvt::AuxState: aux::confirm(e.aux, v != 0); break;
    }
  }
}

void reportAll(const HwStatus &h) {
  zb::reportConfig(settings::get().ledBrightness);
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

// ---- Headwind-Status -> Zigbee ---------------------------------------------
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
    lastHwState = h.state;
  }

  if (h.statusSeq != lastHwSeq) {
    lastHwSeq = h.statusSeq;
    // Externe Änderung (Wahoo-App, HR/Speed-Modus) übernehmen, solange kein lokaler Befehl läuft
    if (!targetSendPending && now - lastLocalCmdMs > LOCAL_HOLD_SYNC_MS && h.speed != target) {
      target = h.speed;
      rememberSpeed(h.speed);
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

  hw = h;
}

}  // namespace

void setup() {
  Serial.begin(115200);
  for (uint32_t t = millis(); !Serial && millis() - t < 3000;) delay(10);  // USB-CDC-Host abwarten (Boot-Log)
  log_i("Headwind Fan Control %s", FW_VERSION);

  settings::load();
  statusled::begin();
  statusled::setBrightness(settings::get().ledBrightness);

  BootAction boot = checkBootButton();
  bool eraseZigbee = false;
  if (boot == BootAction::Reset) {
    log_w("Factory-Reset (NVS + Zigbee)");
    settings::clearAll();
    statusled::setBrightness(settings::get().ledBrightness);
    eraseZigbee = true;
  } else if (boot == BootAction::Pair) {
    log_i("Kopplungsmodus");
  }

  hwButton.setup(PIN_HW_BTN, INPUT_PULLUP, true);
  hwButton.setClickMs(AUX_CLICK_MS);
  hwButton.setPressMs(AUX_HOLD_MS);
  hwButton.attachClick(onHwClick);
  hwButton.attachDoubleClick(onHwDouble);
  aux::begin(onAuxAction);
  aux::setLedBrightness(settings::get().ledBrightness);

  target = settings::get().lastSpeed;  // bis zum ersten Status
  zb::begin(eraseZigbee);
  headwind::begin(boot == BootAction::Pair, zb::connected);
  reportAll(headwind::status());
}

void loop() {
  uint32_t now = millis();

  hwButton.tick();
  aux::tick();

  if (targetSendPending && now - lastSpeedSendMs >= SPEED_SEND_INTERVAL_MS) {
    targetSendPending = false;
    lastSpeedSendMs = now;
    if (headwind::status().state == HwState::Connected) headwind::setSpeed(target);
  }

  handleZigbee();
  syncHeadwind();

  bool zbc = zb::connected();
  if (zbc && !lastZbConnected) reportAll(hw);  // nach (Re-)Join alles einmal melden
  lastZbConnected = zbc;

  if (speedReportPending && target != lastReportedSpeed) {
    speedReportPending = false;
    lastReportedSpeed = target;
    zb::reportSpeed(target);
  } else if (speedReportPending) {
    speedReportPending = false;
  }

  if (settingsDirty && now - settingsDirtyMs > 5000) {  // Flash schonen
    settingsDirty = false;
    settings::save();
  }

  statusled::tick(hw);
  delay(5);
}
