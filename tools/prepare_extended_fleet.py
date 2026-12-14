#!/usr/bin/env python3
"""Prepare supplied C182, MiG-29 and Beluga; runtime uses only bundled GLBs."""
from aircraft_asset_tools import *
from prepare_aircraft_controls import copy_images,body_point
import zipfile,tempfile,subprocess,hashlib,re,sys
ROOT=pathlib.Path(__file__).resolve().parents[1]

def materials(source):
 mats=copy.deepcopy(source.d['materials'])
 def uv(v):
  if isinstance(v,dict):
   if 'texCoord'in v:v['texCoord']=0
   for x in v.values():uv(x)
  elif isinstance(v,list):
   for x in v:uv(x)
 uv(mats)
 for m in mats:
  name=m.get('name','').lower();p=m.setdefault('pbrMetallicRoughness',{})
  if 'hud'in name:m['name']='AeroVista.FighterHUD';m['alphaMode']='BLEND';p['baseColorFactor']=[.08,.6,.15,.15];m['doubleSided']=True
  elif 'glass'in name or 'windshield'in name:m['alphaMode']='BLEND';p['baseColorFactor']=[.35,.43,.48,.15];m['doubleSided']=True
  elif 'blades'in name:m['doubleSided']=True;p['metallicFactor']=.5;p['roughnessFactor']=.36
  elif not any(w in name for w in ['rubber','tire','tyre','gauge','int1','int2']):p['metallicFactor']=max(.15,p.get('metallicFactor',0));p['roughnessFactor']=max(.28,min(.6,p.get('roughnessFactor',.4)))
 return mats

def images(writer,source,name,archive):
 target=ROOT/'assets/models'/name/'aircraft.glb';meta=target.parent/'manifest.json'
 if target.exists()and meta.exists()and json.loads(meta.read_text()).get('sources',{}).get(archive)==hashlib.sha256((ROOT/archive).read_bytes()).hexdigest():
  copy_images(writer,GLB(target),False)
 else:copy_images(writer,source,True)

def finish(name,archive,source,writer,scale,eye,door,extra={}):
 folder=ROOT/'assets/models'/name;writer.write(folder/'aircraft.glb')
 data={'sources':{archive:hashlib.sha256((ROOT/archive).read_bytes()).hexdigest()},'files':{'aircraft.glb':hashlib.sha256((folder/'aircraft.glb').read_bytes()).hexdigest()},'components':writer.meta,'body_scale':scale,'eye_body':body_point(eye,scale),'door_body':body_point(door,scale),**extra}
 (folder/'manifest.json').write_text(json.dumps(data,indent=2)+'\n');print(name,len(writer.b),len(writer.meta),'components',flush=True)

def centre(part):
 lo,hi=bounds(part);return tuple((a+b)/2 for a,b in zip(lo,hi))
def axis_rotation(base,axis):
 length=math.sqrt(sum(v*v for v in axis));axis=tuple(v/length for v in axis);dot=sum(a*b for a,b in zip(base,axis));w=math.sqrt((1+dot)*2)
 cross=(base[1]*axis[2]-base[2]*axis[1],base[2]*axis[0]-base[0]*axis[2],base[0]*axis[1]-base[1]*axis[0])
 return tuple(v/w for v in cross)+(w/2,)

def align_tyre(tris):
 # The source has baked folded axles. Recover the narrow principal axis of
 # each individual tyre, then align it with the aircraft's transverse axle.
 points=[p for _,_,t in tris for p,n,uv in t];mid=tuple(sum(p[k]for p in points)/len(points)for k in range(3));cov=[[sum((p[i]-mid[i])*(p[j]-mid[j])for p in points)/len(points)for j in range(3)]for i in range(3)];vectors=[[float(i==j)for j in range(3)]for i in range(3)]
 for _ in range(24):
  i,j=max(((i,j)for i in range(3)for j in range(i+1,3)),key=lambda pair:abs(cov[pair[0]][pair[1]]))
  if abs(cov[i][j])<1e-12:break
  angle=.5*math.atan2(2*cov[i][j],cov[j][j]-cov[i][i]);c,s=math.cos(angle),math.sin(angle);r=[[float(a==b)for b in range(3)]for a in range(3)];r[i][i]=r[j][j]=c;r[i][j]=s;r[j][i]=-s
  cov=[[sum(r[a][x]*cov[a][b]*r[b][y]for a in range(3)for b in range(3))for y in range(3)]for x in range(3)];vectors=[[sum(vectors[a][b]*r[b][x]for b in range(3))for x in range(3)]for a in range(3)]
 i=min(range(3),key=lambda i:cov[i][i]);axis=tuple(vectors[k][i]*(1 if vectors[0][i]>=0 else-1)for k in range(3));rotation=matrix({'rotation':axis_rotation(axis,(1,0,0))})
 return transform_tris(tris,lambda p:transform(rotation,tuple(p[k]-mid[k]for k in range(3))),lambda n:normal_transform(rotation,n))

