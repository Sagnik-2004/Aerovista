# Cessna 172 asset attribution

Original work: **Cessna 172**, by **e737** (https://sketchfab.com/e0057537).
Original model: https://sketchfab.com/3d-models/cessna-172-64cddaee5aff470682659a8c08525046
Licence: **Creative Commons Attribution 4.0 International (CC BY 4.0)**,
https://creativecommons.org/licenses/by/4.0/ .

Source used: God's Eye View / bilawalsidhu repository, commit `c0a5d4141d4fa6f7648910cedd98654f2381989d`.
https://github.com/bilawalsidhu/gods-eye-view/blob/c0a5d4141d4fa6f7648910cedd98654f2381989d/public/models/README.md
Prior modifications: geometry/material optimisation, 256px WebP textures,
metre-scale +Y-up/-X-nose, centred origin. The upstream GLB and attribution
are retained in source/. Embedded asset.extras confirms author/licence/source.
The original Sketchfab page returned HTTP 403 during inspection; attribution
is grounded in the upstream README and embedded asset metadata.

AeroVista modifications: WebP images converted losslessly from their decoded
RGBA pixels to PNG; optional IOR/specular extensions removed from this teaching
material path; all triangles preserved but regrouped into named rigid parts;
new hierarchy and approximate control/gear pivots; nose -X rotated to -Z,
uniform scale 0.8 and small Y seating offset. Derived GLB and external-buffer
glTF are supplied. This is a visual adaptation of a fixed-gear C172 into the
generic teaching simulation, including synthetic gear retraction, not a
flight-tested C172 configuration. Source geometry has no authored animation rig.
No creator endorsement is implied. Retain this attribution and the prior
modification notices when redistributing.

Nose gear assembly raised 0.02691593 m to match the main-tyre ground line.

A root +1.3776 m Z alignment places the main tyre contacts near the Stage 5
main-wheel longitudinal location. Nose gear and airframe remain approximate
visual/collision proxies; source proportions are preserved.
