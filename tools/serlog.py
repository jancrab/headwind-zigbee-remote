#!/usr/bin/env python3
"""Seriellen Log der Remote mitschneiden.

  tools/serlog.py <port> <sekunden> <datei> [--reset]

--reset löst vorher einen Reset aus (Boot-Log), sonst wird nur mitgelesen.
Läuft mit dem Python von PlatformIO (pyserial vorhanden).
"""
import sys, time, serial

port, secs, out = sys.argv[1], float(sys.argv[2]), sys.argv[3]
reset = "--reset" in sys.argv[4:]

def open_port(timeout=10):
    t0 = time.time()
    while time.time() - t0 < timeout:
        try:
            return serial.Serial(port, 115200, timeout=0.2)
        except Exception:
            time.sleep(0.2)
    sys.exit(f"{port} nicht offen")

s = open_port()
if reset:
    s.dtr = False; s.rts = True; time.sleep(0.1); s.rts = False
    s.close(); time.sleep(1.5); s = None

t0 = time.time()
with open(out, "wb") as f:
    while time.time() - t0 < secs:
        try:
            if s is None or not s.is_open:
                s = serial.Serial(port, 115200, timeout=0.2)
            f.write(s.read(4096)); f.flush()
        except Exception:
            s = None; time.sleep(0.2)
