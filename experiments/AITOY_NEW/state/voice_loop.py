import pathlib
import subprocess
import sys
import time

tools = pathlib.Path(__file__).resolve().parents[1] / 'tools'
log = pathlib.Path(__file__).with_name('voice-v032-live2.log')
python = sys.executable
chunks = int(sys.argv[1]) if len(sys.argv) > 1 else 36
for index in range(chunks):
    with open(log, 'a', encoding='utf-8') as handle:
        handle.write(f'--- chunk {index + 1}/{chunks} {time.strftime("%H:%M:%S")} ---\n')
        handle.flush()
        subprocess.run([python, '-u', str(tools / 'voice_monitor.py'), '--seconds', '300'],
                       stdout=handle, stderr=subprocess.STDOUT, cwd=str(tools))
    time.sleep(1)
