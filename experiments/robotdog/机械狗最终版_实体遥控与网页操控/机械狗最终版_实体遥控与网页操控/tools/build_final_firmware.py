"""Build the final dog project; --remote also rebuilds the unchanged paired remote."""
from pathlib import Path
import argparse
import json
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent.parent
parser = argparse.ArgumentParser()
parser.add_argument('--remote', action='store_true')
args = parser.parse_args()
cli = shutil.which('arduino-cli') or 'D:/Arduino-setup/Arduino/Arduino IDE/resources/app/lib/backend/resources/arduino-cli.exe'
if not Path(cli).is_file():
    raise SystemExit('Arduino CLI not found. Install it and add it to PATH.')
prefix = 'esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,CDCOnBoot=default,PartitionScheme='
projects = [('ToyDogUnified', '机械狗', 'no_fs', 'ToyDogFinal-Dog-20261015-build')]
if args.remote:
    projects.append(('ToyDogRemote', '遥控器', 'app3M_fat9M_16MB', 'ToyDogFinal-Remote-20261015-build'))
for sketch, label, partition, build in projects:
    log = ROOT / '验证记录' / (label + '编译结果.txt')
    log.parent.mkdir(parents=True, exist_ok=True)
    build_path = Path(tempfile.gettempdir()) / build
    command = [cli, 'compile', '--jobs', '8', '--fqbn', prefix + partition,
               '--libraries', str(ROOT / '依赖库'), '--build-path', str(build_path),
               '--output-dir', str(ROOT / '已编译固件' / label), str(ROOT / sketch)]
    print('Building', sketch, flush=True)
    with log.open('w', encoding='utf-8') as stream:
        result = subprocess.run(command, stdout=stream, stderr=subprocess.STDOUT)
    print(log.read_text(encoding='utf-8', errors='replace')[-3500:])
    if result.returncode:
        raise SystemExit(result.returncode)
    snapshot = {'sketch': sketch, 'build_path': str(build_path), 'fqbn': prefix + partition}
    (ROOT / '验证记录' / (label + '编译配置.json')).write_text(json.dumps(snapshot, ensure_ascii=False, indent=2), encoding='utf-8')
print('Firmware build passed. No device has been flashed.')
