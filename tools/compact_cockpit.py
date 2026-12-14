#!/usr/bin/env python3
"""Losslessly remove unused GLB accessor storage and duplicate embedded images."""
from aircraft_asset_tools import GLB,Writer
from pathlib import Path
import copy,hashlib,json
ROOT=Path(__file__).resolve().parents[1]
def compact():
 p=ROOT/'assets/models/b757/cockpit.glb';source=GLB(p);d=copy.deepcopy(source.d);before=p.stat().st_size
 image_map={};unique=[];seen={}
 for i,image in enumerate(d.get('images',[])):
  v=d['bufferViews'][image['bufferView']];data=source.b[v.get('byteOffset',0):v.get('byteOffset',0)+v['byteLength']];key=(image.get('mimeType'),hashlib.sha256(data).hexdigest())
  if key not in seen:seen[key]=len(unique);unique.append(image)
  image_map[i]=seen[key]
 d['images']=unique
 for t in d.get('textures',[]):t['source']=image_map[t['source']]
 used=set()
 for mesh in d['meshes']:
  for prim in mesh['primitives']:
   used.update(prim['attributes'].values())
   if 'indices'in prim:used.add(prim['indices'])
   for target in prim.get('targets',[]):used.update(target.values())
 for skin in d.get('skins',[]):
  if 'inverseBindMatrices'in skin:used.add(skin['inverseBindMatrices'])
 for animation in d.get('animations',[]):
  for sampler in animation['samplers']:used.update([sampler['input'],sampler['output']])
 accessors={old:new for new,old in enumerate(sorted(used))};d['accessors']=[d['accessors'][i]for i in sorted(used)]
 for mesh in d['meshes']:
  for prim in mesh['primitives']:
   prim['attributes']={k:accessors[v]for k,v in prim['attributes'].items()}
   if 'indices'in prim:prim['indices']=accessors[prim['indices']]
   for target in prim.get('targets',[]):
    for k,v in list(target.items()):target[k]=accessors[v]
 for skin in d.get('skins',[]):
  if 'inverseBindMatrices'in skin:skin['inverseBindMatrices']=accessors[skin['inverseBindMatrices']]
 for animation in d.get('animations',[]):
  for sampler in animation['samplers']:
   for k in ['input','output']:sampler[k]=accessors[sampler[k]]
 writer=Writer([]);writer.d=d;writer.d['bufferViews']=[];views={};unique_views={}
 def view(old):
  if old in views:return views[old]
  value=copy.deepcopy(source.d['bufferViews'][old]);data=source.b[value.get('byteOffset',0):value.get('byteOffset',0)+value['byteLength']];key=(hashlib.sha256(data).hexdigest(),value.get('byteStride'),value.get('target'))
  if key not in unique_views:
   n=writer.blob(data);writer.d['bufferViews'][n].update({k:v for k,v in value.items()if k not in ['buffer','byteOffset','byteLength']});unique_views[key]=n
  views[old]=unique_views[key];return views[old]
 for a in d['accessors']:
  a['bufferView']=view(a['bufferView'])
  if 'sparse'in a:
   for k in ['indices','values']:a['sparse'][k]['bufferView']=view(a['sparse'][k]['bufferView'])
 for image in d['images']:image['bufferView']=view(image['bufferView'])
 writer.write(p);data=json.loads((p.parent/'manifest.json').read_text());data['files']['cockpit.glb']=hashlib.sha256(p.read_bytes()).hexdigest();data['compact_cockpit']={'method':'Unused accessors removed; exact duplicate image/view bytes shared; geometry, UVs, normals, textures and rig preserved.','bytes':p.stat().st_size};(p.parent/'manifest.json').write_text(json.dumps(data,indent=2)+'\n');print('Cockpit:',before,'->',p.stat().st_size,'bytes')
if __name__=='__main__':compact()
