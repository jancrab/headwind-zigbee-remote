# Passtest

## 1. Digital (vor jedem Druck)

`./check.py` schneidet jedes Bauteil-Modell mit jedem anderen (Gehäuse, Deckplatte, ESP, OLED, Encoder,
Taster, Knopf, Stecker-Sperrvolumen) und meldet Überlappungen > 0,5 mm³ mit > 0,1 mm mittlerer Dicke.
Läuft auch am Ende von `build.sh` und prüft die Variante mit Profil-Mount (Keil-Adapter, 40×40-Profil, M6-Schrauben,
USB-C-Stecker). Stand: 78 Paare, 0 Kollisionen.

**Ergebnis daraus:** Das OLED braucht eine **gewinkelte Stiftleiste** (Stecker zeigt flach unter der
Platine Richtung Knopf) oder angelötete Kabel. Gerade Dupont-Stecker stoßen in die Rückwand
(`OLED_CONN = "straight"` in der SCAD zeigt das).

## 2. Gedruckt

Der Passtest liegt auch in `stl/headwind_remote_plate.3mf`. Für den ersten Druck in Bambu Studio die drei anderen
Teile löschen (oder auf eine zweite Platte ziehen) und nur „Passtest“ drucken.

`stl/fittest.stl` – ~12 g PETG, ca. 30–40 min. Gleiche Druckeinstellungen wie fürs echte Gehäuse
(0,2 mm, 4 Perimeter), damit Toleranzen übertragbar sind. Keine Stützen.

![Passtest](../docs/img/render_fittest.png)

Drei Teile auf einer Platte:

| Teil | Prüft |
|---|---|
| Deckplatten-Ausschnitt (Sichtseite liegt unten) | Display-Fenster, Glastasche, Zentrierstifte, Encoder-Loch M7, 2× Taster 12 mm, LED-Fenster, Abstände zueinander |
| ESP-Wiege mit Seitenwand | Sitz des SuperMini, Klemmdom (M3 × 5 + Scheibe Ø 9), Lage und Größe des USB-C-Ausschnitts |
| Ring mit D-Bohrung | Sitz des Knopfs auf der Encoder-Welle |

### Passtest 2 (nur Display + ESP)

Taster und Encoder sind seit dem ersten Druck bestätigt. `stl/fittest2.stl` enthält nur noch den Display-Ausschnitt
(mit Datenblattmaßen: Glas 37,3 × 33,9 × 1,45, aktiv 26,86) und die ESP-Wiege (26,1 × 18,1) mit USB-C-Ausschnitt.

![Passtest 2](../docs/img/render_fittest2.png)

## Checkliste

- [ ] **Display:** Glas liegt in der Tasche, aktive Fläche sitzt mittig im Fenster, keine Pixel verdeckt
- [ ] **Zentrierstifte (Ø 2,2):** gehen ohne Druck durch die Platinenlöcher, Platine liegt plan auf den Ringen
- [ ] **Encoder:** Gewinde geht durch, Mutter lässt sich von oben anziehen
- [ ] **Taster:** gehen durch, Mutter passt darunter, Abstand zum Knopf reicht für die Finger (Knopf 30 mm Ø)
- [ ] **ESP:** liegt zwischen den Leisten, Klemmschraube hält ihn, USB-C-Stecker geht ganz rein
- [ ] **Knopf-Welle:** D-Ring sitzt stramm, aber ohne Gewalt

## Wenn etwas nicht passt

Maß nehmen und mir schicken (oder selbst oben in `headwind_remote.scad` ändern), dann `./build.sh`:

| Problem | Parameter |
|---|---|
| Fenster versetzt / zu klein | `OLED_GLASS_Y`, `OLED_ACTIVE`, `OLED_GLASS` |
| Stifte treffen nicht / zu dick | `OLED_HOLE_SPACING` (Mitte–Mitte), `OLED_PCB_HOLE_D` (Stift = Loch − 0,4) |
| Encoder / Taster zu eng | `ENC_HOLE`, `BTN_HOLE` |
| Taster zu nah am Knopf | `BTN_X` (ggf. `W` mit erhöhen, SCAD prüft per assert) |
| ESP wackelt / klemmt | `ESP_W`, `ESP_L`, `ESP_PCB` |
| USB-C zu hoch/tief | `ESP_STANDOFF`, `USB_ZC`, `USB_H` |
| Knopf locker / klemmt | `ENC_SHAFT_D`, `ENC_SHAFT_FLAT` |
