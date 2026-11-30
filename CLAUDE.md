# CLAUDE.md – Headwind Zigbee Remote (ESP32-C6)

Projektkontext und verbindliche Entscheidungen. Sprache mit dem User: Deutsch, locker, knapp, direkt. User ist technisch versiert (IT, Homelab) – keine Grundlagen erklären.

## Repo-Layout

- `src/`, `include/` – Firmware (PlatformIO + pioarduino)
- `include/config.h` – **alle** Pins und Konstanten zentral, nicht im Code verstreuen
- `z2m/` – Zigbee2MQTT External Converter (`headwind_remote.mjs`) + Anleitung
- `enclosure/` – OpenSCAD-Gehäuse, `build.sh` erzeugt `stl/` und `docs/img/`
- `docs/` – Architektur (`architecture.md`), Renders, Übersichtsseite (`overview.html`, als Artifact veröffentlicht)
- `reference/headwind-ble-remote/` – Klon des Originals, **nur lokal** (gitignored), nicht committen

## Stand (2026-11-11, überholt durch Redesign 2026-11-29)

- Auf User-Wunsch wurden M3–M6 vorgezogen. Firmware komplett, Z2M-Converter, Gehäuse + STLs existieren.
- **Nichts davon ist auf Hardware getestet.** M2 (Koexistenz-Spike) bleibt Go/No-Go – erster Flash = Spike.
- Toolchain: `pio` via `uv tool install platformio`, OpenSCAD via `brew install --cask openscad@snapshot` (stabiler Cask ist gesperrt).

## Redesign „Fan Control“ (2026-11-29) – gilt vor allem Älteren unten
- **Display und Drehgeber fliegen raus.** Nur noch 3 Taster (12 mm, 5-V-LED mit Vorwiderstand, direkt am GPIO), von links: **HEADWIND** (GPIO20, LED 18), **FEET** (= aux2, GPIO22, LED 3), **SEAT** (= aux1, GPIO21, LED 2).
- HEADWIND: kurz = an/aus per BLE, doppelt = Stufe 25/50/75/100. Beim Einstecken halten: 3 s Kopplung, 10 s Factory-Reset. LED: an = läuft, langsam blinkend = verbindet, schnell = Kopplung, Blitz = ungekoppelt.
- FEET/SEAT: unverändert über HA-Blueprint (aux1/aux2), Status auf der Tasten-LED.
- Firmware: `ui.cpp`/`encoder.cpp` gelöscht, neu `status_led.cpp`, U8g2 raus. Settings nur noch `ledBrightness`, `lastSpeed`, MAC.
- **Zigbee: EP 5/6/8 entfernt** (Nummern der übrigen bleiben: 1–4, 7, 9, 10). Layout-Wechsel ⇒ `zb_storage` löschen + in Z2M neu anlernen.
- Gehäuse: 96 × 66 mm (seit Magneten 2026-11-30, vorher 90), H_FRONT 28, Neigung 15°. Gravur 0,6 mm: Titel „FAN CONTROL“, Icons Wind / Kettenblatt+Pedale / Rennsitz, Labels. Einleger `lid_inlay` für Zweifarbdruck; 3MF `stl/fan_control_plate.3mf` legt Deckplatte als ein Objekt mit 2 Teilen an. ESP hinten rechts (`ESP_Y` 41,5), Profil-Konsole bleibt (`FLOOR_SCREWS` neu).
- **Bambu-Projekte** `stl/fan_control_lid_2color.3mf` + `stl/fan_control_body.3mf` via `make_bambu_project.py`: User-Drucker **X2D 0.4** (2 Düsen: links Direct Drive, rechts Bowden). Bambu-CLI `--assemble` baut das Projekt, Skript patcht Teil-Extruder, Farben, `filament_map` 1/1 (PETG Basic X2D nur für DD-Düse), Düsen-Arrays + Plate-`filament_maps` (sonst bricht der Slice ab). System-Presets liegen in `~/Library/Application Support/BambuStudio/system/BBL`, X2D-G-Code in separaten „template“-Dateien. CLI-Grenzen: `--load-filament-ids` segfaultet, G-Code-Export mit Filamentwechsel scheitert → Prüfung nur bis „Slicing process finished“.
- **Magnete statt Schrauben (2026-11-30):** 8 × 2 mm, je 4 in Deckplatte (Verdickung `LID_BOSS_H` unten, Tasche 0,8 über Sichtseite) und senkrechten Domen Ø 11 (`BOSS_INSET` 7,4). Taschen liegen auf Layergrenzen (0,2), Pausenhöhen per echo `MAGNET_PAUSE` (Deckel 3,2, Body 26,8 / 40,6). Dafür W 96, `BTN_Y` 17, `ESP_Y` 41,5. Material jetzt **PLA** (Bambu PLA Basic X2D).
- **2026-11-30 später:** Icons neu nach User-Fotos (Headwind-Lüfter von vorn, Pedalbox Kupplung/Bremse/Gas, Rennschale von vorn mit 2 Gurtschlitzen). Griffmulde `GRIP` vorne mittig; build.sh baut beide Varianten (`*_griff.stl`, `*_griff.3mf`). Konsole jetzt **M8** (8,4-mm-Löcher, Nutensteine M8 in Nut 8).
- Bambu-Pausen: `Metadata/custom_gcode_per_layer.xml`, `type="1"` (PausePrint), `gcode="M400 U1"`; `top_z` = print_z des Layers, **vor** dem pausiert wird (per Body-G-Code geprüft). Einfarbiger Body exportiert im CLI G-Code, mehrfarbiger Deckel nicht.
- OLED-/Encoder-Notizen unten sind Historie.

