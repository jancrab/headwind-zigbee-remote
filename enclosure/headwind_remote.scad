// Headwind Fan Control – Tischgehäuse (Pultform) mit 3 Tastern, PLA, Deckel mit 4 Magneten 8 × 2
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Teile:  part = "body" | "body_mount" | "lid" | "lid_inlay" | "mount_bracket" | "fittest"
//         | "assembly" | "exploded" | "assembly_mount" | "installed"
//   lid_inlay: Icons + Schrift als eigenes Teil für Zweifarbdruck (liegt bündig in der Gravur der Deckplatte)
//   fittest:   Streifen der Deckplatte mit einem Taster + Icon + Text (Gravur/Lesbarkeit prüfen)
// Export: ./build.sh (STLs ohne/mit Griffmulde, Renders, Passtest, Bambu-Projekte)
//
// Druck (PLA): 0,2 mm Layer, 4 Perimeter, 25 % Gyroid, keine Stützen.
//   body: Boden aufs Bett.  lid: Sichtseite aufs Bett (Gravur liegt in den ersten 3 Layern).
//   Magnete werden eingedruckt: Pause vor dem Deckel-Layer über der Tasche (Höhen per echo "MAGNET_PAUSE").
//
// Bestätigt (Passtests 2026-11-29): Taster 12 mm, ESP-Wiege 26,1 × 18,1 mit Klemmschraube.

part = "assembly";
$fn = 64;

// ---------------- Gehäuse ----------------
W        = 96;     // Breite (x) – 3 Taster im Abstand BTN_PITCH
D        = 66;     // Tiefe (y, Front = 0)
H_FRONT  = 28;     // Höhe Vorderkante
ANGLE    = 15;     // Neigung der Deckplatte
WALL     = 2.4;
FLOOR    = 2.4;
R_CORNER = 6;
LID_T    = 2.4;
LIP_H    = 2.0;    // Zentrierrand unter der Deckplatte
FIT      = 0.3;    // Spiel Deckplatte/Body

// ---------------- Schrauben ----------------
SCREW_PILOT= 2.5;  // M3 selbstschneidend (ESP-Klemmung)

// Magnete 8 × 2 mm, eingedruckt (Druckpause), je einer in Deckel und Dom pro Ecke
LAYER      = 0.2;
MAG_D      = 8.3;   // Tasche
MAG_H      = 2.2;   // Tasche (Magnet 2,0 + Luft)
MAG_SKIN   = 0.8;   // Deckel: Material zwischen Sichtseite und Magnet (4 Layer)
MAG_COVER  = 0.6;   // Deckschicht über der Tasche (3 Layer)
BOSS_D     = 11;    // Magnetdom im Gehäuse (senkrechte Säule)
BOSS_INSET = 7.4;   // Magnetmitte ab Außenkante
LID_BOSS_D = 10.3;  // Verdickung unter der Deckplatte
LID_BOSS_H = MAG_SKIN + MAG_H + MAG_COVER - LID_T;   // Überstand unter LID_T

// Griffmulde vorne mittig: Mulde in der Frontwand unter der Deckplattenkante + flache Fase unter der Deckplatte
GRIP       = true;
GRIP_W     = 26;    // Breite
GRIP_D     = 1.6;   // Tiefe in die Wand (Wand 2,4)
GRIP_H     = 6;     // Höhe unter der Deckplatte
GRIP_LID   = 1.0;   // Tiefe der Fase in die Deckplatten-Unterseite

// ---------------- ESP32-C6 SuperMini ----------------
ESP_W   = 18.1;    // gemessen
ESP_L   = 26.1;    // gemessen (inkl. USB-C-Seite)
ESP_PCB = 1.0;
ESP_STANDOFF = 2.0;
USB_W   = 12.5;    // Ausschnitt für Stecker-Overmold
USB_H   = 7.0;
USB_ZC  = 1.6;     // Buchsenmitte über PCB-Oberseite
ESP_Y   = 41.5;      // hinten an der rechten Seitenwand, USB-C nach rechts (Rückseite frei für Profil-Mount)
USB_Z   = FLOOR + ESP_STANDOFF + ESP_PCB + USB_ZC;
ESP_CLAMP_Y = -2.6;  // Klemmschraube hinter dem Platinenende (lokal, Platine beginnt bei 0)

