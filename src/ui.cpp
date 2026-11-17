// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui.h"

#include <U8g2lib.h>
#include <Wire.h>

#include "config.h"

namespace {

#if defined(DISPLAY_SH1106_128_64)
U8G2_SH1106_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
constexpr int H = 64;
#else  // DISPLAY_SH1107_128 (Default)
U8G2_SH1107_128X128_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
constexpr int H = 128;
#endif
constexpr int W = 128;

uint32_t lastHash = 0;
uint32_t lastDraw = 0;
uint32_t lastActivity = 0;
bool asleep = false;
bool present = false;   // Display am I2C gefunden
uint8_t ledScale = 77;  // 0..255

uint32_t fnv(uint32_t h, const void *p, size_t n) {
  const uint8_t *b = (const uint8_t *)p;
  for (size_t i = 0; i < n; i++) h = (h ^ b[i]) * 16777619u;
  return h;
}

uint32_t hashModel(const UiModel &m) {
  uint32_t h = 2166136261u;
  h = fnv(h, &m.target, 1);
  h = fnv(h, &m.hw.state, 1);
  h = fnv(h, &m.hw.speed, 1);
  h = fnv(h, &m.hw.mode, 1);
  h = fnv(h, &m.hw.disconnects, 4);
  h = fnv(h, &m.hw.pairBurst, 1);
  h = fnv(h, &m.zigbeeConnected, 1);
  h = fnv(h, &m.infoPage, 1);
  if (m.infoPage) h = fnv(h, &m.hw.rssi, 1);
  bool blink = (millis() / 250) & 1;
  for (const AuxView &a : m.aux) {
    uint8_t k = a.known | (a.on << 1) | (a.pending << 2) | ((a.pending && blink) << 3);
    h = fnv(h, &k, 1);
  }
  return h;
}

void drawHeader(const UiModel &m) {
  oled.setFont(u8g2_font_6x12_tf);
  char buf[24];
  if (m.hw.state == HwState::Pairing)
    snprintf(buf, sizeof buf, "koppeln %u/%u", m.hw.pairBurst, PAIR_SCAN_BURSTS);
  else
    snprintf(buf, sizeof buf, "%s", headwind::stateName(m.hw.state));
  oled.drawStr(0, 10, buf);
  // Zigbee-Badge rechts oben
  if (m.zigbeeConnected) {
    oled.drawBox(W - 16, 0, 16, 12);
    oled.setDrawColor(0);
    oled.drawStr(W - 14, 10, "ZB");
    oled.setDrawColor(1);
  } else {
    oled.drawFrame(W - 16, 0, 16, 12);
    oled.drawStr(W - 14, 10, "ZB");
  }
  oled.drawHLine(0, 13, W);
}

void drawMain(const UiModel &m) {
  drawHeader(m);
  char buf[24];
  // Soll-Speed groß
  oled.setFont(u8g2_font_logisoso42_tn);
  snprintf(buf, sizeof buf, "%u", m.target);
  int w = oled.getStrWidth(buf);
  int base = (H == 128) ? 68 : 58;
  oled.drawStr((W - w) / 2 - 6, base, buf);
  oled.setFont(u8g2_font_helvB10_tf);
  oled.drawStr((W + w) / 2 - 4, base, "%");
  if (H < 128) return;

  // Ist + Modus
  oled.setFont(u8g2_font_6x12_tf);
  if (m.hw.state == HwState::Connected)
    snprintf(buf, sizeof buf, "Ist %u%%", m.hw.speed);
  else
    snprintf(buf, sizeof buf, "Ist --");
  oled.drawStr(0, 88, buf);
  const char *mode = headwind::modeName(m.hw.mode);
  oled.drawStr(W - oled.getStrWidth(mode), 88, mode);

  // Balken
  oled.drawFrame(0, 96, W, 12);
  oled.drawBox(2, 98, (W - 4) * m.target / 100, 8);

  // Zusatzlüfter: ein Chip pro Taste. Gefüllt = an, Rahmen = aus, "?" = noch kein Status von HA,
  // blinkend = gedrückt, Bestätigung aus HA steht aus.
  constexpr int CHIP_W = (W - 4 * (AUX_COUNT - 1)) / AUX_COUNT;
  bool blink = (millis() / 250) & 1;
  for (uint8_t i = 0; i < AUX_COUNT; i++) {
    const AuxView &a = m.aux[i];
    int x = i * (CHIP_W + 4);
    bool filled = a.pending ? blink : (a.known && a.on);
    snprintf(buf, sizeof buf, "%s %s", AUX_LABEL[i], !a.known && !a.pending ? "?" : (a.on ? "AN" : "AUS"));
    if (filled) {
      oled.drawRBox(x, 112, CHIP_W, 16, 3);
      oled.setDrawColor(0);
    } else {
      oled.drawRFrame(x, 112, CHIP_W, 16, 3);
    }
    oled.drawStr(x + (CHIP_W - oled.getStrWidth(buf)) / 2, 124, buf);
    oled.setDrawColor(1);
  }
}

void drawInfo(const UiModel &m) {
  drawHeader(m);
  oled.setFont(u8g2_font_6x12_tf);
  char buf[32];
  int y = 26;
  auto line = [&](const char *k, const String &v) {
    snprintf(buf, sizeof buf, "%-4s%s", k, v.length() ? v.c_str() : "-");
    oled.drawStr(0, y, buf);
    y += 12;
  };
  line("Mfr", m.info.manufacturer);
  line("SN", m.info.serial);
  line("HW", m.info.hwRev);
  line("FW", m.info.fwRev);
  line("MAC", m.hwAddr);
  line("RSSI", m.hw.state == HwState::Connected ? String(m.hw.rssi) + " dBm" : String(""));
  line("DC", String(m.hw.disconnects));
  line("FW", String("remote " FW_VERSION));
  uint32_t up = millis() / 1000;
  snprintf(buf, sizeof buf, "up  %luh%02lum", up / 3600, (up / 60) % 60);
  oled.drawStr(0, y, buf);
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

void ledWrite(uint8_t r, uint8_t g, uint8_t b) {
  rgbLedWrite(PIN_LED_RGB, r * ledScale / 255, g * ledScale / 255, b * ledScale / 255);
}

}  // namespace

namespace ui {

void begin() {
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(400000);
  lastActivity = millis();
  for (uint8_t addr : {0x3C, 0x3D}) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      present = true;
      oled.setI2CAddress(addr << 1);
      log_i("Display an 0x%02X", addr);
      break;
    }
  }
  if (!present) {
    log_w("Kein Display an I2C 0x3C/0x3D – laufe headless");
    return;
  }
  oled.setBusClock(400000);
  oled.begin();
  oled.enableUTF8Print();
}

