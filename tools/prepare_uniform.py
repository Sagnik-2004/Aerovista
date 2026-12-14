#!/usr/bin/env python3
"""Author a pilot uniform on the bundled CC0 human; requires numpy, not at runtime.

Run once after prepare_pilot.py. Keeps civilian.gltf/civilian.bin as the source
body, and builds fitted, skinned uniform details as real geometry (no texture
painting). Re-running uses that preserved source and is deterministic.
"""
import copy
import hashlib
import json
from pathlib import Path
import numpy as np

root = Path(__file__).resolve().parents[1] / 'assets/models/pilot'
if not (root / 'civilian.gltf').exists():
    model = json.loads((root / 'pilot.gltf').read_text())
    (root / 'civilian.bin').write_bytes((root / 'pilot.bin').read_bytes())
    model['buffers'][0]['uri'] = 'civilian.bin'
    (root / 'civilian.gltf').write_text(json.dumps(model, separators=(',', ':')) + '\n')
model = json.loads((root / 'civilian.gltf').read_text())
data = bytearray((root / 'civilian.bin').read_bytes())
if 'aerovistaSource' in model.get('extras', {}):
    source = model['extras']['aerovistaSource']
    model['meshes'][0]['primitives'] = [source['primitive']]
    model['accessors'] = model['accessors'][:source['accessors']]
    model['bufferViews'] = model['bufferViews'][:source['views']]
    model['materials'] = model['materials'][:source['materials']]
    data = data[:source['bytes']]
else:
    model.setdefault('extras', {})['aerovistaSource'] = {
        'primitive': copy.deepcopy(model['meshes'][0]['primitives'][0]),
        'accessors': len(model['accessors']), 'views': len(model['bufferViews']),
        'materials': len(model['materials']), 'bytes': len(data)}

def read(index):
    a = model['accessors'][index];v = model['bufferViews'][a['bufferView']]
    width = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}[a['type']]
    dtype = {5121: 'u1', 5123: '<u2', 5125: '<u4', 5126: '<f4'}[a['componentType']]
    return np.frombuffer(data, dtype=dtype, count=a['count']*width,
                         offset=v.get('byteOffset', 0)+a.get('byteOffset', 0)).copy().reshape(-1, width)

def accessor(array, kind, component=5126):
    a = np.asarray(array, dtype={5123: '<u2', 5125: '<u4', 5126: '<f4'}[component])
    while len(data) % 4:data.append(0)
    view = len(model['bufferViews']);model['bufferViews'].append({'buffer': 0, 'byteOffset': len(data), 'byteLength': a.nbytes});data.extend(a.tobytes())
    item = {'bufferView': view, 'componentType': component, 'count': len(a), 'type': kind}
    if kind == 'VEC3':item.update(min=a.min(axis=0).tolist(), max=a.max(axis=0).tolist())
    model['accessors'].append(item);return len(model['accessors'])-1

pr = model['meshes'][0]['primitives'][0];positions = read(pr['attributes']['POSITION'])
lo, hi = positions.min(0), positions.max(0);scale = (hi[1]-lo[1])/1.8
origin = np.array([(lo[0]+hi[0])/2, lo[1], (lo[2]+hi[2])/2])
metres = (positions-origin)/scale
indices = read(pr['indices']).reshape(-1, 3)
joints = read(pr['attributes']['JOINTS_0']);weights = read(pr['attributes']['WEIGHTS_0'])
skin = model['skins'][0];names = [model['nodes'][i]['name'] for i in skin['joints']]

def material(name, rgb, normal=False):
    m = {'name': name, 'pbrMetallicRoughness': {'baseColorFactor': list(rgb)+[1], 'metallicFactor': 0, 'roughnessFactor': .82}}
    if normal:m['normalTexture'] = {'index': 1, 'scale': .35}
    model['materials'].append(m);return len(model['materials'])-1

shirt = material('AeroVista.Human.Shirt', (.93, .95, .96), True)
trousers = material('AeroVista.Human.Trousers', (.018, .029, .052), True)
navy = material('Captain navy wool', (.014, .023, .043))
black = material('Polished black leather', (.012, .014, .018))
gold = material('Captain gold insignia', (.78, .55, .17))
white = material('White shirt collar', (.94, .96, .97))
groups = {0: [], shirt: [], trousers: [], black: []}
for triangle in indices:
    p = metres[triangle].mean(0)
    # Keep the photographed skin on the face, neck, hands and forearms.
    dominant = [names[int(joints[v, np.argmax(weights[v])])] for v in triangle]
    arms = any(any(s in n for s in ('ForeArm', 'Hand', 'Finger')) for n in dominant)
    if p[1] < .12: mat = black
    elif p[1] < 1.02 and not arms: mat = trousers
    elif p[1] < 1.52 and p[1] > .98 and not arms:mat = shirt
    else:mat = 0
    groups[mat].extend(triangle.tolist())
