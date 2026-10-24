"""Check latest motion preservation and the frozen media/web integration."""
from pathlib import Path
import hashlib
import json
import subprocess
import sys

ROOT = Path(__file__).resolve().parent.parent
KIT = ROOT.parent


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def audit():
    reference = json.loads((ROOT / 'tests/final_merge_reference.json').read_text(encoding='utf-8'))
    changed = set(reference['modified_latest_sources'])
    preserved = 0
    for name, expected in reference['latest_baseline_sha256'].items():
        if name not in changed:
            assert digest(ROOT / name) == expected, 'Latest approved source changed: ' + name
            preserved += 1
    for name, expected in reference['merged_source_sha256'].items():
        assert digest(ROOT / name) == expected, 'Merged delivery source changed: ' + name
    for name, expected in reference['remote_source_sha256'].items():
        assert digest(KIT / 'ToyDogRemote' / name) == expected, 'Remote changed: ' + name
    assert (ROOT / 'src/services/VoiceWire.h').read_bytes() == (KIT / 'ToyDogRemote/VoiceWire.h').read_bytes()
    for name in ['src/services/BleService.h', 'src/services/OtaService.h', 'src/services/VoiceWire.h']:
        assert digest(ROOT / name) == reference['media_input_sha256'][name], 'Media transplant changed: ' + name
    config = (KIT / 'ToyDogRemote/VoiceConfig.h').read_text(encoding='utf-8')
    assert 'WEBSOCKET_URL[] = ""' in config, 'Server address must remain empty for this delivery'
    result = subprocess.run([sys.executable, '-X', 'utf8', str(ROOT / 'tools/embed_console.py'), '--check'])
    assert result.returncode == 0, 'Embedded web console mismatch'
    print(f'PASS: {preserved} latest source files byte-identical, including every action, BoardConfig, ADC and reset; merged source fingerprints verified; corrected remote unchanged; shared BLE audio protocol; server address empty')


if __name__ == '__main__':
    audit()
