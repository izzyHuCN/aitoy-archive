#!/usr/bin/env python3
"""逐文件 SHA-256 清单工具（只读）。

用法:
  python inventory_sha256.py --root <目录> [--out <清单文件>] [--exclude <子串> ...]

输出 sha256sum 兼容格式: "<sha256>  <相对路径>"
用途: 为"独立候选不动原件"提供逐文件存证；任何时候重跑应与首次一致。
"""
import argparse, hashlib, os, sys

def sha256_file(path, chunk=1 << 20):
    h = hashlib.sha256()
    with open(path, 'rb') as fh:
        while True:
            b = fh.read(chunk)
            if not b:
                break
            h.update(b)
    return h.hexdigest()

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--root', required=True)
    ap.add_argument('--out')
    ap.add_argument('--exclude', action='append', default=[])
    a = ap.parse_args()
    root = os.path.abspath(a.root)
    if not os.path.isdir(root):
        print('ERROR: not a directory: ' + root); return 2
    rows, total = [], 0
    for dirpath, dirnames, filenames in os.walk(root):
        dirnames.sort(); filenames.sort()
        for name in filenames:
            full = os.path.join(dirpath, name)
            rel = os.path.relpath(full, root).replace('\\', '/')
            if any(x in rel for x in a.exclude):
                continue
            try:
                d = sha256_file(full)
                size = os.path.getsize(full)
            except OSError as e:
                rows.append(('UNREADABLE:' + str(e), rel)); continue
            rows.append((d, rel)); total += size
    rows.sort(key=lambda r: r[1])
    text = ''.join('%s  %s\n' % (d, rel) for d, rel in rows)
    if a.out:
        os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
        with open(a.out, 'w', encoding='utf-8', newline='\n') as fh:
            fh.write(text)
        print('wrote %d entries (%d bytes) -> %s' % (len(rows), total, os.path.abspath(a.out)))
    else:
        sys.stdout.write(text)
    return 0

if __name__ == '__main__':
    sys.exit(main())
