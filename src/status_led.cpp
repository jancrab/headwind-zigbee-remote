// SPDX-License-Identifier: GPL-3.0-or-later
#include "status_led.h"

#include "config.h"

namespace {

uint8_t scale = 77;  // 0..255
uint8_t flashLeft = 0;
uint32_t flashT0 = 0;

void hwLed(bool on) {
  if (PIN_HW_LED >= 0) ledcWrite(PIN_HW_LED, on ? scale : 0);
}

// HSV (h 0..255) -> RGB, s = v = 255
void hue2rgb(uint8_t h, uint8_t &r, uint8_t &g, uint8_t &b) {
  uint8_t region = h / 43;
  uint8_t rem = (h - region * 43) * 6;
  uint8_t q = 255 - rem, t = rem;
  switch (region) {
    case 0: r = 255; g = t; b = 0; break;
    case 1: r = q; g = 255; b = 0; break;
    case 2: r = 0; g = 255; b = t; break;
    case 3: r = 0; g = q; b = 255; break;
    case 4: r = t; g = 0; b = 255; break;
    default: r = 255; g = 0; b = q; break;
  }
}

void rgb(uint8_t r, uint8_t g, uint8_t b) {
  static uint32_t last = 0xFFFFFFFF;
  uint32_t key = (r << 16) | (g << 8) | b | ((uint32_t)scale << 24);
  if (key == last) return;  // RMT nicht bei jedem Loop anwerfen
  last = key;
  rgbLedWrite(PIN_LED_RGB, r * scale / 255, g * scale / 255, b * scale / 255);
}

bool fanOn(const HwStatus &h) {
  return h.state == HwState::Connected && h.mode != HeadwindMode::Off && h.mode != HeadwindMode::Unknown && h.speed > 0;
}

}  // namespace

namespace statusled {

void begin() {
  if (PIN_HW_LED >= 0) ledcAttach(PIN_HW_LED, 5000, 8);
  hwLed(false);
}

void setBrightness(uint8_t percent) { scale = (uint16_t)percent * 255 / 100; }

void bootHold(uint32_t heldMs) {
  // < 3 s: aus, 3–10 s: langsam blinken (Kopplung), ab 10 s: schnell (Reset)
  uint32_t t = millis();
  if (heldMs >= BOOT_RESET_HOLD_MS) { hwLed((t / 80) & 1); rgb(255, 0, 0); }
  else if (heldMs >= BOOT_PAIR_HOLD_MS) { hwLed((t / 400) & 1); rgb(0, 200, 200); }
  else { hwLed(false); rgb(40, 40, 40); }
}

void flash(uint8_t count) {
  flashLeft = count;
  flashT0 = millis();
}

void tick(const HwStatus &h) {
  uint32_t t = millis();

  // Headwind-Taster-LED
  if (flashLeft) {
    uint32_t ph = (t - flashT0) / 150;           // 150 ms an, 150 ms aus
    if (ph >= (uint32_t)flashLeft * 2 + 2) flashLeft = 0;
    else hwLed(ph < (uint32_t)flashLeft * 2 && !(ph & 1));
  }
  if (!flashLeft) {
    switch (h.state) {
      case HwState::Connected: hwLed(fanOn(h)); break;               // an = Lüfter läuft
      case HwState::Pairing: hwLed((t / 150) & 1); break;            // schnell = Kopplung
      case HwState::Unpaired: hwLed((t % 2000) < 100); break;        // kurzer Blitz = nicht gekoppelt
      default: hwLed((t % 1000) < 500); break;                       // langsam = verbindet
    }
  }

  // Onboard-RGB (im Gehäuse, für Diagnose)
  switch (h.state) {
    case HwState::Connected: {
      if (!fanOn(h)) { rgb(40, 20, 0); break; }
      int s = h.speed;
      int hue = s < 80 ? 160 - 2 * s : 250 - 2 * (s - 80);  // Farbverlauf wie Original
      uint8_t r, g, b;
      hue2rgb((uint8_t)hue, r, g, b);
      rgb(r, g, b);
      break;
    }
    case HwState::Pairing: rgb(0, 200, 200); break;
    case HwState::Connecting:
    case HwState::Initializing: rgb(0, 0, 255); break;
    case HwState::Unpaired: rgb(255, 0, 0); break;
    case HwState::Backoff: rgb(160, 0, 255); break;
  }
}

}  // namespace statusled