## Entschieden in M1
- **BLE-Lib: Core `libraries/BLE`** (Arduino 3.3.12, NimBLE-Backend auf C6). Baut zusammen mit Zigbee ED ohne Konflikte, keine Extra-Lib.
- Core-Makro `PIN_RGB_LED` existiert → eigene Namen `PIN_LED_*`.
- **Eigene `partitions.csv`**: 2× 1,8 MB OTA-Slots + `zb_storage`/`zb_fct`, kein SPIFFS (Default `zigbee.csv` hat nur 1,25 MB/App).
- Arduino-Zigbee: `set*()` ruft den eigenen Change-Callback auf → `localSet`-Guard in `zigbee_iface.cpp`. Multistate-State-Namen sind in der Lib auskommentiert → nur Anzahl setzen, Namen im Converter.
- Z2M-Converter mit eigenen fz/tz statt `modernExtend`, weil `endpointNames` Property-Suffixe erzeugt (`speed_speed`).
- Gehäuse: vorerst **Tisch-Pultform** (Montageort offen), Deckplatte face-down drucken.

## Hardware-Test 2026-11-14
- C6FH4 rev v0.2 bestätigt, Headwind „HEADWIND CCBB“ FW 2.0.57, Zigbee gejoint.
- BLE-Supervision-Timeout 600 ms → 4 s (riss sonst nach jedem Conn-Param-Update ab), BLE wartet beim Start auf Zigbee-Join.
- `Zigbee.connected()` wird nach Abriss nicht zurückgesetzt → Gate ist nur best effort.

## Zusatztasten (2026-11-17)
- 2 Taster (GPIO21/22, LED GPIO2/3; Taster-LED ist 5-V-Typ mit eingebautem Vorwiderstand → direkt am GPIO, kein Extra-Widerstand), Labels „SITZ“/„BEINE“ in `config.h`.
- Remote schaltet nichts selbst: Multistate-Input-Report auf EP 9/10 (`aux*_single/double/hold/sync`) → HA-Blueprint (`ha/blueprints/`) toggelt Ziel-Entity und schreibt Zustand auf den Multistate-Output desselben EPs zurück.
- MSI auf EP 9/10 im Converter **nur binden, kein configureReporting** (periodische Reports wären Phantom-Tastendrücke). Converter filtert doppelte ZCL-Sequenznummern + 300-ms-Fenster.
- **ZBOSS-Limit: max. 10 ZCL-Endpoints** (`ZB_ZCL_MAX_EP_NUMBER 10U`, vorkompiliert). EP 11+ werden nur app-seitig registriert, Report darauf → `esp_zigbee_zcl_command.c:263` Assertion → Bootloop. Layout jetzt: EP1 AO speed + AI rssi, EP3 BI connected + BO repair, EP5–8 Konfig, EP9/10 Tasten.
- Explizite Reports gehen direkt an den Koordinator (0x0000/EP1), nicht an die Binding-Tabelle (`reportToCoordinator`).
- **Endpoint-Layout ändern ⇒ `zb_storage` löschen + in Z2M neu anlernen.** ZBOSS stellt gespeicherte Reporting-Konfiguration fürs alte Layout wieder her und assertet sonst beim ersten Report. Löschen: `~/.platformio/penv/bin/python -m esptool --chip esp32c6 --port <port> erase-region 0x3B0000 0x4000` (NVS/Headwind-Kopplung bleibt).
- Optimistische Anzeige, 3 s Timeout ohne HA-Bestätigung. Nach (Re-)Join `sync` → Blueprint liefert Status.
- Gehäuse dafür auf 78 mm Breite vergrößert; SCAD prüft Bauraum per `assert`.

