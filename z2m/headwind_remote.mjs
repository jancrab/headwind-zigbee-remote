// Zigbee2MQTT External Converter – Headwind Zigbee Remote (DIY / HeadwindRemote)
// Ablage: <z2m-data>/external_converters/headwind_remote.mjs, dann Z2M neu starten.
// Endpoint-Nummern müssen zu include/config.h passen.
// SPDX-License-Identifier: GPL-3.0-or-later

import * as exposes from "zigbee-herdsman-converters/lib/exposes";

const e = exposes.presets;
const ea = exposes.access;

const EP = {
    speed: 1,
    fan: 2,
    connected: 3,
    mode: 4,
    rssi: 5,
    encoder_acceleration: 6,
    display_brightness: 7,
    led_brightness: 8,
    display_timeout: 9,
    repair: 10,
};
const EP_TO_KEY = Object.fromEntries(Object.entries(EP).map(([k, v]) => [v, k]));

const MODES = ["unknown", "off", "heartrate", "speed", "manual"];

// Welche Keys liegen auf welchem Cluster
const ANALOG_OUT_KEYS = ["speed", "encoder_acceleration", "display_brightness", "led_brightness", "display_timeout"];
const ONOFF_KEYS = ["fan", "repair"];

const fzLocal = {
    analog_output: {
        cluster: "genAnalogOutput",
        type: ["attributeReport", "readResponse"],
        convert: (model, msg) => {
            const key = EP_TO_KEY[msg.endpoint.ID];
            if (!ANALOG_OUT_KEYS.includes(key) || msg.data.presentValue === undefined) return;
            return {[key]: Math.round(msg.data.presentValue)};
        },
    },
    analog_input: {
        cluster: "genAnalogInput",
        type: ["attributeReport", "readResponse"],
        convert: (model, msg) => {
            if (msg.endpoint.ID !== EP.rssi || msg.data.presentValue === undefined) return;
            return {ble_rssi: Math.round(msg.data.presentValue)};
        },
    },
    binary_input: {
        cluster: "genBinaryInput",
        type: ["attributeReport", "readResponse"],
        convert: (model, msg) => {
            if (msg.endpoint.ID !== EP.connected || msg.data.presentValue === undefined) return;
            return {headwind_connected: !!msg.data.presentValue};
        },
    },
    multistate_input: {
        cluster: "genMultistateInput",
        type: ["attributeReport", "readResponse"],
        convert: (model, msg) => {
            if (msg.endpoint.ID !== EP.mode || msg.data.presentValue === undefined) return;
            return {headwind_mode: MODES[msg.data.presentValue] ?? "unknown"};
        },
    },
    on_off: {
        cluster: "genOnOff",
        type: ["attributeReport", "readResponse"],
        convert: (model, msg) => {
            const key = EP_TO_KEY[msg.endpoint.ID];
            if (!ONOFF_KEYS.includes(key) || msg.data.onOff === undefined) return;
            return {[key]: msg.data.onOff ? "ON" : "OFF"};
        },
    },
};

const tzLocal = {
    analog_output: {
        key: ANALOG_OUT_KEYS,
        convertSet: async (entity, key, value, meta) => {
            const ep = meta.device.getEndpoint(EP[key]);
            const v = Number(value);
            await ep.write("genAnalogOutput", {presentValue: v});
            return {state: {[key]: v}};
        },
        convertGet: async (entity, key, meta) => {
            await meta.device.getEndpoint(EP[key]).read("genAnalogOutput", ["presentValue"]);
        },
    },
    on_off: {
        key: ONOFF_KEYS,
        convertSet: async (entity, key, value, meta) => {
            const on = typeof value === "string" ? value.toUpperCase() === "ON" : !!value;
            await meta.device.getEndpoint(EP[key]).command("genOnOff", on ? "on" : "off", {});
            return {state: {[key]: on ? "ON" : "OFF"}};
        },
        convertGet: async (entity, key, meta) => {
            await meta.device.getEndpoint(EP[key]).read("genOnOff", ["onOff"]);
        },
    },
    read_only: {
        key: ["headwind_connected", "headwind_mode", "ble_rssi"],
        convertGet: async (entity, key, meta) => {
            const map = {
                headwind_connected: [EP.connected, "genBinaryInput"],
                headwind_mode: [EP.mode, "genMultistateInput"],
                ble_rssi: [EP.rssi, "genAnalogInput"],
            };
            const [ep, cluster] = map[key];
            await meta.device.getEndpoint(ep).read(cluster, ["presentValue"]);
        },
    },
};

