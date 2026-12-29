# FORME.3D — PROJECT INVENTORY & PRIORITY CLEANUP PLAN 3.0
**Дата:** 29.12.2026  
**Статус:** обязательный план инвентаризации и безопасной очистки.  
**Репозитории/ветки:**  
- CLIENT: `FORME-TEAMS/FORME.CLIENT` — `fix/forme-ui-visual-acceptance`
- SERVER: `FORME-TEAMS/FORME.SERVER` — `fix/no-control-plane-runtime`
- OAR: `FORME-TEAMS/FORME.OAR` — `main`

**Нормативные документы:** [Specification 3.0](FORME_REAL_WORLD_SPEC_3.0_RU.md), [Contracts 3.0](CROSS_REPO_CONTRACTS_3.0.md), [Feature Matrix](FEATURE_MATRIX_3.0.md), [Acceptance Matrix](ACCEPTANCE_MATRIX_3.0.md), [Architecture Decisions](ARCHITECTURE_DECISIONS_3.0.md).

## 0. Решение
До добавления новых production-функций сначала фиксируем фактическое состояние всех трёх проектов и очищаем CLIENT/SERVER от доказанно ненужного legacy. Очистка не означает массовое удаление старого движка. Удалять только целые вертикальные срезы после dependency, runtime, data and test proof. OAR — источник мира и контента; его геоданные и инструменты не очищать по аналогии с viewer/server legacy.

