// Headwind Zigbee Remote – Tischgehäuse (Pultform), PETG
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Teile:  part = "body" | "lid" | "knob" | "fittest" | "assembly" | "exploded"
//   fittest: Passtest (~20 min) – Deckplatten-Ausschnitte, ESP-Wiege mit USB-C, D-Wellen-Ring
// Export: openscad -D 'part="body"' -o stl/body.stl headwind_remote.scad
//
// Druck (PETG): 0,2 mm Layer, 4 Perimeter, 25 % Gyroid, keine Stützen.
//   body: Boden aufs Bett.  lid: Sichtseite aufs Bett (glatte Front).  knob: Mulde oben.
//
// ALLE Modulmaße sind Richtwerte – vor dem Druck an den echten Teilen nachmessen!

part = "assembly";
$fn = 64;

// ---------------- Gehäuse ----------------
W        = 78;     // Breite (x) – Platz für Zusatztaster links/rechts vom Knopf
D        = 88;     // Tiefe (y, Front = 0)
H_FRONT  = 27;     // Höhe Vorderkante
ANGLE    = 15;     // Neigung der Deckplatte
WALL     = 2.4;
FLOOR    = 2.4;
R_CORNER = 6;
LID_T    = 2.4;    // Deckplattenstärke (M7-Gewinde des KY-040 reicht für ≤ 3 mm)
LIP_H    = 2.0;    // Zentrierrand unter der Deckplatte
FIT      = 0.3;    // Spiel Deckplatte/Body

// ---------------- Schrauben ----------------
BOSS_D     = 7;
SCREW_PILOT= 2.5;  // M3 selbstschneidend in PETG
SCREW_CLR  = 3.4;
SCREW_HEAD = 6.4;  // Senkkopf M3
BOSS_INSET = 5.2;  // Bossmitte ab Außenkante
BOSS_TOP_L = 14;   // Länge des schrägen Kopfstücks (Schraubtiefe)

// ---------------- ESP32-C6 SuperMini ----------------
ESP_W   = 18.0;
ESP_L   = 22.6;
ESP_PCB = 1.0;
ESP_STANDOFF = 2.0;
USB_W   = 12.5;    // Ausschnitt für Stecker-Overmold
USB_H   = 7.0;
USB_ZC  = 1.6;     // Buchsenmitte über PCB-Oberseite

// ---------------- OLED 1,5" SH1107 (I2C, 4 Pin) ----------------
// Gemessen 2026-11-29: Platine 34,2 × 47,3, Glas 37,2 × 34,4, Löcher außen 27,6 × 40,8
OLED_PCB    = [34.2, 47.3];  // x, y (y entlang Neigung, Pins hinten)
OLED_PCB_T  = 1.6;           // geschätzt
OLED_GLASS  = [37.2, 34.4, 1.6];  // quer, steht seitlich über die Platine; Dicke geschätzt
OLED_GLASS_Y= (OLED_PCB[1] - OLED_GLASS[1]) / 2;  // mittig zwischen den Lochreihen (zu bestätigen)
OLED_ACTIVE = [27.0, 27.0];  // 1,5" 128×128 ≈ 26,9 mm, mittig im Glas angenommen
OLED_PCB_HOLE_D   = 2.6;               // Loch-Ø auf der Platine (zu bestätigen)
OLED_HOLE_OUTER   = [27.6, 40.8];      // Lochabstand außen gemessen
OLED_HOLE_SPACING = OLED_HOLE_OUTER - [OLED_PCB_HOLE_D, OLED_PCB_HOLE_D];
OLED_HOLE_INSET   = (OLED_PCB - OLED_HOLE_SPACING) / 2;
OLED_HOLES  = [for (ix = [0, 1], iy = [0, 1])
               [OLED_HOLE_INSET[0] + ix * OLED_HOLE_SPACING[0], OLED_HOLE_INSET[1] + iy * OLED_HOLE_SPACING[1]]];
OLED_HOLE_D = 1.8;           // Pilot im Abstandshalter (M2 selbstschneidend)
OLED_STANDOFF_D = 3.6;
// Abstandshalter dürfen nicht unter dem Glas liegen
assert(OLED_HOLES[0][1] + OLED_STANDOFF_D/2 <= OLED_GLASS_Y + 0.05,
       "OLED-Abstandshalter kollidieren mit dem Glas – OLED_STANDOFF_D oder Glaslage prüfen");
