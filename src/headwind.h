// Headwind BLE-Client – läuft in eigenem FreeRTOS-Task, besitzt den BLEClient exklusiv.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Arduino.h>
#include "config.h"

enum class HwState : uint8_t {
  Unpaired,     // keine MAC, wartet auf Kopplung
  Pairing,      // Scan nach "HEADWIND "
  Connecting,
  Initializing,
  Connected,
  Backoff,      // wartet auf Reconnect
};

struct HwDeviceInfo {
  String manufacturer, serial, hwRev, fwRev;
};

struct HwStatus {
  HwState state = HwState::Unpaired;
  uint8_t speed = 0;                 // Ist-Speed aus Notification
  HeadwindMode mode = HeadwindMode::Unknown;
  int8_t rssi = 0;
  uint32_t disconnects = 0;
  uint32_t statusSeq = 0;            // erhöht sich bei jeder Notification
  uint8_t pairBurst = 0;             // Fortschritt Kopplungsscan
};

namespace headwind {
// radioReady: liefert true, sobald BLE funken darf (z. B. Zigbee gejoint). Wird beim Start
// höchstens ZB_STARTUP_GRACE_MS lang abgewartet.
void begin(bool forcePairing, bool (*radioReady)() = nullptr);
HwStatus status();                   // Snapshot, thread-safe
HwDeviceInfo deviceInfo();           // thread-safe Kopie
String address();

// Befehle – nicht blockierend, landen in der Queue des BLE-Tasks
void setSpeed(uint8_t speed);        // setzt bei Bedarf vorher MANUAL
void setMode(HeadwindMode mode);
void startPairing();

const char *stateName(HwState s);
const char *modeName(HeadwindMode m);
}  // namespace headwind
