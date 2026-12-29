# FORME.3D — CURRENT PROJECT STATUS & AGENT HANDOVER 3.0
**As of:** 2026-12-29  
**Purpose:** agents must always know what is complete, what is verified, what is active, and what remains.

## Active repositories
| Project | Branch | HEAD snapshot | Status document |
|---|---|---|---|
| CLIENT | `fix/forme-ui-visual-acceptance` | `7e214345e35d0bd36368ef2d46fc88160a03c860` | [Inventory](FORME_CLIENT_INVENTORY_3.0_RU.md) |
| SERVER | `fix/no-control-plane-runtime` | `decfd5df7c5ea8e0943d7dcd5244b60352d9ddd8` | [Inventory](https://github.com/FORME-TEAMS/FORME.SERVER/blob/fix/no-control-plane-runtime/FORME_SERVER_INVENTORY_3.0_RU.md) |
| OAR | `main` | `b7cf579f8025d8bd0f40fd2a2a9c83fb281d1959` | [Inventory](https://github.com/FORME-TEAMS/FORME.OAR/blob/main/FORME_OAR_INVENTORY_3.0_RU.md) |

## Completed in this inventory pass
- Published factual starting inventories for CLIENT, SERVER and OAR.
- Published a cross-project component status register with stable IDs and DONE/VERIFIED distinction.
- Measured key repository surfaces and client settings-file sizes.
- Recorded minimal player settings policy.
- Recorded the accepted last-safe-location/world-spawn behavior and cross-repository contract.
- Linked inventory/status policy into agent instructions, master prompts and roadmaps (update each file as the canonical links are maintained).

## Not yet complete
- Exhaustive per-screen/per-setting reader-writer mapping in CLIENT.
- Exhaustive server plugin/route/CAPS/command/config/table/migration/job mapping.
- Per-asset OAR provenance and runtime acceptance.
- Last-location feature is specified, not implemented.
- Minimal settings policy is specified, not implemented.
- No clean build/runtime acceptance is claimed by this inventory update.

## Mandatory agent report format
1. **DONE** — implementation and scope.
2. **VERIFIED** — exact commands, test results, runtime/platform and commit SHA.
3. **PARTIAL** — what works and what is missing.
4. **IN_PROGRESS** — current task and changed files.
5. **PLANNED** — remaining work in priority order.
6. **BLOCKED/UNKNOWN** — blocker and required investigation.
7. **Next action** — one concrete next deliverable.
8. **Readiness estimate** — product/runtime/content/tests separately, with basis and delta. Estimates are not acceptance evidence.

Every task must update the component status register and affected project inventory in the same functional work package. The task is not complete until status, evidence, remaining work and commit are updated.


## Additional catalogues created in this pass
- CLIENT: 7,828 XUI/XML resource paths, 2,642 setting-key entries, 323 native floater source paths, 30 native menu source paths, 236 native UI source paths.
- SERVER: 1,883 C# source paths, 161 project files, 98 config/runtime resource paths, 37 migration-related paths.
- OAR: 242 source-asset paths, 94 tool paths, 73 test paths.
All catalogue rows begin UNKNOWN. This materially expands path-level inventory but does not yet complete symbol/reference/runtime classification.
