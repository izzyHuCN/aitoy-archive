"""Package the final standalone source kit, dependencies, binaries and verification."""
from pathlib import Path
import hashlib
import json
import zipfile

ROOT = Path(__file__).resolve().parent.parent
excluded_dirs = {'.git', '.vscode', 'build', '__pycache__'}
excluded_names = {'工程保存校验.json', '交付校验.json', '打包结果.json'}
files = [p for p in ROOT.rglob('*') if p.is_file()
         and not any(part in excluded_dirs for part in p.relative_to(ROOT).parts)
         and p.name not in excluded_names]
manifest = {p.relative_to(ROOT).as_posix(): {'bytes': p.stat().st_size,
            'sha256': hashlib.sha256(p.read_bytes()).hexdigest()} for p in files}
record = ROOT / '验证记录/交付校验.json'
record.write_text(json.dumps(manifest, ensure_ascii=False, indent=2), encoding='utf-8')
files.append(record)
archive = ROOT.parent / (ROOT.name + '.zip')
with zipfile.ZipFile(archive, 'w', zipfile.ZIP_DEFLATED, compresslevel=6) as z:
    for p in files:
        z.write(p, ROOT.name + '/' + p.relative_to(ROOT).as_posix())
with zipfile.ZipFile(archive) as z:
    assert z.testzip() is None
    for name, info in manifest.items():
        assert hashlib.sha256(z.read(ROOT.name + '/' + name)).hexdigest() == info['sha256']
result = {'files': len(files), 'archive_bytes': archive.stat().st_size,
          'archive_sha256': hashlib.sha256(archive.read_bytes()).hexdigest(),
          'zip_member_sha256_verified': True}
(ROOT / '验证记录/打包结果.json').write_text(json.dumps(result, ensure_ascii=False, indent=2), encoding='utf-8')
print(json.dumps(result, ensure_ascii=False))
