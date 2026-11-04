"""Start prepared AITOY restore databases, import dumps once, optionally start offline applications."""
import argparse,gzip,hashlib,json,os,subprocess,time
from pathlib import Path

def command(args,**kw):return subprocess.run(args,check=True,**kw)
def db_sql(container,query):
 shell='export MYSQL_PWD="$MYSQL_ROOT_PASSWORD"; exec mysql -uroot --batch --skip-column-names -e "$1"'
 return subprocess.check_output(['docker','exec',container,'sh','-c',shell,'sh',query],text=True)

def main():
 ap=argparse.ArgumentParser(description=__doc__)
 ap.add_argument('--destination',type=Path,required=True)
 ap.add_argument('--profile',choices=['primary','isolation'],default='primary')
 modes=ap.add_mutually_exclusive_group();modes.add_argument('--start-apps',action='store_true');modes.add_argument('--start-web-only',action='store_true')
 args=ap.parse_args()
 if os.name!='posix' or os.geteuid()!=0:raise SystemExit('Run this on Linux as root (sudo)')
 dest=args.destination.resolve();plan=json.loads((dest/'restore-plan.json').read_text());compose=dest/'compose.restore.json'
 if not plan['offline']:raise SystemExit('This tool only starts the offline verification configuration')
 if args.start_apps:
  available=int(next(x.split()[1] for x in Path('/proc/meminfo').read_text().splitlines() if x.startswith('MemAvailable:')))*1024
  if available<4*1024**3:raise SystemExit('Full app startup needs at least 4 GiB available headroom on the validation host')
 base=['docker','compose','-f',str(compose),'--profile',args.profile]
 selected=[s for s in plan['services'] if s['profile']==args.profile];databases=[s for s in selected if s['database']];redis=[s for s in selected if s['redis']]
 command(base+['up','-d','--pull','never',*[s['service'] for s in databases+redis]])
 capture=json.loads((dest/'state'/'capture-state.json').read_text());results=[]
 for service in databases:
  name='aitoy-restored-'+service['service'];marker=dest/(service['service']+'.imported.json')
  for _ in range(180):
   try:
    if db_sql(name,'SELECT 1').strip()=='1':break
   except subprocess.CalledProcessError:pass
   time.sleep(1)
  else:raise RuntimeError('Database did not initialize: '+name)
  source=next(d for d in capture['databases'] if d['container']==service['service']);dump=dest/'state'/source['dump']
  digest=hashlib.sha256(dump.read_bytes()).hexdigest()
  if digest!=source['dump_sha256']:raise RuntimeError('SQL dump checksum mismatch')
  if marker.exists():
   if json.loads(marker.read_text())['dump_sha256']!=digest:raise RuntimeError('Different database dump already imported; use a fresh restore directory')
  else:
   shell='export MYSQL_PWD="$MYSQL_ROOT_PASSWORD"; exec mysql -uroot --default-character-set=utf8mb4'
   p=subprocess.Popen(['docker','exec','-i',name,'sh','-c',shell],stdin=subprocess.PIPE)
   with gzip.open(dump,'rb') as f:
    for b in iter(lambda:f.read(1024*1024),b''):p.stdin.write(b)
   p.stdin.close()
   if p.wait():raise RuntimeError('Database import failed')
   marker.write_text(json.dumps({'dump_sha256':digest,'completed_utc':time.strftime('%Y-%m-%dT%H:%M:%SZ',time.gmtime())}),encoding='utf-8')
  expected=json.loads((dest/'state'/'metadata'/(service['service']+'-table-counts-before.json')).read_text())
  differences=[];checked=0
  for row in expected:
   if row['schema']=='mysql':continue
   query='SELECT COUNT(*) FROM `'+row['schema'].replace('`','``')+'`.`'+row['table'].replace('`','``')+'`;'
   value=int(db_sql(name,query).strip());checked+=1
   if value!=row['rows_before_dump']:differences.append({'schema':row['schema'],'table':row['table'],'expected':row['rows_before_dump'],'actual':value})
  if differences:
   (dest/(service['service']+'.row-count-differences.json')).write_text(json.dumps(differences,indent=2))
   raise RuntimeError('Restored business row counts differ; inspect the report before starting applications')
  tables=db_sql(name,"SELECT TABLE_SCHEMA,COUNT(*) FROM information_schema.tables WHERE TABLE_SCHEMA NOT IN ('information_schema','performance_schema','sys') GROUP BY TABLE_SCHEMA;")
  results.append({'service':service['service'],'schema_table_counts':tables,'business_tables_row_counts_verified':checked,'event_scheduler':db_sql(name,'SELECT @@event_scheduler').strip(),'dump_sha256':digest})
 apps=[s['service'] for s in selected if not s['database'] and not s['redis'] and (not args.start_web_only or s['service'].endswith('-web'))]
 if args.start_apps or args.start_web_only:command(base+['up','-d','--pull','never',*apps])
 report={'status':'database_import_completed','profile':args.profile,'offline':True,'databases':results,'apps_requested':apps if (args.start_apps or args.start_web_only) else [],'production_network_enabled':False,'retired_video_site_started':False}
 (dest/('restore-start-'+args.profile+'.json')).write_text(json.dumps(report,indent=2),encoding='utf-8');print(json.dumps(report))

if __name__=='__main__':main()
