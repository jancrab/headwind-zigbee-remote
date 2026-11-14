// SPDX-License-Identifier: GPL-3.0-or-later
// Protokoll: siehe CLAUDE.md Abschnitt 5 (aus cyc1ingsir/headwind-ble-remote übernommen)
#include "headwind.h"

#include <BLEDevice.h>

#include "settings.h"

namespace {

enum class CmdType : uint8_t { SetSpeed, SetMode, Pair };
struct Cmd {
  CmdType type;
  uint8_t value;
};

QueueHandle_t cmdQueue;
SemaphoreHandle_t mtx;
HwStatus st;
HwDeviceInfo info;
String addrStr;

BLEClient *client = nullptr;
BLERemoteCharacteristic *chrControl = nullptr;
BLERemoteCharacteristic *chrInit = nullptr;
volatile bool linkLost = false;
volatile bool gotNotify = false;
volatile bool pairRequested = false;
bool (*radioReadyFn)() = nullptr;

const BLEUUID UUID_SVC_DEVINFO((uint16_t)0x180A);

void lock() { xSemaphoreTake(mtx, portMAX_DELAY); }
void unlock() { xSemaphoreGive(mtx); }

void setState(HwState s) {
  lock();
  st.state = s;
  unlock();
  log_i("Headwind state -> %s", headwind::stateName(s));
}

class ClientCb : public BLEClientCallbacks {
  void onConnect(BLEClient *) override {}
  void onDisconnect(BLEClient *) override { linkLost = true; }
};
ClientCb clientCb;

void onNotify(BLERemoteCharacteristic *, uint8_t *data, size_t len, bool) {
  // FD 01 <speed> <mode>
  if (len < 4 || data[0] != 0xFD || data[1] != 0x01) return;
  uint8_t m = data[3];
  lock();
  st.speed = data[2] > 100 ? 100 : data[2];
  st.mode = (m >= 1 && m <= 4) ? static_cast<HeadwindMode>(m) : HeadwindMode::Unknown;
  st.statusSeq++;
  unlock();
  gotNotify = true;
}

bool write(BLERemoteCharacteristic *c, std::initializer_list<uint8_t> bytes) {
  if (!c) return false;
  uint8_t buf[16];
  size_t n = 0;
  for (uint8_t b : bytes) buf[n++] = b;
  bool ok = c->writeValue(buf, n, false);
  if (!ok) log_w("BLE write failed");
  delay(20);  // Headwind verschluckt sonst Befehle in schneller Folge
  return ok;
}

String readStr(BLERemoteService *svc, uint16_t uuid) {
  if (!svc) return "";
  BLERemoteCharacteristic *c = svc->getCharacteristic(BLEUUID(uuid));
  if (!c || !c->canRead()) return "";
  return c->readValue();
}

// ---- Kopplung -------------------------------------------------------------
bool doPairing() {
  setState(HwState::Pairing);
  BLEScan *scan = BLEDevice::getScan();
  scan->setActiveScan(true);
  scan->setInterval(45);
  scan->setWindow(15);  // kurzes Fenster -> Zigbee bekommt Funkzeit

  for (uint8_t burst = 1; burst <= PAIR_SCAN_BURSTS; burst++) {
    lock();
    st.pairBurst = burst;
    unlock();
    BLEScanResults *res = scan->start(PAIR_SCAN_BURST_S, false);
    int best = -1;
    int bestRssi = -127;
    for (int i = 0; res && i < res->getCount(); i++) {
      BLEAdvertisedDevice d = res->getDevice(i);
      if (d.haveName() && d.getName().startsWith(HW_NAME_PREFIX) && d.getRSSI() > bestRssi) {
        best = i;
        bestRssi = d.getRSSI();
      }
    }
    if (best >= 0) {
      BLEAdvertisedDevice d = res->getDevice(best);
      Settings &s = settings::get();
      s.hwMac = d.getAddress().toString();
      s.hwAddrType = d.getAddressType();
      settings::save();
      log_i("Gekoppelt: %s (%s, type %u, rssi %d)", d.getName().c_str(), s.hwMac.c_str(), s.hwAddrType, bestRssi);
      scan->clearResults();
      return true;
    }
    scan->clearResults();
    // Pause zwischen Bursts -> Zigbee hat freie Bahn (ED + Scan ist laut Espressif instabil)
    vTaskDelay(pdMS_TO_TICKS(2000));
  }
  log_w("Kein Headwind gefunden");
  return false;
}

// ---- Verbindung + Init ----------------------------------------------------
void cleanupClient() {
  chrControl = nullptr;
  chrInit = nullptr;
  if (client && client->isConnected()) client->disconnect();
}

bool doConnect() {
  Settings &s = settings::get();
  setState(HwState::Connecting);
  linkLost = false;
  gotNotify = false;
  lock();
  st.mode = HeadwindMode::Unknown;
  unlock();

  BLEAddress addr(s.hwMac, s.hwAddrType);
  uint32_t tc = millis();
  log_i("Connect zu %s (type %u)...", s.hwMac.c_str(), s.hwAddrType);
  if (!client->connect(addr, s.hwAddrType, BLE_CONNECT_TIMEOUT_MS)) {
    log_w("Connect zu %s fehlgeschlagen nach %lu ms", s.hwMac.c_str(), millis() - tc);
    return false;
  }
  log_i("BLE verbunden nach %lu ms, MTU %u", millis() - tc, client->getMTU());
  setState(HwState::Initializing);

  BLERemoteService *svcCtl = client->getService(HW_UUID_SVC_CONTROL);
  BLERemoteService *svcInit = client->getService(HW_UUID_SVC_INIT);
  if (svcCtl) chrControl = svcCtl->getCharacteristic(HW_UUID_CHR_CONTROL);
  if (svcInit) chrInit = svcInit->getCharacteristic(HW_UUID_CHR_INIT);
  if (!chrControl || !chrInit) {
    log_e("Headwind-Characteristics nicht gefunden");
    cleanupClient();
    return false;
  }
  if (!chrControl->canNotify() || !chrControl->subscribe(true, onNotify)) {
    log_e("Subscribe fehlgeschlagen");
    cleanupClient();
    return false;
  }

  // Init-Sequenz exakt wie Original
  write(chrControl, {0x01});
  write(chrControl, {0x03});
  write(chrControl, {0x05});
  write(chrControl, {0x06, 0x75, 0x00, 0x00, 0xAB, 0xBB, 0x08, 0x00, 0x00});
  write(chrInit, {0x20, 0xEE, 0xFC});
  write(chrInit, {0x23});

  // Auf ersten Status warten statt blind Manual/0 zu setzen (Bug im Original)
  uint32_t t0 = millis();
  while (!gotNotify && millis() - t0 < FIRST_NOTIFY_TIMEOUT_MS && !linkLost) vTaskDelay(pdMS_TO_TICKS(20));
  if (!gotNotify) log_w("Kein Status innerhalb %lums – Modus bleibt unbekannt", FIRST_NOTIFY_TIMEOUT_MS);

  // Geräteinfo
  BLERemoteService *svcInfo = client->getService(UUID_SVC_DEVINFO);
  HwDeviceInfo di;
  di.manufacturer = readStr(svcInfo, 0x2A29);
  di.serial = readStr(svcInfo, 0x2A25);
  di.hwRev = readStr(svcInfo, 0x2A27);
  di.fwRev = readStr(svcInfo, 0x2A26);
  lock();
  info = di;
  st.rssi = client->getRssi();
  unlock();
  log_i("Headwind %s SN %s HW %s FW %s", di.manufacturer.c_str(), di.serial.c_str(), di.hwRev.c_str(), di.fwRev.c_str());

  // 150 ms Intervall – lässt dem 802.15.4-Radio reichlich Zeitschlitze
  client->updateConnParams(BLE_CONN_INTERVAL, BLE_CONN_INTERVAL, BLE_CONN_LATENCY, BLE_SUPERVISION_TO);

  if (linkLost) return false;
  setState(HwState::Connected);
  return true;
}

HeadwindMode currentMode() {
  lock();
  HeadwindMode m = st.mode;
  unlock();
  return m;
}

void handleCmd(const Cmd &c) {
  switch (c.type) {
    case CmdType::Pair: pairRequested = true; break;
    case CmdType::SetMode:
      write(chrControl, {0x04, c.value});
      break;
    case CmdType::SetSpeed:
      if (currentMode() != HeadwindMode::Manual) write(chrControl, {0x04, (uint8_t)HeadwindMode::Manual});
      write(chrControl, {0x02, c.value});
      break;
  }
}

void bleTask(void *) {
  uint32_t backoff = RECONNECT_BACKOFF_MIN_MS;
  uint32_t lastRssi = 0;
  Cmd c;

  if (radioReadyFn) {
    uint32_t t0 = millis();
    while (!radioReadyFn() && millis() - t0 < ZB_STARTUP_GRACE_MS) vTaskDelay(pdMS_TO_TICKS(200));
    log_i("BLE startet nach %lu ms (Zigbee %s)", millis() - t0, radioReadyFn() ? "im Netz" : "nicht im Netz");
  }

  for (;;) {
    Settings &s = settings::get();

    if (pairRequested || s.hwMac.isEmpty()) {
      bool wasPairReq = pairRequested;
      pairRequested = false;
      cleanupClient();
      if (!doPairing()) {
        if (s.hwMac.isEmpty()) {
          setState(HwState::Unpaired);
          // auf Kopplungsbefehl warten
          while (xQueueReceive(cmdQueue, &c, portMAX_DELAY) == pdTRUE) {
            if (c.type == CmdType::Pair) { pairRequested = true; break; }
          }
          continue;
        }
        (void)wasPairReq;  // alte MAC bleibt gültig
      }
      backoff = RECONNECT_BACKOFF_MIN_MS;
    }

    if (!doConnect()) {
      cleanupClient();
      setState(HwState::Backoff);
      log_i("Reconnect in %lu ms", backoff);
      // Während Backoff nur auf Pair-Befehl reagieren
      if (xQueueReceive(cmdQueue, &c, pdMS_TO_TICKS(backoff)) == pdTRUE && c.type == CmdType::Pair) pairRequested = true;
      backoff = min<uint32_t>(backoff * 2, RECONNECT_BACKOFF_MAX_MS);
      continue;
    }
    backoff = RECONNECT_BACKOFF_MIN_MS;

    // ---- verbunden ----
    while (!linkLost && client->isConnected() && !pairRequested) {
      if (xQueueReceive(cmdQueue, &c, pdMS_TO_TICKS(200)) == pdTRUE) {
        // Speed-Befehle zusammenfassen: nur den letzten senden
        if (c.type == CmdType::SetSpeed) {
          Cmd next;
          while (xQueuePeek(cmdQueue, &next, 0) == pdTRUE && next.type == CmdType::SetSpeed) xQueueReceive(cmdQueue, &c, 0);
        }
        handleCmd(c);
      }
      if (millis() - lastRssi > RSSI_POLL_MS) {
        lastRssi = millis();
        int r = client->getRssi();
        lock();
        st.rssi = r;
        unlock();
      }
    }
    if (!pairRequested) {
      lock();
      st.disconnects++;
      unlock();
      log_w("Verbindung zum Headwind verloren");
    }
    cleanupClient();
    setState(HwState::Backoff);
    vTaskDelay(pdMS_TO_TICKS(RECONNECT_BACKOFF_MIN_MS));
  }
}

}  // namespace