OLED_POCKET = 0.8;           // Glas sitzt so tief in einer Tasche der Deckplatte
OLED_STANDOFF = OLED_GLASS[2] - OLED_POCKET;

// ---------------- KY-040 ----------------
ENC_HOLE   = 7.4;    // M7-Gewinde
ENC_PCB    = [19.0, 32.0, 1.6];
ENC_BODY   = [12.0, 12.0, 6.5];
ENC_SHAFT_D= 6.0;
ENC_SHAFT_FLAT = 4.5;
ENC_SHAFT_L= 15.0;   // ab Gewindeschulter

// ---------------- Layout auf der Deckplatte (lokale Koordinaten) ----------------
L_LID   = D / cos(ANGLE);
ENC_Y   = 17;   // weit vorne, damit der Knopf das Display nicht verdeckt
DISP_Y  = L_LID - WALL - 2 - OLED_PCB[1];   // vordere PCB-Kante
LED_POS = [27, L_LID - 14];                  // kleines Lichtfenster für die RGB-LED (hinten rechts)
LED_D   = 3.0;

// ---------------- Zusatztaster (12 mm, z. B. Metall mit LED-Ring) ----------------
BTN_X      = 25;     // Abstand Mitte Knopf -> Mitte Taster
BTN_Y      = ENC_Y;
BTN_HOLE   = 12.2;
BTN_NUT_D  = 16;     // Mutter unter der Deckplatte (Freiraum)
BTN_BODY_D = 12;
BTN_BODY_L = 25;     // Einbautiefe inkl. Lötfahnen unter der Deckplatte
BTN_BEZEL_D= 14;
// Prüfen, ob der Taster unter der Deckplatte Platz hat (senkrecht gemessen)
_btn_room = H_FRONT + BTN_Y * sin(ANGLE) - FLOOR - LID_T;
echo(str("Zusatztaster: Bauraum ", _btn_room, " mm, benötigt ", BTN_BODY_L, " mm"));
assert(_btn_room > BTN_BODY_L + 1, "Zusatztaster passen nicht unter die Deckplatte – H_FRONT erhöhen");
assert(BTN_X + BTN_NUT_D/2 < W/2 - WALL - FIT - 1.6, "Taster-Mutter kollidiert mit dem Zentrierrand – W erhöhen");

// ---------------- Optional: Mount für 40×40-Alu-Profil (Unterseite) ----------------
// Die Remote sitzt OBEN auf einem waagerechten Profil (läuft links-rechts, Nut oben).
// Separater Keil-Adapter zwischen Gehäuseboden und Profil, 2× M6 von innen durch Boden + Adapter
// in Nutensteine. Rückwand mit USB-C bleibt frei.
// part="body_mount" (Gehäuse mit Schraubauflagen), "mount_adapter", "assembly_mount", "installed".
MOUNT        = false;
MOUNT_TILT   = 10;     // Neigung des Keils (°). Positiv = Rückseite höher -> Display steiler zum Fahrer
PROFILE      = 40;     // Profilquerschnitt
SLOT_W       = 8;      // Nutbreite (Nut 8)
MOUNT_RIB_H  = 2.0;    // Führungsrippe in der Nut
MOUNT_W      = 60;     // Adapterlänge entlang des Profils (x)
MOUNT_DEPTH  = 50;     // Adaptertiefe quer zum Profil (y), Profil 40 + Rand
MOUNT_Y      = 44;     // Lage der Profilmitte unter dem Gehäuse (y, Front = 0)
MOUNT_T_MIN  = 4;      // Adapterdicke an der dünnen Kante
MOUNT_BOLT_D = 6.6;    // M6 Durchgang
MOUNT_BOLT_SPACING = 30;  // Abstand der zwei Schrauben entlang der Nut
MOUNT_HEAD_D = 10.5;   // Zylinderkopf M6
MOUNT_SEAT_L = 3;      // Auflage innen für den Schraubenkopf (senkrecht zur Schraube)

// ---------------- Knopf ----------------
KNOB_D = 30;
KNOB_H = 13;
KNOB_HOLE = KNOB_H - 4;   // D-Loch-Tiefe (Welle sitzt auf, Mulde bleibt geschlossen)

