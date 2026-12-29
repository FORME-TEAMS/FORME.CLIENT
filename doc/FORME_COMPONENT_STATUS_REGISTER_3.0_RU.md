# FORME.3D — COMPONENT STATUS REGISTER 3.0
**Дата снимка:** 29.12.2026  
**Назначение:** единый живой реестр того, что уже существует, что действительно принято, что сейчас делается и что предстоит. Обязателен для Planner/Worker/Auditor и любых разработчиков/агентов.

## 1. Статусы — единый словарь
| Status | Meaning | Evidence required |
|---|---|---|
| DONE | Реализация завершена в согласованном объёме | Код/ресурс + review + все задачи DoD |
| VERIFIED | DONE и подтверждено сборкой, тестами и реальным runtime | Commit SHA, build/test/runtime evidence |
| IN_PROGRESS | Есть активная реализация | Owner, branch, current task, next step |
| PARTIAL | Реализована только часть требований | Explicit completed/missing scope |
| PLANNED | Только план/спецификация, production code ещё нет | Roadmap item |
| ADAPT | Существующая реализация сохраняется, но требует переработки | Exact replacement plan |
| RETIRE | Утверждено к удалению, но ещё не удалено | Dependency proof + deletion manifest |
| BLOCKED | Нельзя продолжить из-за конкретной зависимости | Blocker, owner, unblock condition |
| UNKNOWN | Данных недостаточно | Required investigation |
| OUT_OF_SCOPE | Запрещено продуктовым решением | Explicit exclusion |

**DONE не равно VERIFIED.** Наличие класса, заглушки, схемы, каталога, генератора, unit test или успешного статического сканирования не доказывает runtime-функцию. Агент обязан выбрать PARTIAL/UNKNOWN, если evidence недостаточно.

## 2. Обязательная карточка каждого компонента
`component_id, product_area, repo, branch, path/symbol, status, purpose, shipped_scope, completed_scope, remaining_scope, dependencies, owner, verification_commands, build_evidence, runtime_evidence, data_migration, rollback, last_verified_commit, updated_at, next_action`.

Каждый компонент получает стабильный ID. Не переиспользовать ID после удаления. Компоненты, найденные только по имени файла, получают UNKNOWN до проверки регистрации/consumer/runtime.

## 3. Текущие репозитории и ветки
- CLIENT: `FORME-TEAMS/FORME.CLIENT`, `fix/forme-ui-visual-acceptance`, source/runtime snapshot HEAD `7883bc8cd4b6214652c4e214a0f850188d5eee4e`; subsequent commits in this evidence cycle update only catalogs and documentation.
- SERVER: `FORME-TEAMS/FORME.SERVER`, `fix/no-control-plane-runtime`, snapshot HEAD `abb6e73053693d1eb6c3f73c2c0780c1aaa90589`.
- OAR: `FORME-TEAMS/FORME.OAR`, `main`, snapshot HEAD `812f8f01f284a6d36c3ebf0cfe391f523f4a40a7`.

Это снимки HEAD на момент инвентаризации, не утверждение о сборке/приёмке этих commit.

