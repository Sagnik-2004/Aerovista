> Reference notes: equations and original trainer/loader examples are retained.
> Current fleet parameters and rendering policies are described in the README,
> configuration files and architecture notes.

> Historical Stage 6 notes. Version 0.10.1 adds normal, metallic/roughness, AO and emissive maps plus GGX direct sun. See world_expansion.md.

# Stage 6 model pipeline

ModelCache canonicalises asset paths and returns shared immutable ModelAsset
records. The cgltf C parser handles format structures; our C++ wrapper owns
resource policy, accessor adaptation, scene/material/image records, validation,
normal generation, bounds, animation evaluation and caching. Parser memory is
released after data is copied; cached assets contain no OpenGL objects.

Node world = parentWorld * local. Bind matrices and TRS are retained. Animation
builds per-instance poses, keeping static matrix ancestors intact. STEP holds
keys, LINEAR uses lerp/quaternion slerp and CUBICSPLINE uses Hermite tangents.
The aircraft adapter postmultiplies local hinge rotations on the prepared node
origins. Wheel children inherit gear movement. Shared source nodes are not edited.

ModelRenderer owns static VAO/VBO/EBO and texture resources while the GL context
lives. It reuses per-asset geometry/images across frames and repeated requests.
Image/sampler/sRGB interpretation is part of texture identity. F7 changes the
draw branch, not physical state or asset bytes. Asset hot reload is not supported.

Encoded glTF images retain top-row/v=0 orientation: unlike the terrain path,
image decoding is not vertically flipped. GPU tests use coloured corners to
check this. Base colour uses sRGB sampling; factors/vertex colours stay linear.
Mipmaps, wrap/filter settings and quality texture caps are applied.

Opaque/masked primitives write depth; alpha masks discard below cutoff. Blend
primitives sort back-to-front and disable depth writes. Double-sided materials
flip back-face normals, and negative matrix determinant changes front-face
winding. Render state is restored before procedural axes/UI. Shading shares the
world environment but uses a lightweight scalar material approximation; full
PBR maps/IBL, skinning and general compressed extensions are outside this release.

Local files/base64 resources are bounded, validated and copied. File/buffer/image
budgets are 64 MiB, nodes 2048, vertices/triangles 500k, and decoded image dimensions
4096 maximum. Invalid/missing/unsupported assets or image-decode failures log a
reason and select procedural fallback. There are no runtime network requests.

Primary references: https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html
and https://github.com/jkuhlmann/cgltf . The parser is bundled under MIT;
asset licensing/attribution is recorded independently.
