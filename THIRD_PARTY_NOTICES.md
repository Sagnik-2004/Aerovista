# Third-party notices

AeroVista's original source is MIT-licensed. Vendored code and third-party art
retain the licenses below. Keep these notices, the per-asset attribution files,
and the bundled corresponding source when redistributing. The complete asset
bundle is not collectively covered by the root MIT license.

## Libraries

| Component | Version/revision | License |
| --- | --- | --- |
| GLAD 2 | generator 2.0.8, reproducible OpenGL 3.3 core | [GLAD license](third_party/glad/LICENSE), generated Khronos notices |
| Dear ImGui | v1.91.9b | [MIT](third_party/imgui/LICENSE.txt) |
| stb | d14d46f6b44456eb88beac58cba833a4135d4c89 | [MIT/public-domain alternatives](third_party/stb/LICENSE), header notices |
| cgltf, Johannes Kuhlmann | 1.15, 85cd62382dfea638278962690cf515023f33ed00 | [MIT](third_party/cgltf/LICENSE) |

Original upstream files and their hashes are listed in
`third_party/source_manifest.json`. Dear ImGui's embedded stb notices are
retained. GLFW and GLM are installed as system packages and retain their own
licenses; they are not vendored here.

Upstream: [GLAD](https://github.com/Dav1dde/glad/tree/v2.0.8),
[ImGui](https://github.com/ocornut/imgui/tree/v1.91.9b),
[stb](https://github.com/nothings/stb/tree/d14d46f6b44456eb88beac58cba833a4135d4c89),
[cgltf](https://github.com/jkuhlmann/cgltf), [GLFW](https://www.glfw.org/),
[GLM](https://github.com/g-truc/glm).

## Upstream aircraft and people

| Asset | Author/source | License and adaptation |
| --- | --- | --- |
| 737-800 exterior/cockpit | [FlightGear 737-800](https://github.com/soitanen/737-800), commit 5faef486500aba227804b59b014faf9619e3a18d; Innis Cunningham (3D/panel), Syd Adams (instruments), David Culp (FDM), Michael Soitanen (development) | GPL-2.0; adapted GLBs, [license](assets/models/b738/LICENSE.txt), corresponding `source.tar.gz`, preparation metadata and `tools/prepare_transport.py` are bundled. AeroVista uses its own simulation/instrument code, not FlightGear systems/scripts. |
| Logo-free A320/B737 | [amvlab aircraft-models](https://github.com/amvlab/aircraft-models), commit 91d835e8e851b2317fe79af291c9fed6153fd525 | CC BY 4.0; original bytes and [license](assets/models/airliners/LICENSE.txt) retained; runtime orientation/scale adapted. |
| Cessna 172 | e737, via God's Eye View optimization | CC BY 4.0; [attribution/modifications](assets/models/c172/ATTRIBUTION.md), source and license are retained for the bundled loader/fallback assets. |
| MiG-29 — Fighter Jet — Free | [bohmerang](https://sketchfab.com/bohmerang), [source model](https://sketchfab.com/3d-models/mig-29-fighter-jet-free-0a21787096244220b246ec8747e7b09c) | **CC BY-NC-SA 4.0**; attribution, noncommercial and share-alike terms remain. [Original notice](assets/models/mig29/LICENSE.txt); adapted gear, control surfaces, textures and HUD bindings. |
| Bald Man — Rigged | [EmoPreben / OpenGameArt](https://opengameart.org/content/bald-man-rigged) | CC0 1.0; [license](assets/models/pilot/LICENSE.txt). Converted rig/maps; AeroVista adds a captain's uniform, accessories and contact gait. Civilian variants retain the original body. |
| npc girl Stef | [supersteve / OpenGameArt](https://opengameart.org/content/npc-girl-stef) | CC0 1.0; [license](assets/models/passengers/LICENSE.txt). Rebound materials and original walk/idle clips; runtime child proportions and clothing palettes adapted. |

## Maintainer-supplied aircraft and explosion sequences

The maintainer confirmed public redistribution permission on 14 December 2026
(Asia/Kolkata). The supplied inputs contained no separate standardized license
or detailed author/source information. They are excluded from the root MIT
license; see [the permission record](assets/licenses/SUPPLIED_ASSETS.md).

- Etihad A380: supplied OBJ components and FBX material palette; adapted fans,
  gear, controls and forward door in `assets/models/etihad/`.
- Boeing 757 exterior/livery and Icelandair 757 interior: adapted controls,
  live teaching instruments, seated view and supported native cabin handles.
  The shared interior also serves the A380 and Beluga.
- Cessna 182 Skylane: native interior/exterior, source propeller axis, fixed
  gear, separate ground equipment, supported controls and live display faces.
- Airbus Beluga: supplied exterior, connected/retractable gear, aligned tyres,
  fans and control surfaces; shared supplied 757 cockpit.
- Explosion1/Explosion2: the runtime atlas samples 32 frames from each supplied
  sequence, with alpha-weighted filtering and transparent gutters. Runtime
  shading adapts fire emission, mushroom smoke and sustained soot.

Source hashes, modification metadata and prepared-file hashes remain in each
asset's `manifest.json`. The bulky original authoring inputs are omitted from
the source package because normal builds use the bundled prepared assets.
The input inventory is [authoring_sources.json](assets/licenses/authoring_sources.json).
Optional reproduction tools are documented in [tools/README.md](tools/README.md).

Distant parked-aircraft LODs are derived at startup from the same supplied
geometry and materials. They retain the underlying model's license.
The shared cockpit's storage compaction preserves geometry, image pixels, UVs,
normals, materials and control bindings.

## Water assets

- This work is based on **ocean wave**, by
  [Andrea Marziano / 3dartel](https://sketchfab.com/3dartel),
  [source](https://sketchfab.com/3d-models/ocean-wave-f86f444dc7cc4458a0140f05a03c5896),
  **CC BY 4.0**. Its morph animation is baked into a bounded height/gradient/foam atlas.
- This work is based on **water splash**, by
  [KANG](https://sketchfab.com/kangjing0310),
  [source](https://sketchfab.com/3d-models/water-splash-85a1338a698e45708551448176f1207b),
  **CC BY 4.0**. Geometry is recentered, normalized and reduced for impact sheets.

Original notices and preparation/source hashes are under `assets/effects/water/`.

## Textures and original project content

Ground037, Ground054, Rock030, Asphalt012 and Grass001 by
[ambientCG](https://ambientcg.com/) are **CC0 1.0**. Original filename, source,
license and SHA-256 records are in [CC0_assets.md](assets/licenses/CC0_assets.md)
and `assets/texture_sources.json`. Grass001 colour/normal maps are included;
world and model textures use runtime caps and mipmaps.

`landscape.png` is original fictional aerial material generated with OpenAI
image generation on 14 November 2026, not real satellite imagery. Provenance
is recorded in `assets/expansion_texture_sources.json`.

World geometry, facade material, grass-blade geometry, weather fields,
boarding structures, procedural fallbacks, lighting layouts, flight/ground
simulation and instrument shaders are authored as part of AeroVista.

Run `python3 tools/check_assets.py` to verify bundled resources and hashes.