## 4. CLIENT component register
| ID | Component | Status | What exists / completed | Remaining / next |
|---|---|---|---|---|
| C-001 | Login/auth/session UI bridge | PARTIAL | `formeui_login.cpp/.h` is included in llui; startup trace confirms `login_show()` still calls `FSPanelLogin::show()` at `llstartup.cpp:3187`, with no native FORMEUI login invocation found in the inspected startup/viewer-window path | Wire native screen to production login/auth/session callbacks, credentials, keyboard/text input, focus, rendering, resize, accessibility and error handling; verify login → world runtime acceptance |
| C-002 | Native C++ UI framework | PARTIAL | `formeui_core.cpp` and `formeui_login.cpp` are included in llui CMake; native UI source/header catalog has six PARTIAL/ADAPT foundations. No production-wide runtime replacement is proven | Integrate the native tree with viewer render/input/focus/resize lifecycle; migrate approved screens in vertical slices; complete localization/accessibility and runtime regression |
| C-003 | Legacy XUI/UI catalog | ADAPT | 7,828 skin/XUI XML paths in tree; XML remains widely used; [About floater source trace](https://github.com/FORME-TEAMS/FORME.CLIENT/commit/fd3cfe1b6121b3636bc1831ec7f7edaf95bc7abc) two native rows PARTIAL / proposed ADAPT | Exhaustive window/menu/registration/callback catalog; About launch route and runtime UNKNOWN; replace by approved vertical slices |
| C-004 | Settings definitions | UNKNOWN | Corrected catalogue: 2,303 global keys in settings.xml, 120 per-account and overlapping overlays; 2,641 declarations across nine files. 21 English preference panels / 669 XUI bindings are inventoried. One confirmed stale legacy route: prefs_graphics_advanced has commented-out add(), commented-out CMake source/header entries, retained English XUI and live show/find/hide callers; registry implementation returns null for unregistered names. | Complete source-level reader/writer and runtime/UI trace for all 2,641 declarations; resolve graphics advanced callers through approved native quality-profile replacement; classify every key without deleting runtime settings by name |
| C-005 | Avatar appearance/editor | KEEP / PARTIAL | Avatar, skeleton, wearables, attachments and animation foundations; [avatar display exception floater trace](https://github.com/FORME-TEAMS/FORME.CLIENT/commit/ba25da3b648f0f1b5d37d4ec76ef3d8993289129) confirms active registration, Viewer menu route, startup persistence initialization and per-account avatar-ID map | Preserve user-avatar rendering and exception state; complete full consumers, account migration, native UI port and runtime acceptance; editor design protected |
| C-006 | Inventory/wardrobe/fitting room | KEEP / PARTIAL | [Folder-scoped inventory dependency trace](https://github.com/FORME-TEAMS/FORME.CLIENT/commit/7532f90ee589883aab3f8d66f76ac5494e4aeecf); [four inventory helper floaters](https://github.com/FORME-TEAMS/FORME.CLIENT/commit/10593cd10768057440a07a35549ff57ed0ede428); [FORME inventory/fitting-room trace](https://github.com/FORME-TEAMS/FORME.CLIENT/commit/886b69638303949b453ec9d14c4dab4623d6afd4): `forme_inventory` and `forme_fitting_room` actively registered, CMake compiled, EN/RU XUI present; inventory search/category/sort/page/favorite/folder/apply/animation preview; fitting room worn items/save/wear/compare/lookbook/photo capture and async session guards | Preserve shared inventory/Marketplace dispatcher, stable item/outfit IDs, permissions, asset transfer, saved looks and recoverable trash. These are LLFloater + XUI layouts with C++ behavior, not yet native C++ UI framework integration. Lookbook uses a same-directory temporary file and replacement, refuses writes over unreadable metadata, and removes photos after catalogue update only for matching UUID-based paths with no remaining references. Synthetic filesystem regression passed; platform build, interruption recovery and runtime verification remain open. Full data, permissions, account migration, runtime regression and native UI port remain open |
| C-007 | Social/chat/friends/groups/profile | KEEP / PARTIAL | Existing viewer and FORME integration; [contacts/friends/groups floater trace](https://github.com/FORME-TEAMS/FORME.CLIENT/commit/56e04f722ef4932e1da3d9de1aa006e0bc17cf21) confirms active registration, startup observer initialization, menu entry, EN/RU tabs and friend/group/permission callbacks | Preserve social graph, group workflows, contact sets and relationship permissions; verify all consumers, platform behavior, two-client runtime and migrate presentation to native UI |
| C-008 | FORME Shop/Marketplace | KEEP / PARTIAL | Listings, policies, client bridges and tests | Preserve; separate marketplace acceptance, no cleanup collateral |
| C-009 | Creator/world/object/avatar editors | KEEP / PARTIAL | Existing editors and upload/resource paths; [inventory thumbnail and properties dependency subset](https://github.com/FORME-TEAMS/FORME.CLIENT/commit/10593cd10768057440a07a35549ff57ed0ede428), source only | Audit each editor and full consumers; retain |
| C-010 | Renderer/PBR/terrain/sky/water | ADAPT | OpenGL/GLSL and rendering foundations | Benchmark actual target, world-scale integration and quality acceptance |
| C-011 | Environment/climate receiver | ADAPT | Existing environment, wind, wetness and rendering helpers | Verify authoritative input and material/physics response |
| C-012 | World coordinates/rebasing | PARTIAL | `formeworldcoordinates.h` helper | Hook real camera/renderer/physics lifecycle |
| C-013 | World replication | ADAPT | Region/epoch/cursor replica contract exists | Versioned world/entity identity contract and seamless transition |
| C-014 | World Package | PARTIAL | Typed bootstrap index, integrity helpers, package tooling | Signed manifests, cross-platform install/activation/rollback/runtime readiness |
| C-015 | Local world streaming/LOD/collision prefetch | PLANNED | Foundations and legacy renderer only | Predictive streaming, HLOD and road/bridge/tunnel collision prefetch |
| C-016 | Last-location restore | PLANNED | Legacy `RLVaLoginLastLocation` key exists but is RLVa-specific; no complete FORME authoritative last-location contract evidenced | Implement against SERVER contract; fallback to configured world spawn |
| C-017 | Minimal player settings | ADAPT | Large legacy settings surface remains | Whitelist small user-facing set; hide/remove obsolete UI only after tracing |
| C-018 | Camera/input/audio | KEEP / PARTIAL | Existing viewer runtime; [camera and movement dependency trace](https://github.com/FORME-TEAMS/FORME.CLIENT/commit/cd39db67ddd7fe5d79997a7373ef4cc07632e308), 41 static checks and two audits; [avatar alignment/compass trace](https://github.com/FORME-TEAMS/FORME.CLIENT/commit/ba25da3b648f0f1b5d37d4ec76ef3d8993289129) confirms active full/mini floater registration, menu dispatch and avatar rotation/face-nearest callbacks | Preserve camera/input/avatar orientation; full routes/platform consumers and native input/audio/visual acceptance unverified |
| C-019 | Player safety, blocking and abuse reporting | KEEP / PARTIAL | [Blocklist/report dependency trace](https://github.com/FORME-TEAMS/FORME.CLIENT/commit/57c78436b3e364dbb5cbc1abd8fbaa1aeb5f2b40): active standalone blocklist registration and People-menu route; mute-list server request/cache state machine, per-agent cache, block/unblock and granular text/particle/object-sound flags; abuse reporter with EN/RU resources, AbuseCategories and SendUserReport capabilities, screenshot upload and legacy message fallback | Preserve player/object blocking, per-channel mute flags, persistence, observer updates, abuse reporting, evidence capture and moderation protocol. Verify server contract, abuse-category IDs, upload lifecycle, all entrypoints/locales and two-client runtime before native UI replacement |
| C-020 | Профили, сообщения, уведомления и история диалогов | KEEP / PARTIAL | [Trace профилей и коммуникаций](https://github.com/FORME-TEAMS/FORME.CLIENT/commit/c31f0a2a50000d2dc1e61b4933ccb01a22d9fb78) + [trace IM/nearby/group](https://github.com/FORME-TEAMS/FORME.CLIENT/commit/d71f073a37d243c9a70c773268665eebcdaf5480): profile/profile_details активны; AgentProfile capability и unsaved-change guard; active IM — FSFloaterIM/FSFloaterIMContainer; nearby chat active; IM sessions, typing/unread, restore-open-sessions, participant actions; notification well conditional with persistent storage; conversation history; group floater active; group titles include legacy region mapping | Сохранить profile/social/IM/nearby/group/notification/history semantics and IDs. ADAPT group-title region mapping to world/building/interior context before region-first removal. Native C++ UI vertical slices ещё не подключены; проверить server contracts, persistence, offline/online, locale и multi-client runtime |

### CLIENT tree measurements (snapshot)
- 27,626 tree entries.
- 25,697 entries under `indra/newview` in the previous inventory snapshot; tree count changes slightly as commits land.
- 7,828 XML paths under skins/XUI; 8,833 XML files total.
- 2,303 unique setting keys in `settings.xml`; 120 in `settings_per_account.xml`.
- Additional settings overlays: Firestorm 24, Hybrid 36, Modern 19, Phoenix 47, V3 27; these are separate/overlapping layers, do not sum them as unique settings.
- 1,734 C++/header files under newview; 236 C++/header files under llui; 333 floater-named source/header paths.
Counts describe tree files, not active windows or actual user-visible controls.

## 5. SERVER component register
| ID | Component | Status | What exists / completed | Remaining / next |
|---|---|---|---|---|
| S-001 | Robust/Regions runtime | ADAPT | Runtime and deployment paths remain; [static launch and region plugin trace](https://github.com/FORME-TEAMS/FORME.SERVER/commit/31279f869f2a4817d93daabde1bcf3c3c2c06b54) (4 projects / 11 source records PARTIAL) | [TerrainModule registration trace](https://github.com/FORME-TEAMS/FORME.SERVER/commit/67809f0a143b907ce673279bc5b9befdecc40878) extends the graph; [Framework build metadata](https://github.com/FORME-TEAMS/FORME.SERVER/commit/d26703c9550701d199b6a4937b71c48cb3cf09c2) adds eight projects and three assembly metadata records; keep operational while staged World Runtime migration proceeds; effective configuration, native build and startup unverified |
| S-002 | ForMe.World Core | PARTIAL | Core, ServiceHost, Installer and modules | Runtime integration and end-to-end acceptance |
| S-003 | Accounts/authentication | KEEP / PARTIAL | Account and login/session foundations | Live login, security and recovery acceptance |
| S-004 | Login authority/recovery | PARTIAL | DB-backed login state, epochs, root authority and recovery | Bind resolved destination and last-location state into login flow |
| S-005 | Avatar/appearance/wearables | KEEP / PARTIAL | Framework and region modules; [AvatarFactory registration and passive appearance dependency trace](https://github.com/FORME-TEAMS/FORME.SERVER/commit/7c0e245b66853a98bbb5aef8c2986a56790dd9d0); [attachment and avatar service registration trace](https://github.com/FORME-TEAMS/FORME.SERVER/commit/f70b2ac1922439981757e9b7d9ac5d13300abf86) | Effective config, lifecycle, full data persistence and multi-client acceptance unverified |
| S-006 | Inventory/ownership/permissions | KEEP / PARTIAL | MySQL/SQLite/Null providers, modules and checks; [inventory access, connector and interface trace](https://github.com/FORME-TEAMS/FORME.SERVER/commit/f70b2ac1922439981757e9b7d9ac5d13300abf86), static only | Preserve data; actual provider/table ownership, regression and migration audit |
| S-007 | Social/chat/groups/friends | KEEP / PARTIAL | Modules and connectors exist | Runtime route and two-client acceptance |
| S-008 | Creator grants/assets/uploads | KEEP / PARTIAL | Asset, transaction and creator platform foundations; [asset service connector/interface registration subset](https://github.com/FORME-TEAMS/FORME.SERVER/commit/f70b2ac1922439981757e9b7d9ac5d13300abf86), static only | Effective provider/config and end-to-end upload/delivery/permission checks |
| S-009 | WorldStore/entity journal | PARTIAL | InnoDB world journal, region/entity/change tables and fences | Global identity/cell-independent persistence and recovery |
| S-010 | Physics/furniture/interaction | PARTIAL | Physics kernel, contact, support and constraints foundations; [eight project build graph and five assembly metadata records](https://github.com/FORME-TEAMS/FORME.SERVER/commit/9e925cefcb0227026f742152c14b6724abe6bdd5), 73 static checks and two independent audits | [Nine qualification/diagnostic csproj metadata mappings](https://github.com/FORME-TEAMS/FORME.SERVER/commit/4a58dd9e333bf2ffeb16b495f4696200cea3e0bf), 112 static checks and two independent audits; actual build/loading/tests not executed. Effective build/config/backend selection, qualification, live furniture/avatar/vehicle acceptance |
| S-011 | Environment/weather/wind | PARTIAL | Day-cycle, weather curve, wind and water geometry helpers; [static EnvironmentModule and interface registration trace](https://github.com/FORME-TEAMS/FORME.SERVER/commit/6270c15e60d3666d869a1914259785500c7e4cd1), no runtime | Versioned world environment state, effective activation and multi-client acceptance unverified |
| S-012 | FORME Shop/Marketplace/money | KEEP / PARTIAL | Money/ledger/listings/migrations/modules | Preserve; financial/data regression |
| S-013 | Region/cell authority handoff | PLANNED / PARTIAL | Region transfer and leases exist | Seamless world-cell authority handoff and vehicle continuity |
| S-014 | Interest management/replication | PLANNED | Region-centric replication foundations | Versioned world/entity snapshots/deltas and relevance |
| S-015 | Last safe location persistence | PLANNED | Existing login authority does not include global saved location fields | Add authoritative persisted position and login resolution |
| S-016 | Config/API/module cleanup | UNKNOWN | 98 config-like files, 161 csproj and 1,883 C# paths in tree; [11 source and 4 project rows mapped statically](https://github.com/FORME-TEAMS/FORME.SERVER/commit/31279f869f2a4817d93daabde1bcf3c3c2c06b54) | [Qualification project metadata P0 tranche](https://github.com/FORME-TEAMS/FORME.SERVER/commit/4a58dd9e333bf2ffeb16b495f4696200cea3e0bf) brings total PARTIAL to 39/1883 source, 31/161 projects and 4/98 tracked config resources. Map remaining activation, consumers, effective configuration, DB impact and commands before RETIRE |

### SERVER tree measurements (snapshot)
- 4,766 tree entries.
- 1,883 C# files, 161 project files, 98 config-like files, 37 migration-related paths, 312 paths with test naming, 34 CAPS paths.
- Source, generated bin distribution and third-party files must be distinguished. File counts are not counts of active modules.

## 6. OAR component register
| ID | Component | Status | What exists / completed | Remaining / next |
|---|---|---|---|---|
| A-001 | World specification/coordinate model | PARTIAL | Global metre coordinates, world manifest and spatial index. [25 survey marks and float32 round-trip checks](https://github.com/FORME-TEAMS/FORME.OAR/blob/f4671c2f621b95fc4ca7bdcbc44b3513ba122080/seq/fidelity/evidence/marks.csv) | Independent geodetic alignment and cross-runtime golden vectors including tile boundaries |
| A-002 | Terrain pipeline | PARTIAL | Terrain generator, manifests and pilot blockouts. [DEM5 extent and CRS checks](https://github.com/FORME-TEAMS/FORME.OAR/blob/f4671c2f621b95fc4ca7bdcbc44b3513ba122080/seq/fidelity/evidence/audit.json) | [Brisbane 2019 catalogue metadata](https://github.com/FORME-TEAMS/FORME.OAR/blob/9898a1e944685b3c8b3942f5ddce69d9249be208/seq/SOURCES.md) identifies capture period, EPSG:28356 and AHD/AUSGeoid09; [GC01 SEQ 2009 source lineage](https://github.com/FORME-TEAMS/FORME.OAR/commit/0e1498f9aefe0c860a73997df983bbb4baeca583) includes possible ellipsoidal LAS heights; local LAS/DEM bytes, independent XY/Z and mark-to-ground offsets are missing. [LiDAR coverage index metadata](https://github.com/FORME-TEAMS/FORME.OAR/commit/9a437c70ed9d524d3117e4b05d01287f4d10fad2) identifies tile attribute schema, not actual coverage/datum. [MSQ water datum reference metadata](https://github.com/FORME-TEAMS/FORME.OAR/commit/b6ec149fac0010a41ed6622ef273d66150bee695): six reference IDs, no accepted ground control or verified local AHD. Verify ground levels, materials, seams, collision and runtime |
| A-003 | Roads/transport | PARTIAL | Planning GeoJSON/corridors and source work. [Story Bridge mesh and span checks](https://github.com/FORME-TEAMS/FORME.OAR/blob/32ed87069164d3c3329ab2a0e3136d9d769a6030/seq/fidelity/evidence/StoryBridge.passport.json) | [Cavill/Esplanade reference crosswalk](https://github.com/FORME-TEAMS/FORME.OAR/blob/9898a1e944685b3c8b3942f5ddce69d9249be208/seq/fidelity/CAVILL_REFERENCES.md): 7 segments, 2 stops, 61 static source checks; no survey geometry. [Municipal GIS/reference metadata](https://github.com/FORME-TEAMS/FORME.OAR/commit/9a437c70ed9d524d3117e4b05d01287f4d10fad2) includes six document labels, two CRS28356 candidate services and no local measurements. Verify pier positions, vertical alignment, exact pedestrian-area boundaries and dimensions, production roads, collision and player-vehicle rules |
| A-004 | Buildings/interiors | PARTIAL | Source supplements, indexed pilot assets and interiors folders. [Q1 mesh and height checks](https://github.com/FORME-TEAMS/FORME.OAR/blob/32ed87069164d3c3329ab2a0e3136d9d769a6030/seq/fidelity/evidence/Q1.passport.json) | Verify entrance, spire and facade seams. Production-grade complete models/interiors, textures, collision and optimization |
| A-005 | Hydrology/ocean/beach | PARTIAL | River/waterbody drafts, lake manifest and coastal source | [Beach-access reference metadata](https://github.com/FORME-TEAMS/FORME.OAR/commit/9a437c70ed9d524d3117e4b05d01287f4d10fad2) does not establish shoreline geometry or access widths/heights. [Three historical water-observation archive catalogues](https://github.com/FORME-TEAMS/FORME.OAR/commit/b6ec149fac0010a41ed6622ef273d66150bee695): no raw CSV, local datum transfer, wave or beach profile validation. Real coastline/bathymetry, ocean/river meshes, waves, foam, tides, wet sand |
| A-006 | Vegetation | PARTIAL | Placement generators/manifests and source asset structure | Actual production tree/plant models, 8K materials, LOD and wind response |
| A-007 | Provenance/licensing | PARTIAL | Source/licence documentation and manifests. [13 local datasets checked against SHA-256](https://github.com/FORME-TEAMS/FORME.OAR/blob/f4671c2f621b95fc4ca7bdcbc44b3513ba122080/seq/fidelity/evidence/sources.csv). [FID-02 reference index](https://github.com/FORME-TEAMS/FORME.OAR/blob/32ed87069164d3c3329ab2a0e3136d9d769a6030/seq/fidelity/references.json) | Confirm redistribution rights and complete passport for every delivered asset. [FID-01a declared CC BY 4.0 metadata; FID-02c reference-only publications](https://github.com/FORME-TEAMS/FORME.OAR/blob/9898a1e944685b3c8b3942f5ddce69d9249be208/seq/SOURCES.md); no downloaded local LiDAR/DEM or copied reference imagery. [Four existing CC0 source manifests](https://github.com/FORME-TEAMS/FORME.OAR/blob/0e1498f9aefe0c860a73997df983bbb4baeca583/seq/materials/README.md) include 20 declared maps and 116 static conditions; no new pixel or capture check. [Coverage index and municipal reference metadata](https://github.com/FORME-TEAMS/FORME.OAR/commit/9a437c70ed9d524d3117e4b05d01287f4d10fad2): source-specific file/service licensing still unconfirmed. [MSQ archive catalogue CC BY 4.0 metadata](https://github.com/FORME-TEAMS/FORME.OAR/commit/b6ec149fac0010a41ed6622ef273d66150bee695) does not establish rights for other data or tide tables |
| A-008 | World Package/OAR compatibility | PARTIAL | Builder/installer/verifier and tests; bootstrap package | Production runtime package, client install, signed release and accepted OAR import/export |
| A-009 | Brisbane/Gold Coast production world | IN_PROGRESS | [FID-01](https://github.com/FORME-TEAMS/FORME.OAR/blob/f4671c2f621b95fc4ca7bdcbc44b3513ba122080/seq/fidelity/evidence/tiles.csv) covers 10 clipped pilot areas (2.91 km²). [Control coverage](https://github.com/FORME-TEAMS/FORME.OAR/blob/f4671c2f621b95fc4ca7bdcbc44b3513ba122080/seq/fidelity/evidence/gaps.png). [Two FID-02 blockout profiles](https://github.com/FORME-TEAMS/FORME.OAR/blob/32ed87069164d3c3329ab2a0e3136d9d769a6030/seq/fidelity/evidence/profiles.png). 58 local seq tests passed | Field acceptance BLOCKED pending independent XY/Z and measured dimensions/shore access. [FID-01a/FID-02c source evidence](https://github.com/FORME-TEAMS/FORME.OAR/commit/9898a1e944685b3c8b3942f5ddce69d9249be208) adds no geometry or accepted cells (0/3029). [GC01 datum/material evidence](https://github.com/FORME-TEAMS/FORME.OAR/commit/0e1498f9aefe0c860a73997df983bbb4baeca583) likewise metadata-only; raw native 8K masters/actual field geometry and CLIENT runtime acceptance remain BLOCKED. [FID-01a index and FID-02c reference extension](https://github.com/FORME-TEAMS/FORME.OAR/commit/9a437c70ed9d524d3117e4b05d01287f4d10fad2): source metadata only, local coverage, rights and actual geometry unverified. [Water datum reference metadata](https://github.com/FORME-TEAMS/FORME.OAR/commit/b6ec149fac0010a41ed6622ef273d66150bee695) adds no new control coordinates, geometry or accepted cells. Complete 1:1 city/coast production and client/server acceptance after contract approval |

### OAR tree measurements (snapshot)
- 729 tree entries: 76 docs, 242 source-assets, 50 world, 94 tools, 73 tests.
- 106 JSON, 8 GeoJSON, 23 OBJ files. OBJ presence does not imply complete or runtime-ready models.
- Preserve all source geography, provenance, licences, assets, generators, tests and packaging tools.

## 7. Cross-project dependency map
`OAR World Manifest/Package → CLIENT package verifier/installer/resource resolver → CLIENT renderer/physics/streaming → SERVER world identity/authority/interest/physics → persistent WorldStore`.
`CLIENT login → SERVER account/session/auth → SERVER last-safe-location resolver → saved global position OR configured world spawn → world/tile availability → CLIENT spawn acknowledgement`.
`CLIENT avatar/inventory/social/creator → SERVER permissions/data/assets → persistent storage`.
`CLIENT Shop/Marketplace → SERVER listings/money/ledger → persistent marketplace data`.

## 8. Required progress reporting
Every agent response and every project status document must show:
1. Done and verified (with evidence).
2. Done but not verified (with explicit reason).
3. In progress (commit/path).
4. Remaining roadmap items in priority order.
5. Blockers and dependencies.
6. Status changes since previous report.
7. Overall estimated readiness percentage and basis, separately for product, runtime, content and tests where useful.

Never inflate percentages because documentation or scaffolding was added. Never mark an entire subsystem VERIFIED because a unit test passed.

## 9. Inventory completeness gate
This register is a verified starting catalogue, not yet exhaustive at individual file/symbol level. Remaining P0 work:
- CLIENT: every XUI panel/floater/menu/toolbar/setting/localization, all settings readers/writers, all native window registrations and startup navigation.
- SERVER: every assembly/plugin registration/route/CAPS/console command/config key/table/migration/job/data provider.
- OAR: every source asset, manifest, generator, external dataset and licence/passport.
The owner must keep extending this register until each discovered component is classified. No destructive deletion while a critical component is UNKNOWN.


## 10. Path-level catalogues
CLIENT: [XUI/XML 7,828 paths](FORME_CLIENT_XUI_RESOURCE_CATALOG_3.0.csv), [settings declarations 2,641 entries](FORME_CLIENT_SETTINGS_KEY_CATALOG_3.0.csv), [native floaters 323](FORME_CLIENT_NATIVE_FLOATER_CATALOG_3.0.csv), [native menus 30](FORME_CLIENT_NATIVE_MENU_CATALOG_3.0.csv), [native UI files 236](FORME_CLIENT_NATIVE_UI_CATALOG_3.0.csv). SERVER: [C# source 1,883](https://github.com/FORME-TEAMS/FORME.SERVER/blob/fix/no-control-plane-runtime/doc/FORME_SERVER_SOURCE_CATALOG_3.0.csv), [projects 161](https://github.com/FORME-TEAMS/FORME.SERVER/blob/fix/no-control-plane-runtime/doc/FORME_SERVER_PROJECT_CATALOG_3.0.csv), [config/runtime paths 98](https://github.com/FORME-TEAMS/FORME.SERVER/blob/fix/no-control-plane-runtime/doc/FORME_SERVER_CONFIG_CATALOG_3.0.csv), [migration paths 37](https://github.com/FORME-TEAMS/FORME.SERVER/blob/fix/no-control-plane-runtime/doc/FORME_SERVER_MIGRATION_CATALOG_3.0.csv). OAR: [source assets 242](https://github.com/FORME-TEAMS/FORME.OAR/blob/main/docs/FORME_OAR_SOURCE_ASSET_CATALOG_3.0.csv), [tools 94](https://github.com/FORME-TEAMS/FORME.OAR/blob/main/docs/FORME_OAR_TOOL_CATALOG_3.0.csv), [tests 73](https://github.com/FORME-TEAMS/FORME.OAR/blob/main/docs/FORME_OAR_TEST_CATALOG_3.0.csv). Catalogues are path inventories; UNKNOWN means active status/dependencies still need inspection.


## 11. Documentation governance status — 2026-12-29
| Component | Status | Evidence | Remaining |
|---|---|---|---|
| Cross-repository documentation indexes | DONE | CLIENT, SERVER and OAR each have a canonical index; all three AGENTS.md files point agents to it | Maintain links as files move |
| Roadmap consolidation | DONE | One global product roadmap, one SERVER implementation roadmap and one OAR production roadmap retained | No parallel plans/status/backlogs |
| Superseded documents | REMOVED | Six duplicate/obsolete roadmap and status documents physically deleted | Re-scan on future documentation changes |
| Runtime implementation and acceptance | NOT CHANGED | Documentation-only work; no build/runtime claim | Continue only after Specification 3.0 and affected contract approval |


## 12. Evidence-led inventory expansion — 2026-12-29
| Inventory surface | Status | Change | What is still NOT proven |
|---|---|---|---|
| CLIENT settings catalogue | IN_PROGRESS | Added columns for type/default/owner/readers/writers/UI binding/authority/shipped state/classification/evidence/next action | Values remain UNKNOWN until source-level tracing; no settings were deleted |
| SERVER C# source catalogue | IN_PROGRESS | Added runtime registration, consumers, DB impact, contracts, replacement, tests, rollback and evidence fields | No module was declared active or dead from path names |
| SERVER config catalogue | IN_PROGRESS | Added consumer, override chain, environment, deployment, secret and DB impact fields | No configuration key or file was removed |
| SERVER migration catalogue | IN_PROGRESS | Added schema impact, data risk, order, rollback, backup and runtime consumer fields | No production migration was run or changed |
| OAR source asset catalogue | IN_PROGRESS | Added source/licence/date/accuracy/scale/resolution/quality/consumer/passport fields | No asset is accepted as production-quality without evidence |
| OAR tool catalogue | IN_PROGRESS | Added inputs/outputs/dependencies/determinism/tests/consumer/safe-removal fields | No tool was removed |

This block expands evidence capture only. It does not satisfy the exhaustive reader/writer/module/asset trace and does not authorize implementation against DRAFT contracts or destructive cleanup.


## 13. CLIENT settings declaration extraction
| Component | Status | Evidence | Remaining |
|---|---|---|---|
| Settings XML declaration metadata | DONE | 2,641 declarations across nine files parsed; key/type/default/comment/persist metadata populated in settings catalogue | Verify source readers/writers, UI bindings, runtime/shipped status and classify KEEP/ADAPT/RETIRE |
| Settings retirement decision | NOT APPROVED | No deletion decision based on declaration metadata alone | Complete source-level reference trace and contract gate |


## 14. Legacy quick preferences / graphics preset discovery
| Component | Status | Evidence | Remaining |
|---|---|---|---|
| Quick Preferences declaration inventory | DONE | 9 entries catalogued; 2 explicitly marked developer diagnostics | Trace control creation, UI entry point and setting readers/writers |
| Graphics preset membership inventory | DONE | 108 renderer/profile keys catalogued | Trace preset application, defaults, supported renderer paths and profile migration |
| Player-facing settings redesign | PLANNED | Minimal whitelist policy approved | Native C++ UI implementation after dependency trace and contract approval |
No legacy preference or graphics key was deleted. Renderer preset internals remain protected until a replacement profile system is proven.


## 15. Preference UI and C++ source-reference audit
| Component | Status | Evidence | Remaining |
|---|---|---|---|
| Preference XUI bindings | DONE (bounded scope) | 669 bindings / 623 distinct keys catalogued across all 21 English preference XUI screens | Audit all translated skins and all preference panels |
| C++ accessor scan | DONE (bounded scope) | Six source files scanned; catalogue populated with exact file-level matches | Whole-repository search for all readers/writers, indirect access and registration |
| Quick Preferences | ADAPT / RETIRE PLAYER UI (proposed) | Existing code handles manual sky/water/day-cycle presets and a dynamic user control editor | Replace with server-authoritative environment UI and minimal player controls; preserve renderer and asset foundations |
| Advanced Graphics UI | ADAPT | 68 control bindings in graphics1 XUI; internal renderer tuning exposed | Replace with small quality-profile selector and protected internal diagnostics |
| Advanced settings UI | RETIRE FROM PLAYER UI (proposed) | Exposes multi-viewer, grid selection, advanced/developer menus and low-level runtime controls | Move developer diagnostics to developer-only configuration; preserve necessary platform support |
| Marketplace protection in QuickPrefs inventory | KEEP | FSSettingsCollector excludes Marketplace listings from generic settings collection | Preserve Marketplace/FORME Shop paths and regression coverage |

All proposed UI dispositions require full dependency trace and approved native C++ replacement before physical removal.


## 16. Complete English preference panel audit
| Component | Status | Evidence | Remaining |
|---|---|---|---|
| English preference panel inventory | DONE (bounded to 21 English XUI files) | 21 panels and 669 control bindings / 623 distinct keys catalogued | Scan translated skins and native registration/callers |
| Panel disposition proposal | DONE (proposal only) | KEEP/ADAPT/RETIRE rationale recorded for all 21 panels | Approve vertical slices and validate dependencies/replacements |
| Physical preference UI retirement | NOT STARTED | No runtime UI files changed | Native C++ replacement, migrations, focused tests and regression before removal |


## 17. Preference translation and registration audit
| Component | Status | Evidence | Remaining |
|---|---|---|---|
| Translation screen coverage | DONE (all 12 locale folders, 21-screen scope) | 232 translated files; 20 missing locale/screen pairs | Review missing Danish/Spanish/Turkish screens and translation completeness |
| Widget parity | IN PROGRESS | 15 screen/locale pairs compared by widget name IDs | Extend parity to all 21 screens and 12 locales; classify intentional differences |
| Floater registration map | DONE (target preference/performance floaters) | Actual registrations read from llviewerfloaterreg.cpp | Trace all callers and runtime paths |
| Advanced graphics stale registration | BLOCKER / INVESTIGATE | Registration commented out; multiple show/hide/find call sites remain | Resolve safely before deleting or replacing this path |
| Runtime UI removal | NOT STARTED | No runtime files modified | Native C++ replacement and regression tests required |

### P0: зависимости социальных контекстных меню
C-020 и защищённые социальные/модерационные функции: PARTIAL / KEEP-ADAPT. Десять source/header строк `fsavatarsearchmenu`, `fsblocklistmenu`, `fscontactsfriendsmenu`, `fsnamelistavatarmenu`, `fschatoptionsmenu` связаны с CMake, потребителями и XUI в [инвентаре](FORME_CLIENT_INVENTORY_3.0_RU.md). Требуются проверки runtime, прав, полной локализации и переноса в минимальный FORME UI; проверка исходников не означает ACCEPTED.

### P0: зависимости меню гардероба и объектов
C-006 (инвентарь/примерочная) и C-020 (социальные функции): PARTIAL / KEEP-ADAPT. Общий `LLListContextMenu`, галерея инвентаря, крепление предметов, поиск объектов и радар рассмотрены в [инвентаре](FORME_CLIENT_INVENTORY_3.0_RU.md); необходима проверка runtime, прав и замены UI перед удалением.

### P0: зависимости базовых меню и загрузки ресурсов
C-006 / C-020 и creator/resource foundations остаются PARTIAL / KEEP-ADAPT. Последние пять пар menu source/header и их ограниченные связи отмечены в [инвентаре](FORME_CLIENT_INVENTORY_3.0_RU.md); все 30 строк каталога PARTIAL, но полное исследование callback/runtime ещё не выполнено. Региональный navmesh-код ADAPT / DEFER до выяснения использования, без добавления NPC.

### Исправление остаточных ссылок удалённых окон
C-020 / social и creator/resource paths: PARTIAL. Устранены отсутствующие floater includes и недоступные вызовы после предшествующей очистки; маршрутизация группового `PlacesReply`, существующий поиск и covenant-потребители сохранены. Целевые синтетические проверки пройдены; полноценная сборка, runtime и поиск других категорий отсутствующих заголовков остаются открыты.

### Upload/import и среда после удаления legacy UI
Creator/resource upload: PARTIAL, статически проверены пути недостатка средств с сохранением раннего выхода и уведомления. Environment UI/build dependency: BLOCKED — `llfloaterland.cpp` и два включённых в CMake редактора ссылаются на отсутствующие base headers; runtime renderer и server-authoritative environment не доказаны этой проверкой. Требуется dependency repair и native build.

### CLIENT P0: статические окна редактирования и XUI Copy/Paste (29.12.2026)
Проверен live HEAD `3b4ad303fc4e503e1810216c618cae801a1253b0`. Два независимых пакета, без удаления функций или ресурсов и без изменений кода.

- Native floater: [каталог](FORME_CLIENT_NATIVE_FLOATER_CATALOG_3.0.csv) — шесть файлов build options, color picker, object inspector; 30/30 ограниченных статических проверок. Build options и Inspect имеют подтверждённые регистрации и статические маршруты открытия; Color Picker непосредственно создаётся LLColorSwatchCtrl, не найден как регистрация в проверенном llviewerfloaterreg.cpp. Текущий каталог 327 путей, 53 PARTIAL (46 KEEP, 7 ADAPT), 274 UNKNOWN; прежние 323/38 относятся к прошлому снимку. Нативная работа, CMake build и конечное применение цвета/данные инспектора ещё не проверены.
- XUI/XML: [каталог](FORME_CLIENT_XUI_RESOURCE_CATALOG_3.0.csv) — восемь английских меню Copy/Paste редактора, 22 item/click и 14 enable declarations, 72/72 ограниченных статических проверок. Регистраторы точных имён в llpanelobject.cpp и llpanelface.cpp закомментированы; в проверенном llpanelvolume.cpp не найдено точных строк. Выборочная проверка двух ресурсов и трёх файлов не показывает фактический opening route и не доказывает dead code. 7 828 путей: 9 PARTIAL, 7 819 UNKNOWN; 8 новых PARTIAL / disposition UNKNOWN, защитить функции редактора, не RETIRE до полной трассировки. По rot первая операция copy-all явно связана с enable rot_paste, это не доказанный дефект.
- C-003 ADAPT, C-009 KEEP/PARTIAL без продвижения статусов. Контракты DRAFT, native UI 34% (последняя опубликованная оценка без изменения); полный build/рантайм/локализация/проверка регрессии не выполнялись. Каталожные проценты не готовность клиента.

### CLIENT P0: три существующих окна объектов и визуальной диагностики (29.12.2026)
Проверен HEAD `2ba70af5587c7662b4e31bc19edcf871e6fd11c6`. В [native catalogue](FORME_CLIENT_NATIVE_FLOATER_CATALOG_3.0.csv) дополнены шесть исходников/заголовков. `CMakeLists.txt` (`c6c14a9f09cbe92b272279fc1fbac407bda70445`) содержит все шесть записей, `llviewerfloaterreg.cpp` (`5c3a03889172b19863b571c32c575e3790f12ede`) содержит три соответствующие регистрации. Это статическое наличие build-list и регистраций, не выполненная компиляция.
- Object Weights — 13 C++/EN XUI соответствий контролов (`floater_object_weights.xml`, `874b9dfed712ac812a63459c17d56a52c1eb284f`); `llfloatertools.cpp:809-812` обновляет существующий видимый экземпляр, `floater_tools.xml:184` содержит ссылку `fmw:///app/openfloater/object_weights`, её фактический dispatch не проверен. Не считать вывод реальных весов/стоимостей доказанным.
- Beacons — именованный callback `Beacons.UICheck` и 11 совпадающих EN XUI ссылок (`floater_beacons.xml`, `bbf8cc0b74038fdf3d378a68f26403050505e92d`), `menu_viewer.xml:1194-1204` содержит Visible/Toggle. Чтение настроек и связь с pipeline подтверждены только исходником; диагностика и требование минимальных настроек не определяют замену без полного dependency trace. Disposition UNKNOWN, не RETIRE.
- Open Object — регистрация `openobject`, `lltoolpie.cpp:760-761` открывает зарегистрированный экземпляр для `CLICK_ACTION_OPEN`; `llfloatertools.cpp:842-843` помечает существующий экземпляр dirty. Два callback (CopyAction/Cancel) и два control lookup совпадают с EN XUI (`floater_openobject.xml`, `c11a4c13e83a0eabcff9d7f472e54fb92648541c`). Сохранены creator/inventory пути; сетевые действия, copy semantics, permissions и реальный UI не проверялись.
- 61/61 ограниченных статических проверок: 18 row/compile-list/SHA-shape, 3 регистрации, 4 class declaration checks, 13 weights control pairs, 3 weights onOpen/consumer/link, 11 beacon callback pairs, 2 menu bindings, 2 open callbacks, 2 open control pairs, 2 open routes/consumers и одна проверка 327 уникальных путей. Native catalogue: 59/327 PARTIAL (18,04%, было 53/327=16,21%); 50 KEEP, 7 ADAPT, 2 disposition UNKNOWN, 268 status UNKNOWN. Процент — статическое покрытие каталога, не готовность клиента. C-003 ADAPT, C-006/C-009 KEEP/PARTIAL без продвижения, DRAFT контрактов сохраняется. UI 34% — прежняя опубликованная оценка без изменения. Полные потребители, разрешения, locale/platform behavior, native build, runtime, regression тесты не выполнялись. Следующий блок — новые независимые P0 dependency traces, затем выделенная runtime acceptance; не удалять protected системы.

### CLIENT P0: XUI-меню гардероба и COF (29.12.2026)
На HEAD `2ba70af5587c7662b4e31bc19edcf871e6fd11c6` проверены восемь ранее UNKNOWN ресурсов `menu_cof_attachment/body_part/clothing/gear.xml`, `menu_add_wearable_gear.xml`, `menu_wearing_gear/tab.xml`, `menu_wearable_list_item.xml` из `skins/default/xui/en`. В [каталоге XUI](FORME_CLIENT_XUI_RESOURCE_CATALOG_3.0.csv) зафиксированы 42 item, 41 click (включая 2 inline), 13 enable, 3 check, 1 visible и 5 submenu declarations; один XML item `--no options--` без click, два COF gear submenu не имеют статических item, их заполнение вызывается в исходнике. Проверены литеральные пути загрузки и выбранные регистраторы в `llcofwearables.cpp`, `llpaneloutfitedit.cpp`, `llpanelwearing.cpp`, `llwearableitemslist.cpp`; `RLV.EnableIfNot` остаётся вне подтверждённой трассировки двух меню. Это статическое наличие маршрута и callback declarations, не доказательство зарегистрированного runtime UI, активного меню, прав или успешного изменения аватара. 129/129 ограниченных статических проверок (8 UNKNOWN rows, 8 root tags, 42 item names, 41 click, 13 enable, 3 check, 1 visible, 5 submenu names, 8 matching resource literals). 7828 путей: 17 PARTIAL (1 ADAPT, 16 с disposition UNKNOWN), 7811 UNKNOWN; +8 строк, 0,217% покрытия вместо 0,115%, +0,102 п.п. C-006 / C-005 и защищённые функции внешности, одежды/гардероба и инвентаря не удаляются, статусы компонентов не повышаются. Для следующего шага нужны runtime consumers, локализации, права/settings/data trace и безопасный перенос в нативный C++ UI при подтверждённых контрактах. DRAFT, сборка/рантайм/контрактные тесты не выполнялись; последняя оценка native UI 34% не меняется. Каталожное покрытие не готовность клиента.

Согласованный снимок других репозиториев для отчётности: SERVER `11c145a1b3ddd4936ed93309ef4b7486c907226f` (130/1883 исходников, 102/161 проектов, 4/98 конфигураций PARTIAL, 49 статических проверок; без native запуска), OAR `c5607737a2246de4ed42fd33eb539f6bbd46c47b` (кадастровая основа и дорожные материалы, 23 проверки новизны; 0/3029 принятых ячеек). Это ссылки на опубликованные факты, не утверждение о совместной готовности.

### CLIENT P0: три существующих окна предварительного просмотра ресурсов (29.12.2026)
Проверен HEAD `15cd655d70ba1495a0a1af49c0e891bf525e294d`. В [native catalogue](FORME_CLIENT_NATIVE_FLOATER_CATALOG_3.0.csv) дополнены шесть исходников/заголовков. `CMakeLists.txt` (`c6c14a9f09cbe92b272279fc1fbac407bda70445`) содержит все шесть записей, `llviewerfloaterreg.cpp` (`5c3a03889172b19863b571c32c575e3790f12ede`) — три регистрации `upload_image` L556, `upload_model` L557 и `upload_anim_bvh` L554; это статические декларации, не доказательство открытия или компиляции.
- Image Preview — девять совпадений имён контролов C++/EN XUI (`floater_image_preview.xml`, `e07dcd8795f320cfbd4fdee1d25f0607fa42df04`): clothing_type_combo, preview_area, bad_image_text, temp_check, lossless_check, uploaded_size_text, ok_btn, strip_alpha_check, image_alpha_warning. Подтверждены только декларации и обращения, не фактическая обработка изображений или загрузка.
- Model Preview — тринадцать совпадений имён контролов (`floater_model_preview.xml`, `207a10c5923843577797a93cf35cf0515ad2a117`): gen_normals, ok_btn, reset_btn, show_edges, show_physics, show_textures, show_skin_weight, show_joint_overrides, show_joint_positions, show_uv_guide, preview_panel, calculate_btn, joints_list. `llfloatermodelpreview.cpp:388-398` содержит существующий helper `showModelPreview` с lookup `upload_model` и условным вызовом `loadHighLodModel`. Сохранение creator-пути не означает принятия формата загрузки, корректной геометрии, LOD, физики или прав; независимые внешние callers и фактическое поведение не проверялись.
- BVH Preview — восемнадцать совпадений имён контролов (`floater_animation_bvh_preview.xml`, `48707fd4112a2e14677b15be1c3494b6e384b617`): playback_slider, preview_base_anim, priority, loop_check, loop_in_point/out_point, loop_in_frames/out_frames, hand_pose_combo, emote_combo, ease_in_time/out_time, name_form, reload_btn, ok_btn, play_btn, pause_btn, stop_btn. `llfloaterbvhpreview.cpp:290` вызывает `setAnimCallbacks`; фактический preview, проигрывание и импорт не подтверждены.
- 70/70 ограниченных статических проверок: 18 row/compile-list/SHA-shape, 3 регистрации, 3 class declarations, 3 postBuild declarations, 40 C++/EN XUI control-name pairs, 1 aggregate unique-path count, 2 internal helper/callback-init links. Native catalogue: 65/327 PARTIAL (19,88%, было 59/327=18,04%, +1,83 п.п. по неокруглённым значениям), 56 KEEP, 7 ADAPT, 2 disposition UNKNOWN, 262 status UNKNOWN. KEEP — сохранение существующих creator/resource/avatar foundations, не решение о финальных разрешённых форматах или Legacy UI. C-009/C-006 сохраняют прежние статусы; UI 34% — ранее опубликованная оценка без изменения. DRAFT контрактов сохраняется. Полные потребители, декодирование файлов, permissions, данные, locale/platform, сборка, runtime и регрессионные/контрактные тесты не проверены; далее P0 dependency mapping, позднее отдельная acceptance. Код/ресурсы и XUI catalogue не изменялись этим блоком.

### CLIENT P0: XUI-меню основного инвентаря и галереи (29.12.2026)
На HEAD `15cd655d70ba1495a0a1af49c0e891bf525e294d` в [каталоге XUI](FORME_CLIENT_XUI_RESOURCE_CATALOG_3.0.csv) дополнены шесть ранее UNKNOWN ресурсов `menu_inventory_add.xml`, `menu_inventory_gear_default.xml`, `menu_inventory_search_visibility.xml`, `menu_inventory_view_default.xml`, `menu_inventory.xml`, `menu_gallery_inventory.xml` из `skins/default/xui/en`. Зафиксированы 307 деклараций `menu_item_call/check`, 305 click, 29 enable, 51 check, 29 visible и 27 вложенных menu/context_menu (комментарии исключены, separators и прочие типы item не считались). Четыре пути создания ресурса найдены в `llpanelmaininventory.cpp:2276/2278/2281/2284`, `llinventorypanel.cpp:232` содержит назначение options_menu, `llinventorygallerymenu.cpp:127` — createFromFile. Проверено 41 соответствие уникальных в пределах каждого ресурса имён callback литералам add/replace соответствующего исходника; не все имена обработчиков имеют совпадение в непосредственно проверенном потребителе, это не доказательство отсутствия регистрации в другом scope. Фактическая активность меню, полномочия, настройки, загрузка ресурсов, данные, сохранность пользовательского инвентаря и Marketplace/creator операций требуют отдельных проверок. 112/112 ограниченных статических проверок: 66 per-resource (6×11: old unique row, SHA shape, root, item count, nested menu count, четыре callback counts, путь ресурса, наличие имён callback), 41 совпадение соответствующего литерала, 5 aggregate catalogue/DRAFT. Всего 7828 путей, 23 PARTIAL (1 ADAPT, 22 disposition UNKNOWN), 7805 UNKNOWN; +6 строк, 0,294% вместо 0,217%, +0,077 п.п. Защищённые C-006/C-009 и creator/Marketplace сохраняются, статус компонентов не повышается. Следующий шаг — dependency tracing фактических scope/registration, locale/platform и permission/data consumers; согласование native UI и отдельная runtime acceptance. DRAFT, сборка/контрактные тесты/запуск не выполнялись; UI34% — прежняя оценка. Процент только статическое покрытие каталога.

Согласованный снимок других репозиториев для отчётности: SERVER `25fadf626e8cd726b138459edc2239f6484ddb95` (136/1883 исходников, 102/161 проектов, 4/98 конфигураций PARTIAL, 60 ограниченных статических проверок; без native запуска), OAR `c5607737a2246de4ed42fd33eb539f6bbd46c47b` (кадастровая основа и дорожные материалы, 23 проверки новизны; 0/3029 принятых ячеек). Это опубликованные факты, не утверждение о совместной готовности.
