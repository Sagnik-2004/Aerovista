#!/usr/bin/env python3
"""Blender authoring script: export supersteve's CC0 Stef with its real walk.

blender -b --python tools/prepare_passengers.py -- /path/to/stef_npc1_1.zip
Only Blender and the original archive are needed; runtime uses bundled glTF.
"""
import bpy
import hashlib
import json
from pathlib import Path
import sys
import tempfile
import zipfile
from urllib.parse import unquote

archive = Path(sys.argv[sys.argv.index('--')+1])
out = Path(__file__).resolve().parents[1]/'assets/models/passengers'
out.mkdir(parents=True,exist_ok=True)
with tempfile.TemporaryDirectory(prefix='aerovista-stef-') as folder:
    folder = Path(folder)
    with zipfile.ZipFile(archive) as z:
        for name in z.namelist():
            if Path(name).name != name:raise ValueError('Unexpected archive path')
            (folder/name).write_bytes(z.read(name))
    bpy.ops.wm.open_mainfile(filepath=str(folder/'npc girl stef!.blend'))
    if bpy.context.object and bpy.context.object.mode != 'OBJECT':bpy.ops.object.mode_set(mode='OBJECT')
    # Legacy Blender Internal materials do not export as Principled materials.
    # Rebind the supplied maps explicitly; retain the authored UVs and geometry.
    images = {}
    for path in folder.glob('*.jpg'):images[path.stem.lower()] = bpy.data.images.load(str(path))
    textures = {'mouth2':'mouth SUPER!', 'ear':'2014-12-31 22.17.24', 'eye':'myeye',
                'girljeams1':'girl jeans','female blueshirt1':'girlshirt1',
                'fem head HD 2':'headHDfem2','shoes2':'shoes2','super ladyarms':'ladyarms'}
    for mat in bpy.data.materials:
        image = images.get(textures.get(mat.name,'').lower())
        mat.use_nodes = True;tree=mat.node_tree;tree.nodes.clear()
        bsdf=tree.nodes.new('ShaderNodeBsdfPrincipled');bsdf.inputs['Roughness'].default_value=.8
        output=tree.nodes.new('ShaderNodeOutputMaterial');tree.links.new(bsdf.outputs['BSDF'],output.inputs['Surface'])
        if image:
            tex=tree.nodes.new('ShaderNodeTexImage');tex.image=image;tree.links.new(tex.outputs['Color'],bsdf.inputs['Base Color'])
        else:bsdf.inputs['Base Color'].default_value=(.13,.10,.08,1)
    rig=next(o for o in bpy.data.objects if o.type=='ARMATURE')
    rig.animation_data_create();rig.animation_data.action=bpy.data.actions['apose']
    bpy.context.scene.frame_set(1)
    # Remove hidden duplicates, keep the meshes actually used by the scene rig.
    bpy.ops.object.select_all(action='DESELECT')
    selected=[]
    for obj in bpy.context.scene.objects:
        if obj==rig or (obj.type=='MESH' and not obj.hide_render and not obj.hide_viewport):
            obj.select_set(True);selected.append(obj.name)
    bpy.context.view_layer.objects.active=rig
    bpy.ops.export_scene.gltf(filepath=str(out/'female.gltf'),export_format='GLTF_SEPARATE',
        use_selection=True,export_animations=True,export_animation_mode='ACTIONS',
        export_force_sampling=True,export_frame_range=False,export_def_bones=True,
        export_yup=True,export_image_format='AUTO',export_materials='EXPORT')
    print('Exported',selected,'bones',len(rig.data.bones),'actions',[(a.name,a.frame_range[:]) for a in bpy.data.actions])

# Keep the runtime's deliberately strict plain-local-resource policy.
model=json.loads((out/'female.gltf').read_text())
for i,image in enumerate(model.get('images',[])):
    original=out/unquote(image['uri']);name='texture-'+str(i)+original.suffix
    if original.name!=name:original.rename(out/name)
    image['uri']=name
(out/'female.gltf').write_text(json.dumps(model,separators=(',',':'))+'\n')

manifest={'source':'https://opengameart.org/content/npc-girl-stef',
          'download':'https://opengameart.org/sites/default/files/stef_npc1_1.zip',
          'author':'supersteve','license':'CC0-1.0',
          'source_zip_sha256':hashlib.sha256(archive.read_bytes()).hexdigest(),
          'changes':'Legacy Blender materials converted to Principled and rebound to supplied maps. Rig, UVs and authored animation clips exported to glTF. Runtime caches walk poses; child variants use age-adjusted proportions.',
          'files':{p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(out.iterdir()) if p.name not in ('manifest.json','LICENSE.txt')}}
(out/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
(out/'LICENSE.txt').write_text('npc girl Stef by supersteve\nhttps://opengameart.org/content/npc-girl-stef\nCC0 1.0 Universal\nhttps://creativecommons.org/publicdomain/zero/1.0/\nSee manifest.json for archive provenance and conversion.\n')