// ---------------- Taster (12 mm, Metall mit LED-Ring) ----------------
BTN_PITCH  = 30;     // Mittenabstand
BTN_Y      = 17;     // entlang der Deckplatte ab Vorderkante
BTN_HOLE   = 12.2;
BTN_NUT_D  = 16;     // Mutter unter der Deckplatte (Freiraum)
BTN_BODY_D = 12;
BTN_BODY_L = 25;     // Einbautiefe inkl. Lötfahnen unter der Deckplatte (geschätzt)
BTN_BEZEL_D= 14;
// Reihenfolge links -> rechts; Firmware: HEADWIND = GPIO20, FEET = aux2/GPIO22, SEAT = aux1/GPIO21
BTN_NAMES  = ["HEADWIND", "FEET", "SEAT"];
function btnX(i) = (i - 1) * BTN_PITCH;

// ---------------- Beschriftung (Gravur in der Deckplatte) ----------------
FONT       = "Liberation Sans:style=Bold";
TITLE      = "FAN CONTROL";
TITLE_SIZE = 6.5;
TITLE_Y    = 57;     // Grundlinie entlang der Deckplatte
ICON_Y     = 42.5;     // Icon-Mitte
ICON_SIZE  = 16;     // Icons sind auf 16 × 16 mm gezeichnet
LABEL_SIZE = 3.6;
LABEL_Y    = 27.5;     // Grundlinie der Tasten-Beschriftung
ENGRAVE    = 0.6;    // Gravurtiefe = 3 Layer bei 0,2 mm

_btn_room = H_FRONT + BTN_Y * sin(ANGLE) - FLOOR - LID_T;
echo(str("Taster: Bauraum ", _btn_room, " mm, benötigt ", BTN_BODY_L, " mm"));
assert(_btn_room > BTN_BODY_L + 1, "Taster passen nicht unter die Deckplatte – H_FRONT erhöhen");
assert(BTN_PITCH + BTN_NUT_D/2 < W/2 - WALL - FIT - 1.6, "Taster-Mutter kollidiert mit dem Zentrierrand – W erhöhen");

// ---------------- Optional: Konsole für senkrechtes 40×40-Alu-Profil ----------------
// Profil steht senkrecht HINTER der Remote (Nut zeigt zur Remote). Separate Winkelkonsole:
// senkrechte Platte mit Rippe + 2× M8 in Nutensteine, Ablage unter der Remote, 2× M4 von innen
// durch den Gehäuseboden in Muttern unter der Ablage. USB-C ist an der rechten Seitenwand.
MOUNT        = false;
MOUNT_TILT   = 10;     // Rückseite der Remote höher (°) -> Bedienfeld 15° + 10° = 25° zum Fahrer
PROFILE      = 40;
SLOT_W       = 8;      // Nut 8
MOUNT_RIB_H  = 2.0;    // Führungsrippe in der Nut
MOUNT_GAP    = 3;      // Abstand Rückwand -> Konsolenplatte
PLATE_W      = 40;
PLATE_T      = 6;
PLATE_H      = 75;
SHELF_T      = 6;
SHELF_Y0     = 18;     // Ablage beginnt hier (y) und reicht bis zur Platte
SHELF_W      = 56;
GUSSET_T     = 5;
MOUNT_BOLT_D = 8.4;    // M8 Durchgang (Nutensteine M8, Nut 8)
MOUNT_BOLT_Z = [-22, -60];
MOUNT_HEAD_D = 13.5;   // Zylinderkopf M8 (DIN 912: 13)
FLOOR_SCREWS = [[-20, 26], [0, 52]];  // M4 durch den Gehäuseboden (x, y)
M4_D         = 4.5;
M4_NUT_AF    = 7.0;
M4_NUT_H     = 3.4;