// =====================================================================
function topZ(y) = H_FRONT + y * tan(ANGLE);
H_BACK = topZ(D);

mount_on = MOUNT || part == "body_mount" || part == "mount_adapter" || part == "assembly_mount" || part == "installed";
// Keilfläche: dünn vorne, dick hinten (bei positivem MOUNT_TILT). Dicke an der Profilmitte:
M_TC   = MOUNT_T_MIN + (MOUNT_DEPTH / 2) * tan(abs(MOUNT_TILT));
M_FACE = MOUNT_DEPTH / cos(MOUNT_TILT);
// Lokales System auf der Profilfläche: x entlang Profil, z = Normale nach außen (unten)
module mountFrame() {
    a = MOUNT_TILT;
    multmatrix([[1, 0, 0, 0],
                [0, -cos(a), -sin(a), MOUNT_Y],
                [0,  sin(a), -cos(a), -M_TC],
                [0, 0, 0, 1]]) children();
}
module mountBoltPos() { for (sx = [-1, 1]) mountFrame() translate([sx * MOUNT_BOLT_SPACING / 2, 0, 0]) children(); }
// Abstand Profilfläche -> Oberseite Gehäuseboden entlang der Schraubachse
function mountFloorDist() = (M_TC + FLOOR) / cos(MOUNT_TILT);

module mountAdapter() {   // in Einbaulage: Oberseite = Gehäuseboden (z = 0)
    difference() {
        union() {
            hull() {
                translate([-MOUNT_W/2, MOUNT_Y - MOUNT_DEPTH/2, -0.01]) cube([MOUNT_W, MOUNT_DEPTH, 0.01]);
                mountFrame() translate([-MOUNT_W/2, -M_FACE/2, -0.01]) cube([MOUNT_W, M_FACE, 0.01]);
            }
            // Führungsrippe für die Profilnut
            mountFrame() translate([-MOUNT_W/2, -(SLOT_W - 0.5)/2, -0.01]) cube([MOUNT_W, SLOT_W - 0.5, MOUNT_RIB_H + 0.01]);
        }
        mountHoles();
    }
}
module mountSeats() {     // Auflagen im Gehäuse, Oberseite senkrecht zur Schraube
    t = mountFloorDist();
    // Eintauchtiefe in den Boden so, dass die gekippte Auflage unten nicht aus dem Boden ragt
    dip = FLOOR - (MOUNT_HEAD_D + 3) / 2 * tan(abs(MOUNT_TILT)) - 0.3;
    assert(dip > 0.3, "Schraubauflage: Boden zu dünn für diese Neigung – FLOOR erhöhen oder MOUNT_TILT verringern");
    mountBoltPos() translate([0, 0, -(t - dip)]) rotate([180, 0, 0]) cylinder(d = MOUNT_HEAD_D + 3, h = MOUNT_SEAT_L + dip);
}
module mountHoles() {
    mountBoltPos() translate([0, 0, MOUNT_RIB_H + 1]) rotate([180, 0, 0]) cylinder(d = MOUNT_BOLT_D, h = 80);
}
module bodyFull() {
    if (mount_on) difference() { union() { body(); mountSeats(); } mountHoles(); }
    else body();
}

module lidFrame() { translate([0, 0, H_FRONT]) rotate([ANGLE, 0, 0]) children(); }

module footprint(inset = 0) {
    translate([-W/2 + inset, inset])
        offset(r = max(R_CORNER - inset, 0.5)) offset(delta = -max(R_CORNER - inset, 0.5))
            square([W - 2*inset, D - 2*inset]);
}

module belowTop(extra = 0) {   // Halbraum unter der Deckplattenebene
    lidFrame() translate([-500, -500, -1000 + extra]) cube([1000, 1000, 1000]);
}

module bossPositions() {
    for (sx = [-1, 1], ly = [BOSS_INSET, L_LID - BOSS_INSET])
        translate([sx * (W/2 - BOSS_INSET), ly, 0]) children();
}

module espPos() {   // ESP-Platine hinten mittig, USB-C zur Rückwand
    translate([-ESP_W/2, D - WALL - ESP_L, FLOOR + ESP_STANDOFF]) children();
}

