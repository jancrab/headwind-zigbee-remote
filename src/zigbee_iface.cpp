// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef ZIGBEE_MODE_ED
#error "Zigbee End Device mode muss aktiv sein (-DZIGBEE_MODE_ED)"
#endif

#include "zigbee_iface.h"

#include "Zigbee.h"

namespace {

// 10 Endpoints (ZBOSS-Limit), siehe include/config.h
ZigbeeAnalog epSpeed(EP_SPEED);            // AO Speed + AI RSSI
ZigbeePowerOutlet epFan(EP_FAN);
ZigbeeBinary epConnected(EP_CONNECTED);    // BI verbunden + BO neu koppeln
ZigbeeMultistate epMode(EP_MODE);
ZigbeeAnalog epEncAccel(EP_ENC_ACCEL);
ZigbeeAnalog epDispBright(EP_DISP_BRIGHT);
ZigbeeAnalog epLedBright(EP_LED_BRIGHT);
ZigbeeAnalog epDispTimeout(EP_DISP_TIMEOUT);
ZigbeeMultistate epAux[AUX_COUNT] = {ZigbeeMultistate(EP_AUX[0]), ZigbeeMultistate(EP_AUX[1])};  // MSI Aktion + MSO Status
static_assert(AUX_COUNT == 2, "Endpoint-Arrays oben an AUX_COUNT anpassen");
ZigbeeAnalog &epRssi = epSpeed;
ZigbeeBinary &epRepair = epConnected;

QueueHandle_t evtQueue;
bool eraseNvs = false;

// Die Lib ruft die Change-Callbacks auch bei lokalem set*() auf.
// Während wir selbst setzen, Callbacks ignorieren, sonst Echo-Schleife.
volatile bool localSet = false;

void post(ZbEvt t, float v, uint8_t aux = 0) {
  if (localSet) return;
  ZbEvent e{t, v, aux};
  xQueueSend(evtQueue, &e, 0);
}

void cbSpeed(float v) { post(ZbEvt::Speed, v); }
void cbFan(bool on) { post(ZbEvt::Fan, on ? 1 : 0); }
void cbEncAccel(float v) { post(ZbEvt::EncAccel, v); }
void cbDispBright(float v) { post(ZbEvt::DispBrightness, v); }
void cbLedBright(float v) { post(ZbEvt::LedBrightness, v); }
void cbDispTimeout(float v) { post(ZbEvt::DispTimeout, v); }
void cbRepair(bool on) {
  if (on) post(ZbEvt::Repair, 1);
}
void cbAux0(uint16_t st) { post(ZbEvt::AuxState, st ? 1 : 0, 0); }
void cbAux1(uint16_t st) { post(ZbEvt::AuxState, st ? 1 : 0, 1); }

// Modus-Werte 0..4 = unknown/off/heartrate/speed/manual (Namen liefert der Z2M-Converter)

void setupAnalogOut(ZigbeeAnalog &ep, const char *desc, float min, float max, void (*cb)(float)) {
  ep.addAnalogOutput();
  ep.setAnalogOutputApplication(ESP_ZB_ZCL_AI_PERCENTAGE_OTHER);
  ep.setAnalogOutputDescription(desc);
  ep.setAnalogOutputResolution(1);
  ep.setAnalogOutputMinMax(min, max);
  ep.onAnalogOutputChange(cb);
}

// Report direkt an den Koordinator (0x0000) statt an die Binding-Tabelle.
// Die Lib-Funktionen report*() nutzen DST_ADDR_ENDP_NOT_PRESENT – ohne Binding (z. B. neue
// Endpoints vor dem Z2M-Reconfigure) läuft ZBOSS dabei in eine Assertion und rebootet.
bool reportToCoordinator(uint8_t ep, uint16_t cluster, uint16_t attr) {
  if (!Zigbee.started() || !Zigbee.connected()) return false;
  esp_zb_zcl_report_attr_cmd_t cmd = {};
  cmd.zcl_basic_cmd.dst_addr_u.addr_short = 0x0000;
  cmd.zcl_basic_cmd.dst_endpoint = 1;
  cmd.zcl_basic_cmd.src_endpoint = ep;
  cmd.address_mode = ESP_ZB_APS_ADDR_MODE_16_ENDP_PRESENT;
  cmd.clusterID = cluster;
  cmd.attributeID = attr;
  cmd.direction = ESP_ZB_ZCL_CMD_DIRECTION_TO_CLI;
  cmd.manuf_specific = 0;
  cmd.dis_default_resp = 1;
  if (!esp_zb_lock_acquire(portMAX_DELAY)) return false;
  esp_err_t ret = esp_zb_zcl_report_attr_cmd_req(&cmd);
  esp_zb_lock_release();
  if (ret != ESP_OK) log_w("Report EP%u cluster 0x%04x fehlgeschlagen: %s", ep, cluster, esp_err_to_name(ret));
  return ret == ESP_OK;
}

constexpr uint16_t ATTR_PV = 0x0055;  // presentValue (Analog/Binary/Multistate)

void zbTask(void *) {
  Zigbee.setRxOnWhenIdle(true);  // USB-versorgt: Befehle sofort empfangen
  Zigbee.setTimeout(15000);
  if (!Zigbee.begin(ZIGBEE_END_DEVICE, eraseNvs)) {
    // Kein Netz in Reichweite / noch nicht angelernt – der Stack versucht weiter zu joinen.
    log_w("Zigbee-Start hat Timeout, Stack versucht weiter");
  } else {
    log_i("Zigbee-Stack läuft, Join über Network Steering (Permit Join in Z2M öffnen)");
  }
  vTaskDelete(nullptr);
}

}  // namespace

