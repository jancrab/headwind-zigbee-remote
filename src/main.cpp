// Headwind Zigbee Remote – M1 Toolchain-Check: LED-Blink + USB-CDC-Log
// SPDX-License-Identifier: GPL-3.0-or-later
#include <Arduino.h>
#include "config.h"

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.printf("Headwind Zigbee Remote %s\n", FW_VERSION);
  Serial.printf("Chip: %s rev %d, Flash %u MB\n", ESP.getChipModel(),
                ESP.getChipRevision(), ESP.getFlashChipSize() / (1024 * 1024));
}

void loop() {
  static uint8_t hue = 0;
  // grob HSV->RGB, nur für den Blinktest
  uint8_t r = (hue < 85) ? 85 - hue : (hue < 170 ? 0 : hue - 170);
  uint8_t g = (hue < 85) ? hue : (hue < 170 ? 170 - hue : 0);
  uint8_t b = (hue < 85) ? 0 : (hue < 170 ? hue - 85 : 255 - hue);
  rgbLedWrite(PIN_RGB_LED, r / 4, g / 4, b / 4);
  hue += 8;
  if (hue % 64 == 0) Serial.printf("alive, uptime %lus\n", millis() / 1000);
  delay(100);
}
