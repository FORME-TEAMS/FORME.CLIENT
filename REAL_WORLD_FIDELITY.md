# REAL-WORLD FIDELITY — FORME shared standard

Mandatory extension of MASTER_PROMPT.md for FORME.OAR, FORME.CLIENT and FORME.SERVER.

## Objective
Create a geographically and visually faithful 1:1 digital representation of the actual Brisbane and Gold Coast, Queensland—not a plausible generic Australian city. GTA VI-or-higher is a visual target, not a substitute for factual accuracy.

## Ground-truth hierarchy
1. Surveyed/as-built plans, geodetic control, authoritative LiDAR/DEM and cadastral/building datasets with known datum, epoch and license.
2. Current official council/state/federal open data and official transport datasets.
3. Licensed photogrammetry, terrestrial scans and dated georeferenced photography.
4. Multiple independent current photographs and measured references.
5. Inference only as a last resort, explicitly labelled reconstructed/estimated.

Record provider, source URL, retrieval/capture date, license and permissions, SHA-256, CRS, horizontal/vertical datum, epoch, processing, uncertainty and affected object IDs. Never redistribute copyrighted models or imagery without permission.

## Geographic fidelity
- One metre in source data equals one metre in world. Preserve actual road alignments, intersections, footprints, heights, setbacks, coastlines, dunes, river banks, bridges, slopes and distances.
- Preserve global georeferenced coordinates and datum transformations. Never shift, compress or distort the cities to shorten travel.
- Compare each tile to authoritative control points; report RMS, maximum horizontal/vertical residual, source resolution and uncertainty.
- Shoreline and beach profiles are time-stamped and tide/water-level aware; a coastline observation is not a permanent boundary.

## Object identity and architecture
Every significant asset has a stable object ID, exact location/orientation, measured dimensions and confidence status: SURVEYED, VERIFIED_FROM_MULTIPLE_SOURCES, RECONSTRUCTED or UNKNOWN. Model actual silhouette, massing, floor count, facade rhythm, windows, balconies, roofline, podium, entrances, visible services and distinctive details. Story Bridge, Q1 Tower, Cavill Avenue, Surfers Paradise beachfront and Brisbane River waterfront are unique assets, never generic substitutes. Unknown interiors/details remain explicitly unknown.

## Detail by distance
- Hero assets: full authored geometry for visible architectural features, correct bevels/thickness, plausible glass/metal/concrete, decals and wear.
- Street assets: complete facades, rooflines, entrances, windows, balconies and service equipment.
- District scale: faithful massing, roof heights, street widths, tree canopy, skyline and occlusion.
- LOD/HLOD may simplify geometry but must preserve silhouette, dimensions, material response and continuity. Stream high-detail geometry and texture mips before they become visible. No visible pop, blur or low-resolution fallback in normal movement.

## No invented precision
If exact evidence is unavailable, state what is known, estimated and uncertain. Never present guessed dimensions, facade details, interior layouts, material identities or licenses as facts. Keep assets non-final until evidence is sufficient.

## Roles
- OAR: source evidence, geospatial truth, asset authoring, object passports, materials, validation and world packages.
- CLIENT: rendering, shaders, geometry/texture streaming, LOD/HLOD, lighting, water, weather presentation and in-game visual acceptance.
- SERVER: authoritative global positions, entity identity, cell continuity, simulation state, server time/weather and validated world-data contracts. Server metadata must not claim visual effects rendered by CLIENT.

## Required evidence
Object passport; source evidence/license; measured dimensions and CRS; source-to-model comparison; close, street, aerial and night views; material map inventory and native resolution; LOD transition captures; collision check; in-client runtime capture; performance/memory measurements; reviewer and decision.

## Prohibited shortcuts
No cube-and-photo facade as final; no upscaled low-resolution source labelled native 8K; no generic substitute for named landmarks; no guessed dimensions presented as measured; no coordinate warping; no final status for blockouts/concept art/Blender-only renders. Record limitations and schedule technical solutions.