body = []
attributes={name:read(index) for name,index in pr['attributes'].items()}
for mat, ix in groups.items():
    if ix:
        used,remap=np.unique(ix,return_inverse=True)
        attrs={name:accessor(values[used],model['accessors'][pr['attributes'][name]]['type'],model['accessors'][pr['attributes'][name]]['componentType']) for name,values in attributes.items()}
        body.append({'attributes':attrs,'indices':accessor(remap.reshape(-1,1),'SCALAR',5125),'material':mat})

# A second, accessory-free body is used by passengers and airport workers.
civilian = copy.deepcopy(model);civilian['meshes'][0]['primitives'] = copy.deepcopy(body)
civilian['materials'][shirt]['pbrMetallicRoughness']['baseColorFactor'] = [.25, .38, .49, 1]
civilian['buffers'][0] = {'uri': 'civilian.bin', 'byteLength': len(data)}
(root / 'civilian.bin').write_bytes(data)
(root / 'civilian.gltf').write_text(json.dumps(civilian, separators=(',', ':'))+'\n')
model['meshes'][0]['primitives'] = body

geometry = {}
def triangle(a, b, c, mat, bone):
    vertices = geometry.setdefault((mat, bone), [])
    a,b,c = (np.array(p, float) for p in (a,b,c));n = np.cross(b-a,c-a);length = np.linalg.norm(n)
    if length < 1e-9:return
    for p in (a,b,c):vertices.append((p, n/length))

def box(p, half, mat, bone):
    p,half = np.array(p),np.array(half)
    corners = [p+half*np.array(v) for v in [(-1,-1,-1),(1,-1,-1),(1,1,-1),(-1,1,-1),(-1,-1,1),(1,-1,1),(1,1,1),(-1,1,1)]]
    for a,b,c,d in [(0,3,2,1),(4,5,6,7),(0,4,7,3),(1,2,6,5),(3,7,6,2),(0,1,5,4)]:
        triangle(corners[a],corners[b],corners[c],mat,bone);triangle(corners[a],corners[c],corners[d],mat,bone)

chest = 'mixamorig:Spine2';head = 'mixamorig:Head'
def surface(axis, a, b):
    """Ray-project a fitting point onto the source shirt triangles."""
    plane = [i for i in range(3) if i != axis];point=np.array([a,b]);highest=-1e6
    for ix in indices:
        tri=metres[ix];uv=tri[:,plane]
        if axis==1 and (tri[:,1].max()>1.56 or tri[:,1].max()<1.25):continue
        if np.any(point<uv.min(0)-1e-6) or np.any(point>uv.max(0)+1e-6):continue
        matrix=np.column_stack((uv[1]-uv[0],uv[2]-uv[0]));det=np.linalg.det(matrix)
        if abs(det)<1e-10:continue
        v,w=np.linalg.solve(matrix,point-uv[0]);u=1-v-w
        if min(u,v,w)>=-1e-5:highest=max(highest,u*tri[0,axis]+v*tri[1,axis]+w*tri[2,axis])
    if highest< -100:
        candidates=metres[(metres[:,1]>1.3)&(metres[:,1]<1.56)] if axis==1 else metres
        distances=np.sum((candidates[:,plane]-point)**2,axis=1)
        highest=candidates[distances<=distances.min()+.0001,axis].max()
    return highest
# Tapered tie sits on the chest, with a separate knot and folded collar leaves.
tie=[(1.42,.022),(1.38,.020),(1.30,.023),(1.22,.027),(1.14,.032),(1.10,.032),(1.07,0)]
for (y0,w0),(y1,w1) in zip(tie,tie[1:]):
    a=(-w0,y0,surface(2,-w0,y0)+.007);b=(-w1,y1,surface(2,-w1,y1)+.007)
    c=(w1,y1,surface(2,w1,y1)+.007);d=(w0,y0,surface(2,w0,y0)+.007)
    triangle(a,b,c,navy,'fit');triangle(a,c,d,navy,'fit')
