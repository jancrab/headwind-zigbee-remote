# Zusammenbau

![Explosionszeichnung](img/product_exploded.png)

## Verdrahtung

![Verdrahtung](img/wiring.svg)

| Taster (links → rechts) | Kontakt | ESP32-C6 |
|---|---|---|
| HEADWIND | NO / LED+ | GPIO20 / GPIO18 |
| FEET (aux2) | NO / LED+ | GPIO22 / GPIO3 |
| SEAT (aux1) | NO / LED+ | GPIO21 / GPIO2 |
| alle drei | C / LED− | GND |

- **Polung:** Taster egal (NO und C vertauschbar, nur NC nicht nehmen). LED nicht egal: + an GPIO, − an GND. Verkehrt herum bleibt sie dunkel, geht aber nicht kaputt.
- Keine Widerstände: Die Taster laufen mit internem Pullup, die LEDs sind 5-V-Typen mit eingebautem Vorwiderstand (an 3,3 V etwas dunkler).
- GND: eine Leitung vom ESP an einen Lötstern oder eine Mini-Wago, von dort je C und LED− der drei Taster. Alternativ am Taster C und LED− brücken und nur eine Leitung pro Taster zurückführen.
- Litze 0,14–0,25 mm², 10–12 cm zwischen Deckplatte und ESP, damit sich die Deckplatte zum Verschrauben aufklappen lässt.
- ESP ohne Stiftleisten, die Litzen von oben in die Pads löten. Nichts ans Platinenende gegenüber der USB-Buchse legen, dort drückt die Klemmscheibe.

## Magnete und Schrauben

Die Deckplatte hält mit **8 Magneten 8 × 2 mm** (je 4 in Deckplatte und Gehäusedomen), die beim Druck eingeschlossen werden. Querschnitt durch eine Ecke:

![Magnettaschen](img/render_magnet_section.png)

| Anzahl | Teil | Wofür |
|---|---|---|
| 8 | Scheibenmagnet 8 × 2 mm (N35–N52) | Deckplatte ↔ Gehäuse, eingedruckt |
| 1 | M3 × 5 + Scheibe DIN 9021 (Ø 9 × 0,8) | ESP-Klemmung hinter dem Platinenende |
| – | Muttern liegen bei | Taster (12 mm) von unten an der Deckplatte |
| 2 | M4 × 12 + Mutter | nur mit Profil-Konsole: Gehäuseboden → Ablage |
| 2 | M8 × 12–16 Zylinderkopf + Nutenstein M8, Nut 8 | nur mit Profil-Konsole: Konsole → 40×40-Profil |

## Druck

Jedes Projekt gibt es ohne und mit Griffmulde vorne (`*_griff.3mf`, passende STLs `*_griff.stl`); Deckplatte und Gehäuse aus derselben Variante nehmen. Fertige Bambu-Projekte (X2D 0.4, 0.20mm Standard, Bambu PLA Basic, Textured PEI), neu erzeugen mit `enclosure/make_bambu_project.py` (braucht Bambu Studio und OpenSCAD):

- **Deckplatte** `enclosure/stl/fan_control_lid_2color.3mf`: Sichtseite aufs Bett, Schrift und Icons 0,6 mm tief (die ersten 3 Layer). Platte = Filament 1 (dunkel), Schrift/Icons = Filament 2 (weiß). Beide auf der linken Düse; im Filament-Dialog die echten AMS-Slots zuordnen. **Pause bei 3,2 mm:** 4 Magnete in die Taschen legen.
- **Gehäuse + Profil-Konsole** `enclosure/stl/fan_control_body.3mf`: **Pause bei 26,8 mm** (2 Magnete in die vorderen Dome), **Pause bei 40,6 mm** (2 Magnete in die hinteren Dome).
- Magnete: einen Tropfen Sekundenkleber in die Tasche, damit die Düse den Magneten nicht herauszieht; der Magnet muss bündig unter der Taschenkante liegen. Danach am Drucker „Fortsetzen“.
- **Polung:** Alle Magnete aus einem Stapel nehmen und die obere Seite mit Edding markieren. Gehäuse: markierte Seite **nach oben**. Deckplatte: markierte Seite **nach unten** (die Deckplatte liegt beim Druck kopfüber). Vor dem Druck an zwei Magneten nachprüfen: markiert gegen unmarkiert zieht sich an.
- **Andere Drucker / ohne Projekt:** `lid.stl` (bzw. `lid_griff.stl`) und `lid_inlay.stl` zusammen als ein Objekt mit zwei Teilen laden, dem Einleger die zweite Farbe geben, Pause bei 3,2 mm setzen. Ohne AMS den Einleger weglassen, die Gravur bleibt vertieft.
- **Gehäuse** mit dem Boden aufs Bett, keine Stützen.

## Reihenfolge

1. **Deckplatte bestücken:** Die drei Taster von vorn einstecken und die Muttern von hinten anziehen. Reihenfolge von links: HEADWIND, FEET, SEAT.
2. **Verdrahten** nach dem Schema oben. Vor dem Zuschrauben am offenen Aufbau flashen und testen.
3. **ESP** zwischen die Seitenleisten legen und mit der USB-C-Buchse in den Ausschnitt der rechten Wand schieben. Hinten mit M3 × 5 und großer Scheibe festklemmen.
4. Kabel ordnen, dann die **Deckplatte** aufsetzen, die Magnete ziehen sie auf die Dome. Abnehmen: in der Griffmulde vorne unter die Kante greifen (Variante `_griff`) bzw. an der Kante abheben.
5. Optional **Profil-Konsole:** erst mit 2× M8 am Profil festschrauben, dann die Remote mit abgenommener Deckplatte auf die Ablage setzen und von innen mit 2× M4 verschrauben.
