#!/usr/bin/env python3
"""Offline AC3D -> GLB adapter for the pinned GPL FlightGear 737 source.
Usage: python3 tools/prepare_transport.py SOURCE_REPO assets/models/b738
Requires numpy/Pillow only on the asset-preparation machine, not at runtime.
The full corresponding inputs are shipped as source.tar.gz beside the GLBs.
"""
import sys,pathlib,shlex,struct,json,io,tarfile,math,hashlib
import numpy as np
from PIL import Image
SRC=pathlib.Path(sys.argv[1]).resolve();OUT=pathlib.Path(sys.argv[2]);OUT.mkdir(parents=True,exist_ok=True)
M=SRC/'Models';used=set();stats={};PERM=np.array([[0,1,0],[0,0,1],[1,0,0]],float)
class AC:
 def __init__(self,path):
  used.add(path);self.path=path;self.lines=path.read_text(errors='replace').splitlines();self.i=1;self.materials=[]
  while self.i<len(self.lines) and self.lines[self.i].startswith('MATERIAL'):
   t=shlex.split(self.lines[self.i]);self.i+=1
   def v(k,n):j=t.index(k)+1;return list(map(float,t[j:j+n]))
   self.materials.append({'name':t[1],'rgb':v('rgb',3),'emit':v('emis',3),'shi':v('shi',1)[0],'alpha':1-v('trans',1)[0]})
  self.objects=[];self.obj(np.eye(4))
 def line(self):
  t=shlex.split(self.lines[self.i]);self.i+=1;return t
 def obj(self,parent):
  t=self.line();assert t[0]=='OBJECT',t
  name=t[1];loc=np.zeros(3);rot=np.eye(3);verts=[];faces=[];tex=None;rep=[1,1];off=[0,0]
  while self.i<len(self.lines):
   t=self.line()
   if not t:continue
   k=t[0]
   if k=='name':name=t[1]
   elif k=='loc':loc=np.array(list(map(float,t[1:])))
   elif k=='rot':rot=np.array(list(map(float,t[1:]))).reshape(3,3)
   elif k=='texture':tex=t[1]
   elif k=='texrep':rep=list(map(float,t[1:]))
   elif k=='texoff':off=list(map(float,t[1:]))
   elif k=='data':self.i+=1
   elif k=='numvert':verts=[list(map(float,self.line())) for _ in range(int(t[1]))]
   elif k=='numsurf':
    for _ in range(int(t[1])):
     t=self.line();assert t[0]=='SURF',t;flags=int(t[1],16);mat=0;t=self.line()
     if t[0]=='mat':mat=int(t[1]);t=self.line()
     assert t[0]=='refs',t
     refs=[self.line() for _ in range(int(t[1]))]
     if (flags&15)==0 and len(refs)>=3:faces.append((flags,mat,[(int(r[0]),float(r[1])*rep[0]+off[0],float(r[2])*rep[1]+off[1]) for r in refs]))
   elif k=='kids':
    tr=np.eye(4);tr[:3,:3]=rot;tr[:3,3]=loc;world=parent@tr
    if verts:self.objects.append((name,(world@np.column_stack((verts,np.ones(len(verts)))).T).T[:,:3],faces,tex))
    for _ in range(int(t[1])):self.obj(world)
    return

def transform(x=0,y=0,z=0,pitch=0):
 a=math.radians(pitch);r=np.array([[math.cos(a),0,math.sin(a)],[0,1,0],[-math.sin(a),0,math.cos(a)]]);t=np.eye(4);t[:3,:3]=r;t[:3,3]=[x,y,z];return t

