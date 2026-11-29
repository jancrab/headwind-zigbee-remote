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

- Keine Widerstände: Die Taster laufen mit internem Pullup, die LEDs sind 5-V-Typen mit eingebautem Vorwiderstand (an 3,3 V etwas dunkler).
- GND: eine Leitung vom ESP an einen Lötstern oder eine Mini-Wago, von dort je C und LED− der drei Taster. Alternativ am Taster C und LED− brücken und nur eine Leitung pro Taster zurückführen.
- Litze 0,14–0,25 mm², 10–12 cm zwischen Deckplatte und ESP, damit sich die Deckplatte zum Verschrauben aufklappen lässt.
- ESP ohne Stiftleisten, die Litzen von oben in die Pads löten. Nichts ans Platinenende gegenüber der USB-Buchse legen, dort drückt die Klemmscheibe.

## Schrauben

| Anzahl | Teil | Wofür |
|---|---|---|
| 4 | M3 × 12 Senkkopf, selbstschneidend (oder Blechschraube 3 × 12) | Deckplatte → Gehäusedome |
| 1 | M3 × 5 + Scheibe DIN 9021 (Ø 9 × 0,8) | ESP-Klemmung hinter dem Platinenende |
| – | Muttern liegen bei | Taster (12 mm) von unten an der Deckplatte |
| 2 | M4 × 12 + Mutter | nur mit Profil-Konsole: Gehäuseboden → Ablage |
| 2 | M6 × 12–16 + Nutenstein Nut 8 | nur mit Profil-Konsole: Konsole → 40×40-Profil |

## Druck

- **Deckplatte** mit der Sichtseite aufs Bett. Schrift und Icons sind 0,6 mm tief graviert (3 Layer).
- **Zweifarbig (AMS):** In der 3MF ist die Deckplatte ein Objekt aus zwei Teilen. Dem Teil `lid_inlay` die zweite Farbe zuweisen, dann liegt die Schrift bündig in der Platte. Ohne AMS: Teil löschen, die Gravur bleibt vertieft (optional mit Farbe ausmalen).
- **Gehäuse** mit dem Boden aufs Bett, keine Stützen.

## Reihenfolge

1. **Deckplatte bestücken:** Die drei Taster von vorn einstecken und die Muttern von hinten anziehen. Reihenfolge von links: HEADWIND, FEET, SEAT.
2. **Verdrahten** nach dem Schema oben. Vor dem Zuschrauben am offenen Aufbau flashen und testen.
3. **ESP** zwischen die Seitenleisten legen und mit der USB-C-Buchse in den Ausschnitt der rechten Wand schieben. Hinten mit M3 × 5 und großer Scheibe festklemmen.
4. Kabel ordnen, dann die **Deckplatte** aufsetzen und mit 4× M3 × 12 verschrauben.
5. Optional **Profil-Konsole:** erst mit M6 am Profil festschrauben, dann die Remote mit abgenommener Deckplatte auf die Ablage setzen und von innen mit 2× M4 verschrauben.