## Gehäuse-Maße (2026-11-29)
- Taster: 12-mm-Einbauloch, Encoder: M7 (7-mm-Gewinde) – passen zu `BTN_HOLE` 12,2 / `ENC_HOLE` 7,4.
- OLED **gemessen**: Platine 34,2 × 47,3, Glas 37,2 × 34,4 (quer, steht seitlich über), Lochabstand **Mitte–Mitte 28,2 × 40,1** (vom User bestätigt; alte Angabe „außen 27,6 × 40,8“ war falsch). Annahmen dazu: Loch-Ø 2,6, Glas mittig zwischen den Lochreihen, Glasdicke 1,6, Pixelfläche mittig.
- Dadurch Gehäuse 78 × 88 mm, vorne 27 / hinten ~51 mm, Encoder/Taster bei `ENC_Y` 17 (Display sonst vom Knopf verdeckt).
- **Passtest-Druck (2026-11-29): Taster + Encoder passen.** Display und ESP passten nicht → Datenblatt-Display (Glas 37,3 × 33,9 × 1,45, aktiv 26,86, Modul 34 × 47 × 11,3 mit gerader Leiste) und ESP gemessen 26,1 × 18,1 übernommen, neuer Passtest nötig. Verdrahtung/Montage: `docs/ASSEMBLY.md`, `docs/img/wiring.svg`. OLED: M2-Schrauben verworfen → 4 Zentrierstifte (Ø Loch − 0,4) + Heißkleber, Loch-Ø 2,6 weiter angenommen. ESP-Schnappnasen verworfen (ESP ging nicht rein) → Klemmdom (**ESP-Wiege im Druck bestätigt**). Glastasche nach Druck lang +2,5 / kurz +1,2 (`OLED_POCKET_EXTRA`); Display 1 mm nach vorn (`DISP_Y`), Platinenhinterkante stieß an den Zentrierrand hinter dem Platinenende, M3 × 5 + Scheibe DIN 9021 (`ESP_CLAMP_Y`).
- Noch geschätzt: Taster-Einbautiefe (25), KY-040-Welle (D 6/4,5, Länge 15), SuperMini-Dicke/USB-Höhe. Passtest `stl/fittest.stl` prüft das.
- **Digitaler Passtest `enclosure/check.py`** (läuft in `build.sh`): alle Bauteil-Modelle paarweise geschnitten, Exit 1 bei Kollision. Daraus: OLED braucht **gewinkelte Stiftleiste** oder angelötete Kabel – gerade Dupont stößt in die Rückwand.
- Produktbilder `docs/img/product_*.png` zeigen den echten UI-Inhalt aus `ui.cpp`.
- **Bambu-Druckplatte** `stl/headwind_remote_plate.3mf` aus `make_3mf.py` (Standard-3MF, 256er-Platte, Abbruch bei nicht-mannigfaltigen Netzen). Fix dafür: Wand + Schraubdome erst vereinen, dann einmal an der Deckplattenebene schneiden; Zentrierrand 0,01 mm in die Platte.
- **Profil-Mount, Stand 2026-11-29:** 40×40-Profil steht **senkrecht hinter** der Remote (User-Angabe). Verworfen: Keil an der Rückwand (Profil vor der USB-Buchse), Keil-Adapter unten (setzte waagerechtes Profil voraus). Jetzt: separate **Winkelkonsole** `mount_bracket.stl` (Platte mit Rippe in senkrechter Nut 8, 2× M6 übereinander, Köpfe vorne, Inbus von unten zwischen den Seitenrippen; Ablage unter der Remote; gedruckt Ablage-Oberseite aufs Bett) + `body_mount.stl` mit 2× M4 durch den Boden in Muttertaschen der Ablage (`FLOOR_SCREWS`). `MOUNT_TILT` 10° = Rückseite höher, Display 25°; negative Werte per assert gesperrt (Platte würde in die Rückwand kippen).
- **ESP32 + USB-C an der rechten Seitenwand** (`ESP_Y`), damit die Rückseite fürs Profil frei ist – gilt für alle Gehäusevarianten.

