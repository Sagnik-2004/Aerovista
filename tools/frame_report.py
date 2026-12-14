#!/usr/bin/env python3
"""Summarise a --profile CSV with only Python's standard library."""
import argparse,csv,math,statistics
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('csv');p.add_argument('--warmup',type=int,default=30,help='Discard first N recorded frames (default 30)')
a=p.parse_args()
with open(a.csv,newline='') as f: rows=list(csv.DictReader(f))
rows=rows[max(0,a.warmup):]
if not rows: p.error('No samples after warmup; record a longer session or use --warmup 0')
def values(key):return [float(r[key]) for r in rows if math.isfinite(float(r[key])) and float(r[key])>=0]
def pct(v,q):
    v=sorted(v);return v[int((len(v)-1)*q)]
v=values('total_ms')
print(f'{len(rows)} measured frames | median {statistics.median(v):.2f} ms | p95 {pct(v,.95):.2f} ms | p99 {pct(v,.99):.2f} ms | max {max(v):.2f} ms')
print(f'Frames >33.3 ms: {sum(x>33.3 for x in v)} | >50 ms: {sum(x>50 for x in v)} | >100 ms: {sum(x>100 for x in v)}')
for key in ['events_ui_ms','simulation_ms','shadow_ms','world_ui_ms','present_ms','gpu_ms']:
    v=values(key)
    if v:print(f'{key:18} median {statistics.median(v):8.2f} | p99 {pct(v,.99):8.2f} | max {max(v):8.2f} ms')
print('Largest total-frame spikes (CPU segments; GPU result is delayed):')
for row in sorted(rows,key=lambda r:float(r['total_ms']),reverse=True)[:5]:
    keys=['events_ui_ms','simulation_ms','shadow_ms','world_ui_ms','present_ms'];largest=max(keys,key=lambda k:float(row[k]))
    print(f"  frame {row['frame']:>6}: {float(row['total_ms']):8.2f} ms; largest segment {largest}={float(row[largest]):.2f} ms")
print('CPU timings include driver blocking; present includes VSync. GPU timestamps are asynchronous, from an earlier completed frame. A steady average FPS can hide individual stalls.')
