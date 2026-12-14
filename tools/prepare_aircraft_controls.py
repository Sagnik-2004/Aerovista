#!/usr/bin/env python3
"""Prepare supplied aircraft with audited moving components and portable cockpits.
Requires assimp only to read the Etihad material palette. All runtime files are GLB.
"""
from aircraft_asset_tools import *
import zipfile,tempfile,subprocess,hashlib,re,sys,zlib
ROOT=pathlib.Path(__file__).resolve().parents[1]

def manifest(folder,source,writer,extra):
 files={p.name:hashlib.sha256(p.read_bytes()).hexdigest()for p in folder.glob('*.glb')}
 data={'sources':{n:hashlib.sha256((ROOT/n).read_bytes()).hexdigest()for n in source},'files':files,'components':writer.meta,**extra};(folder/'manifest.json').write_text(json.dumps(data,indent=2)+'\n')

def compact_png(data):
 chunks=[];idat=[];at=8
 while at<len(data):
  n=struct.unpack_from('>I',data,at)[0];kind=data[at+4:at+8];payload=data[at+8:at+8+n];at+=12+n
  if kind==b'IDAT':idat.append(payload)
  elif kind!=b'IEND':chunks.append((kind,payload))
 if not idat:return data
 chunks.append((b'IDAT',zlib.compress(zlib.decompress(b''.join(idat)),9)));chunks.append((b'IEND',b''))
 return data[:8]+b''.join(struct.pack('>I',len(p))+k+p+struct.pack('>I',zlib.crc32(k+p)&0xffffffff)for k,p in chunks)

def copy_images(writer,source,resize=False,size=2048):
 d=source.d
 for key in ['textures','samplers']: 
  if key in d:writer.d[key]=copy.deepcopy(d[key])
 writer.d['images']=[]
 with tempfile.TemporaryDirectory(prefix='av-cockpit-images-')as temporary:
  p=pathlib.Path(temporary)
  if resize:subprocess.run(['g++','-O2','-std=c++17','-I'+str(ROOT/'third_party/stb'),str(ROOT/'tools/resize_asset_image.cpp'),'-o',str(p/'resize')],check=True)
  for i,image in enumerate(d.get('images',[])):
   if 'bufferView'in image:
    view=d['bufferViews'][image['bufferView']];data=source.b[view.get('byteOffset',0):view.get('byteOffset',0)+view['byteLength']];mime=image['mimeType']
   else:data=source.external_images[i];mime='image/png'if data[:4]==b'\x89PNG'else'image/jpeg'
   if resize:
    (p/'input').write_bytes(data);subprocess.run([str(p/'resize'),str(p/'input'),str(p/'output.png'),str(size)],check=True);data=compact_png((p/'output.png').read_bytes());mime='image/png'
   writer.d['images'].append({'name':image.get('name','image'+str(i)),'mimeType':mime,'bufferView':writer.blob(data)})

def source_glb(archive,temporary):
 with zipfile.ZipFile(ROOT/archive)as z:
  path=pathlib.Path(temporary)/'source.glb';path.write_bytes(z.read(next(n for n in z.namelist()if n.endswith('.glb'))));return GLB(path)

def body_point(p,scale):return tuple(p[k]/scale[k]for k in range(3))

def wheel_mesh(writer,name,tris,parent):
 lo,hi=bounds(tris);pivot=tuple((a+b)/2 for a,b in zip(lo,hi));return writer.mesh(name,tris,pivot,parent)

def audit(writer,forbidden):
 for name in forbidden:
  row=writer.meta[name];assert row['max'][2]-row['min'][2]<14,('Moving gear contains long fuselage geometry',name,row)

