// Vorschau der Bambu-Druckplatte (liest die erzeugte 3MF zurück)
color("#3a3d40") translate([0, 0, -0.6]) cube([256, 256, 0.6]);
color("#e2591a") import("stl/fan_control_plate.3mf");
