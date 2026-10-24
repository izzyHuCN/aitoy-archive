"""Concatenate verified parts -> age decrypt -> zstd -> safely restore/verify tar."""
import argparse,json,subprocess,threading,hashlib,tarfile,shutil,os,time
from pathlib import Path,PurePosixPath
import zstandard as zstd

def main():
    ap=argparse.ArgumentParser();ap.add_argument('--index',required=True);ap.add_argument('--key',required=True);ap.add_argument('--age',default='age');ap.add_argument('--destination',required=True);ap.add_argument('--verify-only',action='store_true');ap.add_argument('--wait-for-parts',action='store_true');ap.add_argument('--report',required=True)
    args=ap.parse_args();indexpath=Path(args.index);index=json.loads(indexpath.read_text(encoding='utf-8'));dest=Path(args.destination).resolve()
    if not args.verify_only:
        dest.mkdir(parents=True,exist_ok=False)
        if os.name=='nt':
            account=os.environ.get('USERDOMAIN','')+'\\'+os.environ['USERNAME']
            acl=subprocess.run(['icacls',str(dest),'/inheritance:r','/grant:r',account+':(OI)(CI)F','*S-1-5-18:(OI)(CI)F'],capture_output=True)
            if acl.returncode:raise RuntimeError('Unable to restrict recovered sensitive data directory permissions')
    errors=[];observed={};manifest=[];started=time.time()
    proc=subprocess.Popen([args.age,'--decrypt','--identity',args.key],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
    def feed():
        try:
            for part in index['parts']:
                p=indexpath.parent/part['name'];h=hashlib.sha256();size=0
                if args.wait_for_parts:
                    deadline=time.time()+7200
                    while True:
                        ready=False
                        if p.is_file() and p.stat().st_size==part['size']:
                            check=hashlib.sha256()
                            with open(p,'rb') as f:
                                for block in iter(lambda:f.read(1024*1024),b''):check.update(block)
                            ready=check.hexdigest()==part['sha256']
                        if ready:break
                        if time.time()>deadline:raise RuntimeError('Timed out waiting for independently downloaded part: '+part['name'])
                        time.sleep(5)
                with open(p,'rb') as f:
                    for block in iter(lambda:f.read(1024*1024),b''):
                        h.update(block);size+=len(block);proc.stdin.write(block)
                if h.hexdigest()!=part['sha256'] or size!=part['size']:raise RuntimeError('Ciphertext part checksum mismatch: '+part['name'])
        except Exception as e:errors.append(str(e))
        finally:
            try:proc.stdin.close()
            except OSError:pass
    t=threading.Thread(target=feed);t.start()
    try:
        with zstd.ZstdDecompressor().stream_reader(proc.stdout) as stream,tarfile.open(fileobj=stream,mode='r|') as tar:
            for info in tar:
                rel=PurePosixPath(info.name)
                if rel.is_absolute() or '..' in rel.parts or any(':' in x for x in rel.parts):raise RuntimeError('Unsafe archive path')
                target=dest.joinpath(*rel.parts)
                if info.name=='MANIFEST.jsonl':
                    manifest=[json.loads(x) for x in tar.extractfile(info).read().decode('utf-8').splitlines() if x];continue
                if info.islnk():
                    source=PurePosixPath(info.linkname)
                    if source.is_absolute() or '..' in source.parts or info.linkname not in observed:raise RuntimeError('Unsafe archive hardlink')
                    observed[info.name]=observed[info.linkname]
                    if not args.verify_only:
                        target.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(dest.joinpath(*source.parts),target)
                elif info.isfile():
                    h=hashlib.sha256();n=0;f=tar.extractfile(info);out=None
                    if not args.verify_only:target.parent.mkdir(parents=True,exist_ok=True);out=open(target,'wb')
                    try:
                        for block in iter(lambda:f.read(1024*1024),b''):
                            h.update(block);n+=len(block)
                            if out:out.write(block)
                    finally:
                        if out:out.close()
                    observed[info.name]={'sha256':h.hexdigest(),'size':n}
                else:raise RuntimeError('Unsupported archive member type')
                if len(observed)%5000==0:print(json.dumps({'verified_members':len(observed)}),flush=True)
        t.join();code=proc.wait();err=proc.stderr.read().decode('utf-8','replace')
        if code or errors:raise RuntimeError('Decrypt pipeline failed: '+str(errors)+' '+err[-500:])
        for row in manifest:
            found=observed.get(row['archive_path'])
            if not found or found['sha256']!=row['sha256'] or found['size']!=row['size']:errors.append('Mismatch: '+row['archive_path'])
        if not manifest:errors.append('Missing internal manifest')
        result={'status':'pass' if not errors else 'fail','files':len(manifest),'verified_members':len(observed),'parts':len(index['parts']),'errors':errors,'destination':str(dest),'verify_only':args.verify_only,'elapsed_seconds':round(time.time()-started,2),'index_sha256':hashlib.sha256(indexpath.read_bytes()).hexdigest()}
        Path(args.report).write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8');print(json.dumps(result,ensure_ascii=False),flush=True)
        if errors:raise SystemExit(1)
    except BaseException:
        try:proc.kill()
        except OSError:pass
        raise

if __name__=='__main__':main()
