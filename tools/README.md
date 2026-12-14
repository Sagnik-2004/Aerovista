# Developer tools

Normal builds use bundled runtime assets. No asset downloads, pip, Assimp or
Blender are needed to build/run.

- `check_assets.py`: required resources and SHA-256 integrity.
- `check_release.py`: repository packaging, local documentation links and assets.
- `benchmark.py`: repeatable day/dusk/night/rain samples and optional route segments.
- `frame_report.py`: summarize existing buffered frame traces.
- `compact_cockpit.py`: lossless storage compaction of the prepared shared interior.

The `prepare_*`, `aircraft_asset_tools.py` and C++ image utilities are optional
asset-authoring adapters, retained for provenance and GPL source reproducibility.
Original bulky supplied ZIPs are not needed by the game and are omitted from the
repository. See each adapter's docstring for its authoring dependencies and input
archive names. See `assets/licenses/authoring_sources.json` for their hashes.
Prepared GLB/glTF files, image maps, licenses and corresponding GPL source remain
bundled. Never run the authoring adapters as an installation step.