namespace zb {

void begin(bool eraseNetwork) {
  evtQueue = xQueueCreate(16, sizeof(ZbEvent));
  eraseNvs = eraseNetwork;

  epSpeed.setManufacturerAndModel(ZB_MANUFACTURER, ZB_MODEL);
  epSpeed.setPowerSource(ZB_POWER_SOURCE_MAINS);
  setupAnalogOut(epSpeed, "Fan speed", 0, 100, cbSpeed);

  epFan.onPowerOutletChange(cbFan);

  epConnected.addBinaryInput();
  epConnected.setBinaryInputDescription("Headwind connected");

  epMode.addMultistateInput();
  epMode.setMultistateInputApplication(ZB_MULTISTATE_APPLICATION_TYPE_OTHER_INDEX);
  epMode.setMultistateInputDescription("Headwind mode");
  epMode.setMultistateInputStates(5);

  epRssi.addAnalogInput();
  epRssi.setAnalogInputApplication(ESP_ZB_ZCL_AI_PERCENTAGE_OTHER);
  epRssi.setAnalogInputDescription("BLE RSSI");
  epRssi.setAnalogInputResolution(1);
  epRssi.setAnalogInputMinMax(-127, 0);

  setupAnalogOut(epEncAccel, "Encoder acceleration", 0, 100, cbEncAccel);
  setupAnalogOut(epDispBright, "Display brightness", 0, 100, cbDispBright);
  setupAnalogOut(epLedBright, "LED brightness", 0, 100, cbLedBright);
  setupAnalogOut(epDispTimeout, "Display timeout", 0, 3600, cbDispTimeout);

  epRepair.addBinaryOutput();
  epRepair.setBinaryOutputDescription("Re-pair Headwind");
  epRepair.onBinaryOutputChange(cbRepair);

  for (uint8_t i = 0; i < AUX_COUNT; i++) {
    epAux[i].addMultistateInput();
    epAux[i].setMultistateInputApplication(ZB_MULTISTATE_APPLICATION_TYPE_OTHER_INDEX);
    epAux[i].setMultistateInputDescription(i == 0 ? "Aux button 1" : "Aux button 2");
    epAux[i].setMultistateInputStates(5);   // none/single/double/hold/sync
    epAux[i].addMultistateOutput();
    epAux[i].setMultistateOutputApplication(ZB_MULTISTATE_APPLICATION_TYPE_OTHER_INDEX);
    epAux[i].setMultistateOutputDescription(i == 0 ? "Aux fan 1 state" : "Aux fan 2 state");
    epAux[i].setMultistateOutputStates(2);  // 0 = aus, 1 = an
  }
  epAux[0].onMultistateOutputChange(cbAux0);
  epAux[1].onMultistateOutputChange(cbAux1);

  Zigbee.addEndpoint(&epSpeed);
  Zigbee.addEndpoint(&epFan);
  Zigbee.addEndpoint(&epConnected);
  Zigbee.addEndpoint(&epMode);
  Zigbee.addEndpoint(&epEncAccel);
  Zigbee.addEndpoint(&epDispBright);
  Zigbee.addEndpoint(&epLedBright);
  Zigbee.addEndpoint(&epDispTimeout);
  for (uint8_t i = 0; i < AUX_COUNT; i++) Zigbee.addEndpoint(&epAux[i]);

  xTaskCreate(zbTask, "zb_start", 4096, nullptr, 2, nullptr);
}

bool connected() { return Zigbee.started() && Zigbee.connected(); }

bool poll(ZbEvent &e) { return xQueueReceive(evtQueue, &e, 0) == pdTRUE; }

// Alle report*-Funktionen: Attribut lokal setzen (Callback unterdrückt), dann Report schicken.
// Vor dem Join nur lokal setzen – Z2M liest beim Interview ohnehin die Attribute.

void reportSpeed(uint8_t speed) {
  localSet = true;
  epSpeed.setAnalogOutput(speed);
  localSet = false;
  reportToCoordinator(EP_SPEED, ESP_ZB_ZCL_CLUSTER_ID_ANALOG_OUTPUT, ATTR_PV);
}

void reportFan(bool on) {
  localSet = true;
  epFan.setState(on);
  localSet = false;
  reportToCoordinator(EP_FAN, ESP_ZB_ZCL_CLUSTER_ID_ON_OFF, ESP_ZB_ZCL_ATTR_ON_OFF_ON_OFF_ID);
}

void reportConnected(bool c) {
  epConnected.setBinaryInput(c);
  reportToCoordinator(EP_CONNECTED, ESP_ZB_ZCL_CLUSTER_ID_BINARY_INPUT, ATTR_PV);
}

void reportMode(HeadwindMode mode) {
  epMode.setMultistateInput((uint16_t)mode);
  reportToCoordinator(EP_MODE, ESP_ZB_ZCL_CLUSTER_ID_MULTI_INPUT, ATTR_PV);
}

void reportRssi(int8_t rssi) {
  epRssi.setAnalogInput(rssi);
  reportToCoordinator(EP_RSSI, ESP_ZB_ZCL_CLUSTER_ID_ANALOG_INPUT, ATTR_PV);
}

void reportRepair(bool active) {
  localSet = true;
  epRepair.setBinaryOutput(active);
  localSet = false;
  reportToCoordinator(EP_REPAIR, ESP_ZB_ZCL_CLUSTER_ID_BINARY_OUTPUT, ATTR_PV);
}

void reportConfig(uint8_t encAccel, uint8_t dispBright, uint8_t ledBright, uint16_t dispTimeout) {
  localSet = true;
  epEncAccel.setAnalogOutput(encAccel);
  epDispBright.setAnalogOutput(dispBright);
  epLedBright.setAnalogOutput(ledBright);
  epDispTimeout.setAnalogOutput(dispTimeout);
  localSet = false;
  for (uint8_t ep : {EP_ENC_ACCEL, EP_DISP_BRIGHT, EP_LED_BRIGHT, EP_DISP_TIMEOUT})
    reportToCoordinator(ep, ESP_ZB_ZCL_CLUSTER_ID_ANALOG_OUTPUT, ATTR_PV);
}

bool reportAuxAction(uint8_t idx, AuxAction action) {
  if (idx >= AUX_COUNT) return false;
  epAux[idx].setMultistateInput((uint16_t)action);
  if (!connected()) {
    log_w("Zusatztaste %u: Zigbee nicht verbunden, Aktion verworfen", idx + 1);
    return false;
  }
  return reportToCoordinator(EP_AUX[idx], ESP_ZB_ZCL_CLUSTER_ID_MULTI_INPUT, ATTR_PV);
}

}  // namespace zb