// ---------------- Body ----------------
module body() {
    difference() {
        union() {
            // Wand und Schraubdome erst vereinen, dann EINMAL an der Deckplattenebene schneiden –
            // zwei getrennte Schnitte erzeugen sonst nicht-mannigfaltige Kanten an der Oberkante.
            intersection() {
                union() {
                    difference() {
                        linear_extrude(H_BACK + 10) footprint();
                        translate([0, 0, FLOOR]) linear_extrude(H_BACK + 20) footprint(WALL);   // Innenraum
                    }
                    // Schraubdome: Kopfstück senkrecht zur Deckplatte, darunter senkrechte Säule bis zum Boden
                    // (Hull -> keine Überhänge)
                    intersection() {
                        for (sx = [-1, 1], ly = [BOSS_INSET, L_LID - BOSS_INSET]) hull() {
                            lidFrame() translate([sx * (W/2 - BOSS_INSET), ly, -BOSS_TOP_L]) cylinder(d = BOSS_D, h = BOSS_TOP_L + 1);
                            translate([sx * (W/2 - BOSS_INSET), ly * cos(ANGLE) + BOSS_TOP_L * sin(ANGLE), 0])
                                cylinder(d = BOSS_D, h = H_FRONT + ly * sin(ANGLE) - BOSS_TOP_L * cos(ANGLE));
                        }
                        linear_extrude(H_BACK + 10) footprint(0.1);
                    }
                }
                belowTop();
            }
            // ESP-Wiege: Auflageleisten + Seitenführung mit Schnapp-Nase
            espCradle();
        }
        // Pilotbohrungen
        lidFrame() bossPositions() translate([0, 0, -12]) cylinder(d = SCREW_PILOT, h = 13);
        // USB-C
        translate([0, D - WALL/2, FLOOR + ESP_STANDOFF + ESP_PCB + USB_ZC])
            rotate([90, 0, 0]) roundedRect([USB_W, USB_H], 2, WALL + 2, center = true);
        // Gummifüße Ø10 × 0,8
        for (sx = [-1, 1], y = [10, D - 10])
            translate([sx * (W/2 - 10), y, -0.01]) cylinder(d = 10.4, h = 0.8);
    }
}

module espCradle() {
    rail = 2.0;
    espPos() {
        // Auflage unter den Längskanten
        for (x = [0, ESP_W - 1.5]) translate([x, 0, -ESP_STANDOFF]) cube([1.5, ESP_L, ESP_STANDOFF]);
        // Seitenführung
        for (x = [-rail - 0.2, ESP_W + 0.2])
            translate([x, 0, -ESP_STANDOFF]) cube([rail, ESP_L, ESP_STANDOFF + ESP_PCB + 1.2]);
        // Schnapp-Nasen über der PCB
        for (x = [-0.6, ESP_W - 0.4]) translate([x, ESP_L/2 - 3, ESP_PCB + 0.15]) cube([1.0, 6, 1.0]);
        // vorderer Anschlag
        translate([-rail - 0.2, -2, -ESP_STANDOFF]) cube([ESP_W + 2*rail + 0.4, 2, ESP_STANDOFF + 1]);
    }
}

module roundedRect(size, r, h, center = false) {
    translate(center ? [0, 0, -h/2] : [0, 0, 0])
        linear_extrude(h) offset(r = r) offset(delta = -r) square(size, center = true);
}

