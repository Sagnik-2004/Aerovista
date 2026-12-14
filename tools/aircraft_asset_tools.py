"""Small offline GLB/OBJ preparation helpers. No Python packages are required."""
import struct,json,math,pathlib,collections,copy

def identity(): return [[float(i==j) for j in range(4)]for i in range(4)]
def multiply(a,b):return [[sum(a[i][k]*b[k][j]for k in range(4))for j in range(4)]for i in range(4)]
def transform(m,p):return tuple(sum(m[i][k]*p[k]for k in range(3))+m[i][3] for i in range(3))
def normal_transform(m,p):
 # Inverse transpose of the upper 3x3, including mirrored source transforms.
 a,b,c=m[0][:3];d,e,f=m[1][:3];g,h,i=m[2][:3];det=a*(e*i-f*h)-b*(d*i-f*g)+c*(d*h-e*g)
 co=[[e*i-f*h,f*g-d*i,d*h-e*g],[c*h-b*i,a*i-c*g,b*g-a*h],[b*f-c*e,c*d-a*f,a*e-b*d]]
 v=[sum(co[k][j]*p[j]for j in range(3))/det for k in range(3)];s=math.sqrt(sum(x*x for x in v));return tuple(x/max(s,1e-10)for x in v)
def matrix(n):
 if 'matrix'in n:return [[n['matrix'][j*4+i]for j in range(4)]for i in range(4)]
 x,y,z,w=n.get('rotation',[0,0,0,1]);s=n.get('scale',[1,1,1]);t=n.get('translation',[0,0,0]);m=identity()
 r=[[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],[2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],[2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]]
 for i in range(3):
  for j in range(3):m[i][j]=r[i][j]*s[j]
  m[i][3]=t[i]
 return m
class GLB:
 def __init__(self,path):
  raw=pathlib.Path(path).read_bytes();n=struct.unpack_from('<I',raw,12)[0];self.d=json.loads(raw[20:20+n]);self.b=raw[28+n:];self.cache={}
 def read(self,index):
  if index in self.cache:return self.cache[index]
  a=self.d['accessors'][index];v=self.d['bufferViews'][a['bufferView']];n={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4}[a['type']];f={5126:'f',5125:'I',5123:'H',5121:'B'}[a['componentType']];size=struct.calcsize(f)*n;start=v.get('byteOffset',0)+a.get('byteOffset',0)
  out=[struct.unpack_from('<'+f*n,self.b,start+i*v.get('byteStride',size))for i in range(a['count'])];self.cache[index]=out;return out
 def triangles(self):
  worlds={};parents={j:i for i,n in enumerate(self.d['nodes'])for j in n.get('children',[])}
  def world(i):
   if i not in worlds:worlds[i]=multiply(world(parents[i]),matrix(self.d['nodes'][i])) if i in parents else matrix(self.d['nodes'][i])
   return worlds[i]
  for ni,n in enumerate(self.d['nodes']):
   if 'mesh' not in n:continue
   m=world(ni)
   for prim in self.d['meshes'][n['mesh']]['primitives']:
    if prim.get('mode',4)!=4:continue
    ps=[transform(m,p) for p in self.read(prim['attributes']['POSITION'])]
    ns=[normal_transform(m,p)for p in self.read(prim['attributes']['NORMAL'])] if 'NORMAL'in prim['attributes'] else [(0,1,0)]*len(ps)
    info=self.d.get('materials',[{}])[prim.get('material',0)].get('pbrMetallicRoughness',{}).get('baseColorTexture',{});uvset=info.get('extensions',{}).get('KHR_texture_transform',{}).get('texCoord',info.get('texCoord',0));uvkey='TEXCOORD_'+str(uvset);uv=self.read(prim['attributes'][uvkey])if uvkey in prim['attributes']else self.read(prim['attributes']['TEXCOORD_0'])if'TEXCOORD_0'in prim['attributes']else[(0,0)]*len(ps)
    ids=[x[0]for x in self.read(prim['indices'])]if'indices'in prim else list(range(len(ps)))
    for k in range(0,len(ids),3):yield n.get('name',str(ni)),prim.get('material',0),tuple((ps[j],ns[j],uv[j][:2])for j in ids[k:k+3])
def obj_triangles(path):
 p=[];n=[];uv=[];name='';mat=''
 for l in pathlib.Path(path).read_text(errors='replace').splitlines():
  t=l.split()
  if not t:continue
  if t[0]=='v':p.append(tuple(map(float,t[1:4])))
  elif t[0]=='vn':n.append(tuple(map(float,t[1:4])))
  elif t[0]=='vt':uv.append(tuple(map(float,t[1:3])))
  elif t[0]=='g':name=t[1]
  elif t[0]=='usemtl':mat=t[1]
  elif t[0]=='f':
   vs=[]
   for v in t[1:]:
    a=v.split('/');vs.append((p[int(a[0])-1],n[int(a[2])-1]if len(a)>2 and a[2]else(0,1,0),uv[int(a[1])-1]if len(a)>1 and a[1]else(0,0)))
   for i in range(1,len(vs)-1):yield name,mat,(vs[0],vs[i],vs[i+1])
def bounds(tris):
 p=[v[0]for _,_,tri in tris for v in tri];return tuple(min(v[k]for v in p)for k in range(3)),tuple(max(v[k]for v in p)for k in range(3))