// =====================================================================
L_LID = D / cos(ANGLE);
function topZ(y) = H_FRONT + y * tan(ANGLE);
H_BACK = topZ(D);

mount_on = MOUNT || part == "body_mount" || part == "mount_bracket" || part == "assembly_mount" || part == "installed";
module plateFrame() { translate([0, D + MOUNT_GAP, 0]) rotate([-MOUNT_TILT, 0, 0]) children(); }

module mountBracket() {   // in Gehäusekoordinaten, alles unterhalb von z = 0
    assert(MOUNT_TILT >= 0, "Konsole: negative Neigung würde die Platte in die Rückwand kippen");
    difference() {
        union() {
            translate([-SHELF_W/2, SHELF_Y0, -SHELF_T]) cube([SHELF_W, D + MOUNT_GAP - SHELF_Y0 + 0.01, SHELF_T]);
            plateFrame() translate([-PLATE_W/2, 0, -PLATE_H]) cube([PLATE_W, PLATE_T, PLATE_H]);
            plateFrame() translate([-(SLOT_W - 0.5)/2, PLATE_T - 0.01, -PLATE_H]) cube([SLOT_W - 0.5, MOUNT_RIB_H + 0.01, PLATE_H]);
            for (sx = [-1, 1]) hull() {
                translate([sx * (SHELF_W/2 - GUSSET_T/2) - GUSSET_T/2, D - 35, -SHELF_T]) cube([GUSSET_T, 35 + MOUNT_GAP, SHELF_T]);
                plateFrame() translate([sx * (PLATE_W/2 - GUSSET_T/2) - GUSSET_T/2, 0, -PLATE_H]) cube([GUSSET_T, PLATE_T, PLATE_H]);
            }
        }
        for (z = MOUNT_BOLT_Z) plateFrame() translate([0, -1, z]) rotate([-90, 0, 0]) cylinder(d = MOUNT_BOLT_D, h = PLATE_T + MOUNT_RIB_H + 2);
        for (p = FLOOR_SCREWS) translate([p[0], p[1], 0]) {
            translate([0, 0, -SHELF_T - 1]) cylinder(d = M4_D, h = SHELF_T + 2);
            translate([0, 0, -SHELF_T - 0.01]) cylinder(d = M4_NUT_AF / cos(30) + 0.4, h = M4_NUT_H, $fn = 6);
        }
    }
}
module bodyFull() {
    if (mount_on) difference() {
        body();
        for (p = FLOOR_SCREWS) translate([p[0], p[1], -1]) cylinder(d = M4_D, h = FLOOR + 2);
    }
    else body();
}

module lidFrame() { translate([0, 0, H_FRONT]) rotate([ANGLE, 0, 0]) children(); }

module footprint(inset = 0) {
    translate([-W/2 + inset, inset])
        offset(r = max(R_CORNER - inset, 0.5)) offset(delta = -max(R_CORNER - inset, 0.5))
            square([W - 2*inset, D - 2*inset]);
}

module belowTop(extra = 0) { lidFrame() translate([-500, -500, -1000 + extra]) cube([1000, 1000, 1000]); }

module bossPositions() {
    for (sx = [-1, 1], ly = [BOSS_INSET, L_LID - BOSS_INSET])
        translate([sx * (W/2 - BOSS_INSET), ly, 0]) children();
}

module espPos() {   // lokal: x = Platinenbreite, y = Länge mit USB-C am Ende y = ESP_L
    translate([W/2 - WALL - ESP_L, ESP_Y + ESP_W/2, FLOOR + ESP_STANDOFF]) rotate([0, 0, -90]) children();
}

