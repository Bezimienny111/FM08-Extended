# Source checkpoint — 4 December 2026

This branch preserves current development code, tests and documentation. It is not a release or a claim that every feature is complete.

The normal repository src/, native/, documentation/ and tests/ contain current launcher development sources. workspace/ preserves selected files that live outside Git or under the ignored data/ tree: Database Workbench source/configuration, the accepted isolated ColdStart native source variant, and the 3D viewer with its licensed assets and retained replay test fixtures.

The root native/UefaModern sources are not automatically the accepted ColdStart 913097d3 variant. Its exact source is preserved at the path recorded in MANIFEST.json. Build receipts, complete binary ancestry and a compiled release are separate local artifacts; do not rebuild the root and label it the accepted private package without validating the binding.

For source restoration, recover the normal repository and copy workspace/ into a separate FM08dev workspace, preserving its relative paths. Existing databases/saves must be backed up separately before any restoration. Original FM files, database packages, playable saves, recorded video, browser profiles and build outputs are deliberately excluded.

The viewer R3 has source and browser checks for benches, presentation warmups/medical team, distance-driven gait, movement-facing and hand-attached assistant flags. Live visual acceptance remains pending. Warming and medical behavior are visual approximations, not recovered native instructions. The active launcher button still points to the earlier immutable viewer; R3 is a standalone private trial.

FM08-Database-Tools has its own source backup branch in its existing GitHub repository. The dated OpenFM2007 reference is a separate local clone; the adjacent reference receipt records its upstream URL and exact HEAD. Neither old reference copy was changed.

MANIFEST.json records the final SHA-256 of copied files. The snapshot subtree disables Git newline conversion to preserve those bytes. License/third-party notices accompany viewer assets. No game installation, proprietary database dump or save is required in this Git backup.