def etihad():
 folder=ROOT/'assets/models/etihad';folder.mkdir(exist_ok=True)
 with tempfile.TemporaryDirectory(prefix='av-etihad-')as tmp:
  p=pathlib.Path(tmp)
  with zipfile.ZipFile(ROOT/'3d-model.obj.zip')as z:(p/'source.obj').write_bytes(z.read(z.namelist()[0]))
  with zipfile.ZipFile(ROOT/'3d-model.fbx.zip')as z:(p/'source.fbx').write_bytes(z.read(z.namelist()[0]))
  subprocess.run(['assimp','export',str(p/'source.fbx'),str(p/'flat.glb'),'-fglb2','-ptv','-jiv','-om'],check=True,stdout=subprocess.DEVNULL)
  palette=GLB(p/'flat.glb').d['materials'];source=list(obj_triangles(p/'source.obj'))
 mats={re.sub(r'\W','_',m['name']):i for i,m in enumerate(palette)}
 for name in sorted(set(m for _,m,_ in source)):
  if name not in mats:
   mats[name]=len(palette);palette.append({'name':name,'pbrMetallicRoughness':{'baseColorFactor':([.8,.02,.01,1]if name=='Color_A06'else[.04,.6,.08,1]if name=='Color_F16'else[.8,.79,.75,1])}})
 for m in palette:
  m.pop('extensions',None);pbr=m.setdefault('pbrMetallicRoughness',{});pbr.pop('baseColorTexture',None);pbr.update(roughnessFactor=.42,metallicFactor=.08)
  if 'Glass'in m['name']:m['alphaMode']='BLEND';pbr['baseColorFactor']=[.16,.23,.26,.08]
  if m['name']in['Material12','Material7','Material13']:pbr.update(baseColorFactor=[.28,.31,.34,1],metallicFactor=.65,roughnessFactor=.33);m.pop('alphaMode',None);m['doubleSided']=True
 metres=73/2879.9555;scale=(2.275,2.,1.844);cg=3.034*scale[1]
 def pos(p):return(-p[0]*metres,p[1]*metres-cg,-p[2]*metres)
 tris=[(g,mats[m],tuple((pos(v),(-n[0],n[1],-n[2]),uv)for v,n,uv in tri))for g,m,tri in source]
 bygroup=collections.defaultdict(list)
 for t in tris:bygroup[t[0]].append(t)
 writer=Writer(palette);writer.d['nodes'][0]['name']='Etihad A380'
 gears=collections.defaultdict(list);fans=collections.defaultdict(list);static=[];wing=[];tail=[];fin=[]
 for name,part in bygroup.items():
  number=int(name.split('_')[-1])if name.startswith('Group_')else -1
  if 110<=number<=189 or name in ['Component_8_001','Component_8_002']:
   lo,hi=bounds(part);mid=(lo[0]+hi[0])/2
   gear='gear.nose'if number in [110,111,112,114,115,117]else('gear.left'if mid< -3 else'gear.right'if mid>3 else'gear.body.left'if mid<0 else'gear.body.right')
   gears[gear].extend(part)
  elif 4<=number<=28:fans['fan.left'].extend(part)
  elif 31<=number<=55:fans['fan.outer.left'].extend(part)
  elif 58<=number<=82:fans['fan.right'].extend(part)
  elif 85<=number<=109:fans['fan.outer.right'].extend(part)
  elif name in ['Component_22_001','Component_22_003']:wing.extend(part)
  elif name in ['Component_27_001','Component_27_002']:tail.extend(part)
  elif name=='Group_001':fin.extend(part)
  else:static.extend(part)
 # Split only actual wing/stabiliser meshes; hull and belly faces stay in airframe.
 for side,sign in [('left',-1),('right',1)]:
  for kind,a,b in [('flap',5,25),('aileron',27,38)]:
   region=[((sign,0,0),b),((-sign,0,0),-a),((sign*.45,0,-1),5.58)]
   moving,wing=cut_region(wing,region);centre=sign*(a+b)/2;hinge=-5.58+.45*abs(centre);pivot=(centre,-.5+abs(centre)*.02,hinge)
   writer.mesh(kind+'.'+side,moving,pivot,rotation=yaw(-sign*math.atan(.45)))
  moving,tail=cut_region(tail,[((sign,0,0),16),((-sign,0,0),-1.2),((sign*.5,0,-1),-26)])
  writer.mesh('elevator.'+side,moving,(sign*9,2.25,30.5),rotation=yaw(-sign*math.atan(.5)))
 moving,fin=cut_region(fin,[((0,.45,-1),-24.78),((0,-1,0),-3)])
 writer.mesh('rudder',moving,(0,10,29.28),rotation=pitch(math.atan(.45)))
 static+=wing+tail+fin
 door=(-2.684,-.76,-30.25)
 opening,static=cut_region(static,[((1,0,0),door[0]+.22),((0,1,0),door[1]+1.91),((0,-1,0),-door[1]),((0,0,1),door[2]+.50),((0,0,-1),-door[2]+.50)])
 writer.mesh('door.forward.left',opening,(door[0],door[1],door[2]-.50));writer.mesh('airframe',static)
 for name,part in gears.items():
  lo,hi=bounds(part);pivot=((lo[0]+hi[0])/2,hi[1]-.05,(lo[2]+hi[2])/2)
  # Outer bogies fold around the top of their own strut, not the fuselage centre.
  groups=collections.defaultdict(list)
  for t in part:groups[t[0]].append(t)
  tyres=[];structure=[]
  for g,geometry in groups.items():
   l,h=bounds(geometry)
   if h[1]-l[1]<1.8 and h[1]<-cg+1.65 and any(palette[m].get("name")=="<Black>" or "Glass" in palette[m].get("name","") for _,m,_ in geometry):tyres.append((g,geometry))
   else:structure+=geometry
  parent=writer.mesh(name,structure or part,pivot)
  if structure:
   for i,(g,geometry)in enumerate(tyres):wheel_mesh(writer,'wheel.'+name[5:]+'.'+str(i),geometry,parent)
 for name,part in fans.items():
  lo,hi=bounds(part);writer.mesh(name,part,tuple((a+b)/2 for a,b in zip(lo,hi)))
 audit(writer,list(gears));writer.write(folder/'aircraft.glb')
 # Door sill is on the lower deck L1 aperture, measured from the source skin.
 door=(-2.684,-.76,-30.25);eye=(-.76,1.0,-32.4)
 manifest(folder,['3d-model.obj.zip','3d-model.fbx.zip'],writer,{'model_space':'physical metres relative to CG','body_scale':scale,'door_body':body_point(door,scale),'eye_body':body_point(eye,scale),'length_m':73,'span_m':79.547,'native_cockpit':'Exterior glazing only; no instrumented interior in the supplied exterior.'})
 print('Etihad prepared:',len(tris),'source triangles',len(writer.meta),'rigged components',flush=True)

