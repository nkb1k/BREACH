"""Read BREACH telemetry without toggling USB reset lines."""
import re
import sys
import time

import serial
from serial.tools import list_ports

if len(sys.argv) not in (3,4):
    sys.exit("usage: monitor.py /dev/cu.usbmodem... USB_SERIAL [report_count]")
device, expected = sys.argv[1:3]
reports = int(sys.argv[3]) if len(sys.argv)==4 else 4
ports = [p for p in list_ports.comports() if p.device == device]
if len(ports) != 1 or (ports[0].serial_number or "").lower() != expected.lower():
    sys.exit("Expected USB serial number not found on this port")

port = serial.Serial(port=None, baudrate=115200, timeout=0.45)
port.port = device
port.dtr = False
port.rts = False
port.open()
try:
    start = time.monotonic()
    samples = []
    while time.monotonic() - start < 5.2*reports + 5:
        line = port.readline().decode("utf-8", "replace").strip()
        if not line:
            continue
        line = re.sub(r'\x1b\[[0-9;]*m', '', line)
        if any(tag in line for tag in ("BREACH:", "abort()", "Guru Meditation", "Backtrace:", "rst:", "ESP_ERROR_CHECK failed", "E (", "W (")):
            print(line, flush=True)
        m = re.search(r"BREACH: uptime_ms=(\d+) lcd_frames=(\d+) interval_ms=(\d+)",line)
        if m:
            t, frames, elapsed = map(int, m.groups())
            if samples and t <= samples[-1][0]:
                sys.exit("Device restarted while monitoring")
            samples.append((t, frames, elapsed))
            if len(samples) >= reports:
                break
finally:
    port.close()

if len(samples) < reports:
    sys.exit("Not enough frame reports")
print("LCD transfers %.2f frames/s over %.2f seconds" % (
    sum(v[1] for v in samples)*1000/sum(v[2] for v in samples),
    sum(v[2] for v in samples)/1000))