def leading_hinge(tris,span):
 # Find the long forward edge of the authored surface, including fin cant
 # and wing sweep. This edge, rather than a guessed bounding-box centre,
 # must remain attached when the control rotates.
 points=sorted(set((p[span],p[2])for _,_,t in tris for p,n,uv in t))
 def cross(a,b,c):return(b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])
 def half(sequence):
  out=[]
  for p in sequence:
   while len(out)>1 and cross(out[-2],out[-1],p)<=0:out.pop()
   out.append(p)
  return out
 lower=half(points);width=points[-1][0]-points[0][0]
 def endpoint(at):
  candidates=[p for _,_,t in tris for p,n,uv in t if math.hypot(p[span]-at[0],p[2]-at[1])<.015]
  return tuple(sum(p[k]for p in candidates)/len(candidates)for k in range(3))
 def at(fraction):
  x=points[0][0]+width*fraction
  a,b=next((a,b)for a,b in zip(lower,lower[1:])if a[0]<=x<=b[0]and b[0]-a[0]>1e-8);t=(x-a[0])/(b[0]-a[0]);a,b=endpoint(a),endpoint(b)
  return tuple(a[k]+(b[k]-a[k])*t for k in range(3))
 a,b=at(.12),at(.88);pivot=tuple((a[k]+b[k])/2 for k in range(3));axis=tuple(b[k]-a[k]for k in range(3))
 return pivot,axis_rotation((1,0,0)if span==0 else(0,1,0),axis)

def transform_tris(tris,fn,nfn):return [(g,m,tuple((fn(p),nfn(n),uv)for p,n,uv in t))for g,m,t in tris]
def split_controls(writer,static,side,sign,ranges,hinge,y,lower,upper):
 for kind,a,b in ranges:
  plane=[((sign,0,0),b),((-sign,0,0),-a),((sign*hinge[1],0,-1),-hinge[0]),((0,-1,0),-lower),((0,1,0),upper)]
  part,static=cut_region(static,plane);x=sign*(a+b)/2;writer.mesh(kind+'.'+side,part,(x,y,hinge[0]+hinge[1]*abs(x)),rotation=yaw(-sign*math.atan(hinge[1])))
 return static