def boeing757():
 folder=ROOT/'assets/models/b757';folder.mkdir(exist_ok=True)
 with tempfile.TemporaryDirectory(prefix='av-757-')as temporary:source=source_glb('boeing-757.zip',temporary)
 raw=list(source.triangles());lo,hi=bounds(raw);metres=47.32/(hi[2]-lo[2]);centre=tuple((a+b)/2 for a,b in zip(lo,hi));scale=(1.08,1.30,1.20);cg=3.034*scale[1]
 tris=[(g,m,tuple(((-(p[0]-centre[0])*metres,(p[1]-lo[1])*metres-cg,-(p[2]-centre[2])*metres),(-n[0],n[1],-n[2]),uv)for p,n,uv in tri))for g,m,tri in raw]
 parts=components(tris);writer=Writer(source.d['materials']);writer.d['nodes'][0]['name']='Boeing 757-200';copy_images(writer,source)
 gears=collections.defaultdict(list);wheels=collections.defaultdict(list);fans=collections.defaultdict(list);static=[];fixed=[];stabilisers=[]
 for part in parts:
  lo,hi=bounds(part);mid=tuple((a+b)/2 for a,b in zip(lo,hi));height=hi[1]-lo[1]
  # Audit whole connected components: a shell extending along the aircraft can
  # never enter a gear group even if its lower vertices overlap a wheel bay.
  if hi[2]<-17 and hi[1]<3.5-cg and abs(mid[0])<.7 and hi[2]-lo[2]<2:
   if hi[1]<1.05-cg:wheels['gear.nose'].append(part)
   else:gears['gear.nose']+=part
  elif lo[2]>-.5 and hi[2]<2 and hi[1]<3.6-cg and 1.3<abs(mid[0])<4.5:
   name='gear.left'if mid[0]<0 else'gear.right'
   if hi[1]<1.05-cg:wheels[name].append(part)
   else:gears[name]+=part
  elif lo[2]>15 and hi[1]<6.1-cg and hi[2]-lo[2]>4 and abs(mid[0])>1:stabilisers+=part
  elif lo[2]>-6.5 and hi[2]<-5.0 and hi[1]<3.2-cg and lo[1]>.9-cg and abs(mid[0])>5.5:
   fans['fan.left'if mid[0]<0 else'fan.right']+=part
  elif 5.4<abs(mid[0])<8.1 and hi[2]<2 and hi[1]<4.1-cg:fixed+=part
  elif abs(mid[0])>3 and hi[0]-lo[0]<1 and hi[2]-lo[2]>1 and hi[1]<4.5-cg:fixed+=part
  else:static+=part
 for side,sign in [('left',-1),('right',1)]:
  for kind,a,b in [('flap',4.7,11.5),('aileron',12,18.5)]:
   # Hinge follows the swept trailing edge. Only material outside the fuselage
   # and above the engine nacelles is eligible for a wing control surface.
   planes=[((sign,0,0),b),((-sign,0,0),-a),((sign*.27,0,-1),1.2),((0,-1,0),cg-3.15)]
   moving,static=cut_region(static,planes);x=sign*(a+b)/2;z=-1.2+.27*abs(x)
   writer.mesh(kind+'.'+side,moving,(x,3.6-cg,z),rotation=yaw(-sign*math.atan(.27)))
  moving,stabilisers=cut_region(stabilisers,[((sign,0,0),8),((-sign,0,0),-1),((sign*.5,0,-1),-18.2)])
  writer.mesh('elevator.'+side,moving,(sign*4.5,5.1-cg,20.45),rotation=yaw(-sign*math.atan(.5)))
 moving,static=cut_region(static,[((1,0,0),.6),((-1,0,0),.6),((0,-1,0),cg-7),((0,.2,-1),-19.0-.2*cg)])
 writer.mesh('rudder',moving,(0,9.2-cg,20.84),rotation=pitch(math.atan(.2)))
 static+=stabilisers+fixed
 door=(-1.7924,-.02,-18.52)
 opening,static=cut_region(static,[((1,0,0),door[0]+.20),((0,1,0),door[1]+1.75),((0,-1,0),-door[1]),((0,0,1),door[2]+.38),((0,0,-1),-door[2]+.38)])
 writer.mesh('door.forward.left',opening,(door[0],door[1],door[2]-.38));writer.mesh('airframe',static)
 for name,part in gears.items():
  lo,hi=bounds(part);pivot=(0 if name=='gear.nose'else(-3 if name=='gear.left'else 3),hi[1],-18 if name=='gear.nose'else.75)
  parent=writer.mesh(name,part,pivot)
  for i,geometry in enumerate(wheels[name]):wheel_mesh(writer,'wheel.'+name[5:]+'.'+str(i),geometry,parent)
 for name,part in fans.items():
  lo,hi=bounds(part);writer.mesh(name,part,tuple((a+b)/2 for a,b in zip(lo,hi)))
 audit(writer,list(gears));writer.write(folder/'aircraft.glb')
 # Source doors sit immediately behind the cockpit, not at the 737's L1 point.
 door=(-1.7924,-.02,-18.52);eye=(-.55,1.15,-20.6)
 manifest(folder,['boeing-757.zip'],writer,{'model_space':'physical metres relative to CG','body_scale':scale,'door_body':body_point(door,scale),'eye_body':body_point(eye,scale),'length_m':47.32,'span_m':37.758})
 print('757 prepared:',len(tris),'source triangles',len(writer.meta),'rigged components',flush=True)

