// Zigbee2MQTT External Converter – Headwind Zigbee Remote (DIY / HeadwindRemote)
// Ablage: <z2m-data>/external_converters/headwind_remote.mjs, dann Z2M neu starten.
// Endpoint-Layout muss zu include/config.h passen (max. 10 Endpoints, ZBOSS-Limit):
//   EP1  AO speed        + AI ble_rssi
//   EP2  OnOff fan
//   EP3  BI headwind_connected + BO repair
//   EP4  MSI headwind_mode
//   EP5–8 AO encoder_acceleration, display_brightness, led_brightness, display_timeout
//   EP9  MSI Aktionen Taste 1 + MSO aux1_state
//   EP10 MSI Aktionen Taste 2 + MSO aux2_state
// SPDX-License-Identifier: GPL-3.0-or-later

import * as exposes from "zigbee-herdsman-converters/lib/exposes";

const e = exposes.presets;
const ea = exposes.access;

// key -> [endpoint, cluster, attribute]
const MAP = {
    speed: [1, "genAnalogOutput", "presentValue"],
    ble_rssi: [1, "genAnalogInput", "presentValue"],
    fan: [2, "genOnOff", "onOff"],
    headwind_connected: [3, "genBinaryInput", "presentValue"],
    repair: [3, "genBinaryOutput", "presentValue"],
    headwind_mode: [4, "genMultistateInput", "presentValue"],
    encoder_acceleration: [5, "genAnalogOutput", "presentValue"],
    display_brightness: [6, "genAnalogOutput", "presentValue"],
    led_brightness: [7, "genAnalogOutput", "presentValue"],
    display_timeout: [8, "genAnalogOutput", "presentValue"],
    aux1_state: [9, "genMultistateOutput", "presentValue"],
    aux2_state: [10, "genMultistateOutput", "presentValue"],
};
const AUX_ACTION_EP = {9: "aux1", 10: "aux2"};

const MODES = ["unknown", "off", "heartrate", "speed", "manual"];
// Werte des Multistate-Inputs der Zusatztasten (AuxAction in include/config.h)
const AUX_ACTIONS = [null, "single", "double", "hold", "sync"];
const ACTIONS = ["aux1", "aux2"].flatMap((a) => AUX_ACTIONS.filter(Boolean).map((x) => `${a}_${x}`));

const ON_OFF_KEYS = ["fan", "repair", "aux1_state", "aux2_state"];
const NUMERIC_KEYS = ["speed", "encoder_acceleration", "display_brightness", "led_brightness", "display_timeout"];

// key für (Endpoint, Cluster) finden
const keyFor = (ep, cluster) => Object.keys(MAP).find((k) => MAP[k][0] === ep && MAP[k][1] === cluster);

// Doppelte Zustellung nicht zweimal als Action melden: gleiche ZCL-Sequenznummer ODER
// gleiche Aktion vom selben Endpoint innerhalb von 300 ms. Zwei echte Drücke so schnell
// hintereinander wertet die Firmware ohnehin als Doppelklick.
const lastSeq = new Map();
const lastAction = new Map();
const DEDUPE_MS = 300;

function decode(key, raw) {
    if (key === "headwind_mode") return MODES[raw] ?? "unknown";
    if (key === "headwind_connected") return !!raw;
    if (ON_OFF_KEYS.includes(key)) return raw ? "ON" : "OFF";
    return Math.round(raw);
}

// Z2M matcht fromZigbee per `converter.cluster === msg.cluster` -> ein Converter je Cluster
const valueConverters = Object.fromEntries(
    [...new Set(Object.values(MAP).map(([, cluster]) => cluster))].map((cluster) => [
        `values_${cluster}`,
        {
            cluster,
            type: ["attributeReport", "readResponse"],
            convert: (model, msg) => {
                const key = keyFor(msg.endpoint.ID, cluster);
                if (!key) return;
                const [, , attr] = MAP[key];
                if (msg.data[attr] === undefined) return;
                return {[key]: decode(key, msg.data[attr])};
            },
        },
    ]),
);

