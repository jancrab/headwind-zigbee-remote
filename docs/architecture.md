# Architektur

```mermaid
flowchart LR
  subgraph HW[Peripherie]
    ENC[KY-040<br/>GPIO18/19, SW 20]
    OLED[OLED 1,5in SH1107<br/>I2C 6/7]
    LED[WS2812<br/>GPIO8]
  end
  subgraph C6[ESP32-C6]
    E[encoder.cpp<br/>ISR + Beschleunigung]
    UI[ui.cpp<br/>U8g2 + LED]
    M[main loop<br/>Soll/Ist-Sync, Reports]
    HWD[headwind.cpp<br/>BLE-Task, Queue, Backoff]
    ZB[zigbee_iface.cpp<br/>End Device, 10 EPs]
    S[settings.cpp<br/>NVS]
  end
  HEAD[KICKR Headwind]
  COORD[Zigbee-Koordinator] --> Z2M[Zigbee2MQTT<br/>external converter] --> HA[Home Assistant]

  ENC --> E --> M
  M --> UI --> OLED
  UI --> LED
  M <--> HWD
  M <--> ZB
  M -.-> S
  HWD <-- BLE GATT --> HEAD
  ZB <-- 802.15.4 --> COORD
```

- **Ein Radio**: BLE und 802.15.4 teilen sich das Radio (Time-Slicing). Deshalb Zigbee End Device statt Router und kein Dauer-Scan.
- **Threads**: BLE läuft in einem eigenen Task und besitzt den Client exklusiv. Befehle kommen über eine Queue, der Status geht als Snapshot unter Mutex raus. Zigbee-Callbacks schreiben in eine Event-Queue, die die Main-Loop abholt.
- **Echo-Schutz**: Die Arduino-Zigbee-Lib ruft Change-Callbacks auch bei lokalem `set*()` auf. `zigbee_iface.cpp` unterdrückt das mit einem `localSet`-Flag.
- **Speed-Sync**: Der Encoder gewinnt für 1,5 s nach der letzten Drehung. Danach übernimmt die Remote die Ist-Speed aus der Notification (z. B. Änderung über die Wahoo-App). Zigbee-Reports gehen erst nach 300 ms Ruhe raus.
