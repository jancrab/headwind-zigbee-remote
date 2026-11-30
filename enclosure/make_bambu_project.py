#!/usr/bin/env python3
"""Bambu-Studio-Projekte für Deckplatte (zweifarbig) und Gehäuse bauen, mit Druckpausen für die Magnete.

  ./make_bambu_project.py [--printer "Bambu Lab X2D 0.4 nozzle"] [--process "0.20mm Standard @BBL X2D"]
                          [--filament "Bambu PLA Basic @BBL X2D 0.4 nozzle"]
      -> stl/fan_control_lid_2color.3mf   Deckplatte: lid.stl + lid_inlay.stl als ein Objekt, Teil 2 = Filament 2
      -> stl/fan_control_body.3mf         Gehäuse (body_mount) + Profil-Konsole, einfarbig
      jeweils auch als *_griff.3mf mit Griffmulde vorne

Bambu Studio (CLI) baut das Projekt (eigenes Format, Drucker/Profil/Filamente). Danach setzt das Skript
Teil-Filamente, Farben, Filament-Zuordnung (beide auf die linke Düse) und die Pausen zum Einlegen der Magnete
(Höhen aus dem SCAD, echo "MAGNET_PAUSE") und lässt Bambu Studio jedes Projekt testweise slicen.
"""
import argparse, json, os, re, shutil, subprocess, sys, tempfile, zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
BAMBU = "/Applications/BambuStudio.app/Contents/MacOS/BambuStudio"
SYSDIR = os.path.expanduser("~/Library/Application Support/BambuStudio/system/BBL")

COLOR_BASE = "#2B2E33"   # Deckplatte / Gehäuse
COLOR_TEXT = "#FFFFFF"   # Schrift + Icons (weißes PLA)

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


def resolve(kind, name):
    """System-Preset inkl. inherits-Kette zu einem vollständigen Dict auflösen."""
    path = os.path.join(SYSDIR, kind, f"{name}.json")
    if not os.path.exists(path):
        sys.exit(f"Preset nicht gefunden: {path}")
    d = json.load(open(path))
    if d.get("inherits"):
        base = resolve(kind, d["inherits"])
        base.update(d)
        d = base
    d.pop("inherits", None)
    # X2D & Co.: G-Code-Vorlagen liegen in eigenen Dateien "<Name> template <key>.json"
    tdir = os.path.join(SYSDIR, kind)
    for f in sorted(os.listdir(tdir)):
        if f.startswith(f"{name} template ") and f.endswith(".json"):
            t = json.load(open(os.path.join(tdir, f)))
            d.update({k: v for k, v in t.items() if k not in ("name", "instantiation", "inherits", "from", "type", "setting_id")})
    return d


def write_settings(tmp, args, colors):
    files = {}
    m = resolve("machine", args.printer); m["from"] = "system"; m["is_custom_defined"] = "0"
    p = resolve("process", args.process); p["from"] = "system"; p["is_custom_defined"] = "0"
    for key, d in (("machine", m), ("process", p)):
        files[key] = os.path.join(tmp, f"{key}.json")
        json.dump(d, open(files[key], "w"), indent=1)
    fil = []
    for i, col in enumerate(colors):
        f = resolve("filament", args.filament); f["from"] = "system"; f["is_custom_defined"] = "0"
        f["default_filament_colour"] = [col]
        fil.append(os.path.join(tmp, f"filament{i + 1}.json"))
        json.dump(f, open(fil[-1], "w"), indent=1)
    files["filaments"] = fil
    return files


def pause_xml(heights, mode):
    """Druckpausen (Typ 1 = PausePrint) vor dem Layer mit print_z = h."""
    rows = "".join(f'<layer top_z="{h:.2f}" type="1" extruder="1" color="" extra="" gcode="M400 U1"/>\n' for h in heights)
    return ('<?xml version="1.0" encoding="utf-8"?>\n<custom_gcodes_per_layer>\n<plate>\n<plate_info id="1"/>\n'
            f'{rows}<mode value="{mode}"/>\n</plate>\n</custom_gcodes_per_layer>\n').encode()