// ---------------- Deckplatte ----------------
module lid() {
    difference() {
        union() {
            // Platte, auf Body-Grundriss beschnitten
            intersection() {
                lidFrame() translate([-W/2 - 5, -5, 0]) cube([W + 10, L_LID + 10, LID_T]);
                linear_extrude(H_BACK + 20) footprint();
            }
            // Zentrierrand
            difference() {
                intersection() {
                    lidFrame() translate([-W/2, 0, -LIP_H]) cube([W, L_LID, LIP_H + 0.01]);   // 0,01 mm in die Platte -> sauberer Übergang
                    difference() {
                        linear_extrude(H_BACK + 20) footprint(WALL + FIT);
                        linear_extrude(H_BACK + 20) footprint(WALL + FIT + 1.6);
                    }
                }
                lidFrame() bossPositions() translate([0, 0, -LIP_H - 1]) cylinder(d = BOSS_D + 1.0, h = LIP_H + 1);
            }
            // OLED-Abstandshalter (Glas liegt an der Platte an)
            lidFrame() oledPos() for (h = OLED_HOLES)
                translate([h[0], h[1], -OLED_STANDOFF]) cylinder(d = OLED_STANDOFF_D, h = OLED_STANDOFF + 0.01);
        }
        lidFrame() {
            // Displayfenster mit 45°-Fase nach außen
            oledPos() translate([OLED_PCB[0]/2, OLED_GLASS_Y + OLED_GLASS[1]/2, 0]) {
                translate([0, 0, -0.01]) roundedRect(OLED_ACTIVE + [1, 1], 1, LID_T + 0.02);
                translate([0, 0, LID_T - 1.2]) hull() {
                    roundedRect(OLED_ACTIVE + [1, 1], 1, 0.01);
                    translate([0, 0, 1.21]) roundedRect(OLED_ACTIVE + [3.4, 3.4], 1, 0.01);
                }
                // Tasche für das Glas
                translate([0, 0, -0.01]) roundedRect([OLED_GLASS[0] + 0.6, OLED_GLASS[1] + 0.6], 0.5, OLED_POCKET + 0.01);
            }
            oledPos() for (h = OLED_HOLES) translate([h[0], h[1], -OLED_GLASS[2] - 0.1]) cylinder(d = OLED_HOLE_D, h = OLED_STANDOFF + 0.1 + LID_T - 0.8);
            // Encoder
            translate([0, ENC_Y, -5]) cylinder(d = ENC_HOLE, h = 10);
            // LED-Lichtfenster
            translate([LED_POS[0], LED_POS[1], -5]) cylinder(d = LED_D, h = 10);
            // Zusatztaster
            for (sx = [-1, 1]) translate([sx * BTN_X, BTN_Y, -5]) cylinder(d = BTN_HOLE, h = 10);
            // Schrauben mit Senkung
            bossPositions() {
                translate([0, 0, -5]) cylinder(d = SCREW_CLR, h = 10);
                translate([0, 0, LID_T - 1.7]) cylinder(d1 = SCREW_CLR, d2 = SCREW_HEAD, h = 1.71);
            }
        }
    }
}

module oledPos() { translate([-OLED_PCB[0]/2, DISP_Y, 0]) children(); }

// ---------------- Knopf ----------------
module knob() {
    grip_n = 30;
    difference() {
        union() {
            // Rändelung
            intersection() {
                cylinder(d = KNOB_D, h = KNOB_H);
                union() {
                    cylinder(d = KNOB_D - 1.6, h = KNOB_H);
                    for (i = [0 : grip_n - 1]) rotate([0, 0, i * 360 / grip_n])
                        translate([KNOB_D/2 - 0.8, 0, 0]) cylinder(d = 1.6, h = KNOB_H, $fn = 12);
                }
            }
        }
        // Fase oben
        translate([0, 0, KNOB_H - 1.2]) difference() {
            cylinder(d = KNOB_D + 2, h = 2);
            cylinder(d1 = KNOB_D, d2 = KNOB_D - 2.4, h = 1.2);
        }
        // Mulde
        translate([0, 0, KNOB_H + 14.2]) sphere(r = 16, $fn = 96);   // ~1,8 mm tiefe Mulde
        // Markierung
        translate([0, KNOB_D/2 - 4.5, KNOB_H - 2.5]) cylinder(d = 2, h = 5);
        // D-Welle, von unten
        translate([0, 0, -0.01]) intersection() {
            cylinder(d = ENC_SHAFT_D + 0.25, h = KNOB_HOLE);
            translate([-5, -(ENC_SHAFT_D + 0.25)/2, 0]) cube([10, ENC_SHAFT_FLAT + 0.15 + 0.125, KNOB_HOLE]);
        }
        // Freiraum für Mutter/Gewinde
        translate([0, 0, -0.01]) cylinder(d = 13, h = 2.5);
    }
}

// ---------------- Dummy-Bauteile (nur Darstellung) ----------------
module espDummy() {
    espPos() {
        color("#1a1a1a") cube([ESP_W, ESP_L, ESP_PCB]);
        color("silver") translate([ESP_W/2 - 4.5, ESP_L - 7, ESP_PCB]) cube([9, 7.5, 3.2]);
        color("#333") translate([ESP_W/2 - 3.5, 5, ESP_PCB]) cube([7, 7, 1]);
        color("white") translate([3, 3, ESP_PCB]) cube([1.6, 1.6, 0.8]);
    }
}

