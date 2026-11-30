#!/usr/bin/env bash
# STLs exportieren und Renders erzeugen (OpenSCAD >= 2025 mit manifold-Backend)
set -euo pipefail
cd "$(dirname "$0")"
SCAD=headwind_remote.scad
IMG=../docs/img
mkdir -p stl "$IMG"
R=(--backend=manifold --render --colorscheme=Tomorrow)

# ohne Griffmulde: <teil>.stl, mit Griffmulde: <teil>_griff.stl (nur Gehäuse und Deckplatte unterscheiden sich)
for p in body body_mount mount_bracket lid lid_inlay fittest fittest_inlay; do
  openscad -D "part=\"$p\"" -D GRIP=false --backend=manifold -o "stl/$p.stl" "$SCAD" &
done
for p in body body_mount lid; do
  openscad -D "part=\"$p\"" -D GRIP=true --backend=manifold -o "stl/${p}_griff.stl" "$SCAD" &
done
openscad -D 'part="assembly"' "${R[@]}" --imgsize=1600,1200 --camera=0,42,28,55,0,330,250 -o "$IMG/render_assembly.png" "$SCAD" &
openscad -D 'part="exploded"' "${R[@]}" --imgsize=1600,1200 --camera=0,42,45,60,0,330,300 -o "$IMG/render_exploded.png" "$SCAD" &
openscad -D 'part="body"'     "${R[@]}" --imgsize=1200,900  --camera=0,42,20,50,0,210,220 -o "$IMG/render_body.png" "$SCAD" &
openscad -D 'part="lid"'      "${R[@]}" --imgsize=1200,900  --camera=0,0,0,35,0,20,0 --viewall --autocenter -o "$IMG/render_lid_bottom.png" "$SCAD" &
openscad -D 'part="graphics"' "${R[@]}" --imgsize=1600,900  --camera=0,40,0,0,0,0,130 -o "$IMG/render_graphics.png" "$SCAD" &
openscad -D 'part="fittest"'  "${R[@]}" --imgsize=1200,900  --camera=0,0,0,40,0,25,0 --viewall --autocenter -o "$IMG/render_fittest.png" "$SCAD" &
wait
# Produktbilder (dunkler Hintergrund)
P=(--backend=manifold --render --colorscheme="Tomorrow Night")
openscad -D 'part="assembly"' "${P[@]}" --imgsize=2400,1800 --camera=0,30,25,50,0,340,230 -o "$IMG/product_hero.png" "$SCAD" &
openscad -D 'part="assembly"' "${P[@]}" --imgsize=2000,1500 --camera=0,0,0,15,0,0,0 --viewall --autocenter -o "$IMG/product_top.png" "$SCAD" &
openscad -D 'part="assembly"' "${P[@]}" --imgsize=2000,1500 --camera=0,0,0,85,0,90,0 --viewall --autocenter -o "$IMG/product_side.png" "$SCAD" &
openscad -D 'part="exploded"' "${P[@]}" --imgsize=2000,1500 --camera=0,0,0,60,0,330,0 --viewall --autocenter -o "$IMG/product_exploded.png" "$SCAD" &
openscad -D 'part="assembly_mount"' "${P[@]}" --imgsize=2400,1800 --camera=0,0,0,62,0,325,0 --viewall --autocenter -o "$IMG/product_mount.png" "$SCAD" &
openscad -D 'part="installed"' "${P[@]}" --imgsize=2000,1500 --camera=0,0,0,90,0,90,0 --viewall --autocenter -o "$IMG/product_mount_side.png" "$SCAD" &
openscad -D 'part="assembly_mount"' "${P[@]}" --imgsize=2000,1500 --camera=0,0,0,110,0,160,0 --viewall --autocenter -o "$IMG/product_mount_back.png" "$SCAD" &
wait
# Digitaler Passtest: alle Bauteile gegeneinander
./check.py
# Druckplatte für Bambu Studio (prüft auch, dass alle Netze geschlossen sind)
./make_3mf.py
# Bambu-Projekte (nur wenn Bambu Studio installiert ist)
[ -x /Applications/BambuStudio.app/Contents/MacOS/BambuStudio ] && ./make_bambu_project.py
echo "fertig: stl/ + $IMG/"
