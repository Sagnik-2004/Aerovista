#!/usr/bin/env python3
"""Bake supplied water animation and a reduced splash mesh; stdlib only."""
from aircraft_asset_tools import *
import zipfile,hashlib,zlib,bisect
ROOT=pathlib.Path(__file__).resolve().parents[1]
OUT=ROOT/'assets/effects/water'

class Source:
 def __init__(self,name):
  self.archive=zipfile.ZipFile(ROOT/name);self.d=json.loads(self.archive.read('scene.gltf'));self.b=self.archive.read('scene.bin')
 def read(self,i):
  a=self.d['accessors'][i];v=self.d['bufferViews'][a['bufferView']];n={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4}[a['type']];fmt={5126:'f',5125:'I',5123:'H'}[a['componentType']];size=n*struct.calcsize(fmt);offset=v.get('byteOffset',0)+a.get('byteOffset',0)
  return [struct.unpack_from('<'+fmt*n,self.b,offset+j*v.get('byteStride',size))for j in range(a['count'])]
 def world(self,i):
  parents={c:i for i,n in enumerate(self.d['nodes'])for c in n.get('children',[])}
  return multiply(self.world(parents[i]),matrix(self.d['nodes'][i]))if i in parents else matrix(self.d['nodes'][i])

def png(path,w,h,pixels):
 def chunk(kind,data):return struct.pack('>I',len(data))+kind+data+struct.pack('>I',zlib.crc32(kind+data)&0xffffffff)
 raw=b''.join(b'\0'+pixels[y*w*4:(y+1)*w*4]for y in range(h))
 path.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(raw,9))+chunk(b'IEND',b''))

def ocean():
 source=Source('ocean_wave.zip');d=source.d;p=d['meshes'][0]['primitives'][0];node=next(i for i,n in enumerate(d['nodes'])if n.get('mesh')==0);world=source.world(node)
 positions=source.read(p['attributes']['POSITION']);uv=source.read(p['attributes']['TEXCOORD_0']);targets=[source.read(t['POSITION'])for t in p['targets']]
 sampler=d['animations'][0]['samplers'][0];times=[v[0]for v in source.read(sampler['input'])];weights=[v[0]for v in source.read(sampler['output'])];count=len(targets)
 size=96;frames=[]
 for frame in range(20):
  t=times[0]+(times[-1]-times[0])*frame/20;b=min(len(times)-1,bisect.bisect_right(times,t));a=max(0,b-1);blend=(t-times[a])/max(1e-8,times[b]-times[a]);active=[(i,weights[a*count+i]*(1-blend)+weights[b*count+i]*blend)for i in range(count)];active=[(i,w)for i,w in active if abs(w)>1e-6]
  sums=[0.]*(size*size);hits=[0]*(size*size)
  for j,pos in enumerate(positions):
   y=sum(world[1][k]*(pos[k]+sum(targets[i][j][k]*w for i,w in active))for k in range(3))+world[1][3]
   x=min(size-1,max(0,round(uv[j][0]*(size-1))));z=min(size-1,max(0,round(uv[j][1]*(size-1))));index=z*size+x;sums[index]+=y;hits[index]+=1
  heights=[sums[i]/hits[i]if hits[i]else 0 for i in range(size*size)];mean=sum(heights)/len(heights);frames.append([h-mean for h in heights])
 maximum=max(abs(h)for frame in frames for h in frame);tile=size+4;width=tile*4;height=tile*5;pixels=bytearray(width*height*4)
 for f,values in enumerate(frames):
  field=[]
  for z in range(size):
   for x in range(size):
    edge=min(x,z,size-1-x,size-1-z)/5;fade=min(1,max(0,edge));fade=fade*fade*(3-2*fade);field.append(values[z*size+x]/max(.001,maximum)*fade)
  for z in range(-2,size+2):
   for x in range(-2,size+2):
    px=min(size-1,max(0,x));pz=min(size-1,max(0,z));h=field[pz*size+px];dx=(field[pz*size+min(size-1,px+1)]-field[pz*size+max(0,px-1)])*size/64;dz=(field[min(size-1,pz+1)*size+px]-field[max(0,pz-1)*size+px])*size/64
    foam=max(0,min(1,(h-.25)*1.8))*min(1,math.hypot(dx,dz)*4)
    rgba=[(h+1)*.5,dx*.25+.5,dz*.25+.5,foam];index=(((f//4)*tile+z+2)*width+(f%4)*tile+x+2)*4
    pixels[index:index+4]=bytes(round(max(0,min(1,v))*255)for v in rgba)
 png(OUT/'ocean_animation.png',width,height,pixels)
 (OUT/'ocean-LICENSE.txt').write_bytes(source.archive.read('license.txt'))
 return {'source_vertices':len(positions),'source_shape_targets':count,'source_seconds':times[-1]-times[0],'atlas_frames':20,'frame_size':size,'gutter':2,'atlas_size':[width,height]}

def splash():
 source=Source('water_splash.zip');d=source.d;p=d['meshes'][0]['primitives'][0];world=source.world(next(i for i,n in enumerate(d['nodes'])if n.get('mesh')==0));positions=[transform(world,v)for v in source.read(p['attributes']['POSITION'])];normals=[normal_transform(world,v)for v in source.read(p['attributes']['NORMAL'])];indices=[v[0]for v in source.read(p['indices'])]
 lo=[min(p[k]for p in positions)for k in range(3)];hi=[max(p[k]for p in positions)for k in range(3)];scale=2/max(hi[0]-lo[0],hi[2]-lo[2]);origin=((lo[0]+hi[0])/2,lo[1],(lo[2]+hi[2])/2)
 # Weld spatial cells once offline; preserve the branching splash silhouette.
 cell=.035;vertices={};ids=[]
 for pos in positions:
  q=tuple(round((pos[k]-origin[k])*scale/cell)for k in range(3));ids.append(q);vertices.setdefault(q,[0,0,0])
 for q,n in zip(ids,normals):
  for k in range(3):vertices[q][k]+=n[k]
 triangles=[];seen=set()
 for i in range(0,len(indices),3):
  points=[ids[j]for j in indices[i:i+3]];key=tuple(sorted(points))
  if len(set(points))<3 or key in seen:continue
  seen.add(key);tri=[]
  for q in points:
   n=vertices[q];length=math.sqrt(sum(v*v for v in n));tri.append((tuple(v*cell for v in q),tuple(v/max(length,1e-8)for v in n),(0,0)))
  triangles.append(('splash',0,tuple(tri)))
 writer=Writer([{'name':'Water splash','doubleSided':True,'pbrMetallicRoughness':{'baseColorFactor':[.65,.84,.91,1],'roughnessFactor':.2}}]);writer.mesh('splash',triangles);writer.write(OUT/'splash.glb');(OUT/'splash-LICENSE.txt').write_bytes(source.archive.read('license.txt'))
 return {'source_triangles':len(indices)//3,'runtime_triangles':len(triangles),'cluster_cell':cell}

if __name__=='__main__':
 OUT.mkdir(parents=True,exist_ok=True);metadata={'ocean':ocean(),'splash':splash(),'sources':{name:hashlib.sha256((ROOT/name).read_bytes()).hexdigest()for name in ['ocean_wave.zip','water_splash.zip']}}
 metadata['files']={p.name:hashlib.sha256(p.read_bytes()).hexdigest()for p in OUT.iterdir()if p.name!='manifest.json'}
 (OUT/'manifest.json').write_text(json.dumps(metadata,indent=2)+'\n');print(json.dumps(metadata,indent=2))
