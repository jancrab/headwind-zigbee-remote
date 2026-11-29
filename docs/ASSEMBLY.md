# Zusammenbau

![Explosionszeichnung](img/product_exploded.png)

## Verdrahtung

![Verdrahtung](img/wiring.svg)

| Von (ESP32-C6) | Nach | Hinweis |
|---|---|---|
| 3V3 | OLED VCC, KY-040 + | **nicht 5 V**: die Pullups auf OLED/KY-040 würden sonst 5 V an die GPIOs legen |
| GND | OLED GND, KY-040 GND, Taster 1+2 „C“, LED 1+2 − | Sammelpunkt (Lötstern / Mini-Wago) |
| GPIO6 / GPIO7 | OLED SDA / SCL | |
| GPIO18 / 19 / 20 | KY-040 CLK / DT / SW | |
| GPIO21 / GPIO22 | Taster 1 / 2 „NO“ | interner Pullup, Taster schaltet nach GND |
| GPIO2 / GPIO3 | direkt an LED + von Taster 1 / 2 | 5-V-LED mit eingebautem Vorwiderstand, leuchtet an 3,3 V etwas schwächer; bei nackter 3-V-LED 68 Ω (rot/grün) bzw. 27 Ω (blau/weiß) davor |

Litze 0,14–0,25 mm², zwischen Deckplatte und Boden 10–12 cm Länge lassen, damit sich die Deckplatte zum Verschrauben aufklappen lässt.

**OLED:** Die gerade Stiftleiste (Modulhöhe 11,3 mm) passt nicht ins Gehäuse. Entweder auslöten und eine gewinkelte Leiste einlöten (Stecker zeigt flach Richtung Knopf), oder die Stifte kürzen und Litzen direkt anlöten.

## Schrauben

| Anzahl | Teil | Wofür |
|---|---|---|
| 4 | M3 × 12 Senkkopf, selbstschneidend (oder Blechschraube 3 × 12) | Deckplatte → Gehäusedome |
| 1 | M3 × 5 + Scheibe DIN 9021 (Ø 9 × 0,8) | ESP-Klemmung: Dom hinter dem Platinenende, Scheibe drückt aufs Platinenende |
| 4 | M2 × 4 selbstschneidend (Kunststoff-Schraube) | OLED-Platine → Deckplatte; **max. 4 mm**, sonst kommt die Spitze vorne durch |
| – | Muttern liegen bei | Encoder (M7) und Taster (12 mm) von unten an der Deckplatte |
| 2 | M4 × 12 + Mutter | nur mit Profil-Konsole: Gehäuseboden → Ablage |
| 2 | M6 × 12–16 + Nutenstein Nut 8 | nur mit Profil-Konsole: Konsole → 40×40-Profil |

## Reihenfolge

1. **Deckplatte bestücken** (liegt mit der Sichtseite nach unten):
   - Taster von vorn einstecken, Mutter von hinten anziehen.
   - Encoder von hinten durch das 7-mm-Loch stecken, Scheibe und Mutter von vorn, Verdrehnase ggf. abkneifen.
   - OLED mit dem Glas voraus in die Tasche legen und mit 4× M2 × 4 festschrauben. Mit Gefühl anziehen, denn das Glas liegt direkt auf.
2. **Verdrahten** nach dem Schema oben. Vorher am offenen Aufbau flashen und testen.
3. **ESP** zwischen die Seitenleisten legen, mit der USB-C-Buchse in den Ausschnitt der rechten Wand schieben und hinten mit M3 × 5 + großer Scheibe festklemmen. Die Litzen dabei nicht unter die Scheibe legen.
4. Kabel ordnen, damit nichts über dem ESP liegt. Dann die **Deckplatte** aufsetzen und mit 4× M3 × 12 verschrauben.
5. Den **Knopf** auf die Encoder-Welle drücken; die Abflachung muss dabei zur Abflachung der Welle zeigen.
6. Optional **Profil-Konsole**: erst mit M6 am Profil festschrauben, dann die Remote mit abgenommener Deckplatte auf die Ablage setzen und von innen mit 2× M4 verschrauben.
