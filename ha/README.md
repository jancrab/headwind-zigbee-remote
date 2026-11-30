# Home Assistant: Zusatztasten → Lüfter

Die Tasten **SEAT** (rechts, `aux1`) und **FEET** (Mitte, `aux2`) schalten nichts direkt, sondern melden
Tastendrücke an HA. Welcher Lüfter geschaltet wird, legst du im Blueprint fest – Steckdose, Fan, Licht oder
`input_boolean`, egal welches Protokoll.

```
Taste ──Zigbee──▶ Z2M  action: aux1_single ──▶ Blueprint ──▶ homeassistant.toggle(Lüfter)
                                                                   │
Tasten-LED ◀──Zigbee── Z2M  aux1_state: ON ◀── Blueprint ◀── Lüfter-Zustand ändert sich
```

## Einrichten

1. Z2M-Converter aktualisieren (`z2m/headwind_remote.mjs` → `external_converters/`), Z2M neu starten.
   Bei jedem Wechsel des Endpoint-Layouts (zuletzt: Redesign ohne Display): Gerät in Z2M entfernen und neu anlernen.
2. Blueprint importieren: Einstellungen → Automationen → Blueprints → **Blueprint importieren** mit
   `https://github.com/jancrab/headwind-zigbee-remote/blob/main/ha/blueprints/headwind_remote_buttons.yaml`
   (das Repo ist privat – dann die Datei nach `/config/blueprints/automation/headwind/` kopieren und HA neu laden).
3. **Eine** Automation aus dem Blueprint anlegen (HA ≥ 2024.10; Friendly Name der Remote ohne „/“):
   - **Remote**: das Z2M-Gerät auswählen (Liste zeigt alle MQTT-Geräte). Das Topic ergibt sich aus dem
     Gerätenamen = Friendly Name und folgt Umbenennungen in Z2M automatisch. Vorausgesetzt ist das
     Standard-`base_topic` `zigbee2mqtt` (sonst `trigger_variables.base_topic` im Blueprint ändern).
   - **Lüfter SEAT** und **Lüfter FEET**: z. B. `switch.sitzluefter` und `switch.fussluefter`
   - optional je Taste Aktionen für Doppelklick und langen Druck (z. B. Lüfter auf Stufe 3)

## Verhalten

| Ereignis | Remote | HA |
|---|---|---|
| Kurz drücken | LED blinkt schnell (wartet) | Lüfter umschalten |
| Lüfter hat geschaltet | LED an = Lüfter an, aus = aus | meldet `auxN_state` |
| Keine Antwort in 3 s | Anzeige springt zurück | – (HA/Z2M offline oder Lüfter reagiert nicht) |
| Lüfter woanders geschaltet | Anzeige folgt | meldet `auxN_state` |
| Remote startet / joint neu | sendet `auxN_sync`, LED aus bis Antwort | meldet `auxN_state` |
| Z2M/HA-Start, alle 15 min | – | meldet `auxN_state` (Sicherheitsnetz) |

## Beschriftung

„SEAT“ und „FEET“ sind in die Deckplatte graviert (`BTN_NAMES` in `enclosure/headwind_remote.scad`). Was die Tasten schalten, legt nur der Blueprint fest.
