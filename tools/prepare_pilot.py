#!/usr/bin/env python3
"""Reproduce the bundled CC0 pilot conversion (authoring only; not used at runtime).

Download https://opengameart.org/sites/default/files/baldman_painted_rigged.zip
and run: python3 tools/prepare_pilot.py /path/to/baldman_painted_rigged.zip
Requires the Assimp command-line exporter; Python uses only its standard library.
"""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import tempfile
import zipfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('archive', type=Path)
parser.add_argument('--output', type=Path, default=Path(__file__).resolve().parents[1] / 'assets/models/pilot')
args = parser.parse_args()
args.output.mkdir(parents=True, exist_ok=True)
source_hash = hashlib.sha256(args.archive.read_bytes()).hexdigest()

with tempfile.TemporaryDirectory(prefix='aerovista-pilot-') as folder:
    source = Path(folder)
    names = ('BaldMan_Painted_Rigged.fbx', 'BaldMan_Default_AlbedoTransparency.png', 'BaldMan_Default_Normal.png')
    with zipfile.ZipFile(args.archive) as archive:
        for name in names:
            # Extract only the expected files, without accepting archive paths.
            (source / name).write_bytes(archive.read(name))
    subprocess.run(['assimp', 'export', str(source / names[0]), str(source / 'pilot.gltf'), '-f', 'gltf2'], check=True)
    model = json.loads((source / 'pilot.gltf').read_text())
    for buffer in model['buffers']:
        name = buffer['uri']
        if Path(name).name != name:
            raise ValueError('Unexpected exported buffer path')
        shutil.copy2(source / name, args.output / name)
    shutil.copy2(source / names[1], args.output / 'albedo.png')
    shutil.copy2(source / names[2], args.output / 'normal.png')
    model['images'] = [{'uri': 'albedo.png'}, {'uri': 'normal.png'}]
    model['samplers'] = [{'magFilter': 9729, 'minFilter': 9987, 'wrapS': 10497, 'wrapT': 10497}]
    model['textures'] = [{'sampler': 0, 'source': 0}, {'sampler': 0, 'source': 1}]
    model['materials'] = [{
        'name': 'Clothed human skin and fabric',
        'pbrMetallicRoughness': {'baseColorFactor': [1, 1, 1, 1], 'baseColorTexture': {'index': 0},
                                 'metallicFactor': 0, 'roughnessFactor': .85},
        'normalTexture': {'index': 1, 'scale': .65}, 'alphaMode': 'OPAQUE',
    }]
    model['asset']['copyright'] = ('CC0 1.0. Bald Man - Rigged by EmoPreben, OpenGameArt.org. '
                                   'Converted FBX to glTF; restored texture bindings.')
    (args.output / 'pilot.gltf').write_text(json.dumps(model, separators=(',', ':')) + '\n')

files = ('pilot.gltf', 'pilot.bin', 'albedo.png', 'normal.png')
manifest = {
    'source': 'https://opengameart.org/content/bald-man-rigged',
    'download': 'https://opengameart.org/sites/default/files/baldman_painted_rigged.zip',
    'author': 'EmoPreben', 'license': 'CC0-1.0',
    'license_url': 'https://creativecommons.org/publicdomain/zero/1.0/',
    'source_zip_sha256': source_hash,
    'changes': ('FBX converted using Assimp glTF2 exporter; albedo and normal bindings restored; '
                'nonmetallic rough material. Geometry and skeleton retained. Runtime scales to 1.8 m and animates the rig.'),
    'files': {name: hashlib.sha256((args.output / name).read_bytes()).hexdigest() for name in files},
}
(args.output / 'manifest.json').write_text(json.dumps(manifest, indent=2) + '\n')
(args.output / 'LICENSE.txt').write_text(
    'Bald Man - Rigged\nAuthor: EmoPreben\nSource: https://opengameart.org/content/bald-man-rigged\n'
    'License: CC0 1.0 Universal\nhttps://creativecommons.org/publicdomain/zero/1.0/\n\n'
    'Released by the author under CC0. See manifest.json for archive hash and conversion details.\n')
print('Prepared pilot in', args.output)
