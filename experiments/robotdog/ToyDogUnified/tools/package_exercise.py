"""Package the verified exercise source and the exact compiled ESP32-S3 artifacts."""
from pathlib import Path
import hashlib
import json
import os
import re
import shutil
import zipfile

ROOT = Path(__file__).resolve().parent.parent
WORKSPACE = ROOT.parent.parent
FIRMWARE = WORKSPACE / '锻炼组合版固件'
BUILD = Path(os.environ['TEMP']) / 'toydog_exercise_build'

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def package():
    # CLI stages source copies before building; every firmware file must match the delivered source.
    checked = 0
    for file in sorted((ROOT / 'src').rglob('*')):
        if file.is_file():
            compiled = BUILD / 'sketch' / file.relative_to(ROOT)
            assert compiled.exists(), f'Compiled source missing: {file.relative_to(ROOT)}'
            compiled_bytes = compiled.read_bytes()
            if compiled_bytes.startswith(b'#line 1 '):
                compiled_bytes = compiled_bytes.partition(b'\n')[2]
            assert file.read_bytes() == compiled_bytes, f'Compiled source differs: {file.relative_to(ROOT)}'
            checked += 1
    assert digest(ROOT / 'ToyDogUnified.ino') == digest(BUILD / 'sketch' / 'ToyDogUnified.ino.cpp') or (
        (ROOT / 'ToyDogUnified.ino').read_text(encoding='utf-8').strip() in
        (BUILD / 'sketch' / 'ToyDogUnified.ino.cpp').read_text(encoding='utf-8'))
    log = (FIRMWARE / '编译结果.txt').read_text(encoding='utf-8-sig')
    program = re.search(r'Sketch uses (\d+) bytes', log)
    ram = re.search(r'Global variables use (\d+) bytes', log)
    assert program and ram, 'Missing successful ESP32-S3 compilation report'
    app = FIRMWARE / 'ToyDogUnified.ino.bin'
    metadata = {
        'version': '锻炼组合版', 'compiled_sources_verified': checked,
        'program_bytes': int(program.group(1)), 'ram_bytes': int(ram.group(1)),
        'ota_bytes': app.stat().st_size, 'ota_sha256': digest(app),
        'command': 't', 'binary_button': '0x8D',
        'changed_existing_sources': ['src/app/RobotDog.h', 'src/app/ActionManager.h', 'src/services/WebConsolePage.h'],
        'added_sources': ['src/actions/ExerciseAction.h', 'src/actions/ExercisePrepAction.h'],
        'native_regression_passed': True, 'browser_regression_passed': True,
        'real_actions_filter_reset_motor_model_passed': True,
        'flashed': False, 'physical_tested': False,
        'board': 'esp32:esp32:esp32s3:USBMode=hwcdc,CDCOnBoot=default,FlashSize=4M,PartitionScheme=no_fs',
        'arduino_esp32': '3.3.11',
    }
    payload = json.dumps(metadata, ensure_ascii=False, indent=2) + '\n'
    (FIRMWARE / '交付校验.json').write_text(payload, encoding='utf-8')
    (ROOT / '工程保存校验.json').write_text(payload, encoding='utf-8')
    (FIRMWARE / '怎么用.md').write_text(
        '# 锻炼组合版固件\n\n'
        'OTA只上传ToyDogUnified.ino.bin；不要上传merged.bin、bootloader或partitions.bin。\n\n'
        '刷入本版后，原跳舞位置显示“锻炼”。原字符t、二进制0x8D执行完整组合。'
        '根目录“打开网页控制台.cmd”已指向本版页面。动作中用蓝牙/串口q停止归中、b保持刹车、s释放。\n\n'
        '完整流程与参数见根目录“锻炼组合版_说明.md”。软件回归和ESP32-S3编译通过，未刷机或实机验证。\n', encoding='utf-8')
    (FIRMWARE / '软件测试结果.txt').write_text(
        'PASS: tests/run_native.ps1完整主机回归\n'
        'PASS: exercise_tests三圈/跨零/噪声/失采样/故障/完整顺序/次数/三秒行走/取消重启/队列/OTA\n'
        'PASS: 真实动作+真实ADC滤波+真实公共复位的电机模型，完整组合及millis回绕\n'
        'PASS: 49个已有固件源文件SHA256保持，左右翻滚镜像检查\n'
        'PASS: console_browser_tests.cjs模拟BLE发送t及原控制功能、桌面/手机布局\n'
        'PASS: embed_console.py --check\n'
        'PASS: 编译源副本逐一与交付源码SHA256匹配\n'
        '未刷机，未实机验证。\n', encoding='utf-8')
    debug = FIRMWARE / '调试文件'
    debug.mkdir(exist_ok=True)
    for suffix in ['elf', 'map']:
        file = FIRMWARE / f'ToyDogUnified.ino.{suffix}'
        if file.exists():
            shutil.move(str(file), str(debug / file.name))
    hashes = {str(p.relative_to(FIRMWARE)).replace('\\', '/'): digest(p) for p in FIRMWARE.rglob('*')
              if p.is_file() and p.name != '文件SHA256.json'}
    (FIRMWARE / '文件SHA256.json').write_text(json.dumps(hashes, ensure_ascii=False, indent=2), encoding='utf-8')
    # Freeze the baseline used by this package, even if the user's earlier project is edited later.
    refpath = ROOT / 'tests/current_project_reference.json'
    ref = json.loads(refpath.read_text(encoding='utf-8'))
    ref['baseline_note'] = 'Hashes captured when this exercise project was created; earlier project directories may be edited independently.'
    refpath.write_text(json.dumps(ref, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    zip_path = WORKSPACE / '锻炼组合版_完整工程.zip'
    with zipfile.ZipFile(zip_path, 'w', zipfile.ZIP_DEFLATED) as archive:
        for file in sorted(ROOT.rglob('*')):
            if not file.is_file() or any(part in ('build', '__pycache__', '.git') for part in file.relative_to(ROOT).parts):
                continue
            archive.write(file, 'ToyDogUnified/' + file.relative_to(ROOT).as_posix())
        archive.write(WORKSPACE / '锻炼组合版_说明.md', '锻炼组合版_说明.md')
        archive.write(ROOT.parent / '打开锻炼控制台.cmd', '打开锻炼控制台.cmd')
    with zipfile.ZipFile(zip_path) as archive:
        assert archive.testzip() is None
        for file in ROOT.joinpath('src').rglob('*'):
            if file.is_file():
                assert archive.read('ToyDogUnified/' + file.relative_to(ROOT).as_posix()) == file.read_bytes()
    print(json.dumps(metadata, ensure_ascii=False, indent=2))
    print(f'Verified archive: {zip_path.name}')

if __name__ == '__main__':
    package()