def patch_project(src, dst, proj):
    """Teil-Filamente, Farben, Filament-Zuordnung und Pausen setzen."""
    colors, n_fil = proj["colors"], len(proj["colors"])
    zin = zipfile.ZipFile(src)
    with zipfile.ZipFile(dst, "w", zipfile.ZIP_DEFLATED) as zout:
        for n in zin.namelist():
            data = zin.read(n)
            if n == "Metadata/custom_gcode_per_layer.xml":
                continue
            if n == "Metadata/model_settings.config":
                t = data.decode()
                for part, ext in proj.get("part_filament", {}).items():
                    t, k = re.subn(rf'(value="{part}\.stl"/>.*?key="extruder" value=")\d(")', rf"\g<1>{ext}\2", t, flags=re.S)
                    if k != 1:
                        sys.exit(f"Teil {part} nicht im Projekt gefunden")
                if proj.get("name"):
                    t = t.replace('value="Assembly"', f'value="{proj["name"]}"')
                t = t.replace('key="filament_map_mode" value="Auto For Flush"', 'key="filament_map_mode" value="Manual"')
                if 'key="filament_maps"' not in t:
                    t = t.replace('    <metadata key="gcode_file"', f'    <metadata key="filament_maps" value="{" ".join(["1"] * n_fil)}"/>\n'
                                  f'    <metadata key="filament_volume_maps" value="{" ".join(["0"] * n_fil)}"/>\n    <metadata key="gcode_file"', 1)
                data = t.encode()
            elif n == "Metadata/project_settings.config":
                d = json.loads(data)
                for key, v in list(d.items()):   # Filament-Listen auf n Einträge bringen
                    if isinstance(v, list) and len(v) == 1 and key.startswith("filament") and n_fil > 1:
                        d[key] = v * n_fil
                d["filament_colour"] = list(colors)
                d["filament_map"] = ["1"] * n_fil
                d["filament_map_mode"] = "Manual"
                d["curr_bed_type"] = "Textured PEI Plate"
                # Düsen-Info für beide Extruder (sonst bricht der X2D-Slice ab)
                n_ext = len(d.get("nozzle_volume_type", ["Standard", "Standard"]))
                for key, val in (("extruder_nozzle_count", "1"), ("extruder_nozzle_diameter", "0.4"),
                                 ("extruder_nozzle_volume_type", "Standard")):
                    if len(d.get(key, [])) < n_ext:
                        d[key] = [val] * n_ext
                if len(d.get("extruder_nozzle_slot", [])) < n_ext:
                    d["extruder_nozzle_slot"] = [str(i) for i in range(n_ext)]
                for key in ("extruder_nozzle_stats", "extruder_nozzle_stats_new"):
                    if len(d.get(key, [])) < n_ext:
                        d[key] = ["Standard#1"] * n_ext
                data = json.dumps(d, indent=4).encode()
            zout.writestr(n, data)
        if proj["pauses"]:
            zout.writestr("Metadata/custom_gcode_per_layer.xml",
                          pause_xml(proj["pauses"], "MultiAsSingle" if n_fil > 1 else "SingleExtruder"))


def run(cmd):
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stdout[-3000:], r.stderr[-3000:])
        sys.exit(f"Bambu-CLI fehlgeschlagen (Exit {r.returncode})")
    return r


def magnet_pauses():
    """Pausenhöhen aus dem SCAD (echo MAGNET_PAUSE lid=.. body=..,..)."""
    with tempfile.TemporaryDirectory() as tmp:
        out = os.path.join(tmp, "x.echo")
        subprocess.run(["openscad", "-o", out, os.path.join(HERE, "headwind_remote.scad")], capture_output=True)
        m = re.search(r"MAGNET_PAUSE lid=([\d.]+) body=([\d.]+),([\d.]+)", open(out).read())
    if not m:
        sys.exit("MAGNET_PAUSE nicht im SCAD-echo gefunden")
    return [float(m.group(1))], sorted({float(m.group(2)), float(m.group(3))})


