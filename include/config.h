// Headwind Zigbee Remote – zentrale Konfiguration
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <stdint.h>

#ifndef FW_VERSION
#define FW_VERSION "dev"
#endif

// ---------------------------------------------------------------------------
// Pins (ESP32-C6 SuperMini) – gegen Board-Aufdruck prüfen!
// Vermeiden: Strapping 4/5/8/9/15, USB 12/13, UART0 16/17
// (Namen bewusst != Core-Makros wie PIN_RGB_LED)
// ---------------------------------------------------------------------------
constexpr uint8_t PIN_I2C_SDA = 6;
constexpr uint8_t PIN_I2C_SCL = 7;

constexpr uint8_t PIN_ENC_CLK = 18;  // A
constexpr uint8_t PIN_ENC_DT  = 19;  // B
constexpr uint8_t PIN_ENC_SW  = 20;

constexpr uint8_t PIN_LED_RGB = 8;   // onboard WS2812 (Strapping-Pin, nur Ausgang)

// Zusatztasten für weitere Lüfter (Taster gegen GND, interne Pull-ups)
// LEDs (z. B. LED-Ring im Taster, 3-V-Version + 68 Ohm) optional: -1 = keine LED
constexpr uint8_t AUX_COUNT = 2;
constexpr uint8_t PIN_AUX_BTN[AUX_COUNT] = {21, 22};
constexpr int8_t  PIN_AUX_LED[AUX_COUNT] = {2, 3};
// Anzeige-Namen auf dem Display (max. 6 Zeichen). Was geschaltet wird, legt HA fest.
constexpr const char *AUX_LABEL[AUX_COUNT] = {"SITZ", "BEINE"};

// KY-040: Flanken pro Rastung (EC11 meist 4)
constexpr uint8_t ENC_STEPS_PER_DETENT = 4;

// ---------------------------------------------------------------------------
// Headwind BLE
// ---------------------------------------------------------------------------
#define HW_NAME_PREFIX "HEADWIND "  // mit Leerzeichen

#define HW_UUID_SVC_CONTROL "a026ee0c-0a7d-4ab3-97fa-f1500f9feb8b"
#define HW_UUID_CHR_CONTROL "a026e038-0a7d-4ab3-97fa-f1500f9feb8b"
#define HW_UUID_SVC_INIT    "a026ee01-0a7d-4ab3-97fa-f1500f9feb8b"
#define HW_UUID_CHR_INIT    "a026e002-0a7d-4ab3-97fa-f1500f9feb8b"

enum class HeadwindMode : uint8_t {
  Unknown = 0,
  Off = 1,
  HeartRate = 2,
  Speed = 3,
  Manual = 4,
};

// ---------------------------------------------------------------------------
// Timing
// ---------------------------------------------------------------------------
constexpr uint32_t BLE_CONNECT_TIMEOUT_MS   = 5000;
constexpr uint32_t FIRST_NOTIFY_TIMEOUT_MS  = 2000;   // nach Connect auf Modus warten
constexpr uint32_t PAIR_SCAN_BURST_S        = 8;      // ein Scan-Burst
constexpr uint8_t  PAIR_SCAN_BURSTS         = 8;      // ~1 min Kopplungsfenster
constexpr uint32_t RECONNECT_BACKOFF_MIN_MS = 1000;
constexpr uint32_t RECONNECT_BACKOFF_MAX_MS = 60000;
constexpr uint32_t RSSI_POLL_MS             = 10000;
constexpr uint32_t SPEED_SEND_INTERVAL_MS   = 100;    // max. BLE-Write-Rate vom Encoder
constexpr uint32_t SPEED_REPORT_DEBOUNCE_MS = 300;    // Encoder-Ruhe vor Zigbee-Report
constexpr uint32_t ENCODER_HOLD_SYNC_MS     = 1500;   // so lange gewinnt der Encoder ggü. Notify
constexpr uint32_t RSSI_REPORT_MS           = 60000;

// BLE-Verbindungsparameter nach dem Connect (Einheiten laut BLE-Spec)
// Intervall 120 * 1,25 ms = 150 ms. Supervision-Timeout 400 * 10 ms = 4 s – das Original
// hatte 600 ms, das reißt mit Zigbee im Time-Slicing nach wenigen verpassten Events ab.
constexpr uint16_t BLE_CONN_INTERVAL   = 120;
constexpr uint16_t BLE_CONN_LATENCY    = 0;
constexpr uint16_t BLE_SUPERVISION_TO  = 400;
// BLE-Connect/Scan erst starten, wenn Zigbee im Netz ist (Initiating + Rejoin blockieren sich)
constexpr uint32_t ZB_STARTUP_GRACE_MS = 20000;

constexpr uint32_t AUX_HOLD_MS            = 800;   // langer Druck Zusatztaste
constexpr uint32_t AUX_CLICK_MS           = 250;   // Doppelklick-Fenster = Verzögerung des Kurzdrucks
constexpr uint32_t AUX_PENDING_TIMEOUT_MS = 3000;  // ohne HA-Bestätigung zurück auf alten Zustand

constexpr uint32_t BOOT_PAIR_HOLD_MS  = 3000;   // Taster beim Booten: Kopplungsmodus
constexpr uint32_t BOOT_RESET_HOLD_MS = 10000;  // Taster beim Booten: Factory-Reset

// ---------------------------------------------------------------------------
// Zigbee
// ---------------------------------------------------------------------------
#define ZB_MANUFACTURER "DIY"
#define ZB_MODEL        "HeadwindRemote"

// Endpoint-Nummern – müssen zum Z2M-Converter (z2m/headwind_remote.mjs) passen!
// ZBOSS (vorkompiliert) erlaubt max. 10 ZCL-Endpoints (ZB_ZCL_MAX_EP_NUMBER) – mehr führt beim
// ersten Report auf einen höheren EP zu einer Stack-Assertion. Deshalb teilen sich Werte EPs.
constexpr uint8_t EP_SPEED        = 1;   // Analog Output 0–100  + Analog Input RSSI
constexpr uint8_t EP_RSSI         = 1;
constexpr uint8_t EP_FAN          = 2;   // On/Off
constexpr uint8_t EP_CONNECTED    = 3;   // Binary Input (verbunden) + Binary Output (neu koppeln)
constexpr uint8_t EP_REPAIR       = 3;
constexpr uint8_t EP_MODE         = 4;   // Multistate Input
constexpr uint8_t EP_ENC_ACCEL    = 5;   // Analog Output (Konfig)
constexpr uint8_t EP_DISP_BRIGHT  = 6;   // Analog Output (Konfig)
constexpr uint8_t EP_LED_BRIGHT   = 7;   // Analog Output (Konfig)
constexpr uint8_t EP_DISP_TIMEOUT = 8;   // Analog Output (Konfig)
// Zusatztasten: Multistate Input = Tastenaktion, Multistate Output = Lüfterstatus von HA (0/1)
constexpr uint8_t EP_AUX[AUX_COUNT] = {9, 10};
constexpr uint8_t ZB_EP_COUNT = 10;
static_assert(ZB_EP_COUNT <= 10, "ZBOSS erlaubt max. 10 Endpoints");

// Werte des Multistate-Inputs der Zusatztasten (müssen zum Z2M-Converter passen)
enum class AuxAction : uint8_t { None = 0, Single = 1, Double = 2, Hold = 3, Sync = 4 };
