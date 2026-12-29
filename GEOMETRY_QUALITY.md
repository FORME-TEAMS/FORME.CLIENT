# GEOMETRY_QUALITY — FORME geometry production standard

- Real-world scale 1:1; metric units; preserve source CRS and global coordinates.
- Build from verified footprints, LiDAR/photogrammetry, surveyed sections, plans and dated references. Each dimension records source and uncertainty.
- Significant buildings require correct footprint, orientation, height, floor rhythm, roof/podium silhouette, facade depth, openings, balconies, railings, parapets, entrances, service equipment and visible structure.
- Bridges require supported structural members, supports, deck, barriers, railings, joints, lighting and underside geometry.
- Roads require real lane counts/widths, curb lines, sidewalk levels, crossings, drainage, markings, signs, poles, tram infrastructure and bridge/tunnel clearances.
- Beaches require surveyed terrain profiles, dune geometry, access paths and time/tide-aware shoreline data. Riverbed/bathymetry requires separate licensed evidence.
- No flat photo facades, single-plane windows, floating props, intersecting surfaces, visible tile seam cracks or arbitrary filler objects.
- Use real physical thickness where visible; decals/normal detail only where silhouette and parallax are unaffected.
- Collision meshes must align with visible geometry and support player/vehicle interaction.
- Preserve shared boundary vertices and stable IDs across tiles. Never scale assets to fit a tile.
- LOD/HLOD must preserve silhouette, landmarks, road clearance and collision behavior. Document thresholds and verify transitions in motion.
- Instancing is for genuinely repeated objects, never a disguise for incorrect unique architecture.

Acceptance evidence: object passport, source measurements, dimensions/residuals, topology and intersection report, tile seam report, collision comparison, close/street captures, LOD transition captures and in-client proof. Blockouts remain PRELIMINARY.