const fzLocal = {
    ...valueConverters,
    aux_action: {
        cluster: "genMultistateInput",
        type: ["attributeReport"],  // nur echte Tastendrücke, keine Lese-Antworten
        convert: (model, msg) => {
            const aux = AUX_ACTION_EP[msg.endpoint.ID];
            const action = AUX_ACTIONS[msg.data.presentValue];
            if (!aux || !action) return;
            const key = `${msg.device?.ieeeAddr}_${msg.endpoint.ID}`;
            const seq = msg.meta?.zclTransactionSequenceNumber;
            if (seq !== undefined && lastSeq.get(key) === seq) return;
            lastSeq.set(key, seq);
            const now = Date.now();
            const prev = lastAction.get(key);
            if (prev && prev.action === action && now - prev.t < DEDUPE_MS) return;
            lastAction.set(key, {action, t: now});
            return {action: `${aux}_${action}`};
        },
    },
};

const tzLocal = {
    values: {
        key: [...NUMERIC_KEYS, ...ON_OFF_KEYS],
        convertSet: async (entity, key, value, meta) => {
            const [epId, cluster, attr] = MAP[key];
            const ep = meta.device.getEndpoint(epId);
            if (ON_OFF_KEYS.includes(key)) {
                const on = typeof value === "string" ? value.toUpperCase() === "ON" : !!value;
                if (cluster === "genOnOff") await ep.command("genOnOff", on ? "on" : "off", {});
                else if (cluster === "genBinaryOutput") await ep.write(cluster, {[attr]: on});
                else await ep.write(cluster, {[attr]: on ? 1 : 0});
                return {state: {[key]: on ? "ON" : "OFF"}};
            }
            const v = Number(value);
            await ep.write(cluster, {[attr]: v});
            return {state: {[key]: v}};
        },
        convertGet: async (entity, key, meta) => {
            const [epId, cluster, attr] = MAP[key];
            await meta.device.getEndpoint(epId).read(cluster, [attr]);
        },
    },
    read_only: {
        key: ["headwind_connected", "headwind_mode", "ble_rssi"],
        convertGet: async (entity, key, meta) => {
            const [epId, cluster, attr] = MAP[key];
            await meta.device.getEndpoint(epId).read(cluster, [attr]);
        },
    },
};

async function bindAndReport(endpoint, coordinatorEndpoint, cluster, attribute, change) {
    try {
        await endpoint.bind(cluster, coordinatorEndpoint);
        if (attribute) {
            await endpoint.configureReporting(cluster, [
                {attribute, minimumReportInterval: 0, maximumReportInterval: 3600, reportableChange: change},
            ]);
        }
    } catch (err) {
        // Firmware sendet explizite Reports direkt an den Koordinator – Fehler hier ist nicht fatal
    }
}

export default {
    zigbeeModel: ["HeadwindRemote"],
    model: "HeadwindRemote",
    vendor: "DIY",
    description: "BLE-Fernbedienung für Wahoo KICKR Headwind (ESP32-C6) mit zwei Zusatztasten",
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
        e.action(ACTIONS).withDescription("Zusatztasten: single = kurz, double = doppelt, hold = lang, sync = Remote fragt Status an"),
        e.binary("aux1_state", ea.ALL, "ON", "OFF").withLabel("Taste 1: Lüfterstatus")
            .withDescription("Status des per Taste 1 geschalteten Lüfters – setzt der HA-Blueprint, die Remote zeigt ihn an"),
        e.binary("aux2_state", ea.ALL, "ON", "OFF").withLabel("Taste 2: Lüfterstatus")
            .withDescription("Status des per Taste 2 geschalteten Lüfters – setzt der HA-Blueprint, die Remote zeigt ihn an"),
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
        const ep = (n) => device.getEndpoint(n);
        for (const key of Object.keys(MAP)) {
            const [n, cluster, attr] = MAP[key];
            const change = cluster === "genAnalogInput" ? 3 : cluster === "genAnalogOutput" ? 1 : 0;
            await bindAndReport(ep(n), coordinatorEp, cluster, attr, change);
        }
        // Tasten-Aktionen: nur binden, KEIN periodisches Reporting (jeder Report wäre ein Tastendruck)
        for (const n of Object.keys(AUX_ACTION_EP)) await bindAndReport(ep(Number(n)), coordinatorEp, "genMultistateInput", null);
        // Initialzustand lesen
        for (const key of Object.keys(MAP)) {
            const [n, cluster, attr] = MAP[key];
            await ep(n).read(cluster, [attr]).catch(() => {});
        }
    },
};
