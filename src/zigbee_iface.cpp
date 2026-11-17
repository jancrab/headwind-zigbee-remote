// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef ZIGBEE_MODE_ED
#error "Zigbee End Device mode muss aktiv sein (-DZIGBEE_MODE_ED)"
#endif

#include "zigbee_iface.h"

#include "Zigbee.h"

namespace {

ZigbeeAnalog epSpeed(EP_SPEED);
ZigbeePowerOutlet epFan(EP_FAN);
ZigbeeBinary epConnected(EP_CONNECTED);
ZigbeeMultistate epMode(EP_MODE);
ZigbeeAnalog epRssi(EP_RSSI);
ZigbeeAnalog epEncAccel(EP_ENC_ACCEL);
ZigbeeAnalog epDispBright(EP_DISP_BRIGHT);
ZigbeeAnalog epLedBright(EP_LED_BRIGHT);
ZigbeeAnalog epDispTimeout(EP_DISP_TIMEOUT);
ZigbeePowerOutlet epRepair(EP_REPAIR);
ZigbeeMultistate epAuxBtn[AUX_COUNT] = {ZigbeeMultistate(EP_AUX_BTN[0]), ZigbeeMultistate(EP_AUX_BTN[1])};
ZigbeePowerOutlet epAuxState[AUX_COUNT] = {ZigbeePowerOutlet(EP_AUX_STATE[0]), ZigbeePowerOutlet(EP_AUX_STATE[1])};
static_assert(AUX_COUNT == 2, "Endpoint-Arrays oben an AUX_COUNT anpassen");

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
void cbAux0(bool on) { post(ZbEvt::AuxState, on ? 1 : 0, 0); }
void cbAux1(bool on) { post(ZbEvt::AuxState, on ? 1 : 0, 1); }

// Modus-Werte 0..4 = unknown/off/heartrate/speed/manual (Namen liefert der Z2M-Converter)

void setupAnalogOut(ZigbeeAnalog &ep, const char *desc, float min, float max, void (*cb)(float)) {
  ep.addAnalogOutput();
  ep.setAnalogOutputApplication(ESP_ZB_ZCL_AI_PERCENTAGE_OTHER);
  ep.setAnalogOutputDescription(desc);
  ep.setAnalogOutputResolution(1);
  ep.setAnalogOutputMinMax(min, max);
  ep.onAnalogOutputChange(cb);
}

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

  epRepair.onPowerOutletChange(cbRepair);

  for (uint8_t i = 0; i < AUX_COUNT; i++) {
    epAuxBtn[i].addMultistateInput();
    epAuxBtn[i].setMultistateInputApplication(ZB_MULTISTATE_APPLICATION_TYPE_OTHER_INDEX);
    epAuxBtn[i].setMultistateInputDescription(i == 0 ? "Aux button 1" : "Aux button 2");
    epAuxBtn[i].setMultistateInputStates(5);  // none/single/double/hold/sync
  }
  epAuxState[0].onPowerOutletChange(cbAux0);
  epAuxState[1].onPowerOutletChange(cbAux1);

  Zigbee.addEndpoint(&epSpeed);
  Zigbee.addEndpoint(&epFan);
  Zigbee.addEndpoint(&epConnected);
  Zigbee.addEndpoint(&epMode);
  Zigbee.addEndpoint(&epRssi);
  Zigbee.addEndpoint(&epEncAccel);
  Zigbee.addEndpoint(&epDispBright);
  Zigbee.addEndpoint(&epLedBright);
  Zigbee.addEndpoint(&epDispTimeout);
  Zigbee.addEndpoint(&epRepair);
  for (uint8_t i = 0; i < AUX_COUNT; i++) Zigbee.addEndpoint(&epAuxBtn[i]);
  for (uint8_t i = 0; i < AUX_COUNT; i++) Zigbee.addEndpoint(&epAuxState[i]);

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
  if (connected()) epSpeed.reportAnalogOutput();
}

void reportFan(bool on) {
  localSet = true;
  epFan.setState(on);  // Report übernimmt der Stack (Z2M konfiguriert Reporting für genOnOff)
  localSet = false;
}

void reportConnected(bool c) {
  epConnected.setBinaryInput(c);
  if (connected()) epConnected.reportBinaryInput();
}

void reportMode(HeadwindMode mode) {
  epMode.setMultistateInput((uint16_t)mode);
  if (connected()) epMode.reportMultistateInput();
}

void reportRssi(int8_t rssi) {
  epRssi.setAnalogInput(rssi);
  if (connected()) epRssi.reportAnalogInput();
}

void reportRepair(bool active) {
  localSet = true;
  epRepair.setState(active);
  localSet = false;
}

void reportConfig(uint8_t encAccel, uint8_t dispBright, uint8_t ledBright, uint16_t dispTimeout) {
  localSet = true;
  epEncAccel.setAnalogOutput(encAccel);
  epDispBright.setAnalogOutput(dispBright);
  epLedBright.setAnalogOutput(ledBright);
  epDispTimeout.setAnalogOutput(dispTimeout);
  localSet = false;
  if (connected()) {
    epEncAccel.reportAnalogOutput();
    epDispBright.reportAnalogOutput();
    epLedBright.reportAnalogOutput();
    epDispTimeout.reportAnalogOutput();
  }
}

bool reportAuxAction(uint8_t idx, AuxAction action) {
  if (idx >= AUX_COUNT) return false;
  epAuxBtn[idx].setMultistateInput((uint16_t)action);
  if (!connected()) {
    log_w("Zusatztaste %u: Zigbee nicht verbunden, Aktion verworfen", idx + 1);
    return false;
  }
  return epAuxBtn[idx].reportMultistateInput();
}

}  // namespace zb