def build(proj, args):
    stls = [os.path.join(HERE, "stl", f"{n}.stl") for n in proj["stls"]]
    for f in stls:
        check_manifold(os.path.basename(f), read_stl(f)[1])
    out = os.path.join(HERE, "stl", proj["out"])
    with tempfile.TemporaryDirectory() as tmp:
        s = write_settings(tmp, args, proj["colors"])
        load = ["--load-settings", f'{s["machine"]};{s["process"]}', "--load-filaments", ";".join(s["filaments"]),
                "--curr-bed-type", "Textured PEI Plate"]
        layout = ["--assemble"] if proj.get("assemble") else ["--arrange", "1"]
        run([BAMBU] + load + layout + ["--outputdir", tmp, "--export-3mf", "asm.3mf"] + stls)
        patch_project(os.path.join(tmp, "asm.3mf"), out, proj)
        print(f"{os.path.relpath(out, HERE)}  ({os.path.getsize(out) / 1024:.0f} KB)")

        # Kontrolle: Projekt neu laden und slicen. Der G-Code-Export mit Filamentwechsel scheitert im CLI für den
        # X2D (Bambu-CLI-Grenze), dann zählt, dass das Slicen mit allen Teilen + Filamenten durchläuft.
        r = subprocess.run([BAMBU, "--debug", "3"] + load + ["--slice", "0", "--outputdir", tmp, "--export-3mf", "chk.3mf", out],
                           capture_output=True, text=True)
        log = r.stdout + r.stderr
        with zipfile.ZipFile(out) as z:
            ms = z.read("Metadata/model_settings.config").decode()
        parts = re.findall(r'key="name" value="([^"]+\.stl)".*?key="extruder" value="(\d)"', ms, re.S)
        ok = "Slicing process finished" in log and all((p + ".stl", str(e)) in parts for p, e in proj.get("part_filament", {}).items())
        # G-Code (falls das CLI ihn schreibt): Pausen an der richtigen Höhe?
        gcode = ""
        if os.path.exists(os.path.join(tmp, "chk.3mf")):
            with zipfile.ZipFile(os.path.join(tmp, "chk.3mf")) as z:
                g = [n for n in z.namelist() if n.endswith(".gcode")]
                gcode = z.read(g[0]).decode(errors="ignore") if g else ""
        info = "kein G-Code aus dem CLI"
        if gcode:
            z_at, found, cur = None, [], 0.0
            for line in gcode.splitlines():
                if line.startswith("; Z_HEIGHT:"):
                    cur = float(line.split(":")[1])
                elif line.strip().startswith("M400 U1"):
                    found.append(round(cur, 2))
            info = "Pausen im G-Code vor Layer z = " + ", ".join(map(str, found))
            ok = ok and len(found) == len(proj["pauses"])
        print(f"  Slice-Test: {'ok' if ok else 'FEHLER'} – " + ", ".join(f"{n} → Filament {e}" for n, e in parts)
              + f"; Pausen {proj['pauses']} ({info})")
        if not ok:
            sys.exit("Slice-Test fehlgeschlagen – Projekt in Bambu Studio prüfen")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--printer", default="Bambu Lab X2D 0.4 nozzle")
    ap.add_argument("--process", default="0.20mm Standard @BBL X2D")
    ap.add_argument("--filament", default="Bambu PLA Basic @BBL X2D 0.4 nozzle")
    args = ap.parse_args()
    if not os.path.exists(BAMBU):
        sys.exit("Bambu Studio nicht gefunden (/Applications/BambuStudio.app)")
    lid_p, body_p = magnet_pauses()
    for sfx in ("", "_griff"):   # ohne / mit Griffmulde
        build({"stls": ["lid" + sfx, "lid_inlay"], "assemble": True, "name": "Deckplatte FAN CONTROL",
               "out": f"fan_control_lid_2color{sfx}.3mf", "colors": [COLOR_BASE, COLOR_TEXT],
               "part_filament": {"lid_inlay": 2}, "pauses": lid_p}, args)
        build({"stls": ["body_mount" + sfx, "mount_bracket"], "out": f"fan_control_body{sfx}.3mf",
               "colors": [COLOR_BASE], "pauses": body_p}, args)


if __name__ == "__main__":
    main()
