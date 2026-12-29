# FORME.3D — LAST SAFE LOCATION & WORLD SPAWN CONTRACT 3.0
**Status:** PLANNED — product decision accepted; cross-repository implementation and runtime verification pending.  
**Applies to:** CLIENT, SERVER, OAR.

## 1. Required player experience
On every successful login, place the avatar at the last successfully saved safe location in the FORME world. If no valid saved location exists, use the configured default spawn point for that world. Do not send the player to a generic login screen, home page, random region, or hard-coded legacy region coordinate.

## 2. Resolution order
1. Validate account, world membership, session and permissions.
2. Ask SERVER for the authoritative last-safe-location record for (world_id, agent_id).
3. If a valid saved location exists and its world/tile/package is available and access is permitted, resume there.
4. If there is no saved location, it is invalid/outside current world bounds, or it cannot be restored under approved recovery policy, resolve the configured world spawn.
5. If the configured spawn is missing/invalid/unavailable, fail with an explicit operational error; do not silently fall back to legacy `(128,128,30)`.
6. Return resolved world ID, global position, orientation and a reason code (LAST_LOCATION or WORLD_DEFAULT_SPAWN) to CLIENT.
7. CLIENT loads/streams required local world data and acknowledges readiness; SERVER activates the avatar only after destination authority and spawn admission are valid.

## 3. Persistence ownership and coordinate contract
- SERVER is authoritative for last safe position; client-side cache may only be a non-authoritative hint.
- Persist stable `world_id`, `agent_id`, global X/Y/Z in metres (double precision), orientation, save revision/sequence and timestamp. Cell/tile/region IDs are routing metadata, never the persistent identity or source of truth for coordinates.
- Use the canonical world coordinate convention: right-handed, X east, Y north, Z up, metres. Existing world ID: `FORME-WORLD-MAIN`.
- Do not persist render-origin-relative floats or camera-relative coordinates.
- The configured spawn belongs to world configuration/manifest or authoritative server world settings, not an individual client preference. Store global coordinates and orientation.
- Do not select concrete spawn XYZ until the world owner supplies/approves the spawn point; no coordinates are currently authorized by this decision.

## 4. Save policy
Save a safe authoritative position:
- after successful initial spawn;
- after accepted world/cell/authority handoff;
- on orderly logout;
- on disconnect/lease close when a valid server-side position is known;
- periodically using coalesced, rate-limited writes to limit database load.
Never trust arbitrary client coordinates without movement/authority validation. Save only after the authoritative simulation accepts the position. Define a bounded write cadence and recovery policy in implementation; do not write on every frame or every packet.

## 5. Safety and edge cases
- Reconnect after transient disconnect: resume last committed safe location.
- Crash: resume last periodic/checkpointed safe position; document bounded position staleness.
- Concurrent sessions: respect single-root authority/session fencing; stale sessions cannot overwrite newer location.
- World update/package mismatch: resolve only through compatible world revision or explicit fallback to configured spawn according to version policy.
- Invalid coordinates, NaN/infinity, outside world bounds, unavailable tile, access denial or missing spawn: explicit failure/diagnostic; never random placement.
- Vehicles: preserve avatar position as safe location; vehicle persistence/occupancy requires its own authority contract and must not be inferred from avatar coordinates alone.
- Account migration and DB restore must preserve saved location or explicitly mark it unavailable and use world spawn.

## 6. Required data/API work
- SERVER: versioned last-location record and atomic compare-and-set by session/authority epoch; integrate with authenticated login and root activation.
- SERVER: world spawn configuration with schema validation, bounds check and administrative ownership.
- CLIENT: remove legacy "last location" preference as authority; send login request without selecting destination, accept server-resolved destination and load it.
- OAR: publish canonical world identity, coordinate bounds, tile availability and package version; do not define per-user last location.
- Contracts: golden vectors for coordinates/orientation, API schema, migration, idempotency, stale-session rejection and compatibility tests.

## 7. Acceptance tests
1. First-ever login → configured world spawn.
2. Move to a second location, logout cleanly → next login returns to second location.
3. Crash/disconnect → resume most recent committed safe checkpoint.
4. Two sessions race → only current fenced session can save/activate.
5. Cross-cell/tile travel → saved global position remains continuous.
6. Missing saved location → configured world spawn.
7. Invalid/out-of-bounds saved location → controlled fallback to configured spawn.
8. Missing/invalid spawn configuration → explicit error, never a magic coordinate.
9. World/package version mismatch and inaccessible tile → deterministic policy.
10. Multi-client observation confirms avatar appears at same authoritative location.
