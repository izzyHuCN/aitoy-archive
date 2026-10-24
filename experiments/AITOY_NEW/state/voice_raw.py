import pathlib, sys, time, serial
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / 'tools'))
from serial.tools import list_ports
from board_test import select_port
port = select_port(list_ports.comports())
c = serial.Serial(port=None, baudrate=115200, timeout=.2, write_timeout=2)
c.dtr = False; c.rts = False; c.port = port
c.open()
try:
    deadline = time.monotonic() + 6
    while time.monotonic() < deadline:
        data = c.read(c.in_waiting or 1)
        if data:
            print(repr(data), flush=True)
finally:
    c.close()
