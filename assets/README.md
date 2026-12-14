# Bundled Stage 3 assets

Four ambientCG CC0 photographic colour maps and one original paint PNG ship
inside textures/. There are no runtime downloads. Provenance and file hashes
are in texture_sources.json; licenses/CC0_assets.md explains reuse.

JPEG and PNG are loaded by bundled stb_image, cached by absolute path and colour
space, uploaded as sRGB colour maps and mipmapped. The GPU upload cap is 256 pixels in Low or 1024 in High; original files
remain bundled unchanged. Missing, invalid or excessive input produces a
logged checker fallback; tools/check_assets.py detects absent/modified bundled
assets before launch. The generated 1024 (Low) or 2048 (High) R8 road mask is linear data and not an
image download. Its texels map world X/Z to the same terrain surface.

The aircraft/cockpit still use the Stage 2 procedural geometry with paint.
Real glTF models and animations remain Stage 6. The procedural sky replaces the
need for a 360-degree panorama and can respond continuously to all times of day.
