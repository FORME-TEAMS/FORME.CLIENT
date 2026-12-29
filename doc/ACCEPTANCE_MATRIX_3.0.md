# FORME.3D — ACCEPTANCE MATRIX 3.0
**Status:** DRAFT; target hardware details and thresholds require owner approval before implementation gate.

| ID | Scenario | Required evidence | Repositories |
|---|---|---|---|
| ACC-001 | Real-world geometry | source, CRS, control points, dimensions, photo comparison | OAR, CLIENT |
| ACC-002 | World streaming | continuous high-speed route, no visible seams/hitches | OAR, CLIENT, SERVER |
| ACC-003 | Cell handoff | vehicle/avatar state, authority, contacts, persistence survive handoff | SERVER, CLIENT |
| ACC-004 | Climate sync | same weather/time/tide across multiple clients | SERVER, CLIENT |
| ACC-005 | Ocean/beach | swell, breaking, foam lifecycle, wet sand, tide, close-ups | OAR, CLIENT, SERVER |
| ACC-006 | River/estuary | current direction, turbidity, tide influence, shoreline contact | OAR, CLIENT, SERVER |
| ACC-007 | Rain/storm/fog | exposure, lightning/thunder, volumetrics, runoff and wetness | all |
| ACC-008 | Clothing wet/dry | dry-soak-dry, fabric differences, salt/sand, multi-client | all |
| ACC-009 | Hair/cloth wind | wind gusts, motion, collision, LOD and profiling | CLIENT, SERVER |
| ACC-010 | Furniture compression | avatar mass/pose, multiple occupants, no body-seat intersection | CLIENT, SERVER |
| ACC-011 | Avatar movement | stairs, slopes, turns, sit/lie/swim/vehicle transitions | CLIENT, SERVER |
| ACC-012 | Vehicle physics | wet grip, braking, suspension, collisions, cell handoff | CLIENT, SERVER |
| ACC-013 | Interior acoustics | room reverb, occlusion, indoor/outdoor transitions | CLIENT, OAR |
| ACC-014 | Player social | friends/chat/rooms/privacy/moderation multi-client | CLIENT, SERVER |
| ACC-015 | Creator pipeline | validation, provenance, permissions, version/rollback | all |
| ACC-016 | No NPC population | code/schema/config scan shows no pedestrian/NPC runtime scope | all |
| ACC-017 | Recovery/security | crash/reconnect, backups, abuse/rate-limit and permission tests | SERVER |
| ACC-018 | Performance | approved hardware, FPS/1% low/frame time/RAM/VRAM/bandwidth/tick | all |

Acceptance evidence must include build/commit IDs, test environment, captures from actual client, logs/metrics, limitations and reviewer sign-off. Concept art or helper classes are not evidence of runtime acceptance.
