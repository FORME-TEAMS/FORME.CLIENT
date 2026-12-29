# FORME.3D — CROSS-REPOSITORY CONTRACT REGISTER 3.0
**Status:** DRAFT — NOT APPROVED FOR IMPLEMENTATION.  
**Normative specification:** [REAL-WORLD PRODUCT & SIMULATION SPECIFICATION 3.0](FORME_REAL_WORLD_SPEC_3.0_RU.md).

| ID | Contract | Source owner | Consumers | Must define before approval |
|---|---|---|---|---|
| GEO-001 | Global coordinates / CRS / vertical datum | OAR | CLIENT, SERVER | CRS, datum, geoid, units, precision, transforms, origin rebasing |
| ENT-002 | Entity identity / lifecycle | SERVER | OAR, CLIENT | stable IDs, creation/deletion, ownership, revisions, persistence |
| WPK-003 | World Package / tile manifest | OAR | CLIENT, SERVER | schema, hashes, signatures, dependencies, LOD/collision metadata, rollback |
| NET-004 | Replication / prediction / handoff | SERVER | CLIENT | snapshots/deltas, timestamps, revisions, interpolation, authority lease, resync |
| PHY-005 | Physics / contacts / vehicles / furniture | SERVER | CLIENT, OAR | units, backend boundary, mass, collision, friction, constraints, handoff |
| ENV-006 | Climate / weather / water / tides | SERVER | OAR, CLIENT | field model, units, timebase, interpolation, authoritative state, events |
| AVT-007 | Avatar / appearance / animation | CLIENT + SERVER | OAR | skeleton, coordinate frames, pose/action IDs, attachments, versioning |
| CLO-008 | Hair / cloth / wetness / material physics | CLIENT | SERVER, OAR | profiles, units, wetness lifecycle, local simulation, replicated state |
| SOC-009 | Social / chat / voice / privacy | SERVER | CLIENT | identity, delivery, permissions, moderation, privacy, retention |
| INV-010 | Inventory / ownership / permissions / Shop | SERVER | CLIENT, OAR | item IDs, transactions, grants, idempotency, audit |
| CRE-011 | Creator content / file validation | OAR + SERVER | CLIENT | approved formats, validation, licensing, sandboxing, permissions |
| AUD-012 | Spatial audio / acoustic zones | CLIENT | SERVER, OAR | units, attenuation, occlusion, room zones, voice transport/privacy |
| PER-013 | Performance / telemetry budgets | CLIENT + SERVER | OAR | target hardware, FPS/frame time, RAM/VRAM, bandwidth, tick, metrics |
| SEC-014 | Security / moderation / abuse | SERVER | CLIENT, OAR | auth, trust boundaries, rate limits, reporting, audit, privacy |
| OPS-015 | Persistence / migration / recovery | SERVER | CLIENT, OAR | durability, schema version, backups, restore, idempotency, rollback |

## Approval protocol
For each contract, record: immutable schema file/path, semantic version, owner, reviewers from all affected repositories, units and coordinate frame, source of truth, compatibility policy, test vectors, acceptance evidence and approval commit SHA. A contract is not approved by merely existing or being linked. It requires explicit owner review and passing contract tests in all affected repositories.

## Global gate
No new feature implementation, destructive migration or cross-repository integration based on a DRAFT contract. Only discovery, profiling, documentation, isolated experiments and tests that do not commit to a disputed interface may proceed. Product owner approval is required to mark the baseline APPROVED.
