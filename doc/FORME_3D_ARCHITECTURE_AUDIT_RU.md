# FORME.3D — аудит перехода к новой продуктовой концепции

**Дата:** 27.12.2026  
**Охват:** FORME.CLIENT, FORME.SERVER, FORME.OAR  
**Тип аудита:** репозитории, документация, деревья исходников, существующие статусы и проверяемые основания. Это не заявление о полном построчном code review всех 30k+ файлов.

## 1. Итог

Текущие репозитории содержат полезную социальную, avatar, inventory, asset, physics, weather and world-production основу, но их исходная архитектура всё ещё сильно зависит от OpenSim region model. Для цели «социальная игра + большой бесшовный open world» требуется staged migration, а не массовое удаление OpenSim-кода.

## 2. FORME.CLIENT

### Подтверждённые компоненты
- Native C++ UI foundation: indra/llui/formeui_* and formeuistyle.h.
- Custom inventory/fitting room: fsformeinventory.* and fsforme_fittingroom.*.
- World context/replica/physics contracts: formeworldcontext.h, formeworldreplica.h, formeworldphysics.h.
- Avatar, inventory, attachment, animation, environment and renderer code.
- Water/sky renderer and GLSL assets.
- Social and world UI concepts under doc/ui-concepts/.

### Решения
- KEEP: native C++ UI, login, avatar appearance/rendering, wearable/attachment, animations, inventory, fitting room, chat/social, camera, resource manager/cache, creator permissions.
- KEEP: FORME Shop and all marketplace infrastructure until explicit owner decision.
- ADAPT: region map, region context, terrain/render pipeline, physics integration, vehicle handling, environment rendering.
- RETIRE after dependency audit: unused Firestorm/legacy user-facing panels and features; land auctions/sales/holdings already approved for removal; obsolete parcel-centric workflows not required by open world.
- DO NOT DELETE: sky/water renderer, shaders, asset loading, server environment receive path, avatar renderer, inventory core or network lifecycle because their old UI panels were removed.

### Critical unknown
Current OpenGL viewer renderer and physics stack have not been proven capable of GTA-scale world streaming, stable vehicle physics and high-detail city scenes. A benchmark/vertical prototype must decide whether to evolve them or create a separate FORME World Runtime and port social systems through adapters.

## 3. FORME.SERVER

### Подтверждённые компоненты
- Robust/Regions runtime and operational scripts.
- ForMe.World Core/ServiceHost/Installer.
- Auth/session/agent lifecycle and recovery.
- Avatar appearance, inventory, groups and data providers.
- Creator grants, asset bundles, world store, validation and write fences.
- Physics/contact/interaction/furniture foundations.
- Weather wind, weather curve, day-cycle and water geometry foundations.
- Money/Marketplace-related code and database migrations.

### Решения
- KEEP: accounts, auth, sessions, presence, avatar, wearable, inventory, ownership, permissions, social services, chat, creator grants, asset storage, moderation, security and FORME Shop/Marketplace.
- ADAPT: region runtime to hidden spatial simulation cells; global coordinates; entity identity; interest management; authority leases; handoff; vehicle physics; world persistence; environment state.
- RETIRE after replacement: user-facing region/parcel-first travel and administration that conflicts with seamless world; obsolete land sale/auction endpoints already approved for removal; legacy environment endpoints only after new contract passes compatibility/live tests.
- DEFER: broad agriculture/production, autonomous ecosystems, large NPC civic simulation, factory utilities and other RWS expansion domains not required for initial social open-world release.
- DO NOT DELETE: region runtime, physics, inventory, agent lifecycle or DB schemas before replacement and migration tests.

### Critical unknowns
- Whether current physics backend supports continuous high-speed vehicle simulation across cell boundaries.
- Whether region handoff can be generalized without a visible transfer.
- Whether current renderer/client/server entity model can sustain global coordinates and interest management.
- Actual live multi-client and load results for the current branch.

## 4. FORME.OAR

### Подтверждённые результаты
- 8×8 planning grid at 1024 m (8192×8192 m frame).
- Coastal RAW32 blockout T0306, 1024×1024, locally generated.
- Terrain tile generator and boundary checks.
- Draft river valleys, LAKE-01 and road corridors.
- Forest/tree/waterbody generators and tests.

### Решения
- KEEP: source assets, terrain generators, geospatial drafts, manifests, tests and provenance.
- ADAPT: planning cells become world production/streaming tiles, not visible server regions.
- ADAPT: OAR from final delivery architecture to legacy compatibility bridge.
- ADD: world manifest, stable global coordinates, LOD/collision metadata, local package format, checksum/versioning, install/update/rollback.
- DO NOT CLAIM: finished world, production roads, buildings, interiors, water surface or OAR release; these are not yet confirmed.

## 5. Cross-repository migration rules
1. Establish cross-language coordinate and entity identity contracts before moving data.
2. Build one vertical slice before large-scale renderer or server rewrites.
3. Preserve existing user data and IDs.
4. Preserve marketplace and user-created content paths.
5. No destructive DB migrations during audit.
6. No third-party closed assets or protocols.
7. No server support for FBX/OBJ/GLB/glTF as user formats.
8. Do not introduce a separate Control Plane.
9. A feature is removed only after dependency scan, replacement, build, regression and live acceptance.
10. OAR compatibility remains until World Package pipeline is proven.

## 6. Immediate blockers / open decisions
- Renderer and physics feasibility on current client.
- Server spatial-cell authority/handoff architecture.
- Coordinate precision/origin strategy.
- World package format and local install/update mechanism.
- Vehicle physics ownership/prediction and traffic budget.
- Target hardware and performance budgets.
- Exact first world vertical-slice route and asset scope.

## 7. Audit limitation
This audit is based on repository tree, selected architecture/spec/status/roadmap files and identified source modules. It is not a full symbol-by-symbol dependency graph or clean build. The next phase must expand it into executable dependency scans and compile/runtime baselines before source deletion.


## Обновление 29.12.2026 — Roadmap v2 supersedes this audit's planning order

The binding target is now [FORME.3D Master Product & Engineering Roadmap v2](FORME_3D_MASTER_ROADMAP_RU.md). The first delivery priority is Product Freeze and Clean Product Surface (PHASE 0/1), before new gameplay feature expansion. The existing audit remains a snapshot of repository facts and risks, not the current execution order. Cleanup decisions and protected systems are tracked in [FORME_CLEANUP_LEDGER_RU.md](FORME_CLEANUP_LEDGER_RU.md). The legacy viewer, XML panels, settings, Robust/Regions and database objects must be classified before removal; no blanket deletion. A clean FORME World Client Runtime and regionless World Runtime are target architecture decisions, with renderer/physics replacement gated by benchmark and live acceptance.