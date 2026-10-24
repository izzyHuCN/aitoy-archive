import pathlib
import sys
import time
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / 'tools'))
from serial.tools import list_ports
import serial
from board_test import select_port, exchange
port = select_port(list_ports.comports())
print('PORT', port, flush=True)
c = serial.Serial(port=None, baudrate=115200, timeout=.2, write_timeout=2)
c.dtr = False; c.rts = False; c.port = port
c.open()
try:
    print(exchange(c, '@status', 10), flush=True)
    c.write(b'@gate\n'); c.flush(); time.sleep(1.0)
    c.write(b'@listen\n'); c.flush()
    deadline = time.monotonic() + 3
    while time.monotonic() < deadline:
        line = c.readline().decode('utf-8', 'replace').strip()
        if line: print(line, flush=True)
finally:
    c.close()
