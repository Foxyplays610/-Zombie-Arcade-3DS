# Legacy — update archive
Versions are retrospective: the original playable dot prototype is 0.0; the first arena update is 1.0. All distinct subsequent repository changes are numbered, including build fixes and maintenance entries. Original setup/upload duplicates are grouped with version 0.0. Hollow Cathedral is 62.0, Legacy is 63.0, and Cathedral Polish is 64.0 and Night Performance is 65.0.

The images in Legacy are labeled historical reconstructions, not screenshots captured from a 3DS. The preview renderer uses historical map grids extracted from the original C source, the original dot palette, historical 12-pixel character matrices, and the existing 32-pixel art and level tile generators.

Controls: D-pad/Touch previous or next, L/R jump 10, X/Y first/latest, B back. All entries are available immediately and require no save changes. The texture is only drawn in the archive. Future versions should append new entries and preserve existing numbers; the packer now grows the preview archive in compact 64-entry RGB565 atlas pages, with the final page sized to fit.

Source metadata: assets/legacy_history.json, source/legacy_history.h. Run the packer as part of the standard Make build. 
