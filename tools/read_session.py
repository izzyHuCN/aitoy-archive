"""Read/search an archived .jsonl.zst or .md.zst without the original app."""
import argparse,re,sys,shutil
from pathlib import Path
import zstandard as zstd
import io

ap=argparse.ArgumentParser();ap.add_argument('input');ap.add_argument('--output');ap.add_argument('--search');ap.add_argument('--max-matches',type=int,default=30);args=ap.parse_args()
raw=open(args.input,'rb');reader=zstd.ZstdDecompressor().stream_reader(raw) if args.input.endswith('.zst') else raw
if args.output:
    target=Path(args.output)
    if target.exists():raise SystemExit('Refusing to overwrite an existing output file')
    with open(target,'wb') as out:shutil.copyfileobj(reader,out)
elif args.search:
    count=0;pattern=re.compile(args.search,re.I)
    for number,line in enumerate(io.TextIOWrapper(reader,encoding='utf-8'),1):
        if pattern.search(line):
            print(str(number)+': '+line.rstrip());count+=1
            if args.max_matches and count>=args.max_matches:break
else:shutil.copyfileobj(reader,sys.stdout.buffer)
