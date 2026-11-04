"""Prepare an isolated Docker Compose restore from verified AITOY application/image archives."""
import argparse,hashlib,json,os,re,shutil,subprocess,tarfile
from pathlib import Path

def run(args,**kw):return subprocess.run(args,check=True,**kw)
def extract_application(archive,destination):
 # Native zstd plus Python standard library avoids adding packages to the source host.
 proc=subprocess.Popen(['zstd','-dc',str(archive)],stdout=subprocess.PIPE,stderr=subprocess.PIPE)
 try:
  with tarfile.open(fileobj=proc.stdout,mode='r|') as tar:
   for member in tar:
    path=Path(member.name)
    if path.is_absolute() or '..' in path.parts:raise RuntimeError('Unsafe archive path: '+member.name)
  while proc.stdout.read(1024*1024):pass
  code=proc.wait();error=proc.stderr.read().decode('utf-8','replace')
  if code:raise RuntimeError('Compressed application archive failed validation: '+error[-300:])
 except BaseException:
  proc.kill();raise
 run(['tar','--zstd','--xattrs','--acls','--numeric-owner','-xpf',str(archive),'-C',str(destination)])
def load_images(archive):
 z=subprocess.Popen(['zstd','-dc',str(archive)],stdout=subprocess.PIPE)
 docker=subprocess.Popen(['docker','load'],stdin=z.stdout);z.stdout.close()
 dc=docker.wait();zc=z.wait()
 if dc or zc:raise RuntimeError('Docker image load failed')