## 1. Ziel

Nachbau von **https://gitlab.com/cyc1ingsir/headwind-ble-remote** (GPL-3.0): eine physische Fernbedienung (Drehgeber + OLED) für den **Wahoo KICKR Headwind** Lüfter, die per BLE mit dem Lüfter spricht.

Erweiterung gegenüber dem Original:
- **ESP32-C6** statt klassischem ESP32
- Gerät ist zusätzlich ein **Zigbee End Device** und hängt in Zigbee2MQTT (läuft in Home Assistant)
- Über HA/Z2M: Lüfter steuern (Speed, An/Aus), Status sehen, und **Geräteeinstellungen konfigurieren** (persistiert im NVS)
- Bedienung am Drehgeber funktioniert weiterhin unabhängig von HA

Lizenz: abgeleitetes Werk → **GPL-3.0**, Original-Autor im README nennen.

## 3. Hardware

| Teil | Details | Hinweise |
|---|---|---|
| MCU | 3× „ESP32-C6 Mini Dev-Board“ (SuperMini-Bauform, USB-C) | **Chip-Aufdruck prüfen: ESP32-C6, nicht ESP32-C61** (C61 hat kein 802.15.4). Meist 4 MB Flash, native USB (kein UART-Chip). Onboard WS2812 an **GPIO8**, Status-LED meist an GPIO15. |
| Display | 1,5" OLED 128×128, **SH1107**, **I2C**, 4 Pin, weiß | Pin-Reihenfolge VCC/GND auf der Platine prüfen. I2C-Adresse 0x3C oder 0x3D. |
| Encoder | KY-040 (EC11, 20 Rastungen, mit Taster) | Version mit M7-Gewinde für Gehäusemontage. |
| Strom | USB-C 5 V | Dauerbetrieb, keine Akku-Anforderung. |
| Headwind | KICKR Headwind | Ab FW 1.0.3 bis zu 3 BLE-Verbindungen parallel → Remote blockiert Wahoo-App/Zwift nicht. |

User hat einen 3D-Drucker → Gehäuse später als OpenSCAD. Montageort erfragen, bevor ein Gehäuse entsteht.

### Pinbelegung (Vorschlag – gegen das echte Board prüfen)

Vermeiden: Strapping-Pins **GPIO4, 5, 8, 9, 15**, USB **GPIO12/13**, UART0 **GPIO16/17**.

| Funktion | GPIO |
|---|---|
| I2C SDA (OLED) | 6 |
| I2C SCL (OLED) | 7 |
| Encoder CLK (A) | 18 |
| Encoder DT (B) | 19 |
| Encoder SW | 20 |
| RGB-LED (onboard WS2812) | 8 |

## 4. Original-Projekt (Analyse)

PlatformIO + Arduino, klassischer ESP32 (WROOM-32). Libs: NimBLE-Arduino 1.4.2, U8g2, ArduinoLog, AiEsp32RotaryEncoder, FastLED, OneButton, Uptime. Optionales Loki-Logging (WLAN) – **nicht übernehmen**.