// ---------------- Body ----------------
module body() {
    difference() {
        union() {
            // Wand an der Deckplattenebene schneiden, Magnetdome LID_BOSS_H tiefer (dort sitzt die Verdickung der Deckplatte)
            intersection() {
                difference() {
                    linear_extrude(H_BACK + 10) footprint();
                    translate([0, 0, FLOOR]) linear_extrude(H_BACK + 20) footprint(WALL);
                }
                belowTop();
            }
            intersection() {
                domePositions() translate([0, 0, 1]) cylinder(d = BOSS_D, h = H_BACK + 10);
                linear_extrude(H_BACK + 10) footprint(0.1);
                belowTop(-LID_BOSS_H);
            }
            espCradle();
        }
        // Magnettaschen in den Domen, waagerecht, auf Layergrenze
        domePositions() translate([0, 0, domePocketTop($ly) - MAG_H]) cylinder(d = MAG_D, h = MAG_H);
        espClampHole();
        translate([W/2 - WALL/2, ESP_Y, USB_Z])
            rotate([0, 90, 0]) roundedRect([USB_H, USB_W], 2, WALL + 2, center = true);
        if (GRIP) translate([0, 0, H_FRONT]) scale([GRIP_W/2, GRIP_D, GRIP_H]) sphere(1, $fn = 96);
        // Gummifüße Ø10 × 0,8
        for (sx = [-1, 1], y = [10, D - 10])
            translate([sx * (W/2 - 10), y, -0.01]) cylinder(d = 10.4, h = 0.8);
    }
}

// Dome: senkrechte Säule, Achse durch den Magnetpunkt unter der Deckplatte (Deckplatten-Koordinaten ly, z = -LID_BOSS_H)
function domeY(ly) = ly * cos(ANGLE) + LID_BOSS_H * sin(ANGLE);
function domeTopLow(ly) = H_FRONT + (domeY(ly) - BOSS_D/2) * tan(ANGLE) - LID_BOSS_H / cos(ANGLE);
function domePocketTop(ly) = floor((domeTopLow(ly) - MAG_COVER) / LAYER + 1e-6) * LAYER;
module domePositions() {
    for (sx = [-1, 1], ly = [BOSS_INSET, L_LID - BOSS_INSET])
        let($ly = ly) translate([sx * (W/2 - BOSS_INSET), domeY(ly), 0]) children();
}
_lidPause = MAG_SKIN + MAG_H + LAYER;
echo(str("MAGNET_PAUSE lid=", _lidPause, " body=", domePocketTop(BOSS_INSET) + LAYER, ",", domePocketTop(L_LID - BOSS_INSET) + LAYER));

module espCradle() {
    rail = 2.0;
    espPos() {
        for (x = [0, ESP_W - 1.5]) translate([x, 0, -ESP_STANDOFF]) cube([1.5, ESP_L, ESP_STANDOFF]);
        for (x = [-rail - 0.2, ESP_W + 0.2])
            translate([x, 0, -ESP_STANDOFF]) cube([rail, ESP_L, ESP_STANDOFF + ESP_PCB + 1.2]);
        // Klemmdom hinter dem Platinenende: M3 × 5 + Scheibe DIN 9021 (Ø 9 × 0,8)
        intersection() {
            translate([ESP_W/2, ESP_CLAMP_Y, -ESP_STANDOFF - 1]) cylinder(d = 7.5, h = ESP_STANDOFF + ESP_PCB + 1);
            translate([-10, -20, -ESP_STANDOFF - 2]) cube([ESP_W + 20, 20 - 0.2, 10]);
        }
    }
}
module espClampHole() {
    espPos() translate([ESP_W/2, ESP_CLAMP_Y, -ESP_STANDOFF - FLOOR + 0.6]) cylinder(d = SCREW_PILOT, h = 10);
}

module roundedRect(size, r, h, center = false) {
    translate(center ? [0, 0, -h/2] : [0, 0, 0])
        linear_extrude(h) offset(r = r) offset(delta = -r) square(size, center = true);
}

// ---------------- Icons (2D, 16 × 16 mm, Mitte = 0) ----------------
function arc(c, r, a0, a1, n = 24) = [for (i = [0 : n]) c + r * [cos(a0 + (a1 - a0) * i / n), sin(a0 + (a1 - a0) * i / n)]];
module stroke(pts, w) {
    for (i = [0 : len(pts) - 2]) hull() { translate(pts[i]) circle(d = w, $fn = 24); translate(pts[i + 1]) circle(d = w, $fn = 24); }
}