def door_opening(triangle):
 # Subtract the measured L1 doorway from the fuselage skin. The separate door
 # closes this aperture in flight; opening it reveals a real hole, not a decal.
 if any(v[0]>-1.1 for v in triangle):return [triangle]
 pending=[triangle];kept=[]
 for axis,limit,sign in [(1,.110152,1),(1,1.74887,-1),(2,-15.070358,1),(2,-14.070621,-1)]:
  following=[]
  for polygon in pending:
   inside=[];outside=[]
   for a,b in zip(polygon,polygon[1:]+polygon[:1]):
    da=(a[axis]-limit)*sign;db=(b[axis]-limit)*sign
    (inside if da>=0 else outside).append(a)
    if (da>=0)!=(db>=0):
     cut=a+(b-a)*(da/(da-db));inside.append(cut);outside.append(cut)
   if len(outside)>=3:kept.append(outside)
   if len(inside)>=3:following.append(inside)
  pending=following
 return [[polygon[0],polygon[i],polygon[i+1]] for polygon in kept for i in range(1,len(polygon)-1)]

class GLB:
 def __init__(self):
  self.d={'asset':{'version':'2.0','generator':'AeroVista AC3D preparation adapter'},'scene':0,'scenes':[{'nodes':[]}],'nodes':[],'meshes':[],'materials':[],'accessors':[],'bufferViews':[],'buffers':[],'images':[],'textures':[],'samplers':[{'wrapS':10497,'wrapT':10497,'minFilter':9987,'magFilter':9729}]};self.b=bytearray();self.mats={};self.imgs={};self.groups={};self.bounds={}
 def blob(self,b):
  while len(self.b)%4:self.b.append(0)
  i=len(self.d['bufferViews']);self.d['bufferViews'].append({'buffer':0,'byteOffset':len(self.b),'byteLength':len(b)});self.b.extend(b);return i
 def accessor(self,a,typ):
  a=np.asarray(a);component=5126 if a.dtype.kind=='f' else 5125;a=a.astype('<f4' if component==5126 else '<u4');v=self.blob(a.tobytes());r={'bufferView':v,'componentType':component,'count':len(a),'type':typ}
  if typ=='VEC3':r.update(min=a.min(axis=0).tolist(),max=a.max(axis=0).tolist())
  i=len(self.d['accessors']);self.d['accessors'].append(r);return i
 def material(self,mat,tex,basepath):
  key=(tuple(mat['rgb']),mat['shi'],mat['alpha'],tex)
  if key in self.mats:return self.mats[key]
  # Tiny bright instrument pieces remain dim until illuminated by the environment.
  m={'name':mat['name'],'doubleSided':True,'pbrMetallicRoughness':{'baseColorFactor':mat['rgb']+[mat['alpha']],'metallicFactor':0,'roughnessFactor':max(.15,math.sqrt(2/(mat['shi']+2)))}}
  if mat['alpha']<.99:m['alphaMode']='BLEND'
  if tex:
   path=(basepath/tex).resolve()
   if not path.exists():path=next((p for p in M.rglob('*') if p.name.lower()==path.name.lower()),None)
   if path and path.exists():
    used.add(path);k=str(path)
    if k not in self.imgs:
     im=Image.open(path).convert('RGBA');im.thumbnail((1024,1024));mem=io.BytesIO();im.save(mem,format='PNG');idx=len(self.d['images']);self.d['images'].append({'name':path.name,'bufferView':self.blob(mem.getvalue()),'mimeType':'image/png'});self.d['textures'].append({'source':idx,'sampler':0});self.imgs[k]=idx
    m['pbrMetallicRoughness']['baseColorTexture']={'index':self.imgs[k]}
  i=len(self.d['materials']);self.d['materials'].append(m);self.mats[key]=i;return i
 def add(self,filename,tr=np.eye(4),classify=None):
  ac=AC(M/filename)
  for name,vs,faces,tex in ac.objects:
   native=vs@np.array([[1,0,0],[0,0,-1],[0,1,0]],float).T
   vs=(tr@np.column_stack((native,np.ones(len(vs)))).T).T[:,:3]@PERM.T
   if filename=='nosegear.ac':vs[:,1]-=.165124
   rig,pivot=classify(name,vs) if classify else ('static',np.zeros(3))
   self.bounds.setdefault(rig,[]).extend(vs.tolist());vs=vs-pivot
   smooth=np.zeros_like(vs);triangles=[]
   for flags,mi,refs in faces:
    for i in range(1,len(refs)-1):
     r=[refs[0],refs[i],refs[i+1]];a,b,c=[vs[k[0]] for k in r];n=np.cross(b-a,c-a);length=np.linalg.norm(n)
     if length<1e-12:continue
     n/=length;triangles.append((flags,mi,r,n))
     if flags&16:
      for rr in r:smooth[rr[0]]+=n
   norm=np.linalg.norm(smooth,axis=1);smooth/=np.maximum(norm[:,None],1e-12)
   for flags,mi,refs,n in triangles:
    material=self.material(ac.materials[mi],tex,(M/filename).parent)
    if 'screen' in name.lower() and any(k in filename for k in ['/PFD/','/ND/','/EICAS/']):
     label='PFD' if '/PFD/' in filename else 'ND' if '/ND/' in filename else 'EICAS'
     livekey=('live',label)
     if livekey not in self.mats:
      self.mats[livekey]=len(self.d['materials']);self.d['materials'].append({'name':'AeroVista.'+label,'doubleSided':True,'pbrMetallicRoughness':{'baseColorFactor':[1,1,1,1],'metallicFactor':0,'roughnessFactor':1}})
     material=self.mats[livekey]
    key=(rig,tuple(pivot),material);arr=self.groups.setdefault(key,[])
    triangle=[np.array([*vs[idx],*(smooth[idx] if flags&16 else n),u,1-v]) for idx,u,v in refs]
    for tri in door_opening(triangle) if filename=='737-800.ac' and name=='fuselage' else [triangle]:
     for vertex in tri:arr.append(vertex.tolist())
 def save(self,path):
  tris=0
  for (name,pivot,mat),vertices in self.groups.items():
   a=np.array(vertices,dtype=np.float32);pr={'attributes':{'POSITION':self.accessor(a[:,:3],'VEC3'),'NORMAL':self.accessor(a[:,3:6],'VEC3'),'TEXCOORD_0':self.accessor(a[:,6:8],'VEC2')},'indices':self.accessor(np.arange(len(a),dtype=np.uint32),'SCALAR'),'material':mat}
   mesh=len(self.d['meshes']);self.d['meshes'].append({'primitives':[pr]});node=len(self.d['nodes']);self.d['nodes'].append({'name':name,'mesh':mesh,'translation':list(pivot)});self.d['scenes'][0]['nodes'].append(node);tris+=len(a)//3
  self.d['buffers']=[{'byteLength':len(self.b)}];j=json.dumps(self.d,separators=(',',':')).encode();j+=b' '*((-len(j))%4);self.b.extend(b'\0'*((-len(self.b))%4));total=12+8+len(j)+8+len(self.b)
  path.write_bytes(struct.pack('<III',0x46546c67,2,total)+struct.pack('<II',len(j),0x4e4f534a)+j+struct.pack('<II',len(self.b),0x004e4942)+self.b)
  stats[path.name]={'triangles':tris,'vertices':tris*3,'draw_primitives':len(self.d['meshes']),'bytes':total,'bounds':{k:[np.min(v,axis=0).tolist(),np.max(v,axis=0).tolist()] for k,v in self.bounds.items()},'sha256':hashlib.sha256(path.read_bytes()).hexdigest()};print(path,tris,'triangles',total,'bytes',flush=True)

