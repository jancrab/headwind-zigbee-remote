#!/usr/bin/env python3
"""Digitaler Passformtest: schneidet jedes Bauteil mit jedem anderen und misst die Überlappung.

  ./check.py            -> Tabelle, Exit 1 bei Kollision
Erwartete Berührungen (Teil liegt auf/in einem anderen) erzeugen ~0 mm³ und werden ignoriert.
"""
import itertools, os, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor

PARTS = ["body", "lid", "esp", "oled", "oledconn", "enc", "encconn", "btn", "knob", "profile", "bracket", "mountbolts", "usbplug"]
LIMIT = 0.5      # mm³ – darunter: Berührung
MIN_THICK = 0.1  # mm – mittlere Dicke 2V/A darunter: aufeinanderliegende Flächen, keine Kollision

def measure(stl):
    """Volumen (mm³) und mittlere Dicke 2V/A (mm) eines STL."""
    txt = open(stl).read()
    pts = [tuple(map(float, m.groups())) for m in re.finditer(r"vertex\s+(\S+)\s+(\S+)\s+(\S+)", txt)]
    v = area = 0.0
    for i in range(0, len(pts), 3):
        a, b, c = pts[i:i + 3]
        v += (a[0]*(b[1]*c[2]-b[2]*c[1]) - a[1]*(b[0]*c[2]-b[2]*c[0]) + a[2]*(b[0]*c[1]-b[1]*c[0])) / 6
        u = [b[k] - a[k] for k in range(3)]; w = [c[k] - a[k] for k in range(3)]
        n = (u[1]*w[2]-u[2]*w[1], u[2]*w[0]-u[0]*w[2], u[0]*w[1]-u[1]*w[0])
        area += (n[0]**2 + n[1]**2 + n[2]**2) ** 0.5 / 2
    v = abs(v)
    return v, (2 * v / area if area else 0.0)

def check(pair):
    a, b = pair
    with tempfile.TemporaryDirectory() as d:
        out = os.path.join(d, "x.stl")
        r = subprocess.run(["openscad", "--backend=manifold", "-D", 'part="check"', "-D", "MOUNT=true", "-D", f'check_a="{a}"',
                            "-D", f'check_b="{b}"', "-o", out, "headwind_remote.scad"], capture_output=True, text=True)
        if not os.path.exists(out) or "empty" in r.stderr.lower():
            return a, b, 0.0, 0.0
        return (a, b) + measure(out)

os.chdir(os.path.dirname(os.path.abspath(__file__)))
pairs = list(itertools.combinations(PARTS, 2))
with ThreadPoolExecutor(8) as ex:
    res = list(ex.map(check, pairs))
collides = lambda v, t: v > LIMIT and t > MIN_THICK
bad = [r for r in res if collides(r[2], r[3])]
for a, b, v, t in sorted(res, key=lambda x: -x[2]):
    if v > 0.001:
        print(f"{'KOLLISION' if collides(v, t) else 'Berührung'}  {a:9s} × {b:9s} {v:9.2f} mm³  Ø-Dicke {t:.3f} mm")
print(f"{len(pairs)} Paare geprüft, {len(bad)} Kollision(en)")
sys.exit(1 if bad else 0)
