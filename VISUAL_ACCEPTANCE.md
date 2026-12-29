# VISUAL_ACCEPTANCE — FORME in-client quality gate

## Non-negotiable
An asset/district is not COMPLETE because it exists in a DCC tool, concept image, generator or isolated render. Final visual acceptance requires the actual FORME.CLIENT runtime using the intended world package and target hardware.

## Required views and conditions
For every pilot and significant landmark capture matched source-vs-client views:
1. Aerial overview and skyline.
2. Street-level approach and pedestrian eye height.
3. Vehicle approach and moving-camera sequence.
4. 10 m, 1 m and 30 cm detail views.
5. Daylight, overcast, sunrise/sunset and night.
6. Heavy rain and post-rain wet surfaces.
7. Ocean/river/beach conditions with tide/water-level metadata.
8. LOD/HLOD and texture-streaming transitions during movement.

Match camera position, orientation, focal length/FOV, time, weather and tide where possible. Label source-photo date and mismatches. Include overlays/difference views for silhouette, footprint, height and alignment. Never present concept art or offline DCC renders as client screenshots.

## Technical checks
Record target PC/GPU/CPU/RAM/VRAM/storage/resolution/HDR and quality preset. Capture average FPS, 1% low, frame-time distribution, CPU/GPU time, RAM/VRAM, streaming IO, hitch count and load distance on a repeatable route. Verify no tile seams, collision holes, floating assets, missing materials, obvious blur, LOD pop, stalled vehicle or authority discontinuity. Test clean package install/update/rollback and validate hashes, licenses and object metadata. Report hardware fallbacks honestly; they do not redefine the high-end target.

## Acceptance statuses
CONCEPT, BLOCKOUT, SOURCE_READY, GEOMETRY_READY, MATERIAL_READY, INTEGRATED, ACCEPTED, BLOCKED. Only ACCEPTED counts as complete in the roadmap. Reviewer, date, build/package SHA and evidence paths are mandatory.
