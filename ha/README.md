# Home Assistant: Zusatztasten → Lüfter

Die Remote hat zwei Zusatztasten (links „SITZ“, rechts „BEINE“). Sie schalten nichts direkt, sondern melden
Tastendrücke an HA. Welcher Lüfter geschaltet wird, legst du im Blueprint fest – Steckdose, Fan, Licht oder
`input_boolean`, egal welches Protokoll.

```
Taste ──Zigbee──▶ Z2M  action: aux1_single ──▶ Blueprint ──▶ homeassistant.toggle(Lüfter)
                                                                   │
Display/LED ◀──Zigbee── Z2M  aux1_state: ON ◀── Blueprint ◀── Lüfter-Zustand ändert sich
```

## Einrichten

1. Z2M-Converter aktualisieren (`z2m/headwind_remote.mjs` → `external_converters/`), Z2M neu starten.
   Beim Wechsel von der Firmware ohne Zusatztasten: Gerät in Z2M entfernen und neu anlernen (neues Endpoint-Layout).
2. Blueprint importieren: Einstellungen → Automationen → Blueprints → **Blueprint importieren** mit
   `https://github.com/jancrab/headwind-zigbee-remote/blob/main/ha/blueprints/headwind_remote_aux_button.yaml`
   (das Repo ist privat – dann die Datei nach `/config/blueprints/automation/headwind/` kopieren und HA neu laden).
3. Pro Taste eine Automation aus dem Blueprint anlegen:
   - **Z2M-Topic**: `zigbee2mqtt/<Friendly Name>` der Remote
   - **Taste**: Taste 1 oder 2
   - **Lüfter**: z. B. `switch.sitzluefter` bzw. `switch.beinluefter`
   - optional Aktionen für Doppelklick und langen Druck (z. B. Lüfter auf Stufe 3)

## Verhalten

| Ereignis | Remote | HA |
|---|---|---|
| Kurz drücken | Chip/LED blinkt (wartet) | Lüfter umschalten |
| Lüfter hat geschaltet | Chip gefüllt = an, Rahmen = aus, LED an/aus | meldet `auxN_state` |
| Keine Antwort in 3 s | Anzeige springt zurück | – (HA/Z2M offline oder Lüfter reagiert nicht) |
| Lüfter woanders geschaltet | Anzeige folgt | meldet `auxN_state` |
| Remote startet / joint neu | sendet `auxN_sync`, Chip zeigt „?“ bis Antwort | meldet `auxN_state` |
| HA-Start, alle 15 min | – | meldet `auxN_state` (Sicherheitsnetz) |

## Anzeige-Namen

„SITZ“ und „BEINE“ stehen in `include/config.h` (`AUX_LABEL`). Die Namen kommen nicht aus HA – ändern heißt neu flashen.
