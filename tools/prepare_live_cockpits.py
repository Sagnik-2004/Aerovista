#!/usr/bin/env python3
"""Bind the supplied 757 interior without replacing its mesh or recompressing images.
Run after prepare_aircraft_controls.py cockpit. Safe to rerun on a bound asset.
"""
from aircraft_asset_tools import *
import hashlib
ROOT=pathlib.Path(__file__).resolve().parents[1]
def prepare():
 folder=ROOT/'assets/models/b757';path=folder/'cockpit.glb';source=GLB(path)
 if source.d['asset'].get('extras',{}).get('liveCockpitVersion')==1:
  print('757 cockpit bindings already current');return
 writer=Writer(source.d['materials']);writer.d=copy.deepcopy(source.d);writer.b=bytearray(source.b);writer.origins={0:(0,0,0)}
 moving=collections.defaultdict(list)
 def binding(mat,p):
  x,y,z=p
  if mat in (28,55,56) and y>-.73 and -.78<z<-.50:
   if -.16<x<.20:return 'cockpit.yoke.captain'
   if .89<x<1.26:return 'cockpit.yoke.firstOfficer'
  if mat in (25,37,10) and -.715<y<-.55 and -.56<z<-.35:
   if .50<x<.566:return 'cockpit.throttle.left'
   if .567<x<.635:return 'cockpit.throttle.right'
  if mat in (37,10) and .745<x<.78 and -.84<y<-.80 and -.355<z<-.29:return 'cockpit.flaps'
  if mat in (37,10) and .34<x<.362 and -.86<y<-.82 and -.465<z<-.402:return 'cockpit.parkingBrake'
 for mesh in list(writer.d['meshes']):
  for prim in mesh['primitives']:
   a=prim['attributes'];ps=source.read(a['POSITION']);ns=source.read(a['NORMAL']);uv=source.read(a['TEXCOORD_0']);ids=[v[0]for v in source.read(prim['indices'])];static=[]
   for at in range(0,len(ids),3):
    tri=ids[at:at+3];mid=tuple(sum(ps[j][k]for j in tri)/3 for k in range(3));name=binding(prim.get('material',0),mid)
    if name:moving[name].append((name,prim.get('material',0),tuple((ps[j],ns[j],uv[j])for j in tri)))
    else:static.extend(tri)
   if len(static)!=len(ids):prim['indices']=writer.accessor(static,'SCALAR')
 pivots={'cockpit.yoke.captain':(.022,-.65,-.63),'cockpit.yoke.firstOfficer':(1.077,-.65,-.63),'cockpit.throttle.left':(.535,-.71,-.52),'cockpit.throttle.right':(.602,-.71,-.52),'cockpit.flaps':(.76,-.84,-.32),'cockpit.parkingBrake':(.351,-.86,-.436)}
 for name,tris in moving.items():writer.mesh(name,tris,pivots[name])
 def panel(name,x,y,w,h):
  mat=len(writer.d['materials']);writer.d['materials'].append({'name':'AeroVista.'+name,'doubleSided':True,'pbrMetallicRoughness':{'baseColorFactor':[.01,.02,.025,1],'metallicFactor':0,'roughnessFactor':.6}})
  # Source instrument panel tilts away at its upper edge. Stand 8 mm in front
  # of the printed screens to avoid coplanar depth flicker.
  def point(x,y):return(x,y,-.917-.268*(y+.65)+.008)
  positions=[point(x-w,y-h),point(x+w,y-h),point(x+w,y+h),point(x-w,y+h)];uv=[(0,1),(1,1),(1,0),(0,0)]
  tris=[('display',mat,tuple((positions[j],(0,.259, .966),uv[j])for j in t))for t in ((0,1,2),(0,2,3))];writer.mesh('cockpit.display.'+name+'.'+str(x),tris)
 for x in (.025,1.077):panel('PFD',x,-.555,.070,.055);panel('ND',x,-.707,.071,.067)
 panel('EICAS',.55,-.568,.082,.064);panel('Systems',.55,-.716,.082,.060)
 writer.d['asset'].setdefault('extras',{})['liveCockpitVersion']=1;writer.write(path)
 data=json.loads((folder/'manifest.json').read_text());data['files']['cockpit.glb']=hashlib.sha256(path.read_bytes()).hexdigest();data['live_cockpit_bindings']={'components':writer.meta,'notes':'Native upper yokes, paired throttles, flap and parking-brake handles; fitted teaching displays. Not a Boeing or Airbus avionics simulation.'};(folder/'manifest.json').write_text(json.dumps(data,indent=2)+'\n')
 print('757 live cockpit:', {name:len(tris)for name,tris in moving.items()},path.stat().st_size,flush=True)
if __name__=='__main__':prepare()
