#!/usr/bin/env python3
"""Create original AeroVista grass assets, with a persistent base and near detail.
Standard library only. Geometry blades taper, bend and have a folded midrib;
there are no alpha-card borders to shimmer or sort. Runtime instances the meshes.
"""
import hashlib
import json
import math
from pathlib import Path
import random
import struct

out=Path(__file__).resolve().parents[1]/'assets/models/grass'
out.mkdir(parents=True,exist_ok=True)
data=bytearray();views=[];accessors=[]
def accessor(values,kind):
    width={'SCALAR':1,'VEC2':2,'VEC3':3}[kind]
    integer=kind=='SCALAR';flat=[v for row in values for v in (row if isinstance(row,(tuple,list)) else [row])]
    while len(data)%4:data.append(0)
    blob=struct.pack('<'+('I' if integer else 'f')*len(flat),*flat)
    views.append({'buffer':0,'byteOffset':len(data),'byteLength':len(blob)});data.extend(blob)
    a={'bufferView':len(views)-1,'componentType':5125 if integer else 5126,'count':len(values),'type':kind}
    if kind=='VEC3':a.update(min=[min(v[i] for v in values) for i in range(3)],max=[max(v[i] for v in values) for i in range(3)])
    accessors.append(a);return len(accessors)-1
def mesh(count,seed,segments):
    rng=random.Random(seed);positions=[];normals=[];uv=[];indices=[]
    for blade in range(count):
        angle=rng.random()*math.tau;radius=rng.random()*.38
        root=(math.cos(angle)*radius,0,math.sin(angle)*radius)
        direction=rng.random()*math.tau;height=.22+rng.random()*.23;width=.008+rng.random()*.009;bend=.06+rng.random()*.13
        side=(math.cos(direction),0,math.sin(direction));forward=(-side[2],0,side[0])
        for section in range(segments+1):
            t=section/segments;half=width*(1-t)**.7*.5
            centre=(root[0]+forward[0]*bend*t*t,height*t,root[2]+forward[2]*bend*t*t)
            normal=(forward[0],-2*bend*t/height,forward[2]);length=math.sqrt(sum(v*v for v in normal));normal=tuple(v/length for v in normal)
            for across in (-1,0,1):
                # Fold around a central rib to catch both grazing and back light.
                p=tuple(centre[k]+side[k]*half*across+forward[k]*width*.18*(1-abs(across))*(1-t) for k in range(3))
                positions.append(p);normals.append(normal);uv.append(((across+1)/2,t))
        base=len(positions)-(segments+1)*3
        for segment in range(segments):
            for strip in range(2):
                a=base+segment*3+strip;b=a+1;c=a+3;d=c+1;indices.extend([a,b,c,b,d,c])
    return {'primitives':[{'attributes':{'POSITION':accessor(positions,'VEC3'),'NORMAL':accessor(normals,'VEC3'),'TEXCOORD_0':accessor(uv,'VEC2')},'indices':accessor(indices,'SCALAR'),'material':0}]}
meshes=[mesh(4,71,2),mesh(6,103,3)]
model={'asset':{'version':'2.0','generator':'AeroVista original grass authoring','copyright':'Original AeroVista project content'},
       'scene':0,'scenes':[{'nodes':[0,1]}],'nodes':[{'name':'grass.base','mesh':0},{'name':'grass.detail','mesh':1}],
       'meshes':meshes,'materials':[{'name':'Meadow blade','doubleSided':True,'pbrMetallicRoughness':{'baseColorFactor':[.15,.27,.055,1],'metallicFactor':0,'roughnessFactor':.86}}],
       'buffers':[{'uri':'grass.bin','byteLength':len(data)}],'bufferViews':views,'accessors':accessors}
(out/'meadow.gltf').write_text(json.dumps(model,separators=(',',':'))+'\n');(out/'grass.bin').write_bytes(data)
(out/'manifest.json').write_text(json.dumps({'origin':'Original AeroVista project geometry','generator':'tools/prepare_grass.py','description':'Four persistent curved blades plus six near-detail blades; tapered, folded, terrain-aligned and instanced at runtime. No downloaded content or alpha cards.',
    'files':{p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in [out/'meadow.gltf',out/'grass.bin']}},indent=2)+'\n')
print('Prepared grass:',len(data),'bytes')