async function report(endpoint, coordinatorEndpoint, cluster, attribute, change) {
    try {
        await endpoint.bind(cluster, coordinatorEndpoint);
        await endpoint.configureReporting(cluster, [
            {attribute, minimumReportInterval: 0, maximumReportInterval: 3600, reportableChange: change},
        ]);
    } catch (err) {
        // Firmware sendet ohnehin explizite Reports – Fehler hier ist nicht fatal
    }
}
export default {
    zigbeeModel: ["HeadwindRemote"],
    model: "HeadwindRemote",
    vendor: "DIY",
    description: "BLE-Fernbedienung für Wahoo KICKR Headwind (ESP32-C6)",
    fromZigbee: Object.values(fzLocal),
    toZigbee: Object.values(tzLocal),
    exposes: [
        e.numeric("speed", ea.ALL).withValueMin(0).withValueMax(100).withValueStep(1).withUnit("%")
            .withLabel("Lüfter-Speed").withDescription("Lüftergeschwindigkeit (setzt Modus MANUAL)"),
        e.binary("fan", ea.ALL, "ON", "OFF").withLabel("Lüfter").withDescription("An = MANUAL mit letzter Speed, Aus = Modus OFF"),
        e.binary("headwind_connected", ea.STATE_GET, true, false).withLabel("Headwind verbunden")
            .withDescription("BLE-Verbindung zum Headwind"),
        e.enum("headwind_mode", ea.STATE_GET, MODES).withLabel("Headwind-Modus"),
        e.numeric("ble_rssi", ea.STATE_GET).withUnit("dBm").withLabel("BLE RSSI").withCategory("diagnostic"),
        e.binary("repair", ea.ALL, "ON", "OFF").withLabel("Neu koppeln")
            .withDescription("Startet den Kopplungsscan, schaltet sich danach selbst aus").withCategory("config"),
        e.numeric("encoder_acceleration", ea.ALL).withValueMin(0).withValueMax(100).withValueStep(1)
            .withLabel("Encoder-Beschleunigung").withCategory("config"),
        e.numeric("display_brightness", ea.ALL).withValueMin(0).withValueMax(100).withValueStep(1).withUnit("%")
            .withLabel("Display-Helligkeit").withCategory("config"),
        e.numeric("led_brightness", ea.ALL).withValueMin(0).withValueMax(100).withValueStep(1).withUnit("%")
            .withLabel("LED-Helligkeit").withCategory("config"),
        e.numeric("display_timeout", ea.ALL).withValueMin(0).withValueMax(3600).withValueStep(10).withUnit("s")
            .withLabel("Display-Timeout").withDescription("0 = immer an").withCategory("config"),
    ],
    meta: {multiEndpoint: false},
    configure: async (device, coordinatorEp) => {
        const ep = (k) => device.getEndpoint(EP[k]);
        await report(ep("speed"), coordinatorEp, "genAnalogOutput", "presentValue", 1);
        await report(ep("fan"), coordinatorEp, "genOnOff", "onOff", 0);
        await report(ep("connected"), coordinatorEp, "genBinaryInput", "presentValue", 0);
        await report(ep("mode"), coordinatorEp, "genMultistateInput", "presentValue", 0);
        await report(ep("rssi"), coordinatorEp, "genAnalogInput", "presentValue", 3);
        await report(ep("repair"), coordinatorEp, "genOnOff", "onOff", 0);
        for (const k of ["encoder_acceleration", "display_brightness", "led_brightness", "display_timeout"]) {
            await report(ep(k), coordinatorEp, "genAnalogOutput", "presentValue", 1);
        }
        // Initialzustand lesen
        for (const k of ANALOG_OUT_KEYS) await ep(k).read("genAnalogOutput", ["presentValue"]).catch(() => {});
        for (const k of ONOFF_KEYS) await ep(k).read("genOnOff", ["onOff"]).catch(() => {});
        await ep("connected").read("genBinaryInput", ["presentValue"]).catch(() => {});
        await ep("mode").read("genMultistateInput", ["presentValue"]).catch(() => {});
        await ep("rssi").read("genAnalogInput", ["presentValue"]).catch(() => {});
    },
};