# Native FlightGear coordinates: X aft, Y right, Z up. Convert to +X right,+Y up,+Z aft.
def exterior_rig(file):
 def f(n,v):
  p=np.zeros(3);side='left' if file=='LWing.ac' else 'right'
  if file=='737-800.ac' and n in ['doorLF','doorLF.001']:
   return 'door.forward.left',np.array([-1.817372,.110152,-15.070358])
  if file in ['LWing.ac','RWing.ac']:
   s=-1 if side=='left' else 1
   if 'aileron' in n.lower():return 'aileron.'+side,np.array([s*10.58,.42,2.46])
   if 'flap' in n.lower() and 'fair' not in n.lower():return 'flap.'+side,np.array([s*6.,-.19,.68])
   if any(t in n.lower() for t in ['strut','mglh','mgrh','sidestrut','geardoor','gdmid','gdouter','mgdouter']):return 'gear.'+side,np.array([s*2.8,-.4,1.4])
   if n in ['fan','fan2']:return 'fan.'+side,np.array([s*5.4,-1.2,-5.2])
  if file=='HorzStab.ac' and 'elevator' in n:return 'elevator.'+('left' if n.startswith('lh') else 'right'),np.array([-2. if n.startswith('lh') else 2.,1.64,17.13])
  if file=='VertStab.ac' and 'rudder' in n:return 'rudder',np.array([0,2.4,15.8])
  if file=='nosegear.ac':return 'gear.nose',np.array([0,-1.22,-15.5])
  return 'static',p
 return f