module oledDummy() {
    lidFrame() oledPos() translate([0, 0, OLED_POCKET - OLED_GLASS[2]]) {
        color("#0b3d2e") translate([0, 0, -OLED_PCB_T]) cube([OLED_PCB[0], OLED_PCB[1], OLED_PCB_T]);
        color("#111") translate([(OLED_PCB[0] - OLED_GLASS[0])/2, OLED_GLASS_Y, 0]) cube(OLED_GLASS);
        // Bildschirminhalt wie in src/ui.cpp (Hauptansicht), 128×128 px auf die Pixelfläche skaliert
        color("white") translate([OLED_PCB[0]/2, OLED_GLASS_Y + OLED_GLASS[1]/2, OLED_GLASS[2]])
            linear_extrude(0.05) oledScreen2D();
    }
}

// ---- Bildschirm (2D, Pixelkoordinaten wie U8g2: x nach rechts, y nach unten) ----
UI_FONT   = "Liberation Sans:style=Bold";
UI_FONT_N = "Liberation Sans";
function PXK() = OLED_ACTIVE[0] / 128;
function P(x, y) = [-OLED_ACTIVE[0]/2 + x * PXK(), OLED_ACTIVE[1]/2 - y * PXK()];  // oben = hinten
module pxText(t, x, y, h, align = "left", font = UI_FONT_N) {
    translate(P(x, y)) text(t, size = h * PXK(), font = font, halign = align, valign = "baseline");
}
module pxBox(x, y, w, h) { translate(P(x, y + h)) square([w * PXK(), h * PXK()]); }
module pxFrame(x, y, w, h, t = 1) { difference() { pxBox(x, y, w, h); pxBox(x + t, y + t, w - 2*t, h - 2*t); } }
module oledScreen2D() {
    pxText("verbunden", 0, 10, 7.5);
    difference() { pxBox(112, 0, 16, 12); pxText("ZB", 114, 9.5, 7.5, font = UI_FONT); }
    pxBox(0, 13, 128, 1);
    pxText("42", 56, 68, 40, "center", UI_FONT);
    pxText("%", 88, 68, 11, font = UI_FONT);
    pxText("Ist 42%", 0, 88, 7.5);
    pxText("MANUELL", 128, 88, 7.5, "right");
    pxFrame(0, 96, 128, 12);
    pxBox(2, 98, 52, 8);
    difference() { pxBox(0, 112, 62, 16); pxText("SITZ AN", 31, 123.5, 7.5, "center", UI_FONT); }
    pxFrame(66, 112, 62, 16);
    pxText("BEINE AUS", 97, 123.5, 7.5, "center", UI_FONT);
}

module encDummy() {
    lidFrame() translate([0, ENC_Y, 0]) {
        color("#2a5db0") translate([-ENC_PCB[0]/2, -10, -ENC_BODY[2] - ENC_PCB[2]]) cube(ENC_PCB);
        color("silver") translate([-ENC_BODY[0]/2, -ENC_BODY[1]/2, -ENC_BODY[2]]) cube(ENC_BODY);
        color("silver") cylinder(d = 7, h = LID_T + 2);
        color("silver") translate([0, 0, LID_T]) cylinder(d = 11, h = 2, $fn = 6);  // Mutter
    }
}

module knobPlaced(dz = 0) {
    lidFrame() translate([0, ENC_Y, ENC_SHAFT_L - KNOB_HOLE + dz]) color("#333") knob();
}

module auxBtnDummy() {
    lidFrame() for (sx = [-1, 1]) translate([sx * BTN_X, BTN_Y, 0]) {
        color("silver") translate([0, 0, -BTN_BODY_L]) cylinder(d = BTN_BODY_D, h = BTN_BODY_L);
        color("silver") translate([0, 0, -4]) cylinder(d = BTN_NUT_D - 1, h = 2, $fn = 6);
        color("silver") translate([0, 0, LID_T]) cylinder(d = BTN_BEZEL_D, h = 1.6);
        color("#d9d9d9") translate([0, 0, LID_T + 1.6]) cylinder(d = 9, h = 1.2);
        color(sx < 0 ? "#3fa9ff" : "#7a7f86") translate([0, 0, LID_T + 1.6]) difference() {
            cylinder(d = 11, h = 1.0); translate([0, 0, -0.1]) cylinder(d = 9.6, h = 1.2);
        }
    }
}

