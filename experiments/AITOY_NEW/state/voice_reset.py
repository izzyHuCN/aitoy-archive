import pathlib, sys, time, serial
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / 'tools'))
from serial.tools import list_ports
for p in list_ports.comports():
    print('PORT', p.device, p.vid, p.pid, p.serial_number, p.description, flush=True)
port = None
for p in list_ports.comports():
    if p.device == 'COM18':
        port = p.device
print('using', port, flush=True)
c = serial.Serial(port=None, baudrate=115200, timeout=.2, write_timeout=2)
c.port = port
c.open()
try:
    c.setDTR(False); c.setRTS(True)
    time.sleep(.15)
    c.setRTS(False)
    deadline = time.monotonic() + 20
    buf = b''
    while time.monotonic() < deadline:
        data = c.read(c.in_waiting or 1)
        if data:
            buf += data
    print(buf.decode('utf-8', 'replace'), flush=True)
finally:
    c.close()
