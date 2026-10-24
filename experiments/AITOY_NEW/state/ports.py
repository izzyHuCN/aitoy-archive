import sys
from serial.tools import list_ports
for p in list_ports.comports():
    print(repr(p.device), repr(p.serial_number), repr(p.hwid), repr(p.description), flush=True)