ext=GLB()
for file in ['737-800.ac','LWing.ac','RWing.ac','HorzStab.ac','VertStab.ac','nosegear.ac','winglet.ac']:ext.add(file,classify=exterior_rig(file))
ext.save(OUT/'exterior.glb')
cock=GLB();base=transform(x=-18.32)
cock.add('cockpit.ac',base);cock.add('flightdesk.ac',base@transform(x=.430,z=.91,pitch=-15));cock.add('pedestal.ac',base@transform(x=.115,z=-.075));cock.add('pedals.ac',base@transform(x=.43,y=-.53,z=.315));cock.add('pedals.ac',base@transform(x=.43,y=.48,z=.315))
# The overhead shell is already in cockpit.ac. Add the local MCP at the flightdesk offset.
if (M/'Instruments/autopilot-panel.ac').exists():cock.add('Instruments/autopilot-panel.ac',base@transform(x=.430,z=.91,pitch=-15)@transform(x=.130,y=-.004,z=.153))
panel=base@transform(x=.430,z=.91,pitch=-15)
for y in [-.532,.489]:cock.add('Instruments/PFD/EFIS.ac',panel@transform(x=-.026,y=y,z=-.062))
for name,y in [('nd_l',-.318),('nd_r',.275)]:cock.add('Instruments/ND/'+name+'.ac',panel@transform(x=-.026,y=y,z=-.062))
cock.add('Instruments/EICAS/EFIS.ac',panel@transform(x=-.026,y=.002,z=-.062))
for file,z in [('att-ball',.052),('standby-asi',-.035),('vor',-.123)]:cock.add('Instruments/STANDBY/'+file+'.ac',panel@transform(x=-.045,y=-.156,z=z))
cock.save(OUT/'cockpit.glb')
(OUT/'preparation.json').write_text(json.dumps({'source':'https://github.com/soitanen/737-800','commit':'5faef486500aba227804b59b014faf9619e3a18d','licence':'GPL-2.0','pilot_eye_body_m':[-.51,1.28,-17.18],'changes':'AC3D converted to GLB, native axis conversion, grouped rigid parts and approximate pivots, PNG maps capped at 1024, AC UV v flipped. FlightGear systems/scripts not executed.','files':stats},indent=2))
for p in SRC.rglob('*.xml'):
 if p.parent==M or p.parent==SRC:used.add(p)
for name in ['LICENSE','README.md','738-set.xml']:
 if (SRC/name).exists():used.add(SRC/name)
with tarfile.open(OUT/'source.tar.gz','w:gz') as t:
 for p in sorted(used):t.add(p,arcname='737-800/'+str(p.relative_to(SRC)))
(OUT/'LICENSE.txt').write_bytes((SRC/'LICENSE').read_bytes())