module iconWind() {   // KICKR-Headwind-Lüfter von vorn: Turm mit Luftschlitz, zwei gespreizte Beine
    half = [[0, 8.2], [1.7, 8.0], [2.7, 7.0], [3.1, 5.2], [4.0, 1.0], [6.0, -3.6], [7.8, -7.8],
            [4.6, -7.8], [2.6, -4.2], [0, -3.4]];
    shape = concat(half, [for (i = [len(half) - 2 : -1 : 1]) [-half[i][0], half[i][1]]]);
    difference() {
        offset(r = 0.6) offset(delta = -0.6) polygon(shape);
        // Luftschlitz mit drei Lamellen
        difference() {
            translate([0, 3.6]) offset(r = 0.6) square([3.0 - 1.2, 6.0 - 1.2], center = true);
            for (y = [2.1, 3.6, 5.1]) translate([0, y]) square([4, 0.7], center = true);
        }
        // Fugen zwischen Turm und Beinen
        for (sx = [-1, 1]) stroke([[sx * 3.4, -0.6], [sx * 5.3, -5.6]], 0.7);
    }
}

module iconSeat() {   // Rennschale von vorn: Kopfteil mit zwei Gurtschlitzen, Schulter- und Hüftwangen, Sitzkissen
    half = [[0, 8.2], [2.4, 8.2], [3.3, 7.5], [3.5, 5.2], [5.4, 4.5], [6.3, 3.0], [5.8, 0.0],
            [6.8, -2.8], [7.0, -5.8], [6.0, -7.8], [0, -7.8]];
    shape = concat(half, [for (i = [len(half) - 2 : -1 : 1]) [-half[i][0], half[i][1]]]);
    difference() {
        offset(r = 0.7) offset(delta = -0.7) polygon(shape);
        for (sx = [-1, 1]) translate([sx * 1.4, 6.3]) offset(r = 0.5) square([0.3, 1.0], center = true);   // Gurtschlitze
        for (sx = [-1, 1]) stroke([[sx * 3.3, 3.4], [sx * 3.0, 0.0], [sx * 3.4, -4.4]], 0.7);              // Nähte Wangen
        stroke([[-3.4, -4.4], [3.4, -4.4]], 0.7);                                                          // Lehne / Sitzkissen
    }
}

module iconPedals() {  // Pedalbox von vorn: Kupplung, Bremse, Gas auf einer Grundplatte
    pedals = [[-5.0, 3.4, 1.6, 6.2], [-0.8, 3.4, 1.6, 6.2], [4.8, 2.8, 0.8, 8.0]];   // x, Breite, y unten, y oben
    for (p = pedals) {
        translate([p[0] - p[1]/2, p[2]]) offset(r = 0.7) offset(delta = -0.7) square([p[1], p[3] - p[2]]);
        stroke([[p[0], p[2] + 0.5], [p[0], -5.4]], 1.2);
    }
    translate([-8, -7.8]) offset(r = 0.6) offset(delta = -0.6) square([16, 2.0]);
}

module icon(i) {
    if (BTN_NAMES[i] == "HEADWIND") iconWind();
    else if (BTN_NAMES[i] == "SEAT") iconSeat();
    else iconPedals();
}

module graphics2D() {   // in Deckplatten-Koordinaten (x quer, y entlang der Neigung, Blick auf die Sichtseite)
    translate([0, TITLE_Y]) text(TITLE, size = TITLE_SIZE, font = FONT, halign = "center", valign = "baseline", spacing = 1.08);
    for (i = [0 : len(BTN_NAMES) - 1]) {
        translate([btnX(i), ICON_Y]) icon(i);
        translate([btnX(i), LABEL_Y]) text(BTN_NAMES[i], size = LABEL_SIZE, font = FONT, halign = "center", valign = "baseline");
    }
}