def cockpit():
 folder=ROOT/'assets/models/b757';folder.mkdir(exist_ok=True)
 with tempfile.TemporaryDirectory(prefix='av-757-cockpit-')as temporary:source=source_glb('boeing-757-200-icelandair-cockpit.zip',temporary)
 # Source meshes are already Y-up; obsolete empty transform nodes are omitted.
 eye=(-.55,-4.5,-25.65);tris=[(g,m,tuple((tuple(p[k]-eye[k]for k in range(3)),n,uv)for p,n,uv in tri))for g,m,tri in source.triangles()]
 materials=copy.deepcopy(source.d['materials'])
 def flatten_uv(value):
  if isinstance(value,dict):
   if 'texCoord'in value:value['texCoord']=0
   for child in value.values():flatten_uv(child)
  elif isinstance(value,list):
   for child in value:flatten_uv(child)
 flatten_uv(materials)
 for m in materials:
  if 'glass'in m.get('name','').lower():m['alphaMode']='BLEND';m.setdefault('pbrMetallicRoughness',{})['baseColorFactor']=[.7,.8,.9,.07]
 writer=Writer(materials);writer.d['nodes'][0]['name']='Supplied 757 cockpit / seated captain';copy_images(writer,source,True)
 writer.mesh('cockpit',tris);writer.write(folder/'cockpit.glb')
 assert(folder/'cockpit.glb').stat().st_size<64*1024*1024
 data=json.loads((folder/'manifest.json').read_text());data['sources']['boeing-757-200-icelandair-cockpit.zip']=hashlib.sha256((ROOT/'boeing-757-200-icelandair-cockpit.zip').read_bytes()).hexdigest();data['files']['cockpit.glb']=hashlib.sha256((folder/'cockpit.glb').read_bytes()).hexdigest();data['cockpit_source_eye']=eye;data['cockpit_triangles']=len(tris);(folder/'manifest.json').write_text(json.dumps(data,indent=2)+'\n')
 print('Cockpit prepared:',len(tris),'triangles', (folder/'cockpit.glb').stat().st_size,'bytes',flush=True)
 from prepare_live_cockpits import prepare
 prepare()
 from compact_cockpit import compact
 compact()

