#!/usr/bin/env python3
"""Compress two supplied image sequences to one mipmapped 64-frame runtime atlas."""
import pathlib,zipfile,tempfile,subprocess,hashlib,json
root=pathlib.Path(__file__).resolve().parents[1];out=root/'assets/effects';out.mkdir(exist_ok=True)
with tempfile.TemporaryDirectory(prefix='av-explosion-') as temporary:
 p=pathlib.Path(temporary);exe=p/'prepare'
 subprocess.run(['g++','-O2','-std=c++17','-I'+str(root/'third_party/stb'),str(root/'tools/prepare_explosion_atlas.cpp'),'-o',str(exe)],check=True)
 paths=[];sources=[]
 for sequence in [1,2]:
  source=root/f'Explosion{sequence}.zip';sources.append({'archive':source.name,'sha256':hashlib.sha256(source.read_bytes()).hexdigest()})
  with zipfile.ZipFile(source) as z:
   images=sorted(n for n in z.namelist() if n.lower().endswith('.png'))
   for frame in range(32):
    name=images[round(frame*(len(images)-1)/31)];target=p/f's{sequence}-{frame:02}.png';target.write_bytes(z.read(name));paths.append(str(target))
 subprocess.run([str(exe),str(out/'explosions.png')]+paths,check=True)
target=out/'explosions.png';metadata={'sources':sources,'frames_per_sequence':32,'grid':[8,8],'tile':256,'padding':4,'files':{'explosions.png':hashlib.sha256(target.read_bytes()).hexdigest()},'note':'User supplied sequences; RGBA, alpha-weighted linear-light downsampling, four-pixel transparent gutters.'};(out/'manifest.json').write_text(json.dumps(metadata,indent=2)+'\n');print('Prepared',target,target.stat().st_size,'bytes')