// ---------------- Deckplatte ----------------
module lid() {
    difference() {
        union() {
            intersection() {
                lidFrame() translate([-W/2 - 5, -5, 0]) cube([W + 10, L_LID + 10, LID_T]);
                linear_extrude(H_BACK + 20) footprint();
            }
            // Zentrierrand
            difference() {
                intersection() {
                    lidFrame() translate([-W/2, 0, -LIP_H]) cube([W, L_LID, LIP_H + 0.01]);
                    difference() {
                        linear_extrude(H_BACK + 20) footprint(WALL + FIT);
                        linear_extrude(H_BACK + 20) footprint(WALL + FIT + 1.6);
                    }
                }
                lidFrame() bossPositions() translate([0, 0, -LIP_H - 1]) cylinder(d = BOSS_D * 1.04 + 1.0, h = LIP_H + 1);
            }
            // Verdickung für die Magnete, liegt auf den Domen
            intersection() {
                lidFrame() bossPositions() translate([0, 0, -LID_BOSS_H]) cylinder(d = LID_BOSS_D, h = LID_BOSS_H + 0.01);
                linear_extrude(H_BACK + 20) footprint(WALL + FIT);
            }
        }
        lidFrame() {
            for (i = [0 : len(BTN_NAMES) - 1]) translate([btnX(i), BTN_Y, -5]) cylinder(d = BTN_HOLE, h = 10);
            // Gravur
            translate([0, 0, LID_T - ENGRAVE]) linear_extrude(ENGRAVE + 1) graphics2D();
            if (GRIP) scale([GRIP_W/2, GRIP_D, GRIP_LID]) sphere(1, $fn = 96);
            // Magnettaschen (geschlossen, Sichtseite liegt beim Druck unten)
            bossPositions() translate([0, 0, LID_T - MAG_SKIN - MAG_H]) cylinder(d = MAG_D, h = MAG_H);
        }
    }
}

// Einleger für Zweifarbdruck: füllt die Gravur bündig
module lidInlay() { lidFrame() translate([0, 0, LID_T - ENGRAVE]) linear_extrude(ENGRAVE) graphics2D(); }

// ---------------- Dummy-Bauteile (nur Darstellung / Kollisionsprüfung) ----------------
module espDummy() {
    espPos() {
        color("#1a1a1a") cube([ESP_W, ESP_L, ESP_PCB]);
        color("silver") translate([ESP_W/2 - 4.5, ESP_L - 7, ESP_PCB]) cube([9, 7.5, 3.2]);
        color("#333") translate([ESP_W/2 - 3.5, 5, ESP_PCB]) cube([7, 7, 1]);
        color("silver") translate([ESP_W/2, ESP_CLAMP_Y, ESP_PCB]) { cylinder(d = 9, h = 0.8); cylinder(d = 5.5, h = 0.8 + 2.4); }
    }
}

BTN_RING = ["#3fa9ff", "#3fa9ff", "#3fa9ff"];
module btnDummy() {
    lidFrame() for (i = [0 : len(BTN_NAMES) - 1]) translate([btnX(i), BTN_Y, 0]) {
        color("silver") translate([0, 0, -BTN_BODY_L]) cylinder(d = BTN_BODY_D, h = BTN_BODY_L);
        color("silver") translate([0, 0, -4]) cylinder(d = BTN_NUT_D - 1, h = 2, $fn = 6);
        color("silver") translate([0, 0, LID_T]) cylinder(d = BTN_BEZEL_D, h = 1.6);
        color("#d9d9d9") translate([0, 0, LID_T + 1.6]) cylinder(d = 9, h = 1.2);
        color(BTN_RING[i]) translate([0, 0, LID_T + 1.6]) difference() {
            cylinder(d = 11, h = 1.0); translate([0, 0, -0.1]) cylinder(d = 9.6, h = 1.2);
        }
    }
}

