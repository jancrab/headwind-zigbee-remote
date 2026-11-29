# Passtest

## 1. Digital (vor jedem Druck)

`./check.py` schneidet jedes Bauteil-Modell mit jedem anderen (Gehäuse, Deckplatte, Schrift-Einleger, ESP mit
Klemmschraube, Taster, USB-C-Stecker, mit Profil-Konsole auch Profil und Schrauben) und meldet Überlappungen
> 0,5 mm³ mit > 0,1 mm mittlerer Dicke. Läuft auch am Ende von `build.sh`. Stand: 36 Paare, 0 Kollisionen.

## 2. Gedruckt

Bestätigt aus den Passtests vom 2026-11-29 (alte Display-Version):
- Taster 12 mm (`BTN_HOLE` 12,2) passen.
- ESP-Wiege 26,1 × 18,1 mit Klemmschraube passt.

Neu und noch ungeprüft ist nur die Gravur. `stl/fittest.stl` + `stl/fittest_inlay.stl` (in der 3MF als
„Passtest Gravur“) ist ein 30 mm breiter Streifen der Deckplatte mit dem HEADWIND-Taster, Icon und Text.
Damit prüfst du Lesbarkeit, Gravurtiefe und den Zweifarbdruck.

![Passtest](../docs/img/render_fittest.png)

## Checkliste

- [ ] Schrift `HEADWIND` (3,6 mm) ist sauber lesbar, keine zugelaufenen Buchstaben
- [ ] Icon-Details (Windlinien, Abstand zwischen Wind-Kringel und Text) sind getrennt
- [ ] Zweifarbig: Einleger liegt bündig, keine Farbe läuft in die Nachbarfläche

## Wenn etwas nicht passt

Parameter oben in `headwind_remote.scad`, dann `./build.sh`:

| Problem | Parameter |
|---|---|
| Schrift zu klein / zu fein | `LABEL_SIZE`, `TITLE_SIZE` |
| Gravur zu flach / zu tief | `ENGRAVE` |
| Icons zu groß / zu nah am Text | `ICON_Y`, `LABEL_Y`, `TITLE_Y` |
| Taster zu eng | `BTN_HOLE` |
| Tasterabstand | `BTN_PITCH` (ggf. `W` mit erhöhen, SCAD prüft per assert) |
| ESP wackelt / klemmt | `ESP_W`, `ESP_L` |