def c182():
 archive='cessna-182-skylane.zip'
 with tempfile.TemporaryDirectory(prefix='av-c182-')as temporary:
  with zipfile.ZipFile(ROOT/archive)as z:
   path=pathlib.Path(temporary)/'source.glb';path.write_bytes(z.read('source/cessna_182_skylane.glb'));source=GLB(path)
 raw=list(source.triangles());lo,hi=bounds(raw);metres=11/(hi[0]-lo[0]);scale=(1.264,1.18,1.2);cg=1.11*scale[1];cz=-.35
 # Source tyres, rather than a collider protruding below them, define the floor.
 ground=min(p[1]for g,m,t in raw if g in ['Object_103','Object_105','Object_107']for p,n,u in t)
 def pos(p):return(p[0]*metres,(p[1]-ground)*metres-cg,(p[2]-cz)*metres)
 parents={child:i for i,n in enumerate(source.d['nodes'])for child in n.get('children',[])}
 def equipment(i):return source.d['nodes'][i].get('name')=='c182_rbf_112'or(i in parents and equipment(parents[i]))
 ground_groups={n.get('name')for i,n in enumerate(source.d['nodes'])if'mesh'in n and equipment(i)}
 def world(i):return multiply(world(parents[i]),matrix(source.d['nodes'][i]))if i in parents else matrix(source.d['nodes'][i])
 prop_joint=next(i for i,n in enumerate(source.d['nodes'])if n.get('name')=='prop_1_slow_31');shaft=world(prop_joint)
 prop_pivot=pos(transform(shaft,(0,0,0)));prop_axis=tuple(-shaft[k][1]for k in range(3));prop_rotation=axis_rotation((0,0,1),prop_axis)
 yoke_pivot=pos(transform(world(next(i for i,n in enumerate(source.d['nodes'])if n.get('name')=='steeringwheel_14')),(0,0,0)))
 tris=transform_tris(raw,pos,lambda n:n)
 for group in ['Object_51','Object_53']:
  faces=[t for t in tris if t[0]==group];l,h=bounds(faces)
  tris=[(g,m,tuple((p,n,((p[0]-l[0])/(h[0]-l[0]),1-(p[1]-l[1])/(h[1]-l[1])))for p,n,u in t))if g==group else(g,m,t)for g,m,t in tris]
 mats=materials(source);mats[17]['name']='AeroVista.ND';mats[18]['name']='AeroVista.PFD'
 for i in [17,18]:mats[i]['alphaMode']='OPAQUE';mats[i]['doubleSided']=True
 tris=[(g,m,tuple(((p[0],p[1],p[2]+.002),n,uv)for p,n,uv in t))if m in[17,18]else(g,m,t)for g,m,t in tris]
 writer=Writer(mats);writer.d['nodes'][0]['name']='Cessna 182 Skylane';images(writer,source,'c182',archive)
 static=[]
 for group,part in __import__('itertools').groupby(sorted(tris,key=lambda t:t[0]),lambda t:t[0]):
  part=list(part)
  if group in ['Object_8','Object_10']:continue # original collision proxies
  if group in ground_groups:writer.mesh('ground.'+group,part);continue
  if group in ['Object_95','Object_97','Object_99']:writer.mesh('cockpit.yoke.'+group,part,yoke_pivot);continue
  if group in ['Object_103','Object_105','Object_107']:
   wheel='nose'if group=='Object_103'else'left'if group=='Object_105'else'right';writer.mesh('wheel.'+wheel,part,centre(part))
  elif group=='Object_89':writer.mesh('propeller',part,prop_pivot,rotation=prop_rotation)
  else:static+=part
 for side,sign in [('left',-1),('right',1)]:
  static=split_controls(writer,static,side,sign,[('flap',1.45,3.65),('aileron',3.7,5.4)],((.23-cz)*metres,0),pos((0,.50,0))[1],pos((0,.24,0))[1],pos((0,.82,0))[1])
  moving,static=cut_region(static,[((sign,0,0),1.85),((-sign,0,0),-.2),((0,0,-1),-pos((0,0,4.0))[2]),((0,1,0),pos((0,-.1,0))[1])]);writer.mesh('elevator.'+side,moving,pos((sign*.9,-.25,4.0)))
 moving,static=cut_region(static,[((1,0,0),.13),((-1,0,0),.13),((0,0,-1),-pos((0,0,4.37))[2]),((0,-1,0),-pos((0,-.25,0))[1])]);writer.mesh('rudder',moving,pos((0,.4,4.37)));writer.mesh('airframe',static)
 finish('c182',archive,source,writer,scale,pos((-.25,.43,-.42)),pos((-.57,-.2,-.20)),{'fixed_gear':True,'native_cockpit':True,'span_m':11,'propeller_source_joint':'prop_1_slow_31','propeller_axis':tuple(v/math.sqrt(sum(x*x for x in prop_axis))for v in prop_axis)})