// Sperrvolumen für Stiftleisten + Dupont-Stecker (gerade Leiste, Stecker senkrecht zur Platine)
DUPONT_L = 14;   // Steckergehäuse
PIN_L    = 6;    // Stift über Kunststoff
// OLED-Anschluss: "angled" = gewinkelte Stiftleiste, Dupont liegt flach unter der Platine Richtung Knopf
//                 "solder" = Kabel direkt angelötet
//                 "straight" = gerade Leiste + Dupont (passt NICHT: stößt in die Rückwand)
OLED_CONN = "angled";
module oledConnDummy() {
    lidFrame() oledPos() translate([OLED_PCB[0]/2 - 5.5, OLED_PCB[1] - 3.5, OLED_POCKET - OLED_GLASS[2] - OLED_PCB_T]) color("#222") {
        if (OLED_CONN == "straight")
            translate([0, 0, -(2.5 + PIN_L + DUPONT_L)]) cube([11, 2.6, 2.5 + PIN_L + DUPONT_L]);
        else if (OLED_CONN == "angled")   // Winkel unter der Platine, Stecker zeigt nach vorne
            translate([0, 2.6 - (2.5 + PIN_L + DUPONT_L), -2.6]) cube([11, 2.5 + PIN_L + DUPONT_L, 2.6]);
        else                              // angelötete Kabel, kurz abgewinkelt
            translate([0, -6, -3]) cube([11, 8.6, 3]);
    }
}
module encConnDummy() {    // 5-polige Winkelleiste am PCB-Ende, parallel zur Platine
    lidFrame() translate([0, ENC_Y, 0])
        color("#222") translate([-6.5, -10 + ENC_PCB[1], -ENC_BODY[2] - ENC_PCB[2] - 2.6]) cube([13, 2.5 + PIN_L + DUPONT_L, 2.6]);
}

module profileDummy() {   // 40×40-Profil, waagerecht entlang x, Nut oben zur Remote
    mountFrame() color("#9aa3ab") difference() {
        translate([-150/2, -PROFILE/2, 0]) cube([150, PROFILE, PROFILE]);
        translate([-150/2 - 1, -SLOT_W/2, -0.01]) cube([152, SLOT_W, MOUNT_RIB_H + 2]);   // Nut
    }
}
module mountBoltDummy() {
    t = mountFloorDist();
    mountBoltPos() color("#555") {
        translate([0, 0, -(t + MOUNT_SEAT_L)]) rotate([180, 0, 0]) cylinder(d = MOUNT_HEAD_D, h = 6);   // Kopf
        // Schaft bis in die Nutöffnung (dahinter sitzt der Nutenstein im hohlen Nutkanal)
        translate([0, 0, MOUNT_RIB_H + 1.5]) rotate([180, 0, 0]) cylinder(d = 5.8, h = t + MOUNT_SEAT_L + MOUNT_RIB_H + 1.5);
    }
}
module usbPlugDummy() {    // USB-C-Stecker mit Knickschutz, gerade nach hinten
    translate([0, D, FLOOR + ESP_STANDOFF + ESP_PCB + USB_ZC]) color("#222")
        translate([-6, 0, -3.25]) cube([12, 35, 6.5]);
}

// Einzelteile für die Kollisionsprüfung (check.py)
module comp(name) {
    if (name == "body") bodyFull();
    else if (name == "lid") lid();
    else if (name == "esp") espDummy();
    else if (name == "oled") oledDummy();
    else if (name == "oledconn") oledConnDummy();
    else if (name == "enc") encDummy();
    else if (name == "encconn") encConnDummy();
    else if (name == "btn") auxBtnDummy();
    else if (name == "knob") knobPlaced();
    else if (name == "profile") { if (mount_on) profileDummy(); }
    else if (name == "adapter") { if (mount_on) mountAdapter(); }
    else if (name == "mountbolts") { if (mount_on) mountBoltDummy(); }
    else if (name == "usbplug") usbPlugDummy();
}
check_a = "body";
check_b = "lid";

PETG = "#e8e8ea";
PETG_ACCENT = "#ff6a13";

