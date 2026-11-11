// Headwind Zigbee Remote – zentrale Konfiguration
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <stdint.h>

// ---------------------------------------------------------------------------
// Pins (ESP32-C6 SuperMini) – gegen Board-Aufdruck prüfen!
// Vermeiden: Strapping 4/5/8/9/15, USB 12/13, UART0 16/17
// ---------------------------------------------------------------------------
constexpr uint8_t PIN_I2C_SDA = 6;
constexpr uint8_t PIN_I2C_SCL = 7;

constexpr uint8_t PIN_ENC_CLK = 18;  // A
constexpr uint8_t PIN_ENC_DT  = 19;  // B
constexpr uint8_t PIN_ENC_SW  = 20;

constexpr uint8_t PIN_RGB_LED = 8;   // onboard WS2812 (Strapping-Pin, nur Ausgang)

// ---------------------------------------------------------------------------
// Headwind BLE
// ---------------------------------------------------------------------------
#define HW_NAME_PREFIX "HEADWIND "  // mit Leerzeichen

#define HW_UUID_SVC_CONTROL "a026ee0c-0a7d-4ab3-97fa-f1500f9feb8b"
#define HW_UUID_CHR_CONTROL "a026e038-0a7d-4ab3-97fa-f1500f9feb8b"
#define HW_UUID_SVC_INIT    "a026ee01-0a7d-4ab3-97fa-f1500f9feb8b"
#define HW_UUID_CHR_INIT    "a026e002-0a7d-4ab3-97fa-f1500f9feb8b"

enum class HeadwindMode : uint8_t {
  Off = 1,
  HeartRate = 2,
  Speed = 3,
  Manual = 4,
  Unknown = 0xFF,
};

// ---------------------------------------------------------------------------
// Timing
// ---------------------------------------------------------------------------
constexpr uint32_t FIRST_NOTIFY_TIMEOUT_MS = 2000;  // nach Connect auf Modus warten
constexpr uint32_t SPEED_REPORT_DEBOUNCE_MS = 300;  // Encoder-Ruhe vor Zigbee-Report