def mig29():
 archive='mig-29_-_fighter_jet_-_free.zip'
 with tempfile.TemporaryDirectory(prefix='av-mig29-')as temporary:
  p=pathlib.Path(temporary)
  with zipfile.ZipFile(ROOT/archive)as z:z.extractall(p)
  subprocess.run(['assimp','export',str(p/'scene.gltf'),str(p/'source.glb'),'-fglb2'],check=True,stdout=subprocess.DEVNULL);source=GLB(p/'source.glb');source.external_images={i:(p/image['uri']).read_bytes()for i,image in enumerate(source.d.get('images',[]))if'uri'in image}
  license_data=(p/'license.txt').read_bytes()
 raw=list(source.triangles());lo,hi=bounds(raw);metres=17.32/(hi[0]-lo[0]);cx=(hi[0]+lo[0])/2;scale=(.4,.7,.45);cg=3.034*scale[1]
 def pos(p):return(-p[2]*metres,(p[1]-lo[1])*metres-cg,-(p[0]-cx)*metres)
 def norm(n):return(-n[2],n[1],-n[0]) # reflection needs triangle winding reversal
 tris=transform_tris(raw,pos,norm);tris=[(g,m,(t[0],t[2],t[1]))for g,m,t in tris]
 faces=[t for t in tris if t[0]=='Object_10'];l,h=bounds(faces)
 updated=[]
 for group,mat,tri in tris:
  if group=='Object_10':tri=tuple((p,n,((p[0]-l[0])/max(.001,h[0]-l[0]),1-(p[1]-l[1])/max(.001,h[1]-l[1])))for p,n,u in tri)
  updated.append((group,mat,tri))
 tris=updated
 writer=Writer(materials(source));writer.d['nodes'][0]['name']='MiG-29 fighter';images(writer,source,'mig29',archive)
 groups=collections.defaultdict(list)
 for t in tris:groups[t[0]].append(t)
 static=[];gears=collections.defaultdict(list)
 for name,part in groups.items():
  if name in ['Object_14','Object_18']:continue # mutually exclusive landing-light/gear states
  if name=='Object_16':
   for c in components(part):
    mid=centre(c);gears['gear.nose'if mid[2]<-.5 and abs(mid[0])<.5 else'gear.left'if mid[0]<0 else'gear.right']+=c
  else:static+=part
 for name,part in gears.items():
  lo1,hi1=bounds(part);pivot=(centre(part)[0],hi1[1],centre(part)[2]);tyres=[];struts=[]
  for c in components(part):
   l,h=bounds(c)
   if h[1]-l[1]>.3 and h[1]<-1 and max(h[k]-l[k]for k in range(3))<.9 and abs((h[1]-l[1])-(h[2]-l[2]))<.1 and h[0]-l[0]<(h[1]-l[1])*.75:tyres.append(c)
   else:struts+=c
  parent=writer.mesh(name,struts or part,pivot)
  if struts:
   for i,c in enumerate(tyres):writer.mesh('wheel.'+name[5:]+'.'+str(i),c,centre(c),parent)
 # The supplied body already has separate complete control-surface islands.
 # Broad half-space cuts used to take the tail, pylons and tip equipment along
 # with the wing controls. Preserve those static parts and rig the native islands.
 body=[t for t in static if t[0]=='Object_4'];static=[t for t in static if t[0]!='Object_4'];islands=components(body)
 envelopes={'flap':((1.70,-.25,3.40),(3.60,.05,4.70)),'aileron':((3.48,-.30,3.80),(4.90,.05,5.00)),'elevator':((1.60,-.40,5.10),(4.00,-.05,8.60)),'rudder':((1.60,.30,6.30),(2.00,1.65,7.40))}
 for side,sign in [('left',-1),('right',1)]:
  for kind,(lower,upper)in envelopes.items():
   candidates=[]
   for i,part in enumerate(islands):
    lo1,hi1=bounds(part);l=(min(sign*lo1[0],sign*hi1[0]),lo1[1],lo1[2]);h=(max(sign*lo1[0],sign*hi1[0]),hi1[1],hi1[2])
    if all(l[k]>=lower[k]and h[k]<=upper[k]for k in range(3)):candidates.append((len(part),i))
   if not candidates:raise RuntimeError('Missing native MiG control: '+kind+'.'+side)
   _,i=max(candidates);part=islands.pop(i)
   if kind=='elevator':
    lo1,hi1=bounds(part);root=min((p for _,_,t in part for p,n,uv in t),key=lambda p:sign*p[0]);pivot=(root[0],(lo1[1]+hi1[1])/2,6.60);rotation=None
   else:pivot,rotation=leading_hinge(part,1 if kind=='rudder'else 0)
   writer.mesh(kind+'.'+side,part,pivot,rotation=rotation)
 for part in islands:static+=part
 writer.mesh('airframe',static)
 (ROOT/'assets/models/mig29').mkdir(parents=True,exist_ok=True);(ROOT/'assets/models/mig29/LICENSE.txt').write_bytes(license_data)
 finish('mig29',archive,source,writer,scale,pos((66.5,13,0)),pos((64,4,6.5)),{'native_cockpit':True,'native_control_islands':True,'length_m':17.32,'exhaust_metres':[[-.79,-.4,7.5],[.79,-.4,7.5]]})

