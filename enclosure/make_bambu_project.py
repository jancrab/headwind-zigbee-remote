#!/usr/bin/env python3
"""Bambu-Studio-Projekt für den Zweifarbdruck der Deckplatte bauen.

  ./make_bambu_project.py [--printer "Bambu Lab X2D 0.4 nozzle"] [--process "0.20mm Standard @BBL X2D"]
                          [--filament "Bambu PETG Basic @BBL X2D 0.4 nozzle"]
      -> stl/fan_control_lid_2color.3mf

Bambu Studio (CLI) baut aus lid.stl + lid_inlay.stl ein Objekt mit zwei Teilen (eigenes Projektformat,
Drucker/Profil/2× PETG). Danach setzt das Skript Teil 2 (Schrift/Icons) auf Filament 2, die Farben und die
Filament-Zuordnung (beide auf die linke Düse, PETG Basic ist beim X2D nur für die Direct-Drive-Düse freigegeben)
und lässt Bambu Studio das Projekt testweise slicen.
"""
import argparse, json, os, re, shutil, subprocess, sys, tempfile, zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
BAMBU = "/Applications/BambuStudio.app/Contents/MacOS/BambuStudio"
SYSDIR = os.path.expanduser("~/Library/Application Support/BambuStudio/system/BBL")

COLOR_BASE = "#2B2E33"   # Deckplatte / Gehäuse
COLOR_TEXT = "#F2F2F2"   # Schrift + Icons

sys.path.insert(0, HERE)
from make_3mf import read_stl, check_manifold  # noqa: E402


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


def write_settings(tmp, args):
    files = {}
    m = resolve("machine", args.printer); m["from"] = "system"; m["is_custom_defined"] = "0"
    p = resolve("process", args.process); p["from"] = "system"; p["is_custom_defined"] = "0"
    for key, d in (("machine", m), ("process", p)):
        files[key] = os.path.join(tmp, f"{key}.json")
        json.dump(d, open(files[key], "w"), indent=1)
    fil = []
    for i, col in enumerate((COLOR_BASE, COLOR_TEXT)):
        f = resolve("filament", args.filament); f["from"] = "system"; f["is_custom_defined"] = "0"
        f["default_filament_colour"] = [col]
        fil.append(os.path.join(tmp, f"filament{i + 1}.json"))
        json.dump(f, open(fil[-1], "w"), indent=1)
    files["filaments"] = fil
    return files


def patch_project(src, dst):
    """Teil lid_inlay -> Filament 2, Farben + Filament-Zuordnung setzen."""
    zin = zipfile.ZipFile(src)
    with zipfile.ZipFile(dst, "w", zipfile.ZIP_DEFLATED) as zout:
        for n in zin.namelist():
            data = zin.read(n)
            if n == "Metadata/model_settings.config":
                t = data.decode()
                t, k = re.subn(r'(value="lid_inlay\.stl"/>.*?key="extruder" value=")\d(")', r"\g<1>2\2", t, flags=re.S)
                if k != 1:
                    sys.exit("Teil lid_inlay nicht im Projekt gefunden")
                t = t.replace('value="Assembly"', 'value="Deckplatte FAN CONTROL"')
                t = t.replace('key="filament_map_mode" value="Auto For Flush"', 'key="filament_map_mode" value="Manual"')
                if 'key="filament_maps"' not in t:
                    t = t.replace('    <metadata key="gcode_file"', '    <metadata key="filament_maps" value="1 1"/>\n'
                                  '    <metadata key="filament_volume_maps" value="0 0"/>\n    <metadata key="gcode_file"', 1)
                data = t.encode()
            elif n == "Metadata/project_settings.config":
                d = json.loads(data)
                for key, v in list(d.items()):   # Filament-Listen auf 2 Einträge bringen
                    if isinstance(v, list) and len(v) == 1 and key.startswith("filament"):
                        d[key] = v * 2
                d["filament_colour"] = [COLOR_BASE, COLOR_TEXT]
                d["filament_map"] = ["1", "1"]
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


def run(cmd):
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stdout[-3000:], r.stderr[-3000:])
        sys.exit(f"Bambu-CLI fehlgeschlagen (Exit {r.returncode})")
    return r


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--printer", default="Bambu Lab X2D 0.4 nozzle")
    ap.add_argument("--process", default="0.20mm Standard @BBL X2D")
    ap.add_argument("--filament", default="Bambu PETG Basic @BBL X2D 0.4 nozzle")
    args = ap.parse_args()
    if not os.path.exists(BAMBU):
        sys.exit("Bambu Studio nicht gefunden (/Applications/BambuStudio.app)")
    stls = [os.path.join(HERE, "stl", f"{n}.stl") for n in ("lid", "lid_inlay")]
    for f in stls:
        check_manifold(os.path.basename(f), read_stl(f)[1])

    out = os.path.join(HERE, "stl", "fan_control_lid_2color.3mf")
    with tempfile.TemporaryDirectory() as tmp:
        s = write_settings(tmp, args)
        load = ["--load-settings", f'{s["machine"]};{s["process"]}', "--load-filaments", ";".join(s["filaments"]),
                "--curr-bed-type", "Textured PEI Plate"]
        run([BAMBU] + load + ["--assemble", "--outputdir", tmp, "--export-3mf", "asm.3mf"] + stls)
        patch_project(os.path.join(tmp, "asm.3mf"), out)
        print(f"{os.path.relpath(out, HERE)}  ({os.path.getsize(out) / 1024:.0f} KB)")

        # Kontrolle: Projekt neu laden und slicen. Der G-Code-Export mit Filamentwechsel scheitert im CLI für den
        # X2D (Bambu-CLI-Grenze), deshalb zählt hier, dass das Slicen mit 2 Teilen + 2 Filamenten durchläuft.
        r = subprocess.run([BAMBU, "--debug", "3"] + load + ["--slice", "0", "--outputdir", tmp, "--export-3mf", "chk.3mf", out],
                           capture_output=True, text=True)
        log = r.stdout + r.stderr
        vols = re.search(r"slice_volumes_inner\] (\d+) volumes", log)
        with zipfile.ZipFile(out) as z:
            ms = z.read("Metadata/model_settings.config").decode()
        parts = re.findall(r'key="name" value="(lid[^"]*)".*?key="extruder" value="(\d)"', ms, re.S)
        ok = "Slicing process finished" in log and vols and vols.group(1) == "2" and ("lid_inlay.stl", "2") in parts
        print(f"  Slice-Test: {'ok' if ok else 'FEHLER'} – {vols.group(1) if vols else '?'} Teile, "
              + ", ".join(f"{n} → Filament {e}" for n, e in parts) + f" ({COLOR_BASE} / {COLOR_TEXT})")
        if not ok:
            sys.exit("Slice-Test fehlgeschlagen – Projekt in Bambu Studio prüfen")


if __name__ == "__main__":
    main()
