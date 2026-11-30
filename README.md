# Headwind Fan Control (Zigbee Remote)

Bedienteil mit drei Tastern für den Wahoo® KICKR Headwind™ und zwei weitere Lüfter am Rad-Rig, auf Basis eines **ESP32-C6**. Spricht per BLE mit dem Headwind und hängt gleichzeitig als **Zigbee End Device** in Zigbee2MQTT / Home Assistant.

> Status: Redesign 2026-11-29 ohne Display und Drehgeber. Firmware baut, Gehäuse und Z2M-Converter sind fertig. Die neue Variante ist noch nicht auf Hardware getestet.

![Fan Control](docs/img/product_hero.png)

## Features

- **HEADWIND**: schaltet den Headwind direkt per BLE (funktioniert auch ohne HA)
- **FEET / SEAT**: schalten beliebige HA-Entities per Blueprint, Status kommt aus HA zurück auf die Tasten-LED
- Headwind-Speed, Modus und Verbindung zusätzlich über Home Assistant steuer- und sichtbar
- LED-Helligkeit aus HA konfigurierbar, im NVS persistiert
- Gekoppelter Headwind wird gespeichert – kein Dauer-Scan

## Hardware

- ESP32-C6 SuperMini (USB-C)
- 3× Taster 12 mm (Schließer, LED-Ring 5 V mit eingebautem Vorwiderstand)

| Taster (links → rechts) | Kontakt NO / LED+ | C / LED− |
|---|---|---|
| HEADWIND | GPIO20 / GPIO18 | GND |
| FEET (aux2) | GPIO22 / GPIO3 | GND |
| SEAT (aux1) | GPIO21 / GPIO2 | GND |

Keine Widerstände nötig. Pinbelegung: [`include/config.h`](include/config.h). **Verdrahtung, Schrauben, Reihenfolge:** [`docs/ASSEMBLY.md`](docs/ASSEMBLY.md). Architektur: [`docs/architecture.md`](docs/architecture.md).

## Bedienung

| Taste | Aktion | Wirkung |
|---|---|---|
| HEADWIND | kurz | Lüfter an (letzte Speed) / aus |
| HEADWIND | doppelt | nächste Stufe 25 → 50 → 75 → 100 %, LED blinkt 1–4× |
| FEET / SEAT | kurz | zugeordneten Lüfter umschalten (über HA) |
| FEET / SEAT | doppelt / lang | frei belegbar im Blueprint |
| HEADWIND beim Einstecken | 3 s halten | Kopplungsmodus (Scan nach `HEADWIND `) |
| HEADWIND beim Einstecken | 10 s halten | Factory-Reset (NVS + Zigbee) |

**LED HEADWIND:** an = Lüfter läuft, aus = Lüfter aus, langsam blinkend = verbindet, schnell blinkend = Kopplung, kurzer Blitz alle 2 s = nicht gekoppelt.
**LED FEET / SEAT:** an/aus = Status aus HA, schnelles Blinken = wartet auf Bestätigung (max. 3 s).

## Home Assistant / Zigbee2MQTT

Converter und Anleitung: [`z2m/`](z2m/README.md). Zusatztasten: Blueprint in [`ha/`](ha/README.md).

## Gehäuse

Pultgehäuse aus PLA (96 × 66 mm), Deckplatte mit 8 eingedruckten Magneten 8 × 2 mm statt Schrauben, in OpenSCAD: [`enclosure/headwind_remote.scad`](enclosure/headwind_remote.scad), fertige STLs in [`enclosure/stl/`](enclosure/stl). Titel „FAN CONTROL“, Icons (Headwind-Lüfter, Pedalbox, Rennschale) und Beschriftung sind in die Deckplatte graviert, als eigener Einleger für den Zweifarbdruck. Neu bauen mit `enclosure/build.sh` (OpenSCAD ≥ 2025, manifold). Passtest: [`enclosure/PASSTEST.md`](enclosure/PASSTEST.md).

**Druckfertig für Bambu Studio:** [`enclosure/stl/fan_control_plate.3mf`](enclosure/stl/fan_control_plate.3mf) –
Deckplatte (2 Teile: Platte + Schrift für die 2. Farbe), Gehäuse, Gravur-Passtest und Profil-Konsole auf einer
256 × 256-Platte (X1/P1/A1), alles schon in Druckorientierung. Neu erzeugen mit `enclosure/make_3mf.py` (läuft auch in `build.sh`).

**Bambu-Projekte (X2D, PLA, Farben und Magnet-Pausen gesetzt):** Deckplatte zweifarbig [`enclosure/stl/fan_control_lid_2color.3mf`](enclosure/stl/fan_control_lid_2color.3mf), Gehäuse + Konsole [`enclosure/stl/fan_control_body.3mf`](enclosure/stl/fan_control_body.3mf), erzeugt mit `enclosure/make_bambu_project.py`. Pausen und Polung: [`docs/ASSEMBLY.md`](docs/ASSEMBLY.md#druck).

**Optional: Konsole für senkrechtes 40×40-Alu-Profil** – das Profil steht hinter der Remote.
`stl/mount_bracket.stl` (Winkelkonsole: Platte mit Rippe für Nut 8, Ablage, Seitenrippen) + `stl/body_mount.stl`
(Gehäuse mit 2 M4-Löchern im Boden). Konsole mit 2× M8 × 12–16 in Nutensteine M8 (Löcher 8,4 mm) (Köpfe von unten zugänglich),
Remote mit 2× M4 × 12 von innen in Muttern unter der Ablage. Die Rückseite der Remote ist um `MOUNT_TILT` = 10°
angehoben, das Bedienfeld steht 25° zum Fahrer. **USB-C sitzt an der rechten Seitenwand.**

![Profil-Mount](docs/img/product_mount.png)

## Build

PlatformIO mit [pioarduino](https://github.com/pioarduino/platform-espressif32):

```bash
pio run -e headwind-c6 -t upload && pio device monitor
```

## Credits

Dieses Projekt ist ein abgeleitetes Werk von **[headwind-ble-remote](https://gitlab.com/cyc1ingsir/headwind-ble-remote)** von **Meinhard R. (cyc1ingsir)**, lizenziert unter GPL-3.0. Das BLE-Protokoll stammt aus dem Original.

## Disclaimer

DIY-Projekt, nicht mit Wahoo Fitness verbunden. Wahoo und KICKR Headwind sind Marken ihrer jeweiligen Inhaber.

## Lizenz

[GPL-3.0](LICENSE)
