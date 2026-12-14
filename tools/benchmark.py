#!/usr/bin/env python3
"""Run repeatable Release benchmark segments; no pip, downloads or game changes."""
import argparse,csv,datetime,hashlib,json,os,platform,re,statistics,subprocess,time
from pathlib import Path
CASES={
 'day':['--scenario','runway','--camera','chase','--time','14:00'],
 'dusk':['--scenario','runway','--camera','chase','--time','17:55'],
 'night':['--scenario','runway','--camera','chase','--time','22:00'],
 'night-rain':['--scenario','runway','--camera','chase','--time','22:00','--weather','rain','--seed','91'],
 'walk':['--scenario','hangar','--time','14:00'],
 'cruise':['--scenario','cruise','--camera','chase','--time','14:00'],
 'approach':['--scenario','approach','--camera','cockpit','--time','17:55'],
 'cockpit':['--aircraft','c182','--scenario','runway','--camera','cockpit','--time','14:00'],
 'cargo-night':['--aircraft','beluga','--scenario','runway','--camera','cockpit','--time','22:00']}
TARGETS={'software':{'fps':20,'p95_ms':50},'integrated_gpu':{'fps':30,'p95_ms':33.33},'dedicated_gpu':{'fps':60,'p95_ms':16.67}}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--binary',default='build/aerovista');p.add_argument('--output',default='benchmark-results');p.add_argument('--frames',type=int,default=180);p.add_argument('--quality',choices=['auto','low','balanced','high'],default='auto');p.add_argument('--size',default='1920x1080');p.add_argument('--render-scale',type=float);p.add_argument('--case',choices=CASES);p.add_argument('--full',action='store_true');p.add_argument('--no-adaptive',action='store_true');p.add_argument('--sync-stages',action='store_true',help='Diagnostic barriers; do not compare this mode with normal throughput');p.add_argument('--timeout',type=int,default=1800);a=p.parse_args()
 if not 30<=a.frames<=10000:p.error('--frames must be 30..10000')
 binary=Path(a.binary).resolve();out=Path(a.output).resolve();out.mkdir(parents=True,exist_ok=True)
 if not binary.is_file():p.error('Build the Release executable first: '+str(binary))
 names=[a.case]if a.case else list(CASES)if a.full else ['day','dusk','night','night-rain']
 results=[];system={'platform':platform.platform(),'cpu':platform.processor(),'logical_cpus':os.cpu_count(),'binary_sha256':hashlib.sha256(binary.read_bytes()).hexdigest()}
 if Path('/proc/cpuinfo').exists():
  for line in Path('/proc/cpuinfo').read_text().splitlines():
   if line.startswith('model name'):system['cpu']=line.split(':',1)[1].strip();break
 for name in names:
  prefix=out/name;cmd=[str(binary),'--hidden','--benchmark',str(a.frames),'--quality',a.quality,'--size',a.size,'--aircraft','b738','--profile',str(prefix)+'.csv','--log',str(prefix)+'.log']+CASES[name]
  if a.no_adaptive:cmd+=['--no-adaptive']
  if a.render_scale is not None:cmd+=['--render-scale',str(a.render_scale)]
  env=os.environ.copy()
  if a.sync_stages:env['AEROVISTA_PROFILE_SYNC']='1'
  else:env.pop('AEROVISTA_PROFILE_SYNC',None)
  start=time.monotonic();rss=0
  print('Running',name,flush=True)
  with Path(str(prefix)+'.console.txt').open('w')as console:
   proc=subprocess.Popen(cmd,stdout=console,stderr=subprocess.STDOUT,env=env)
   while proc.poll()is None:
    if time.monotonic()-start>a.timeout:proc.kill();proc.wait();raise RuntimeError(name+' timed out; inspect '+str(prefix)+'.log')
    try:
     status=Path('/proc/'+str(proc.pid)+'/status').read_text();m=re.search(r'VmRSS:\s+(\d+)',status)
     if m:rss=max(rss,int(m[1]))
    except OSError:pass
    time.sleep(.1)
  if proc.returncode:raise RuntimeError(name+' exited '+str(proc.returncode)+'; inspect '+str(prefix)+'.console.txt')
  log=Path(str(prefix)+'.log').read_text();match=re.search(r'BENCHMARK_RESULT (.+)',log)
  if not match or 'Clean shutdown:'not in log:raise RuntimeError(name+' has no complete benchmark result')
  if a.sync_stages and 'PROFILE_SYNC_STAGES:'not in log:raise RuntimeError('Binary lacks synchronized stage profiling; rebuild it first')
  fields=dict(re.findall(r'(\w+)=([^ ]+)',match.group(1)));rows=list(csv.DictReader(Path(str(prefix)+'.csv').open()))[30:];times=sorted(float(r['total_ms'])for r in rows)
  renderer=re.search(r'Renderer: (.+)',log).group(1)
  result={'case':name,'command':cmd,'returncode':0,'wall_seconds_including_startup':round(time.monotonic()-start,3),'peak_sampled_rss_mib':round(rss/1024,2)if rss else None,'renderer':renderer,'scene':fields['scene'],'quality':fields['quality'],'scale':float(fields['scale']),'measured_frames':len(times),'mean_ms':round(statistics.mean(times),3),'p95_ms':times[int((len(times)-1)*.95)],'p99_ms':times[int((len(times)-1)*.99)],'max_ms':max(times),'fps':round(1000/statistics.mean(times),3),'triangles':int(fields['triangles']),'draw_calls':int(fields['draw_calls']),'stage_means_ms':{k:round(statistics.mean(float(r[k])for r in rows),3)for k in rows[0]if k.endswith('_ms')},'sync_stages':a.sync_stages}
  results.append(result);Path(str(prefix)+'.json').write_text(json.dumps(result,indent=2)+'\n')
  report={'measured_at_utc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'method':'30 warm-up frames excluded; fixed simulation step per frame; VSync off; final glFinish includes completed GPU work. Stage timings are CPU submission times unless sync_stages=true. Startup and resident memory are separate.','system':system,'actual_measurements':results,'targets_not_measurements':TARGETS,'hardware_coverage':'Only the renderer strings above were measured. Other hardware remains unmeasured.'};(out/'summary.json').write_text(json.dumps(report,indent=2)+'\n')
  print(name+': '+str(result['fps'])+' FPS; p95 '+str(result['p95_ms'])+' ms; '+str(result['peak_sampled_rss_mib'])+' MiB; '+renderer,flush=True)
 print('Report:',out/'summary.json')
if __name__=='__main__':main()