namespace headwind {

void begin(bool forcePairing, bool (*radioReady)()) {
  radioReadyFn = radioReady;
  mtx = xSemaphoreCreateMutex();
  cmdQueue = xQueueCreate(16, sizeof(Cmd));
  pairRequested = forcePairing;
  BLEDevice::init("HeadwindRemote");
  client = BLEDevice::createClient();
  client->setClientCallbacks(&clientCb);
  xTaskCreate(bleTask, "headwind", 8192, nullptr, 3, nullptr);
}

HwStatus status() {
  lock();
  HwStatus c = st;
  unlock();
  return c;
}

HwDeviceInfo deviceInfo() {
  lock();
  HwDeviceInfo c = info;
  unlock();
  return c;
}

String address() { return settings::get().hwMac; }

void setSpeed(uint8_t speed) {
  Cmd c{CmdType::SetSpeed, speed > 100 ? (uint8_t)100 : speed};
  xQueueSend(cmdQueue, &c, 0);
}

void setMode(HeadwindMode mode) {
  Cmd c{CmdType::SetMode, (uint8_t)mode};
  xQueueSend(cmdQueue, &c, 0);
}

void startPairing() {
  Cmd c{CmdType::Pair, 0};
  xQueueSendToFront(cmdQueue, &c, 0);
  pairRequested = true;  // greift auch, wenn der Task gerade nicht liest
}

const char *stateName(HwState s) {
  switch (s) {
    case HwState::Unpaired: return "nicht gekoppelt";
    case HwState::Pairing: return "koppeln...";
    case HwState::Connecting: return "verbinde...";
    case HwState::Initializing: return "init...";
    case HwState::Connected: return "verbunden";
    case HwState::Backoff: return "getrennt";
  }
  return "?";
}

const char *modeName(HeadwindMode m) {
  switch (m) {
    case HeadwindMode::Off: return "AUS";
    case HeadwindMode::HeartRate: return "HF";
    case HeadwindMode::Speed: return "SPEED";
    case HeadwindMode::Manual: return "MANUELL";
    default: return "?";
  }
}

}  // namespace headwind
