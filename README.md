# Headwind Zigbee Remote

Physische Fernbedienung (Drehgeber + 1,5" OLED) für den Wahoo® KICKR Headwind™ auf Basis eines **ESP32-C6**. Spricht per BLE mit dem Lüfter und hängt gleichzeitig als **Zigbee End Device** in Zigbee2MQTT / Home Assistant.

> Status: Firmware, Z2M-Converter und Gehäuse sind fertig. Auf Hardware ist noch nichts getestet, der Koexistenz-Spike steht aus.

![Render](docs/img/render_assembly.png)

## Features

- Speed 0–100 % per Drehgeber, Modus-Anzeige, Geräteinfo
- Steuerung und Status über Home Assistant (Zigbee2MQTT, Standard-ZCL-Cluster + External Converter)
- Geräteeinstellungen (Helligkeit, Encoder-Beschleunigung, Display-Timeout) aus HA konfigurierbar, im NVS persistiert
- Gekoppelter Headwind wird gespeichert – kein Dauer-Scan
- Zwei Zusatztasten (z. B. Sitz- und Beinlüfter): schalten beliebige HA-Entities per Blueprint, Status auf Display und Tasten-LED

## Hardware

- ESP32-C6 SuperMini (USB-C)
- 1,5" OLED 128×128, SH1107, I2C
- KY-040 Drehgeber mit Taster
- 2× Taster 12 mm (Schließer, optional mit LED-Ring 5 V)

| Bauteil | Pin | ESP32-C6 |
|---|---|---|
| OLED SDA / SCL | | GPIO6 / GPIO7 |
| KY-040 CLK / DT / SW | | GPIO18 / GPIO19 / GPIO20 |
| Taste 1 (SITZ) | Kontakt → GND | GPIO21 |
| Taste 2 (BEINE) | Kontakt → GND | GPIO22 |
| LED Taste 1 / 2 | Anode direkt (5-V-LED mit Vorwiderstand), Kathode → GND | GPIO2 / GPIO3 |

Pinbelegung: siehe [`include/config.h`](include/config.h). **Verdrahtung, Schrauben, Reihenfolge:** [`docs/ASSEMBLY.md`](docs/ASSEMBLY.md). Architektur: [`docs/architecture.md`](docs/architecture.md).

## Bedienung

| Aktion | Wirkung |
|---|---|
| Drehen | Speed 0–100 % (setzt Modus MANUAL) |
| Klick | Geräteinfo ein/aus |
| Langer Druck (1,5 s) | Lüfter an (letzte Speed) / aus |
| Zusatztaste kurz | zugeordneten Lüfter umschalten (über HA) |
| Zusatztaste doppelt / lang | frei belegbar im Blueprint |
| Taster beim Booten 3 s | Kopplungsmodus (Scan nach `HEADWIND `) |
| Taster beim Booten 10 s | Factory-Reset (NVS + Zigbee) |

## Home Assistant / Zigbee2MQTT

Converter und Anleitung: [`z2m/`](z2m/README.md). Zusatztasten: Blueprint in [`ha/`](ha/README.md).

## Gehäuse

Pultgehäuse aus PETG in OpenSCAD: [`enclosure/headwind_remote.scad`](enclosure/headwind_remote.scad), fertige STLs in [`enclosure/stl/`](enclosure/stl). Neu bauen mit `enclosure/build.sh` (OpenSCAD ≥ 2025, manifold). **Vor dem Druck den Passtest machen:** [`enclosure/PASSTEST.md`](enclosure/PASSTEST.md).

**Druckfertig für Bambu Studio:** [`enclosure/stl/headwind_remote_plate.3mf`](enclosure/stl/headwind_remote_plate.3mf) –
Gehäuse, Deckplatte, Knopf, Passtest und Profil-Konsole auf einer 256 × 256-Platte (X1/P1/A1), alles schon in
Druckorientierung. Neu erzeugen mit `enclosure/make_3mf.py` (läuft auch in `build.sh`).

**Optional: Konsole für senkrechtes 40×40-Alu-Profil** – das Profil steht hinter der Remote.
`stl/mount_bracket.stl` (Winkelkonsole: Platte mit Rippe für Nut 8, Ablage, Seitenrippen) + `stl/body_mount.stl`
(Gehäuse mit 2 M4-Löchern im Boden). Konsole mit 2× M6 × 12–16 in Nutensteine (Köpfe von unten zugänglich),
Remote mit 2× M4 × 12 von innen in Muttern unter der Ablage. Die Rückseite der Remote ist um `MOUNT_TILT` = 10°
angehoben, das Display steht 25° zum Fahrer. **USB-C sitzt an der rechten Seitenwand.**

![Profil-Mount](docs/img/product_mount.png)

## Build

PlatformIO mit [pioarduino](https://github.com/pioarduino/platform-espressif32):

```bash
pio run -e headwind-c6 -t upload && pio device monitor
# 1,3" SH1106 statt SH1107:
pio run -e headwind-c6-sh1106 -t upload
```

## Credits

Dieses Projekt ist ein abgeleitetes Werk von **[headwind-ble-remote](https://gitlab.com/cyc1ingsir/headwind-ble-remote)** von **Meinhard R. (cyc1ingsir)**, lizenziert unter GPL-3.0. BLE-Protokoll und Bedienkonzept stammen aus dem Original.

## Disclaimer

DIY-Projekt, nicht mit Wahoo Fitness verbunden. Wahoo und KICKR Headwind sind Marken ihrer jeweiligen Inhaber.

## Lizenz

[GPL-3.0](LICENSE)