module profileDummy() {
    plateFrame() color("#9aa3ab") difference() {
        translate([-PROFILE/2, PLATE_T, -PLATE_H - 80]) cube([PROFILE, PROFILE, PLATE_H + 200]);
        translate([-SLOT_W/2, PLATE_T - 0.01, -PLATE_H - 81]) cube([SLOT_W, MOUNT_RIB_H + 2, PLATE_H + 202]);
    }
}
module mountBoltDummy() {
    color("#555") {
        for (z = MOUNT_BOLT_Z) plateFrame() translate([0, 0, z]) {
            translate([0, -6, 0]) rotate([-90, 0, 0]) cylinder(d = MOUNT_HEAD_D, h = 6);
            rotate([-90, 0, 0]) cylinder(d = 7.8, h = PLATE_T + MOUNT_RIB_H + 1.5);
        }
        for (p = FLOOR_SCREWS) translate([p[0], p[1], FLOOR]) cylinder(d = 7, h = 4);
    }
}
module usbPlugDummy() { translate([W/2, ESP_Y, USB_Z]) color("#222") translate([0, -6, -3.25]) cube([35, 12, 6.5]); }

module comp(name) {
    if (name == "body") bodyFull();
    else if (name == "lid") lid();
    else if (name == "inlay") lidInlay();
    else if (name == "esp") espDummy();
    else if (name == "btn") btnDummy();
    else if (name == "profile") { if (mount_on) profileDummy(); }
    else if (name == "bracket") { if (mount_on) mountBracket(); }
    else if (name == "mountbolts") { if (mount_on) mountBoltDummy(); }
    else if (name == "usbplug") usbPlugDummy();
}
check_a = "body";
check_b = "lid";

BODY_COL    = "#e8e8ea";
LID_COL     = "#2b2e33";   // Deckplatte dunkel
INLAY       = "#f2f2f2";   // Schrift/Icons hell

module assembly(explode = 0) {
    color(BODY_COL) bodyFull();
    color("#8a8f96") domePositions() translate([0, 0, domePocketTop($ly) - MAG_H + 0.1]) cylinder(d = 8, h = 2);
    if (mount_on) { color("#ff6a13") mountBracket(); profileDummy(); }
    espDummy();
    translate([0, 0, explode]) {
        color(LID_COL) lid();
        color("#8a8f96") lidFrame() bossPositions() translate([0, 0, LID_T - MAG_SKIN - MAG_H + 0.1]) cylinder(d = 8, h = 2);
        color(INLAY) lidInlay();
        btnDummy();
    }
}

// ---------------- Druckorientierung ----------------
module lidFlat() {   // Sichtseite aufs Bett
    translate([0, 0, LID_T]) rotate([180, 0, 0]) rotate([-ANGLE, 0, 0]) translate([0, 0, -H_FRONT]) children();
}

// Passtest: Deckplatten-Streifen mit dem linken Taster, Icon und Text (Gravurtiefe/Lesbarkeit)
module fittest(inlay = false) {
    lidFlat() intersection() {
        if (inlay) lidInlay(); else lid();
        lidFrame() translate([btnX(0) - 15, BTN_Y - 11, -10]) cube([30, ICON_Y - BTN_Y + 20, 20]);
    }
}

if (part == "body" || part == "body_mount") bodyFull();
else if (part == "lid") lidFlat() lid();
else if (part == "lid_inlay") lidFlat() lidInlay();
else if (part == "fittest") fittest();
else if (part == "fittest_inlay") fittest(true);
else if (part == "check") intersection() { comp(check_a); comp(check_b); }
else if (part == "exploded") assembly(30);
else if (part == "assembly_mount") assembly(0);
else if (part == "installed") rotate([MOUNT_TILT, 0, 0]) assembly(0);
else if (part == "mount_bracket") rotate([180, 0, 0]) mountBracket();
else if (part == "graphics") graphics2D();
else if (part == "section") intersection() { assembly(0); translate([W/2 - BOSS_INSET, -10, -10]) cube([30, 100, 100]); }
else assembly(0);