## 1. Что уже есть в проектах
- [CLIENT inventory](FORME_CLIENT_INVENTORY_3.0_RU.md)
- [SERVER inventory](https://github.com/FORME-TEAMS/FORME.SERVER/blob/fix/no-control-plane-runtime/FORME_SERVER_INVENTORY_3.0_RU.md)
- [OAR inventory](https://github.com/FORME-TEAMS/FORME.OAR/blob/main/FORME_OAR_INVENTORY_3.0_RU.md)

Inventory distinguishes source presence, registration, runtime activation, tested behavior and accepted production capability. No agent may describe a subsystem as working solely because files/classes/configs exist.

## 2. Disposition rules
- KEEP — active or protected product/data foundation.
- ADAPT — retain domain behavior but replace legacy UI/protocol/runtime boundary.
- RETIRE — removal explicitly approved, but deletion only after dependency, data, migration, tests and rollback proof.
- DEFER — future product feature not in current implementation phase.
- OUT OF SCOPE — must not be designed or implemented.
- UNKNOWN — insufficient evidence; inventory continues, no deletion.

Every cleanup record must contain: ID, repo/branch, exact paths/symbols, user-visible entry point, runtime registration, consumers, DB/data impact, build impact, replacement, migration, tests, rollback, status and commit SHA.

## 3. Priority order

### P0 — freeze and baseline (first, no destructive changes)
1. Record exact HEAD SHA and clean working baseline for all three approved branches.
2. Run source tree inventory and build/CI status collection; distinguish latest successful build SHA from current HEAD.
3. Export component lists: client UI/windows/menus/settings/XML/localization; server assemblies/modules/routes/CAPS/commands/config/DB tables/migrations/jobs; OAR data/tools/assets/licenses.
4. Build cross-repository dependency graph from CLIENT UI → client symbols → protocol/API → SERVER route/module → DB/data → OAR/package/asset.
5. Mark every component KEEP/ADAPT/RETIRE/DEFER/OUT OF SCOPE/UNKNOWN.
6. Protect user data and capture schema/storage/Marketplace/avatar/inventory baselines before any removal.
**Exit:** no unclassified high-risk component; cleanup candidates have exact paths and evidence. No code deletion in P0.

### P1 — CLIENT cleanup candidates
1. **Duplicate legacy home/dashboard/start pages** — remove old entry points and resources only if startup/login flow and active navigation prove they are unused. The product flow is login → world; no separate legacy home screen.
2. **Legacy destinations/region travel UI** — remove user-facing region hopping/teleport as ordinary world navigation after continuous-world route contract is ready. Keep emergency/admin/debug transfer if operationally required, hidden from normal player UI.
3. **Land sale/auction/holdings and parcel-commerce UI** — already approved for physical removal; scan for residual XML, labels, menu actions, handlers, network requests and localization. Preserve parcel ownership/selection/access, group transfer, object management, permissions, parcel sync/split/merge and Buy Pass only where still part of approved product/data contract; re-evaluate Buy Pass under separate explicit product decision, do not silently delete.
4. **Manual environment controls** — retire user-facing controls for manual day/time/weather if environment is server-authoritative. Keep sky/water/weather rendering, shaders, data receiver, debug instrumentation and climate runtime.
5. **Obsolete external integrations** — Discord, Flickr and Primfeed were previously targeted for removal; verify remaining source, SDK, CMake, XML, menu, localization, installer and packaging references before further deletion. Do not infer all remnants are dead.
6. **Legacy Viewer/Firestorm panels and duplicate preferences** — screen-by-screen disposition. Keep camera/input/accessibility/graphics/network/diagnostics and essential support settings.
7. **XML/XUI cleanup and native C++ UI migration** — replace one functional screen block at a time; remove XML, localization, textures, callbacks and registrations only after native replacement and regression pass. Do not bulk-delete the 7,828 XML paths.
8. **Orphan assets/localization/registrations/tests** — remove only after reference and runtime registration scan.
**Exit:** login→world flow stable; no dead menu routes; native UI replacement accepted; avatar/inventory/social/creator/Marketplace regression passes.

### P1 — SERVER cleanup candidates
1. **Legacy land sale/auction/holdings and parcel-commerce endpoints** — already approved for removal; identify exact routes, CAPS, commands, services, tables and migrations. Do not drop tables/data until ownership, user data export/migration and rollback are approved.
2. **User-facing region/parcel administration** — retire obsolete player workflows that conflict with continuous world. Preserve low-level region runtime, permissions, object ownership and admin operations while migration requires them.
3. **Adjacent-region teleport workflow** — remove as ordinary travel only after world streaming/cell handoff is live; preserve recovery/admin transfer pathways.
4. **Duplicate/dead OpenSim/Robust modules** — only after module registration, reflection/assembly load, config, runtime and consumer graph proves no dependency from auth, sessions, inventory, avatar, assets, physics, creator tools, Shop/Marketplace or operations.
5. **Old weather/environment routes** — remove only after versioned environment contract deployed and multi-client state/compatibility/reconnect tests pass.
6. **Unused commands/config keys/jobs/endpoints** — collect usage and deployment references; no deletion by grep-only absence.
7. **Build/packaging duplication and obsolete binary payloads** — inspect source projects vs bin distribution and packaging manifests. Do not delete runtime DLLs/assets because they appear generated; prove clean install can regenerate/package them.
8. **Old database providers/migrations/tables** — no database cleanup in this phase without explicit DB architecture decision, full backup, migration/rollback and production-data verification. MySQL/SQLite/Null and PostgreSQL-related history must be inventoried; do not assume any provider is safe to remove.
**Exit:** clean .NET build; robust/regions compatibility still works during migration; auth/login/session/reconnect, avatar, inventory, chat, permissions, creator upload, Marketplace and physics/furniture regression pass.

### P2 — cross-repository convergence
- Remove stale protocol schemas/fixtures only after all consumers migrate.
- Remove old region-specific UI and service routes only after new contracts are approved and compatibility adapters are tested.
- Remove unused assets and duplicate packages after dependency closure and license review.
- Keep OAR source materials and provenance; do not delete world production data as part of CLIENT/SERVER cleanup.

## 4. Protected systems — never remove as collateral
- Account/auth/session/presence/security/moderation.
- Avatar editor/appearance/skeleton/animation/attachments/wearables/hair.
- Inventory, wardrobe, fitting room, saved looks and asset delivery.
- Friends, groups, chat, profiles, notifications and player social functions.
- Creator tools, world/object/avatar editors, upload/import and resource loading.
- Object permissions, ownership, creator grants, parcel/access primitives where still required.
- FORME Shop, Marketplace, listings, publishing, money/ledger, migrations and related data.
- Physics/contact/interaction, furniture support/compression and vehicle foundations.
- Environment/climate/water rendering and server state foundations.
- Camera, input, audio, crash reporting, diagnostics, essential graphics/network settings.
- OAR geodata, source assets, licenses, generators, manifests and tests.

## 5. Explicit no-NPC rule
Pedestrians/NPCs/crowds/autonomous human agents/civilian schedules/services/NPC traffic are OUT OF SCOPE, not cleanup-deferred. Do not create their code, schemas, API, configs, jobs or assets. Sidewalks, promenades, crossings, pedestrian paving and walkable city geometry are required world infrastructure and must remain.

## 6. Special data and migration safeguards
- Preserve production DB and user data; no destructive migration in cleanup-only PR.
- Do not remove PostgreSQL provider/migrations or alter DB architecture without explicit product-owner decision. MySQL production storage and SQLite/Null compatibility paths require separate classification.
- Keep Robust/Regions operational until a replacement World Runtime can pass migration and rollback.
- Preserve furniture profile/DynAttrs, mattress→pillow dependency and seat/mattress compression semantics; assigned pillow deletion remains blocked while referenced.
- Marketplace and FORME Shop are protected even if legacy commerce UI is retired; distinguish land/parcel commerce from avatar/item Marketplace.
- Do not remove pedestrian walkways because the word pedestrian occurs in source paths.

## 7. Required outputs before each deletion PR
1. Exact deletion manifest (paths, symbols, UI labels, routes, settings, DB references).
2. Dependency and registration report.
3. Before/after feature behavior mapping.
4. Replacement implementation and compatibility plan.
5. Focused tests + clean build + relevant runtime smoke.
6. Data migration/backup/rollback plan where state is affected.
7. Protected-system regression evidence.
8. Final scan for dead references, localization, config and build wiring.
9. Commit SHA and status; no merge to default branch unless separately approved.

## 8. Status vocabulary
DISCOVERED → CLASSIFIED → DEPENDENCIES_VERIFIED → REPLACEMENT_READY → REMOVAL_APPROVED → REMOVED → REGRESSION_VERIFIED → ACCEPTED.
No candidate advances based on assumptions. "Found in tree" is not equivalent to "active". "No grep result" is not proof of no runtime dependency.

## 9. Current baseline limitations
This plan uses the current branch trees and existing subsystem audits. It is not yet a full per-window/per-setting/per-module/per-route/per-table catalog. P0 inventory must complete those exhaustive maps before deletion begins. OAR status is a snapshot and needs fresh artifact/CI verification before production progress claims.


## 10. Additional binding requirements accepted 2026-12-29
- Every component must use the shared status register and report completed, verified, in progress, remaining, blocked, evidence and commit SHA. See [Component Status Register](FORME_COMPONENT_STATUS_REGISTER_3.0_RU.md).
- CLIENT settings must be reduced to the [Minimal Player Settings Policy](FORME_CLIENT_MINIMAL_SETTINGS_POLICY_3.0_RU.md). The 2,642-key catalogue is available at [settings key catalogue](FORME_CLIENT_SETTINGS_KEY_CATALOG_3.0.csv); no key is removed until reader/writer/owner/runtime tracing is complete.
- Login must resolve to the last authoritative safe world location, or the owner-configured world spawn when no valid saved position exists. See [Last Safe Location & World Spawn Contract](FORME_LAST_SAFE_LOCATION_AND_WORLD_SPAWN_3.0_RU.md). This is PLANNED, not implemented.
