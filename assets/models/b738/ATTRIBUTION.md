# FlightGear 737-800 model adaptation

Source: https://github.com/soitanen/737-800
Pinned commit: 5faef486500aba227804b59b014faf9619e3a18d
Licence: GNU General Public License version 2; full text in LICENSE.txt.

The upstream `737-ng-set-common.xml` credits David Culp (FDM), Syd Adams
(glass instruments), Innis Cunningham (3D and Panel), and Michael Soitanen
(current development). Preserve these credits and the included original sources.

AeroVista changes: original AC3D geometry converted to glTF 2.0/GLB; coordinates
changed to +X right, +Y up, -Z forward; static geometry batched by material;
rigid control-surface/gear groups and approximate pivots prepared; nose tyre
bottom aligned to the main tyres; diffuse maps reduced to at most 1024 pixels;
matching cockpit assembly and instrument frames included. Live PFD/ND/engine
screens use original AeroVista shader code. Optional source systems, FlightGear
Nasal scripts, sounds, JSBSim FDM and full avionics are not executed by AeroVista.
The simplified flight coefficients in config/b738.ini are AeroVista teaching
parameters, not the FlightGear FDM or certified 737 performance data.

`source.tar.gz` contains the unmodified corresponding geometry, maps, XML,
upstream README and licence used for the adaptation. The reproducible adapter is
`tools/prepare_transport.py` in the project ZIP; run it against the pinned full
repository. `preparation.json` records counts, dimensions, source, conversion
changes and prepared GLB hashes. The adapted model assets remain GPL-2.0.