Dateien (`src/`): `main.cpp` (Setup/Loop, Scan, Connect), `headwindclient.*` (Protokoll), `headwindclientcallbacks.*` (onConnect/onDisconnect), `scancallbacks.*`, `headwinddisplay.*` (UI), `rgbstatusled.*`, `rotary-ky-40.h`; `include/logo.h` (XBM 100×64). BLE-Mitschnitte als pcapng in `BLE_captures/`. (Die 128×128-Variante im Original ist ein SSD1327 per SPI – nicht unser Display.)

Verhalten:
- Scannt **endlos** (`scanTime = 0`, aktiv, interval 45 / window 15) nach Gerätename mit Präfix **`"HEADWIND "`** (mit Leerzeichen), verbindet zum ersten Treffer, nach Disconnect wieder Endlos-Scan.
- Connect-Params initial `setConnectionParams(12, 12, 0, 51)`, nach Connect `updateConnParams(120, 120, 0, 60)` (150 ms Intervall).
- Encoder: Grenzen 0–100, kein Wrap, `setAcceleration(15)`, `ROTARY_ENCODER_STEPS 4`. Jede Änderung → Speed sofort senden.
- Taster: Long-Press (1500 ms) → Modus OFF, aber nur wenn Speed == 0. Klick bei Speed 0 → Geräteinfo-Seite ein/aus (Hersteller, Serial, HW/FW-Rev, RSSI).
- Display: Logo + Version beim Start, Statuszeile („scanning..“, „connecting...“), Soll-Speed groß (`u8g2_font_7Segments_26x42_mn`), Ist-Speed, Modus, Uptime, Disconnect-Zähler.
- LED: CONNECTING blau, CONNECTED orange, DISCONNECTED violett; bei Speed-Notify Farbe nach Speed (`speed < 80 ? hue = 160 - 2*speed : hue = 250 - 2*(speed-80)`).

Schwächen, die wir **nicht** übernehmen:
- Endlos-Scan (Koexistenz-Problem, s. Abschnitt 6).
- `initDevice()` setzt nach Connect blind Manual + Speed 0, wenn der Modus noch unbekannt ist (erste Notification noch nicht da) → laufender Lüfter wird beim Reconnect gestoppt. Stattdessen erste Notification abwarten (Timeout ~1–2 s).
- `remoteCharacteristic0x20/0x19` im Header nicht mit `nullptr` initialisiert.

## 5. Headwind BLE-Protokoll

Alle UUIDs Basis `xxxxxxxx-0a7d-4ab3-97fa-f1500f9feb8b`:

| Rolle | Service | Characteristic | Nutzung |
|---|---|---|---|
| Control | `a026ee0c-…` | `a026e038-…` (Handle 0x20) | Write (ohne Response) + **Notify abonnieren** |
| Init | `a026ee01-…` | `a026e002-…` (Handle 0x19) | Write, kein Subscribe |
| Device Info | `0x180A` | `0x2A29` Hersteller, `0x2A25` Serial, `0x2A27` HW-Rev, `0x2A26` FW-Rev | Read |

Init-Sequenz nach Connect + Subscribe (Reihenfolge exakt so):
1. auf `e038`: `01` → `03` → `05` → `06 75 00 00 AB BB 08 00 00`
2. auf `e002`: `20 EE FC` → `23`

Befehle (auf `e038`):
- Speed setzen: `02 <0..100>` (vorher Modus Manual setzen, falls nicht Manual)
- Modus setzen: `04 <mode>` mit `01` OFF, `02` HEARTRATE, `03` SPEED, `04` MANUAL

Notification (auf `e038`): `FD 01 <speed> <mode>` (Länge ≥ 4). Modus > 4 → UNKNOWN.

## 6. Architektur-Entscheidungen (verbindlich)

### Zigbee-Rolle: End Device, NICHT Router
ESP32-C6 hat **ein** 2,4-GHz-Radio für BLE + 802.15.4 (Time-Slicing). Espressif-Koexistenztabelle (ESP32-C6):

| 802.15.4-Rolle | BLE Scan | BLE Advertising | BLE Connected |
|---|---|---|---|
| Scan | X | Y | Y |
| Router | **X** | Y | Y |
| End Device | **C1** (instabil) | Y | **Y** |