box((0,1.424,surface(2,0,1.424)+.013),(.023,.022,.010),navy,chest)
triangle((-.085,1.454,.068),(-.045,1.384,.124),(-.025,1.451,.109),white,chest)
triangle((.085,1.454,.068),(.025,1.451,.109),(.045,1.384,.124),white,chest)
for side in (-1,1):
    # The epaulette lies above the shoulder cloth and follows the upper torso.
    def shoulder(x0,x1,z0,z1,mat,lift):
        a=(x0,surface(1,x0,z0)+lift,z0);b=(x0,surface(1,x0,z1)+lift,z1)
        c=(x1,surface(1,x1,z1)+lift,z1);d=(x1,surface(1,x1,z0)+lift,z0)
        triangle(a,b,c,mat,'fit');triangle(a,c,d,mat,'fit')
    x0,x1=sorted([side*.11,side*.23]);shoulder(x0,x1,-.055,.025,navy,.004)
    for stripe in range(4):
        x=side*(.13+stripe*.024);shoulder(x-.006,x+.006,-.050,.020,gold,.007)
    # Breast pockets and captain's wing pin.
    box((side*.095,1.277,.128),(.040,.042,.004),shirt,chest)
box((.093,1.355,.131),(.050,.009,.004),gold,chest)
box((.093,1.355,.137),(.012,.016,.003),gold,chest)
for h in (1.12,1.20,1.28,1.36):box((.038,h,.133),(.0035,.0035,.002),black,chest)
for i in range(32):
    a,b=i*np.pi/16,(i+1)*np.pi/16
    lower=lambda t:(.165*np.cos(t),1.007,.021+.109*np.sin(t))
    upper=lambda t:(.165*np.cos(t),1.043,.021+.109*np.sin(t))
    triangle(lower(a),upper(a),upper(b),black,'mixamorig:Hips')
    triangle(lower(a),upper(b),lower(b),black,'mixamorig:Hips')
box((0,1.025,.137),(.025,.014,.006),gold,'mixamorig:Hips')
# Peaked service cap: fitted elliptical crown, dark band, projecting visor.
for i in range(32):
    a,b = np.array([np.cos(i*np.pi/16),np.sin(i*np.pi/16)]),np.array([np.cos((i+1)*np.pi/16),np.sin((i+1)*np.pi/16)])
    lower = lambda v: (.104*v[0],1.756,-.025+.105*v[1])
    upper = lambda v: (.112*v[0],1.815,-.025+.111*v[1])
    triangle(lower(a),upper(b),lower(b),navy,head);triangle(lower(a),upper(a),upper(b),navy,head)
    triangle((0,1.834,-.025),upper(b),upper(a),navy,head)
    if a[1] > -.15 and b[1] > -.15:
        triangle((0,1.759,.047),(.132*b[0],1.737,.053+.119*b[1]),(.132*a[0],1.737,.053+.119*a[1]),black,head)
box((0,1.787,.083),(.022,.016,.005),gold,head)
for (mat,bone),vertices in geometry.items():
    if bone=='fit':
        nearest=[int(np.argmin(np.sum((metres-p)**2,axis=1))) for p,n in vertices]
        fitted_joints=joints[nearest];fitted_weights=weights[nearest]
    else:
        fitted_joints=[[names.index(bone),0,0,0]]*len(vertices);fitted_weights=[[1,0,0,0]]*len(vertices)
    attrs = {'POSITION': accessor(np.array([p for p,n in vertices])*scale+origin,'VEC3'),
             'NORMAL': accessor([n for p,n in vertices],'VEC3'),
             'JOINTS_0': accessor(fitted_joints,'VEC4',5123),
             'WEIGHTS_0': accessor(fitted_weights,'VEC4')}
    model['meshes'][0]['primitives'].append({'attributes':attrs,'indices':accessor(np.arange(len(vertices)).reshape(-1,1),'SCALAR',5125),'material':mat})
model['buffers'][0] = {'uri':'pilot.bin','byteLength':len(data)}
model['asset']['copyright'] += ' AeroVista adaptation: fitted captain uniform, cap, collar, tie, epaulettes and insignia.'
(root / 'pilot.bin').write_bytes(data)
(root / 'pilot.gltf').write_text(json.dumps(model,separators=(',',':'))+'\n')
manifest = json.loads((root/'manifest.json').read_text())
manifest['changes'] = manifest['changes'].split(' Uniform adaptation:')[0] + ' Uniform adaptation: white shirt, navy trousers, leather shoes, skinned cap, collar, tie, four-stripe epaulettes, wing badge and belt. Accessory-free civilian body retained.'
manifest['files'] = {name:hashlib.sha256((root/name).read_bytes()).hexdigest() for name in ('pilot.gltf','pilot.bin','civilian.gltf','civilian.bin','albedo.png','normal.png')}
(root/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
print('Prepared captain uniform and civilian body')
