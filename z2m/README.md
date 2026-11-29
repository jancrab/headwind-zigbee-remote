# Zigbee2MQTT-Anbindung

1. `headwind_remote.mjs` nach `<z2m-data>/external_converters/` kopieren (Z2M ≥ 2.0 lädt den Ordner automatisch).
2. Z2M neu starten, „Permit join“ an, Remote einschalten → joint als `DIY HeadwindRemote`.
3. Falls das Interview vor dem Converter lief: in Z2M beim Gerät **Reconfigure** drücken.

**Update auf das Layout ohne Display (Redesign „Fan Control“, EP 5/6/8 entfallen):** Gerät in Z2M entfernen, Converter aktualisieren, Z2M neu starten, Permit Join an. Die Remote muss neu anlernen (Zigbee-Speicher löschen, siehe CLAUDE.md), sonst bootet sie in einer Schleife.

## Gerätebild in Z2M

Der Converter kann kein Bild mitliefern. Z2M nimmt aber ein Icon pro Gerät:

1. `headwind_remote.png` (Render der Remote) oder ein eigenes Bild, z. B. vom Headwind, nach `<z2m-data>/device_icons/` kopieren. Fremde Produktbilder nicht ins Repo committen (`z2m/headwind_kickr.png` ist gitignored).
2. In Z2M beim Gerät unter **Einstellungen → Icon** `device_icons/headwind_remote.png` eintragen
   (oder in `configuration.yaml` unter `devices: '0x…': icon: device_icons/headwind_remote.png`).

Ein eigenes Foto geht genauso.

Getestet gegen `zigbee-herdsman-converters` 26.129 (Definition + fz/tz mit Mocks), noch nicht gegen ein echtes Gerät.

## Entities in HA

| Property | Typ | Endpoint | Cluster |
|---|---|---|---|
| `speed` | Number 0–100 % | 1 | genAnalogOutput |
| `ble_rssi` | Sensor dBm (Diagnose) | 1 | genAnalogInput |
| `fan` | Switch | 2 | genOnOff |
| `headwind_connected` | Binary Sensor | 3 | genBinaryInput |
| `repair` | Switch (Konfig) | 3 | genBinaryOutput |
| `headwind_mode` | Sensor (unknown/off/heartrate/speed/manual) | 4 | genMultistateInput |
| `led_brightness` | Number % (Konfig) | 7 | genAnalogOutput |
| `action` | Event: `aux1_…` = SEAT, `aux2_…` = FEET (`single/double/hold/sync`) | 9, 10 | genMultistateInput (nur gebunden, kein Reporting) |
| `aux1_state`, `aux2_state` | Switch: Lüfterstatus, setzt der Blueprint | 9, 10 | genMultistateOutput (0/1) |

Mehr als 10 Endpoints kann der ZBOSS-Stack nicht, deshalb teilen sich Werte Endpoints. EP 5, 6 und 8 sind seit dem Redesign frei.

FEET und SEAT schaltest du über den Blueprint in [`ha/`](../ha/README.md).

Endpoint-Nummern müssen zu `include/config.h` passen.

## Beispiel: HA-Template-Fan

Wer statt Switch + Number eine echte Fan-Entity will:

```yaml
template:
  - fan:
      - name: Headwind
        state: "{{ is_state('switch.headwind_remote_fan', 'on') }}"
        percentage: "{{ states('number.headwind_remote_speed') | int(0) }}"
        turn_on:
          action: switch.turn_on
          target: { entity_id: switch.headwind_remote_fan }
        turn_off:
          action: switch.turn_off
          target: { entity_id: switch.headwind_remote_fan }
        set_percentage:
          action: number.set_value
          target: { entity_id: number.headwind_remote_speed }
          data: { value: "{{ percentage }}" }
```
