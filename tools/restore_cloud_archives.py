"""Download, checksum and decrypt the 2026-11-04 AITOY cloud archive. No deployment."""
import argparse,hashlib,json,shutil,subprocess,threading
from pathlib import Path

def sha(path):
 h=hashlib.sha256()
 with path.open('rb') as f:
  for b in iter(lambda:f.read(4*1024*1024),b''):h.update(b)
 return h.hexdigest()

def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--index',type=Path,required=True)
 p.add_argument('--identity',type=Path,required=True)
 p.add_argument('--destination',type=Path,required=True)
 p.add_argument('--age',default='age')
 p.add_argument('--gh',default='gh',help='GitHub CLI executable path if it is not on PATH')
 p.add_argument('--download',action='store_true',help='Use authenticated gh to download missing ciphertext parts')
 args=p.parse_args();index=json.loads(args.index.read_text(encoding='utf-8-sig'))
 if index.get('identity_included'):raise SystemExit('Invalid archive identity policy')
 if args.destination.exists() and any(args.destination.iterdir()):raise SystemExit('Use an empty destination directory')
 if not args.identity.is_file():raise SystemExit('Archive decryption identity is missing')
 args.destination.mkdir(parents=True,exist_ok=True)
 parts_dir=args.index.resolve().parent;results=[]
 for name,record in index['archives'].items():
  if Path(name).name!=name:raise RuntimeError('Unsafe archive filename')
  for part in record['parts']:
   filename=part['name']
   if Path(filename).name!=filename:raise RuntimeError('Unsafe part filename')
   path=parts_dir/filename
   if not path.exists() and args.download:
    subprocess.run([args.gh,'release','download',index['release_tag'],'--repo',index['repository'],'--pattern',filename,'--output',str(path)],check=True)
   if path.stat().st_size!=part['size'] or sha(path)!=part['sha256']:raise RuntimeError('Ciphertext checksum mismatch: '+filename)
  target=args.destination/name
  proc=subprocess.Popen([args.age,'--decrypt','--identity',str(args.identity),'-o',str(target)],stdin=subprocess.PIPE,stderr=subprocess.PIPE)
  errors=[]
  def feed():
   try:
    for part in record['parts']:
     with (parts_dir/part['name']).open('rb') as f:shutil.copyfileobj(f,proc.stdin,1024*1024)
    proc.stdin.close()
   except BaseException as e:errors.append(str(e));proc.kill()
  thread=threading.Thread(target=feed);thread.start();code=proc.wait();thread.join();error=proc.stderr.read().decode('utf-8','replace')
  if code or errors:raise RuntimeError('Decryption failed: '+name+' '+error[-300:]+' '+str(errors))
  if target.stat().st_size!=record['source_compressed_bytes'] or sha(target)!=record['source_compressed_sha256']:raise RuntimeError('Decrypted archive checksum mismatch: '+name)
  results.append({'archive':name,'sha256':sha(target),'parts':len(record['parts']),'status':'pass'});print('Verified '+name,flush=True)
 report={'status':'pass','archives':results,'deployment_performed':False}
 (args.destination/'decryption-report.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
 print('All archives decrypted and verified. Next read CLOUD_RESTORE_20261104.md.')

if __name__=='__main__':main()
