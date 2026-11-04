"""Probe the offline restored management web from its own internal Docker network."""
import argparse,json,re,subprocess
from pathlib import Path

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--destination',type=Path,required=True);p.add_argument('--profile',choices=['primary','isolation'],default='primary');args=p.parse_args()
 dest=args.destination.resolve();plan=json.loads((dest/'restore-plan.json').read_text())
 web=next(s['service'] for s in plan['services'] if s['profile']==args.profile and s['service'].endswith('-web'))
 name='aitoy-restored-'+web;info=json.loads(subprocess.check_output(['docker','inspect',name]))[0]
 network=next(iter(info['NetworkSettings']['Networks']))
 url='http://'+name+':8002/xiaozhi/ota/'
 cmd=['docker','run','--rm','--pull=never','--network',network,'--memory','64m','--entrypoint','sh','nginx:alpine','-c','wget -S -O /dev/null "$1"','sh',url]
 result=subprocess.run(cmd,capture_output=True,text=True)
 codes=[int(x) for x in re.findall(r'HTTP/\S+\s+(\d{3})',result.stderr)]
 report={'container':name,'container_health':info['State'].get('Health',{}).get('Status'),'request_network':network,'http_statuses':codes,'http_server_responded':bool(codes),'wget_exit':result.returncode,'public_network_required':False,'provider_api_called':False,'note':'An HTTP 4xx on an unauthenticated OTA request confirms route response, not full device acceptance. Docker internal networks may intentionally omit host port publication.'}
 (dest/('offline-web-check-'+args.profile+'.json')).write_text(json.dumps(report,indent=2),encoding='utf-8');print(json.dumps(report))
 if not codes:raise SystemExit(2)

if __name__=='__main__':main()