def parked757():
 # Merge bind-pose batches and collapse detail below a 12cm cell for distant
 # static stands. The flyable aircraft and nearby stands retain the full rig.
 folder=ROOT/'assets/models/b757';source=GLB(folder/'aircraft.glb');writer=Writer(source.d['materials']);copy_images(writer,source)
 triangles=[];cell=.12
 for group,mat,tri in source.triangles():
  points=[tuple(round(x/cell)*cell for x in v[0])for v in tri]
  a=[points[1][k]-points[0][k]for k in range(3)];b=[points[2][k]-points[0][k]for k in range(3)]
  cross=(a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
  if sum(x*x for x in cross)<1e-12:continue
  triangles.append(('parked',mat,tuple((points[k],tri[k][1],tri[k][2])for k in range(3))))
 writer.mesh('parked',triangles);writer.write(folder/'parked.glb')
 data=json.loads((folder/'manifest.json').read_text());data['files']['parked.glb']=hashlib.sha256((folder/'parked.glb').read_bytes()).hexdigest();data['parked_lod']={'triangles':len(triangles),'cell_metres':cell,'maximum_vertex_displacement_metres':math.sqrt(3)*cell/2};(folder/'manifest.json').write_text(json.dumps(data,indent=2)+'\n')
 print('Parked 757:',len(triangles),'triangles',flush=True)

if __name__=='__main__':
 for task in sys.argv[1:]or['etihad','757','cockpit','parked']:{'etihad':etihad,'757':boeing757,'cockpit':cockpit,'parked':parked757}[task]()