def main():
 ap=argparse.ArgumentParser(description=__doc__)
 ap.add_argument('--archives',type=Path,required=True,help='Directory produced by restore_cloud_archives.py')
 ap.add_argument('--destination',type=Path,required=True)
 ap.add_argument('--port-offset',type=int,default=20000,help='Safe default avoids old service ports during validation')
 ap.add_argument('--skip-image-load',action='store_true',help='For validation only when all preserved images already exist locally')
 args=ap.parse_args()
 if os.name!='posix' or os.geteuid()!=0:raise SystemExit('Prepare this application on Linux as root (sudo)')
 dest=args.destination.resolve()
 if dest==Path('/') or (dest.exists() and any(dest.iterdir())):raise SystemExit('Use a new empty restore destination')
 if not 0<=args.port_offset<=30000:ap.error('port-offset must be 0..30000')
 report=args.archives/'decryption-report.json'
 if not report.is_file() or json.loads(report.read_text())['status']!='pass':raise SystemExit('Run archive decryption/checksum verification first')
 dest.mkdir(parents=True,exist_ok=True);dest.chmod(0o700);state=dest/'state';state.mkdir()
 extract_application((args.archives/'application-state.tar.zst').resolve(),state)
 if not args.skip_image_load:load_images((args.archives/'docker-images.tar.zst').resolve())
 inventory=json.loads((state/'metadata'/'containers-original.json').read_text())
 capture=json.loads((state/'capture-state.json').read_text());images={r['container']:r['tag'] for r in capture['snapshots']}
 services={};networks={};plan=[]
 for c in inventory:
  name=c['Name'].lstrip('/');retired=c['State']['Status']!='running';profile='retired' if retired else ('isolation' if name.startswith('xiaozhi-iso-') else 'primary')
  config=c['Config'];host=c['HostConfig'];service={'image':images[name],'container_name':'aitoy-restored-'+name,'restart':'no','profiles':[profile]}
  for key,value in [('entrypoint',config.get('Entrypoint')),('command',config.get('Cmd')),('user',config.get('User')),('working_dir',config.get('WorkingDir'))]:
   if value:service[key]=value
  service['environment']={e.split('=',1)[0]:e.split('=',1)[1] for e in config.get('Env',[]) if '=' in e}
  if host.get('NanoCpus'):service['cpus']=host['NanoCpus']/1e9
  if host.get('LogConfig',{}).get('Type'):service['logging']={'driver':host['LogConfig']['Type'],'options':host['LogConfig'].get('Config') or {}}
  for source_key,target_key in [('Memory','mem_limit'),('MemorySwap','memswap_limit'),('PidsLimit','pids_limit')]:
   if host.get(source_key):service[target_key]=host[source_key]
  mounts=[];is_mysql='mysql' in config['Image'];is_redis='redis' in config['Image']
  for m in c['Mounts']:
   if m['Type']!='bind':raise RuntimeError('Unimplemented mount type must be reviewed: '+m['Type'])
   source=state/m['Source'].lstrip('/')
   if is_mysql and m['Destination']=='/var/lib/mysql':source=dest/'runtime'/name;source.mkdir(parents=True)
   if is_redis and m['Destination']=='/data':
    source=dest/'runtime'/name;source.mkdir(parents=True)
    snapshot=next(r for r in capture['redis'] if r['container']==name)
    shutil.copyfile(state/snapshot['rdb'],source/'dump.rdb')
   if not source.exists():raise RuntimeError('Restored bind source missing: '+str(source))
   # Business bind sources must not follow absolute links back into a source server workspace.
   if not source.resolve().is_relative_to(dest):raise RuntimeError('Bind source escapes fresh restore directory: '+str(source))
   mounts.append({'type':'bind','source':str(source),'target':m['Destination'],'read_only':not m['RW']})
  if mounts:service['volumes']=mounts
  if is_mysql:
   command=list(config.get('Cmd') or ['mysqld'])
   command += ['--event-scheduler=DISABLED','--skip-log-bin','--innodb-buffer-pool-size=64M','--performance-schema=OFF']
   service['command']=command
  if is_redis:
   command=list(config.get('Cmd') or ['redis-server'])
   if '--appendonly' in command:command[command.index('--appendonly')+1]='no'
   else:command+=['--appendonly','no']
   service['command']=command
  bindings=[]
  for container_port,entries in (host.get('PortBindings') or {}).items():
   target,protocol=container_port.split('/')
   for entry in entries or []:
    port=int(entry['HostPort'])+args.port_offset
    if port>65535:raise RuntimeError('Port offset exceeds range')
    bindings.append({'target':int(target),'published':str(port),'host_ip':'127.0.0.1','protocol':protocol})
  if bindings:service['ports']=bindings
  service['networks']={}
  for original,details in c['NetworkSettings']['Networks'].items():
   key=re.sub('[^a-zA-Z0-9_-]','_',original);networks[key]={'internal':True}
   aliases=[a for a in details.get('Aliases') or [] if not re.fullmatch('[0-9a-f]{12,64}',a)]
   service['networks'][key]={'aliases':aliases} if aliases else {}
  if not service['networks']:del service['networks']
  services[name]=service
  plan.append({'service':name,'profile':profile,'database':is_mysql,'redis':is_redis,'original_status':c['State']['Status'],'image':images[name]})
 compose={'name':'aitoy-preserved-restore','services':services,'networks':networks}
 def escape_compose(value):
  if isinstance(value,str):return value.replace('$','$$')
  if isinstance(value,list):return [escape_compose(v) for v in value]
  if isinstance(value,dict):return {k:escape_compose(v) for k,v in value.items()}
  return value
 compose=escape_compose(compose)
 path=dest/'compose.restore.json';path.write_text(json.dumps(compose,indent=2),encoding='utf-8');path.chmod(0o600)
 (dest/'restore-plan.json').write_text(json.dumps({'offline':True,'host_ports':'loopback only','source_date':'2026-11-04','services':plan,'database_import_required':True,'production_cutover_performed':False},indent=2),encoding='utf-8')
 run(['docker','compose','-f',str(path),'config','--quiet'])
 print('Prepared offline restore: '+str(dest));print('No containers have been started. Follow start_cloud_restore.py and CLOUD_RESTORE_20261104.md.')

if __name__=='__main__':main()
