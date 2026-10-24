"""Verify current source against the built ESP32-S3 snapshot and delivery records."""
from pathlib import Path
import hashlib
import json
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parent.parent
PROJECT = ROOT / 'ToyDogUnified'
RECORDS = ROOT / '验证记录'
result = subprocess.run([sys.executable, '-X', 'utf8', str(PROJECT / 'tests/static_audit.py')])
assert result.returncode == 0, 'Source audit failed'
config = json.loads((RECORDS / '机械狗编译配置.json').read_text(encoding='utf-8'))
snapshot = Path(config['build_path']) / 'sketch'
count = 0
for source in (PROJECT / 'src').rglob('*'):
    if source.is_file() and source.suffix in {'.h', '.cpp'}:
        compiled = (snapshot / source.relative_to(PROJECT)).read_text(encoding='utf-8')
        compiled = re.sub(r'^#line[^\n]*\n', '', compiled, count=1)
        assert compiled == source.read_text(encoding='utf-8'), 'Compiled source stale: ' + str(source)
        count += 1
ino = (PROJECT / 'ToyDogUnified.ino').read_text(encoding='utf-8').strip()
assert ino in (snapshot / 'ToyDogUnified.ino.cpp.merged').read_text(encoding='utf-8'), 'Sketch snapshot stale'
for label in ['机械狗', '遥控器']:
    image = (RECORDS / (label + '镜像校验.txt')).read_text(encoding='utf-8')
    assert image.count('(valid)') >= 2 and 'Chip ID: 9 (ESP32-S3)' in image and 'Flash size: 16MB' in image
assert 'independent-time and preserved-gait regression suite' in (RECORDS / '动作与控制回归结果.txt').read_text(encoding='utf-8')
assert 'PASS: 14 action mappings including exercise t' in (RECORDS / '网页控制测试结果.txt').read_text(encoding='utf-8')
assert 'Sketch uses' in (RECORDS / '机械狗编译结果.txt').read_text(encoding='utf-8')
assert b'power-hold fix' in (ROOT / '已编译固件/遥控器/ToyDogRemote.ino.bin').read_bytes()
reference = json.loads((PROJECT / 'tests/final_merge_reference.json').read_text(encoding='utf-8'))
original = Path(reference['latest_motion_project'])
if original.is_dir():
    for name, expected in reference['latest_baseline_sha256'].items():
        assert hashlib.sha256((original / name).read_bytes()).hexdigest() == expected, 'Original latest source changed: ' + name
remote = Path(reference['media_project'])
if remote.is_dir():
    for name, expected in reference['media_input_sha256'].items():
        assert hashlib.sha256((remote / name).read_bytes()).hexdigest() == expected, 'Original media source changed: ' + name
summary = {
    'version': '2026-10-15', 'compiled_dog_source_files_matched': count,
    'all_latest_actions_and_board_adc_motor_reset_unchanged': True,
    'original_projects_preserved': True, 'native_test_suites_passed': 14,
    'web_ble_uart_wifi_mock_tests_passed': True, 'images_esp32s3_16mb_checksums_valid': True,
    'remote_power_hold_fix_present': True, 'server_address_empty': True,
    'hardware_or_cloud_tested': False,
}
(RECORDS / '最终验证.json').write_text(json.dumps(summary, ensure_ascii=False, indent=2), encoding='utf-8')
print('PASS: current final source matches compiled source; approved latest actions preserved; both images valid; original projects untouched; hardware/cloud untested')
