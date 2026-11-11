# Headwind Zigbee Remote

Physische Fernbedienung (Drehgeber + 1,5" OLED) für den Wahoo® KICKR Headwind™ auf Basis eines **ESP32-C6**. Spricht per BLE mit dem Lüfter und hängt gleichzeitig als **Zigbee End Device** in Zigbee2MQTT / Home Assistant.

> Status: in Entwicklung (M0). Koexistenz BLE + Zigbee wird zuerst in einem Spike verifiziert.

## Features (geplant)

- Speed 0–100 % per Drehgeber, Modus-Anzeige, Geräteinfo
- Steuerung und Status über Home Assistant (Zigbee2MQTT, Standard-ZCL-Cluster + External Converter)
- Geräteeinstellungen (Helligkeit, Encoder-Beschleunigung, Display-Timeout) aus HA konfigurierbar, im NVS persistiert
- Gekoppelter Headwind wird gespeichert – kein Dauer-Scan

## Hardware

- ESP32-C6 SuperMini (USB-C)
- 1,5" OLED 128×128, SH1107, I2C
- KY-040 Drehgeber mit Taster

Pinbelegung: siehe [`include/config.h`](include/config.h).

## Build

PlatformIO mit [pioarduino](https://github.com/pioarduino/platform-espressif32):

```bash
pio run -e headwind-c6 -t upload && pio device monitor
```

## Credits

Dieses Projekt ist ein abgeleitetes Werk von **[headwind-ble-remote](https://gitlab.com/cyc1ingsir/headwind-ble-remote)** von **Meinhard R. (cyc1ingsir)**, lizenziert unter GPL-3.0. BLE-Protokoll und Bedienkonzept stammen aus dem Original.

## Disclaimer

DIY-Projekt, nicht mit Wahoo Fitness verbunden. Wahoo und KICKR Headwind sind Marken ihrer jeweiligen Inhaber.

## Lizenz

[GPL-3.0](LICENSE)