module assembly(explode = 0) {
    color(PETG) bodyFull();
    if (mount_on) { color(PETG_ACCENT) mountAdapter(); profileDummy(); }
    espDummy();
    translate([0, 0, explode]) {
        color(PETG_ACCENT) lid();
        oledDummy();
        encDummy();
        auxBtnDummy();
        oledConnDummy();
        encConnDummy();
        knobPlaced(explode * 0.6);
    }
}

// ---------------- Passtest ----------------
// Nur die kritischen Ausschnitte, aus denselben Modulen wie die echten Teile.
module lidFlat() {   // Deckplatte in Druckorientierung (Sichtseite aufs Bett)
    translate([0, 0, LID_T]) rotate([180, 0, 0]) rotate([-ANGLE, 0, 0]) translate([0, 0, -H_FRONT]) children();
}

module fitMask2D() {   // in Deckplatten-Koordinaten (x quer, y entlang der Neigung)
    m = 3;
    translate([0, ENC_Y]) circle(r = 13);                                    // Encoder
    for (sx = [-1, 1]) translate([sx * BTN_X, BTN_Y]) circle(r = BTN_BEZEL_D / 2 + 3);  // Taster
    dw = max(OLED_PCB[0], OLED_GLASS[0]);
    translate([-dw/2 - m, DISP_Y - m]) square([dw + 2*m, OLED_PCB[1] + 2*m]);  // Display
    translate([LED_POS[0], LED_POS[1]]) circle(r = 4);                       // LED-Fenster
    // Stege, damit alles ein Teil bleibt
    translate([-BTN_X, ENC_Y - 3]) square([2 * BTN_X, 6]);
    translate([-3, ENC_Y]) square([6, DISP_Y - ENC_Y + 1]);
    hull() { translate([LED_POS[0], LED_POS[1]]) circle(r = 2.5); translate([OLED_PCB[0]/2, LED_POS[1] - 6]) square([1, 12]); }
}

module fitLid() {
    lidFlat() intersection() {
        lid();
        lidFrame() translate([0, 0, -10]) linear_extrude(20) fitMask2D();
    }
}

module fitCradle() {   // Rückwand-Ausschnitt mit USB-C + ESP-Wiege, Boden aufs Bett
    h = FLOOR + ESP_STANDOFF + ESP_PCB + USB_ZC + USB_H / 2 + 4;
    translate([0, -(D - WALL - ESP_L - 5), 0]) intersection() {
        body();
        translate([-ESP_W/2 - 6, D - WALL - ESP_L - 5, -1]) cube([ESP_W + 12, ESP_L + WALL + 6, h + 1]);
    }
}

module fitShaft() {   // D-Wellen-Probe: gleiche Bohrung wie im Knopf
    difference() {
        cylinder(d = 14, h = KNOB_HOLE);
        translate([0, 0, -0.01]) intersection() {
            cylinder(d = ENC_SHAFT_D + 0.25, h = KNOB_HOLE + 1);
            translate([-5, -(ENC_SHAFT_D + 0.25)/2, 0]) cube([10, ENC_SHAFT_FLAT + 0.15 + 0.125, KNOB_HOLE + 1]);
        }
    }
}

module fittest() {
    fitLid();
    translate([W/2 + 20, -40, 0]) fitCradle();
    translate([W/2 + 20, 0, 0]) fitShaft();
}

if (part == "body" || part == "body_mount") bodyFull();
else if (part == "lid")   // Sichtseite aufs Bett
    translate([0, 0, LID_T]) rotate([180, 0, 0]) rotate([-ANGLE, 0, 0]) translate([0, 0, -H_FRONT]) lid();
else if (part == "fittest") fittest();
else if (part == "check") intersection() { comp(check_a); comp(check_b); }
else if (part == "knob") knob();   // Unterseite (D-Loch) aufs Bett, keine Stützen
else if (part == "exploded") assembly(35);
else if (part == "assembly_mount") assembly(0);
else if (part == "installed") rotate([MOUNT_TILT, 0, 0]) assembly(0);   // wie montiert: Profiloberseite waagerecht
else if (part == "mount_adapter") rotate([180, 0, 0]) mountAdapter();     // Gehäuseseite aufs Bett, Rippe oben
else assembly(0);