def components(tris,precision=4):
 points={};parent=[];face_ids=[]
 def find(a):
  while parent[a]!=a:parent[a]=parent[parent[a]];a=parent[a]
  return a
 for _,_,tri in tris:
  ids=[]
  for p,_,_ in tri:
   key=tuple(round(x,precision)for x in p)
   if key not in points:points[key]=len(parent);parent.append(len(parent))
   ids.append(points[key])
  root=find(ids[0]);parent[find(ids[1])]=root;parent[find(ids[2])]=root;face_ids.append(ids[0])
 groups=collections.defaultdict(list)
 for i,j in enumerate(face_ids):groups[find(j)].append(tris[i])
 return sorted(groups.values(),key=len,reverse=True)
class Writer:
 def __init__(self,materials):
  self.d={'asset':{'version':'2.0','generator':'AeroVista aircraft component adapter'},'scene':0,'scenes':[{'nodes':[0]}],'nodes':[{'name':'aircraft','children':[]}],'meshes':[],'materials':copy.deepcopy(materials),'accessors':[],'bufferViews':[],'buffers':[]};self.b=bytearray();self.meta={};self.origins={0:(0,0,0)}
 def blob(self,data):
  self.b+=b'\0'*((-len(self.b))%4);i=len(self.d['bufferViews']);self.d['bufferViews'].append({'buffer':0,'byteOffset':len(self.b),'byteLength':len(data)});self.b.extend(data);return i
 def accessor(self,values,typ):
  n={'SCALAR':1,'VEC2':2,'VEC3':3}[typ];f='I'if typ=='SCALAR'else'f';flat=values if n==1 else[x for v in values for x in v];view=self.blob(struct.pack('<'+f*len(flat),*flat));a={'bufferView':view,'componentType':5125 if f=='I'else 5126,'count':len(values),'type':typ}
  if n==3:a.update(min=[min(v[k]for v in values)for k in range(3)],max=[max(v[k]for v in values)for k in range(3)])
  self.d['accessors'].append(a);return len(self.d['accessors'])-1
 def mesh(self,name,tris,pivot=(0,0,0),parent=0,rotation=None):
  if not tris:return None
  mats=collections.defaultdict(list)
  for _,mat,tri in tris:mats[mat].extend(tri)
  mesh={'name':name,'primitives':[]}
  for mat,vs in mats.items():
   # Deduplicate complete vertices; normals and UV seams are preserved.
   ids=[];vertices=[];known={}
   for p,n,uv in vs:
    offset=tuple(p[k]-pivot[k]for k in range(3))
    if rotation:
     r=matrix({'rotation':rotation});offset=tuple(sum(r[j][k]*offset[j]for j in range(3))for k in range(3));n=tuple(sum(r[j][k]*n[j]for j in range(3))for k in range(3))
    v=(offset,n,uv)
    if v not in known:known[v]=len(vertices);vertices.append(v)
    ids.append(known[v])
   mesh['primitives'].append({'attributes':{'POSITION':self.accessor([v[0]for v in vertices],'VEC3'),'NORMAL':self.accessor([v[1]for v in vertices],'VEC3'),'TEXCOORD_0':self.accessor([v[2]for v in vertices],'VEC2')},'indices':self.accessor(ids,'SCALAR'),'material':mat,'mode':4})
  idx=len(self.d['nodes']);self.d['nodes'].append({'name':name,'mesh':len(self.d['meshes']),'translation':tuple(pivot[k]-self.origins[parent][k]for k in range(3))});self.origins[idx]=pivot;
  if rotation:self.d['nodes'][-1]['rotation']=rotation
  self.d['nodes'][parent].setdefault('children',[]).append(idx);self.d['meshes'].append(mesh)
  lo,hi=bounds(tris);self.meta[name]={'triangles':len(tris),'min':lo,'max':hi,'pivot':pivot};return idx
 def write(self,path):
  self.d['buffers']=[{'byteLength':len(self.b)}];j=json.dumps(self.d,separators=(',',':')).encode();j+=b' '*((-len(j))%4);b=self.b+b'\0'*((-len(self.b))%4);path=pathlib.Path(path);path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(struct.pack('<III',0x46546c67,2,28+len(j)+len(b))+struct.pack('<II',len(j),0x4e4f534a)+j+struct.pack('<II',len(b),0x004e4942)+b)

def cut_region(tris,planes):
 """Clip complete source faces into a specified control surface and its remainder."""
 inside=[];outside=[]
 def triangles(poly,name,mat,destination):
  for i in range(1,len(poly)-1):destination.append((name,mat,(poly[0],poly[i],poly[i+1])))
 def lerp(a,b,t):
  p=tuple(a[0][k]+(b[0][k]-a[0][k])*t for k in range(3));n=tuple(a[1][k]+(b[1][k]-a[1][k])*t for k in range(3));s=math.sqrt(sum(x*x for x in n));uv=tuple(a[2][k]+(b[2][k]-a[2][k])*t for k in range(2));return p,tuple(x/max(s,1e-10)for x in n),uv
 for name,mat,tri in tris:
  pending=list(tri)
  for normal,limit in planes:
   if len(pending)<3:break
   signed=[sum(p[0][k]*normal[k]for k in range(3))-limit for p in pending]
   if max(signed)<=1e-7:continue
   if min(signed)>=-1e-7:triangles(pending,name,mat,outside);pending=[];break
   low=[];high=[]
   for i,a in enumerate(pending):
    b=pending[(i+1)%len(pending)];da=signed[i];db=signed[(i+1)%len(pending)]
    if da<=1e-7:low.append(a)
    if da>=-1e-7:high.append(a)
    if da*db<0:
     v=lerp(a,b,da/(da-db));low.append(v);high.append(v)
   triangles(high,name,mat,outside);pending=low
  triangles(pending,name,mat,inside)
 return inside,outside

def yaw(angle):return(0,math.sin(angle/2),0,math.cos(angle/2))
def pitch(angle):return(math.sin(angle/2),0,0,math.cos(angle/2))
