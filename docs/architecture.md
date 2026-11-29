# Architektur

```mermaid
flowchart LR
  subgraph HW[Peripherie]
    HWB[Taste HEADWIND + LED<br/>GPIO20, LED 18]
    AUXB[Tasten SEAT/FEET + LED<br/>GPIO21/22, LED 2/3]
    LED[WS2812 onboard<br/>GPIO8]
  end
  subgraph C6[ESP32-C6]
    M[main loop<br/>Soll/Ist-Sync, Reports]
    SL[status_led.cpp<br/>Tasten-LED + RGB]
    HWD[headwind.cpp<br/>BLE-Task, Queue, Backoff]
    ZB[zigbee_iface.cpp<br/>End Device, 7 EPs]
    S[settings.cpp<br/>NVS]
    AX[aux_buttons.cpp<br/>OneButton, optimistisch + Timeout]
  end
  FANS[Sitz-/Fußlüfter<br/>beliebige HA-Entities]
  BP[HA-Blueprint<br/>toggle + Status zurück]
  HEAD[KICKR Headwind]
  COORD[Zigbee-Koordinator] --> Z2M[Zigbee2MQTT<br/>external converter] --> HA[Home Assistant]

  HWB --> M
  M --> SL --> HWB
  SL --> LED
  M <--> HWD
  M <--> ZB
  M -.-> S
  HWD <-- BLE GATT --> HEAD
  ZB <-- 802.15.4 --> COORD
  AUXB --> AX --> M
  HA --> BP --> FANS
  BP -. auxN_state .-> Z2M
```

- **Ein Radio**: BLE und 802.15.4 teilen sich das Radio (Time-Slicing). Deshalb Zigbee End Device statt Router und kein Dauer-Scan.
- **Threads**: BLE läuft in einem eigenen Task und besitzt den Client exklusiv. Befehle kommen über eine Queue, der Status geht als Snapshot unter Mutex raus. Zigbee-Callbacks schreiben in eine Event-Queue, die die Main-Loop abholt.
- **Echo-Schutz**: Die Arduino-Zigbee-Lib ruft Change-Callbacks auch bei lokalem `set*()` auf. `zigbee_iface.cpp` unterdrückt das mit einem `localSet`-Flag.
- **Zusatztasten**: Die Remote schaltet nichts selbst. Ein Druck auf SEAT/FEET geht als Multistate-Input-Report auf EP 9/10 (`auxN_single/double/hold`) an Z2M, der Blueprint schaltet den gewählten Lüfter und schreibt dessen Zustand auf den Multistate-Output desselben Endpoints zurück. Mehr als 10 Endpoints kann ZBOSS nicht, deshalb teilen sich Werte Endpoints. Die Remote zeigt sofort optimistisch an und springt nach 3 s ohne Bestätigung zurück. Nach jedem (Re-)Join sendet sie `auxN_sync`, damit HA den Stand nachliefert.
- **HEADWIND-Taste**: Kurz = an (letzte Speed, MANUAL) / aus (Modus OFF), doppelt = nächste Stufe 25/50/75/100 %. Geht direkt per BLE, HA wird nur per Report informiert.
- **Speed-Sync**: Ein lokaler Befehl (Taste oder HA) gewinnt 1,5 s lang. Danach übernimmt die Remote die Ist-Speed aus der Notification (z. B. Änderung über die Wahoo-App) und meldet sie an Z2M.
- **Endpoints**: EP 1–4, 7, 9, 10. EP 5/6/8 (Encoder/Display) entfallen seit dem Redesign; Nummern bleiben, damit Converter und Blueprint gleich bleiben.
