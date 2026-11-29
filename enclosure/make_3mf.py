#!/usr/bin/env python3
"""Druckplatte als 3MF für Bambu Studio (und jeden anderen Slicer) aus den STLs bauen.

  ./make_3mf.py            -> stl/fan_control_plate.3mf

Alle Teile liegen bereits in Druckorientierung (z = 0) und werden nebeneinander auf eine
256 × 256-Platte (X1/P1/A1) gelegt. Nur Standard-3MF, keine Slicer-Profile: Material (PETG)
und Profil wählst du in Bambu Studio.
"""
import os, re, sys, zipfile

BED = 256.0
MARGIN, GAP = 12.0, 10.0

# (STL-Namen, Objektname im Slicer) – Reihen von links nach rechts, oben nach unten.
# Mehrere STLs = ein Objekt mit mehreren Teilen (z. B. Deckplatte + Einleger für die 2. Farbe).
LAYOUT = [
    [(["lid", "lid_inlay"], "Deckplatte + Schrift (Teil 2 = 2. Farbe)"), (["body_mount"], "Gehäuse (mit M4-Löchern für Profil-Konsole)")],
    [(["fittest", "fittest_inlay"], "Passtest Gravur (optional)"), (["mount_bracket"], "Profil-Konsole (optional)")],
]


def read_stl(path):
    txt = open(path).read()
    pts = [tuple(float(v) for v in m.groups())
           for m in re.finditer(r"vertex\s+(\S+)\s+(\S+)\s+(\S+)", txt)]
    if not pts or len(pts) % 3:
        sys.exit(f"{path}: keine gültige ASCII-STL")
    index, verts, tris = {}, [], []
    for i in range(0, len(pts), 3):
        tri = []
        for p in pts[i:i + 3]:
            key = tuple(round(c, 5) for c in p)
            if key not in index:
                index[key] = len(verts)
                verts.append(key)
            tri.append(index[key])
        if len(set(tri)) == 3:          # degenerierte Dreiecke weglassen
            tris.append(tri)
    return verts, tris


def check_manifold(name, tris):
    """Jede gerichtete Kante genau einmal, Gegenkante vorhanden -> geschlossen und mannigfaltig."""
    from collections import Counter
    e = Counter()
    for a, b, c in tris:
        for x in ((a, b), (b, c), (c, a)):
            e[x] += 1
    dup = sum(1 for v in e.values() if v > 1)
    open_ = sum(1 for (a, b) in e if (b, a) not in e)
    if dup or open_:
        sys.exit(f"{name}: nicht mannigfaltig ({dup} doppelte, {open_} offene Kanten) – SCAD reparieren")


def bbox(verts):
    xs, ys, zs = zip(*verts)
    return (min(xs), min(ys), min(zs)), (max(xs), max(ys), max(zs))


def esc(s):
    return s.replace("&", "&amp;").replace('"', "&quot;").replace("<", "&lt;")


def main():
    os.chdir(os.path.dirname(os.path.abspath(__file__)))
    objects, items, placed = [], [], []
    y = MARGIN
    oid = 0
    for row in LAYOUT:
        x, row_depth = MARGIN, 0.0
        for stls, name in row:
            meshes = []
            for stl in stls:
                verts, tris = read_stl(f"stl/{stl}.stl")
                check_manifold(f"{name} / {stl}", tris)
                meshes.append((stl, verts, tris))
            (x0, y0, z0), (x1, y1, z1) = bbox([v for _, vs, _ in meshes for v in vs])
            tx, ty, tz = x - x0, y - y0, -z0
            ids = []
            for stl, verts, tris in meshes:
                oid += 1
                ids.append(oid)
                v = "".join(f'<vertex x="{a:.5f}" y="{b:.5f}" z="{c:.5f}"/>' for a, b, c in verts)
                t = "".join(f'<triangle v1="{a}" v2="{b}" v3="{c}"/>' for a, b, c in tris)
                part = name if len(meshes) == 1 else f"{name} – {stl}"
                objects.append(f'<object id="{oid}" type="model" name="{esc(part)}"><mesh><vertices>{v}</vertices>'
                               f'<triangles>{t}</triangles></mesh></object>')
            if len(ids) > 1:   # Baugruppe: ein Objekt, mehrere Teile (Slicer weist pro Teil ein Filament zu)
                oid += 1
                comps = "".join(f'<component objectid="{i}"/>' for i in ids)
                objects.append(f'<object id="{oid}" type="model" name="{esc(name)}"><components>{comps}</components></object>')
            items.append(f'<item objectid="{oid}" transform="1 0 0 0 1 0 0 0 1 {tx:.4f} {ty:.4f} {tz:.4f}"/>')
            placed.append((name, x, y, x + (x1 - x0), y + (y1 - y0), z1 - z0, sum(len(m[2]) for m in meshes)))
            x += (x1 - x0) + GAP
            row_depth = max(row_depth, y1 - y0)
        y += row_depth + GAP

    for name, ax, ay, bx, by, h, n in placed:
        if ax < 0 or ay < 0 or bx > BED or by > BED:
            sys.exit(f"{name} passt nicht auf die {BED:.0f}-mm-Platte ({ax:.0f}..{bx:.0f}, {ay:.0f}..{by:.0f})")

    model = ('<?xml version="1.0" encoding="UTF-8"?>\n'
             '<model unit="millimeter" xml:lang="de-DE" '
             'xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02">'
             '<metadata name="Title">Headwind Fan Control</metadata>'
             '<metadata name="Designer">headwind-zigbee-remote</metadata>'
             '<metadata name="License">GPL-3.0-or-later</metadata>'
             f'<resources>{"".join(objects)}</resources><build>{"".join(items)}</build></model>')
    content_types = ('<?xml version="1.0" encoding="UTF-8"?>\n'
                     '<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">'
                     '<Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>'
                     '<Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/>'
                     '</Types>')
    rels = ('<?xml version="1.0" encoding="UTF-8"?>\n'
            '<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">'
            '<Relationship Target="/3D/3dmodel.model" Id="rel0" '
            'Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/></Relationships>')

    out = "stl/fan_control_plate.3mf"
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr("[Content_Types].xml", content_types)
        z.writestr("_rels/.rels", rels)
        z.writestr("3D/3dmodel.model", model)

    print(f"{out}  ({os.path.getsize(out) / 1024:.0f} KB, Platte {BED:.0f} × {BED:.0f} mm)")
    for name, ax, ay, bx, by, h, n in placed:
        print(f"  {name:36s} x {ax:5.1f}..{bx:5.1f}  y {ay:5.1f}..{by:5.1f}  h {h:4.1f} mm  {n} Dreiecke")


if __name__ == "__main__":
    main()