def beluga():
 source=GLB(ROOT/'airbus_beluga.glb')
 for node in source.d['nodes']:
  if node.get('name')=='Door_3':
   for row in range(3):
    for col in range(3):node['matrix'][col*4+row]=float(row==col)
 raw=list(source.triangles());lo,hi=bounds(raw);metres=56.15/(hi[2]-lo[2]);cz=(hi[2]+lo[2])/2;scale=(1.28,5.2/3.034,1.414);cg=5.2
 def pos(p):return(-p[0]*metres,p[1]*metres,-(p[2]-cz)*metres)
 tris=transform_tris(raw,pos,lambda n:(-n[0],n[1],-n[2]));writer=Writer(materials(source));writer.d['nodes'][0]['name']='Airbus Beluga';images(writer,source,'beluga','airbus_beluga.glb')
 parents={c:i for i,n in enumerate(source.d['nodes'])for c in n.get('children',[])};names={n['name']:source.d['nodes'][parents[i]].get('name','')for i,n in enumerate(source.d['nodes'])if'mesh'in n};groups=collections.defaultdict(list)
 for t in tris:groups[t[0]].append(t)
 static=[];gears=collections.defaultdict(list)
 for group,part in groups.items():
  parent=names[group];number=int(re.search(r'Object_(\d+)',group)[1])
  if 'EntranceStaircase'in parent:continue # replace retracted source stairs with docked mobile stairs
  if 'LGCover'in parent:static+=part;continue
  if ('LandingGear'in parent or 'LandinGear'in parent or 31<=number<=107)and'Blades'not in parent:
   mid=centre(part);gears['gear.nose'if mid[2]<-10 else'gear.left'if mid[0]<0 else'gear.right']+=part
  elif 'Blades'in parent:writer.mesh('fan.left'if centre(part)[0]<0 else'fan.right',part,centre(part))
  elif 'HeightRudder'in parent:writer.mesh('elevator.left'if centre(part)[0]<0 else'elevator.right',part,centre(part))
  elif parent.startswith('Rudder'):writer.mesh('rudder',part,(0,5.3,26))
  else:static+=part
 for name,part in gears.items():
  mid=centre(part);sign=-1 if mid[0]<0 else 1;pivot=(sign*4.5,-.8,1.2)if name!='gear.nose'else(0,-2.,-21.0)
  # The supplied assembly is stowed. Deploy whole struts/bogies around their
  # native attachment, then position tyres on the same physical ground plane.
  angle=sign*math.pi/2 if name!='gear.nose'else 0
  def deploy(p):
   x,y,z=(p[k]-pivot[k]for k in range(3));return(pivot[0]+math.cos(angle)*x-math.sin(angle)*y,pivot[1]+math.sin(angle)*x+math.cos(angle)*y,pivot[2]+z)
  def normal(n):return(math.cos(angle)*n[0]-math.sin(angle)*n[1],math.sin(angle)*n[0]+math.cos(angle)*n[1],n[2])
  part=transform_tris(part,deploy,normal);low=min(p[1]for _,_,t in part for p,n,u in t);shift=-cg-low;part=transform_tris(part,lambda p:(p[0],p[1]+shift,p[2]),lambda n:n)
  wheel_groups={'Object_53','Object_55','Object_81','Object_83','Object_105'}
  wheels=collections.defaultdict(list);structure=[]
  for tri in part:
   if tri[0]in wheel_groups:wheels[tri[0]].append(tri)
   else:structure.append(tri)
  # Arrange complete native wheel meshes into level bogies. Their frozen source
  # transforms include independent folded axle rotations, so moving the strut
  # alone leaves several tyres above the ground.
  steel=len(writer.d['materials']);writer.d['materials'].append({'name':'AeroVista.Undercarriage','pbrMetallicRoughness':{'baseColorFactor':[.30,.33,.35,1],'metallicFactor':.65,'roughnessFactor':.35}})
  individual=[]
  for geometry in wheels.values():individual+=sorted(components(geometry),key=lambda part:centre(part)[0])
  individual=[align_tyre(part)for part in individual if len(part)>100]
  radii=[(bounds(part)[1][1]-bounds(part)[0][1])*.5 for part in individual]
  radius=sum(radii)/len(radii);axle=(0,-cg+radius,-21.0)if name=='gear.nose'else(sign*3.8,-cg+radius,1.8)
  def beam(a,b,r):
   direction=tuple(b[k]-a[k]for k in range(3));length=math.sqrt(sum(x*x for x in direction));axis=tuple(x/length for x in direction)
   tangent=(1,0,0)if abs(axis[0])<.8 else(0,0,1);normal=(axis[1]*tangent[2]-axis[2]*tangent[1],axis[2]*tangent[0]-axis[0]*tangent[2],axis[0]*tangent[1]-axis[1]*tangent[0]);norm=math.sqrt(sum(x*x for x in normal));normal=tuple(x/norm for x in normal);other=(axis[1]*normal[2]-axis[2]*normal[1],axis[2]*normal[0]-axis[0]*normal[2],axis[0]*normal[1]-axis[1]*normal[0]);out=[]
   for j in range(16):
    corners=[]
    for origin,angle in [(a,j*math.tau/16),(b,j*math.tau/16),(b,(j+1)*math.tau/16),(a,(j+1)*math.tau/16)]:
     n=tuple(normal[k]*math.cos(angle)+other[k]*math.sin(angle)for k in range(3));corners.append((tuple(origin[k]+n[k]*r for k in range(3)),n,(0,0)))
    out.extend([('strut',steel,(corners[0],corners[2],corners[1])),('strut',steel,(corners[0],corners[3],corners[2]))])
   return out
  # Replace the baked folded support links with connected hydraulic struts;
  # original tyres, hubs and their textures are retained without stretching.
  structure=beam(pivot,axle,.14)
  if name!='gear.nose':
   structure+=beam((axle[0],axle[1],axle[2]-.85),(axle[0],axle[1],axle[2]+.85),.11)
   for z in [axle[2]-.8,axle[2]+.8]:structure+=beam((axle[0]-.55,axle[1],z),(axle[0]+.55,axle[1],z),.10)
  else:structure+=beam((-.42,axle[1],axle[2]),(.42,axle[1],axle[2]),.09)
  parent=writer.mesh(name,structure,pivot)
  for i,geometry in enumerate(individual):
   l,h=bounds(geometry);mid=centre(geometry);radius=(h[1]-l[1])*.5
   target=(axle[0]+(-.32 if i%2==0 else .32),-cg+radius,axle[2]+(0 if name=='gear.nose'else(i//2-.5)*1.6))
   geometry=transform_tris(geometry,lambda p:tuple(p[k]+target[k]-mid[k]for k in range(3)),lambda n:n)
   writer.mesh('wheel.'+name[5:]+'.'+str(i),geometry,centre(geometry),parent)
 for side,sign in [('left',-1),('right',1)]:static=split_controls(writer,static,side,sign,[('flap',4.5,13),('aileron',13.5,21.5)],(-3.6,.35),-.7,-2.2,1.2)
 door=(-2.3025,-1.65,-20.5)
 moving,static=cut_region(static,[((1,0,0),door[0]+.25),((0,-1,0),-door[1]),((0,1,0),door[1]+1.8),((0,0,1),door[2]+.45),((0,0,-1),-door[2]+.45)]);writer.mesh('door.forward.left',moving,(door[0],door[1],door[2]-.45));writer.mesh('airframe',static)
 finish('beluga','airbus_beluga.glb',source,writer,scale,(-.55,-.1,-25.0),door,{'native_cockpit':False,'length_m':56.15,'span_m':(hi[0]-lo[0])*metres,'gear_deployed_offline':True})

def parked_c182():
 folder=ROOT/'assets/models/c182';source=GLB(folder/'aircraft.glb');writer=Writer(source.d['materials']);copy_images(writer,source,True,1024);triangles=[];cell=.04
 for group,mat,tri in source.triangles():
  points=[tuple(round(v/cell)*cell for v in vertex[0])for vertex in tri];a=[points[1][i]-points[0][i]for i in range(3)];b=[points[2][i]-points[0][i]for i in range(3)];cross=(a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
  if sum(v*v for v in cross)<1e-12:continue
  triangles.append(('parked',mat,tuple((points[i],tri[i][1],tri[i][2])for i in range(3))))
 writer.mesh('parked',triangles);writer.write(folder/'parked.glb');meta=json.loads((folder/'manifest.json').read_text());meta['files']['parked.glb']=hashlib.sha256((folder/'parked.glb').read_bytes()).hexdigest();meta['parked_lod_triangles']=len(triangles);(folder/'manifest.json').write_text(json.dumps(meta,indent=2)+'\n');print('C182 parked:',len(triangles),flush=True)

if __name__=='__main__':
 for name in sys.argv[1:]or['c182','mig29','beluga','parked']:{'c182':c182,'mig29':mig29,'beluga':beluga,'parked':parked_c182}[name]()