void splash(const char *line1, const char *line2) {
  if (!present) return;
  oled.clearBuffer();
  oled.setFont(u8g2_font_helvB12_tf);
  oled.drawStr((W - oled.getStrWidth("HEADWIND")) / 2, H / 2 - 18, "HEADWIND");
  oled.setFont(u8g2_font_6x12_tf);
  oled.drawStr((W - oled.getStrWidth("zigbee remote")) / 2, H / 2 - 4, "zigbee remote");
  if (line1) oled.drawStr((W - oled.getStrWidth(line1)) / 2, H / 2 + 18, line1);
  if (line2) oled.drawStr((W - oled.getStrWidth(line2)) / 2, H / 2 + 32, line2);
  oled.sendBuffer();
  lastHash = 0;
}

void bootHold(uint32_t heldMs) {
  if (!present) return;
  oled.clearBuffer();
  oled.setFont(u8g2_font_6x12_tf);
  const char *what = heldMs >= BOOT_RESET_HOLD_MS ? "FACTORY RESET"
                     : heldMs >= BOOT_PAIR_HOLD_MS ? "Kopplungsmodus"
                                                   : "Taste halten...";
  oled.drawStr((W - oled.getStrWidth(what)) / 2, H / 2 - 10, what);
  if (heldMs >= BOOT_PAIR_HOLD_MS && heldMs < BOOT_RESET_HOLD_MS)
    oled.drawStr(0, H / 2 + 26, "weiter halten=Reset");
  oled.drawFrame(4, H / 2, W - 8, 10);
  uint32_t p = min<uint32_t>(heldMs, BOOT_RESET_HOLD_MS);
  oled.drawBox(6, H / 2 + 2, (W - 12) * p / BOOT_RESET_HOLD_MS, 6);
  oled.sendBuffer();
}

void render(const UiModel &m) {
  if (!present || asleep) return;
  uint32_t h = hashModel(m);
  // Uptime-Zeile einmal pro Minute aktualisieren
  uint32_t minute = millis() / 60000;
  h = fnv(h, &minute, 4);
  if (h == lastHash || millis() - lastDraw < 40) return;
  lastHash = h;
  lastDraw = millis();
  oled.clearBuffer();
  if (m.infoPage)
    drawInfo(m);
  else
    drawMain(m);
  oled.sendBuffer();
}

void setBrightness(uint8_t percent) {
  if (present) oled.setContrast((uint16_t)percent * 255 / 100);
}

void setLedBrightness(uint8_t percent) { ledScale = (uint16_t)percent * 255 / 100; }

void wake() {
  lastActivity = millis();
  if (asleep) {
    asleep = false;
    if (present) oled.setPowerSave(0);
    lastHash = 0;
  }
}

void tick(uint16_t timeoutS) {
  if (!asleep && timeoutS > 0 && millis() - lastActivity > (uint32_t)timeoutS * 1000) {
    asleep = true;
    if (present) oled.setPowerSave(1);
  }
}

bool isAsleep() { return asleep; }

void led(const UiModel &m) {
  static uint32_t last = 0xFFFFFFFF;
  uint32_t key = ((uint32_t)m.hw.state << 16) | ((uint32_t)m.hw.speed << 8) | (uint8_t)m.hw.mode | ((uint32_t)ledScale << 24);
  if (key == last) return;
  last = key;
  switch (m.hw.state) {
    case HwState::Connected: {
      if (m.hw.mode == HeadwindMode::Off || m.hw.speed == 0) { ledWrite(40, 20, 0); break; }  // gedimmtes Orange
      // Farbverlauf wie Original (Hue auf 0..255-Skala)
      int s = m.hw.speed;
      int hue = s < 80 ? 160 - 2 * s : 250 - 2 * (s - 80);
      uint8_t r, g, b;
      hue2rgb((uint8_t)hue, r, g, b);
      ledWrite(r, g, b);
      break;
    }
    case HwState::Pairing: ledWrite(0, 200, 200); break;               // cyan
    case HwState::Connecting:
    case HwState::Initializing: ledWrite(0, 0, 255); break;            // blau
    case HwState::Unpaired: ledWrite(255, 0, 0); break;                // rot
    case HwState::Backoff: ledWrite(160, 0, 255); break;               // violett
  }
}

}  // namespace ui
