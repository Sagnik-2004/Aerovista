#!/usr/bin/env python3
"""Check bundled source hashes and the stage's mandatory runtime resources."""
from pathlib import Path
import hashlib,json,sys

root=Path(__file__).resolve().parents[1]
required=['shaders/boarding_aperture.glsl','shaders/forest.vert','shaders/forest.frag','shaders/forest_depth.vert','shaders/water.glsl','shaders/local_lights.glsl','shaders/basic.vert','shaders/basic.frag','config/app.ini','config/controls.ini','assets/asset_manifest.csv','assets/texture_sources.json','assets/licenses/CC0_assets.md','config/time.ini','config/flight.ini','shaders/sky.vert','shaders/sky.frag','shaders/low.vert','shaders/low.frag','shaders/sky_low.frag']
required.extend(['shaders/depth.vert','shaders/depth.frag','shaders/depth_view.vert',
                 'shaders/depth_view.frag','shaders/sun_shadow.glsl','shaders/imported.vert','shaders/imported.frag'])
required.extend(['shaders/fog.glsl','shaders/smoke.vert','shaders/smoke.frag',
                 'shaders/present.vert','shaders/present.frag'])
required.extend(['shaders/clouds.glsl','shaders/airport_surfaces.glsl'])
required.extend(['config/checkpoints.csv'])
required.extend(['assets/textures/landscape.png','assets/expansion_texture_sources.json','config/b738.ini','config/region_checkpoints.csv','shaders/cockpit_displays.glsl','shaders/landcover.glsl','shaders/heightfield.glsl','assets/textures/facade.png','assets/models/b738/exterior.glb','assets/models/b738/cockpit.glb','assets/models/b738/source.tar.gz','assets/models/b738/LICENSE.txt','assets/models/airliners/B737_nologo.glb','assets/models/airliners/A320_nologo.glb','assets/models/airliners/LICENSE.txt'])
required.extend(['assets/models/pilot/pilot.gltf','assets/models/pilot/pilot.bin','assets/models/pilot/civilian.gltf','assets/models/pilot/civilian.bin','assets/models/pilot/albedo.png','assets/models/pilot/normal.png','assets/models/pilot/LICENSE.txt','assets/models/pilot/manifest.json','assets/models/passengers/female.gltf','assets/models/passengers/female.bin','assets/models/passengers/manifest.json','assets/models/passengers/LICENSE.txt'])
required.append('assets/models/mig29/LICENSE.txt')
errors=[]
for folder in ['assets/models/etihad','assets/models/b757','assets/models/c182','assets/models/mig29','assets/models/beluga','assets/effects','assets/effects/water']:
    manifest=root/folder/'manifest.json'
    if not manifest.is_file():errors.append('Missing supplied-asset manifest '+folder)
    else:
        for name,expected in json.loads(manifest.read_text())['files'].items():
            file=manifest.parent/name
            if not file.is_file() or hashlib.sha256(file.read_bytes()).hexdigest()!=expected:errors.append('Supplied asset missing/hash mismatch '+str(file))

required.extend(['shaders/grass.vert','shaders/grass.frag','shaders/tonemap.frag','assets/models/grass/meadow.gltf','assets/models/grass/grass.bin','assets/models/grass/manifest.json','assets/textures/meadow_albedo.jpg','assets/textures/meadow_normal.jpg'])
required.extend(['shaders/water_splash.vert','shaders/water_splash.frag','assets/effects/water/ocean-LICENSE.txt','assets/effects/water/splash-LICENSE.txt'])
grass_manifest=root/'assets/models/grass/manifest.json'
if grass_manifest.is_file():
    for name,expected in json.loads(grass_manifest.read_text())['files'].items():
        file=grass_manifest.parent/name
        if not file.is_file():errors.append('Missing grass asset '+name)
        elif hashlib.sha256(file.read_bytes()).hexdigest()!=expected:errors.append('Grass hash mismatch '+name)
pilot_manifest=root/'assets/models/pilot/manifest.json'
if pilot_manifest.is_file():
    for name,expected in json.loads(pilot_manifest.read_text())['files'].items():
        file=pilot_manifest.parent/name
        if not file.is_file():errors.append('Missing pilot asset '+name)
        elif hashlib.sha256(file.read_bytes()).hexdigest()!=expected:errors.append('Pilot hash mismatch '+name)
for relative in required:
    if not (root/relative).is_file():errors.append('Missing '+relative)
passengers=root/'assets/models/passengers/manifest.json'
if passengers.is_file():
    for name,expected in json.loads(passengers.read_text())['files'].items():
        file=passengers.parent/name
        if not file.is_file():errors.append('Missing passenger asset '+name)
        elif hashlib.sha256(file.read_bytes()).hexdigest()!=expected:errors.append('Passenger hash mismatch '+name)
manifest=root/'third_party/source_manifest.json'
if not manifest.is_file():errors.append('Missing third_party/source_manifest.json')
else:
    for row in json.loads(manifest.read_text()):
        file=root/'third_party'/row['path']
        if not file.is_file():errors.append('Missing '+str(file.relative_to(root)))
        elif hashlib.sha256(file.read_bytes()).hexdigest()!=row['sha256']:errors.append('Hash mismatch '+row['path'])
textures=root/'assets/texture_sources.json'
if textures.is_file():
    for row in json.loads(textures.read_text()):
        file=root/row['path']
        if not file.is_file():errors.append('Missing '+row['path'])
        elif hashlib.sha256(file.read_bytes()).hexdigest()!=row['sha256']:errors.append('Texture hash mismatch '+row['path'])
for row in json.loads((root/'assets/model_sources.json').read_text()):
    file=root/row['path']
    if not file.is_file():errors.append('Missing '+row['path'])
    elif hashlib.sha256(file.read_bytes()).hexdigest()!=row['sha256']:errors.append('Model hash mismatch '+row['path'])
for row in json.loads((root/'assets/expansion_texture_sources.json').read_text()):
    file=root/row['path']
    if not file.is_file():errors.append('Missing '+row['path'])
    elif hashlib.sha256(file.read_bytes()).hexdigest()!=row['sha256']:errors.append('Expansion texture hash mismatch '+row['path'])
for error in errors:print(error,file=sys.stderr)
print('PASS: resources, texture hashes, model/source hashes and bundled dependency hashes' if not errors else 'FAIL: resource check')
sys.exit(bool(errors))
