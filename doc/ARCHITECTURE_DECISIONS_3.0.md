# FORME.3D — ARCHITECTURE DECISIONS 3.0
**Status:** OPEN REGISTER. No unresolved decision is an implementation permission.

| ID | Decision | Current direction | Evidence required before approval |
|---|---|---|---|
| ADR-001 | Renderer/runtime | Benchmark legacy renderer against clean FORME runtime | target-scene benchmark, API/features, 4K/HDR, performance |
| ADR-002 | Physics backend | Choose one authoritative supported backend plus client presentation | vehicle, soft-body, contacts, large-world and multi-client tests |
| ADR-003 | Global coordinates | persistent global coordinates + local rebased render/physics frames | precision analysis and golden vectors |
| ADR-004 | Simulation partitioning | dynamic internal server cells, independent client/OAR tiles | handoff, load, recovery and no-seam tests |
| ADR-005 | Water simulation | scalable hybrid physical model + GPU/client rendering | ocean, river, shore and performance comparisons |
| ADR-006 | Hair/cloth/soft body | local high-frequency client simulation; server gameplay state | clipping, deterministic state inputs, profiling |
| ADR-007 | Climate model | authoritative continuous world fields | geographic validation and client synchronization |
| ADR-008 | Audio engine | spatial audio and acoustic zones | occlusion/reverb/voice privacy benchmarks |
| ADR-009 | World packages | signed/versioned manifests and immutable asset IDs | clean install, update, rollback and integrity tests |
| ADR-010 | NPC exclusion | no pedestrians or NPCs | feature/code/schema scan and owner sign-off |

Each ADR must record alternatives, tradeoffs, dependencies, owner, affected repos, decision date, approval and superseding ADR. Do not select backend or schema by guess.