Router braucht Dauerempfang; 802.15.4-Normal-RX hat niedrigste Priorität → **End Device**. USB-versorgt → nicht-schlafend konfigurieren (rx_on_when_idle bzw. kurzes Poll-Intervall), damit HA-Befehle sofort ankommen.

### Kein Dauer-Scan
- **Kopplungsmodus**: scannt nach `"HEADWIND "`, speichert MAC + Adresstyp im NVS (`Preferences`). Auslöser: keine MAC gespeichert, Long-Press beim Booten, oder HA-Schalter „Neu koppeln“.
- **Normalbetrieb**: direkt per gespeicherter Adresse verbinden, kein Scan. Reconnect mit Backoff.
- Scan-Phasen kurz halten.

### Koexistenz-Konfig
- `CONFIG_ESP_COEX_SW_COEXIST_ENABLE` ist default y, sobald BT und 802.15.4 aktiv sind.
- Arduino-Lib-Builder `defconfig.esp32c6`: NimBLE an, Bluedroid aus, `CONFIG_ZB_ENABLED=y`, `CONFIG_ZB_ZED=y` → BLE + 802.15.4 parallel ist ein vorgesehener Fall.
- **Kein WLAN** im Normalbetrieb. Updates per USB, optional später Zigbee-OTA.

### Framework & Libs
- **PlatformIO + pioarduino** (Arduino-Core 3.3.x+).
- Board-Basis `esp32-c6-devkitm-1` (4 MB), Flashgröße gegen echtes Board prüfen. Native USB: `-DARDUINO_USB_MODE=1 -DARDUINO_USB_CDC_ON_BOOT=1`.
- Zigbee: Arduino-Zigbee-Lib aus dem Core. `-DZIGBEE_MODE_ED`, Partitionstabelle mit `zb_storage` + `zb_fct`. Beispiele im Core: `Zigbee_Analog_Input_Output`, `Zigbee_Binary_Input_Output`, `Zigbee_Multistate_Input_Output`, `Zigbee_Fan_Control`, `Zigbee_OTA_Client`.
- BLE: **Risiko zuerst klären** – NimBLE-Arduino 2.x vs. im Core vorkompilierter NimBLE-Host (Symbolkonflikte?). Fallback: Core-BLE-Lib oder esp-nimble-cpp. Entscheidung in M1/M2 per echtem Build.
- Display: **U8g2**, `U8G2_SH1107_128X128_F_HW_I2C`. Falls versetzt: `PIMORONI_128X128`, `SEEED_128X128`. Display-Typ per Build-Flag umschaltbar (SH1106 1,3" als Alternative). Nur geänderte Bereiche neu zeichnen (`updateDisplayArea`) – I2C-Vollbild ≈ 50 ms.
- LED: Core-Funktion `rgbLedWrite()` statt FastLED.
- Encoder: AiEsp32RotaryEncoder auf C6 prüfen, sonst eigene ISR-Quadraturauswertung mit Beschleunigung.
- Taster: OneButton.

## 7. Zigbee-Exposition (HA via Zigbee2MQTT)

Nur Standard-ZCL-Cluster. Pro Analog-Wert ein eigener Endpoint. Basic-Cluster: `DIY` / `HeadwindRemote`, SW-Build-ID = Firmware-Version.

| HA-Entity | Cluster | Richtung | Funktion |
|---|---|---|---|
| Lüfter-Speed 0–100 % | Analog Output | R/W, Reporting | Speed setzen/zurücklesen |
| Lüfter an/aus | On/Off | R/W | An = Manual mit letzter Speed; Aus = Modus OFF |
| Headwind verbunden | Binary Input | R, Reporting | BLE-Verbindungsstatus |
| Headwind-Modus | Multistate Input (OFF/HR/SPEED/MANUAL) | R | aktueller Modus |
| BLE-RSSI | Analog Input | R | Diagnose |
| Encoder-Beschleunigung | Analog Output | R/W | Konfig, NVS |
| Display-Helligkeit | Analog Output | R/W | Konfig, NVS |
| LED-Helligkeit | Analog Output | R/W | Konfig, NVS |
| Display-Timeout (s) | Analog Output | R/W | Konfig, NVS (0 = aus) |
| Neu koppeln | On/Off (eigener EP) | W | startet Kopplungsscan, setzt sich danach zurück |
| Zusatztasten-Aktionen | Multistate Input (EP 9/10) | R (Report pro Druck) | `aux1_single/double/hold/sync`, `aux2_…` |
| Status Zusatzlüfter | Multistate Output 0/1 (EP 9/10) | W (von HA) | Anzeige auf Display + Tasten-LED |

Am Drehgeber geänderte Werte per Attribut-Reporting nach Z2M zurückmelden. Speed-Reporting entprellen (~300 ms Ruhe am Encoder).

Dazu ein **Z2M External Converter** (JS, `modernExtend`: numeric/binary/enumLookup/onOff): Endpoints benennen, Modus als Enum, Konfig-Werte als Settings kategorisiert. Ablage in Z2M: `external_converters/`.

## 8. Konfig/Persistenz
- NVS (`Preferences`): Headwind-MAC + Adresstyp, Encoder-Beschleunigung, Display-/LED-Helligkeit, Display-Timeout, letzte Speed.
- Zigbee-Netzwerkdaten in `zb_storage`. Factory-Reset (Zigbee + NVS) per sehr langem Druck beim Booten (~10 s), auf dem Display bestätigen.

## 9. Meilensteine

- **M0 Repo**: Git + GitHub, CLAUDE.md, README (Attribution), LICENSE, `.gitignore`, `platformio.ini`-Gerüst.
- **M1 Toolchain**: pioarduino-Build für C6, LED blinkt an GPIO8, Serial-Log über USB-CDC. BLE-Lib-Frage per Testbuild mit BLE + Zigbee gleichzeitig klären.
- **M2 Koexistenz-Spike (Go/No-Go)**: BLE-Central zum Headwind (Scan, Init, Notify, Speed setzen) + Zigbee ED mit **einem** Analog Output „Speed“. In Z2M anlernen. 30 min Speed aus HA hin und her, Abbrüche und Latenz loggen. **Erst bei stabilem Ergebnis weiter – vorher keinen großen Port.**
- **M3 UI-Port**: SH1107 (Layout 128×128 neu, große Ziffern), Encoder mit Beschleunigung, Taster, LED.
- **M4 Kopplung + Reconnect**: NVS-MAC, Direkt-Connect, Backoff, Kopplungsmodus.
- **M5 Zigbee komplett**: alle Entities aus Abschnitt 7, Reporting, Konfig via HA, Z2M Converter, Test in HA.
- **M6 Feinschliff**: Factory-Reset, optional Zigbee-OTA, Gehäuse (OpenSCAD) nach Klärung des Montageorts.

## 10. Offene Fragen an den User
- KY-040 schon gekauft? Breadboard/Jumper vorhanden?
- Maße der echten Module (OLED-Platine/Löcher, SuperMini-Dicke, USB-Höhe) fürs Gehäuse
- Foto vom Board-Aufdruck (Pinbelegung, Chip-Markierung C6 vs. C61)
- Headwind-Firmware-Version
- Montageort für Gehäuse/Halterung (aktuell Tischgehäuse als Default)

## 11. Referenzen
- Original: https://gitlab.com/cyc1ingsir/headwind-ble-remote
- ESP-IDF RF Coexistence (C6): https://docs.espressif.com/projects/esp-idf/en/latest/esp32c6/api-guides/coexist.html
- ESP-IDF Coex-Kconfig: https://github.com/espressif/esp-idf/blob/master/components/esp_coex/Kconfig
- Arduino Lib-Builder C6-Config: https://github.com/espressif/esp32-arduino-lib-builder/blob/master/configs/defconfig.esp32c6
- Arduino-ESP32 Zigbee-Lib: https://github.com/espressif/arduino-esp32/tree/master/libraries/Zigbee
- pioarduino: https://github.com/pioarduino/platform-espressif32
- U8g2: https://github.com/olikraus/u8g2
- Headwind Firmware Release Notes: https://support.wahoofitness.com/hc/en-us/articles/360000760259-KICKR-HEADWIND-Firmware-Release-Notes
