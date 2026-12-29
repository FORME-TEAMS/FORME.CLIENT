# FORME.3D — CURRENT PROJECT STATUS & AGENT HANDOVER 3.0
**As of:** 2026-12-29  
**Purpose:** agents must always know what is complete, what is verified, what is active, and what remains.

## Active repositories
| Project | Branch | HEAD snapshot | Status document |
|---|---|---|---|
| CLIENT | `fix/forme-ui-visual-acceptance` | live HEAD (branch ref) | [Inventory](FORME_CLIENT_INVENTORY_3.0_RU.md) |
| SERVER | `fix/no-control-plane-runtime` | `4a58dd9e333bf2ffeb16b495f4696200cea3e0bf` | [Inventory](https://github.com/FORME-TEAMS/FORME.SERVER/blob/fix/no-control-plane-runtime/FORME_SERVER_INVENTORY_3.0_RU.md) |
| OAR | `main` | `b6ec149fac0010a41ed6622ef273d66150bee695` | [Inventory](https://github.com/FORME-TEAMS/FORME.OAR/blob/main/FORME_OAR_INVENTORY_3.0_RU.md) |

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
- CLIENT: 7,828 XUI/XML resource paths, 2,641 setting declarations, 323 native floater source/header paths (285 UNKNOWN, 38 PARTIAL: 32 KEEP, 6 ADAPT), 30 native menu source paths, 236 native UI source paths.
- SERVER: 1,883 C# source paths, 161 project files, 98 config/runtime resource paths, 37 migration-related paths.
- OAR: 242 source-asset paths, 94 tool paths, 73 test paths.
All catalogue rows begin UNKNOWN. This materially expands path-level inventory but does not yet complete symbol/reference/runtime classification.


## Documentation consolidation — 2026-12-29
- Added canonical documentation indexes in CLIENT, SERVER and OAR and made them mandatory entry points in all three AGENTS.md files.
- Kept one global product roadmap (CLIENT), one SERVER implementation roadmap, and one OAR production roadmap.
- Deleted superseded CLIENT execution plan, duplicate SERVER status page, archived OAR production/status documents, obsolete regional roadmap and superseded terrain draft.
- Preserved technical contracts, test plans, source/licensing records, component inventories, cleanup decisions and historical audit evidence.
- Final remaining documentation paths were re-scanned; no duplicate project roadmap/status documents remain among the identified candidates.


## Verified branch snapshot after documentation consolidation
- CLIENT `fix/forme-ui-visual-acceptance`: live HEAD; resolve branch ref at execution time
- SERVER `fix/no-control-plane-runtime`: `abb6e73053693d1eb6c3f73c2c0780c1aaa90589`
- OAR `main`: `812f8f01f284a6d36c3ebf0cfe391f523f4a40a7`

These are live branch heads read from GitHub after the cleanup commits. They prove publication only, not compilation, tests or runtime acceptance.


## Inventory expansion — 2026-12-29
Published evidence-oriented schema extensions to six path catalogues:
- CLIENT settings: value type/default, owning subsystem, read/write references, UI binding, authority, shipped state, classification and evidence.
- SERVER source/config/migration: runtime registration, consumers, deployment/override chain, DB impact, schema effect, migration risk and rollback.
- OAR source assets/tools: source/licence/date, geographic accuracy, scale/resolution, object passport, inputs/outputs, dependencies and test evidence.
All newly added trace fields intentionally start UNKNOWN. This is a more complete audit template, not completed source tracing. No code, settings, server config, DB migration or world asset was removed or altered in this phase.


## CLIENT settings metadata extraction — 2026-12-29
Parsed 2,641 actual declarations across nine settings XML files and populated declaration metadata in the machine-readable catalogue. Corrected preliminary global count from 2,304 to 2,303 and removed one false nested XML Value key. This is declaration-level evidence only; reader/writer/UI/runtime classification remains open. No runtime setting or code was deleted.


## Additional CLIENT inventory — 2026-12-29
- 9 quick_preferences.xml entries catalogued; two are explicit debug display controls.
- 108 graphic_preset_controls.xml renderer/profile keys catalogued.
- The 2,641 settings declaration catalogue now includes declared XML metadata.
- No runtime settings, renderer keys, UI controls or source code were removed. UI and reader/writer trace remains pending.


## CLIENT preference UI and source-reference audit — 2026-12-29
- Corrected the settings declaration count to 2,641.
- Added [669 preference UI bindings / 623 distinct keys](FORME_CLIENT_PREFERENCES_ALL_BINDINGS_3.0.csv) across all 21 English preference XUI files.
- Added six bounded C++ source-file reference columns to the settings catalogue: quickprefs.cpp, llfloaterpreference.cpp, llfloaterpreferencesgraphicsadvanced.cpp, llfloaterpreferenceviewadvanced.cpp, llfloaterperformance.cpp and llpresetsmanager.cpp.
- The C++ scan found settings accessor references in these files only; absence from the six files is not proof of global dead code.
- Proposed UI dispositions: manual player environment controls -> retire after authoritative environment replacement; advanced renderer controls -> replace with quality profiles; developer controls -> developer-only. Preserve engine/rendering foundations, Marketplace and FORME Shop.
- No runtime source, XML, settings or Marketplace files were deleted. No build/test/runtime acceptance claimed.


## Full English preference audit — 2026-12-29
- Audited all 21 default English preference XUI files.
- Published a per-panel inventory and a 669-row control binding catalogue covering 623 distinct setting keys.
- Published proposed panel-level KEEP / ADAPT / RETIRE dispositions for all 21 panels.
- Inspected six related C++ source files and added bounded source accessor references to the settings catalogue.
- Found legacy player environment preset controls; retire player-side overrides only after server-authoritative environment delivery and native UI replacement.
- Found explicit Marketplace exclusion in the generic QuickPrefs settings collector; Marketplace and FORME Shop remain protected.
- No runtime UI, settings or C++ code deleted; no build or runtime acceptance claimed.


## Translation and runtime registration follow-up — 2026-12-29
- Audited coverage across 12 non-English locales: 232 translated files out of 252 possible; 20 locale/screen pairs are missing, mainly Danish (10 missing), Turkish (8 missing) and Spanish (1 missing). English baseline contains all 21 screens.
- Compared widget-name IDs on five representative screens in Russian, German and Chinese. Several differences need review; localized files may intentionally omit features, so mismatches are not automatically defects.
- Added [translation coverage](FORME_CLIENT_PREFERENCES_TRANSLATION_COVERAGE_3.0.csv), [widget parity sample](FORME_CLIENT_PREFERENCES_TRANSLATION_WIDGET_PARITY_SAMPLE_3.0.csv), and [runtime registration matrix](FORME_CLIENT_PREFERENCES_RUNTIME_REGISTRATION_3.0.csv).
- Identified a potentially stale registration: `prefs_graphics_advanced` registration is commented out in `llviewerfloaterreg.cpp`, but several callers in `llfloaterpreference.cpp` still show/hide/find the same floater key. This is now a dependency investigation blocker; do not delete the class/XML yet.
- Confirmed `performance` is registered to `FSFloaterPerformance`; legacy `LLFloaterPerformance` registration is commented out. `quickprefs` and `phototools` both instantiate `FloaterQuickPrefs`.
- No runtime C++, XML or settings were modified/deleted in this follow-up. No compilation or runtime acceptance claimed.


## Native C++ UI readiness estimate — 2026-12-29
**Estimated readiness: 34% (unchanged; change 0 percentage points).** This work package completed source/UI inventory, localization coverage and runtime registration tracing only. It did not implement new native C++ UI behavior or visual acceptance, so cleanup/audit progress is not counted as native UI implementation. Previous reported estimate: 34%.


## P0 / FID source-evidence checkpoint • 29.12.2026 13:40 MSK
- SERVER [31279f8](https://github.com/FORME-TEAMS/FORME.SERVER/commit/31279f869f2a4817d93daabde1bcf3c3c2c06b54): 11/1883 existing C# source rows, 4/161 existing projects mapped to actual startup/plug-in source; two independent static reviews, no native compile, runtime, configuration or database verification. Remaining P0 dependency inventory.
- OAR [9898a1e](https://github.com/FORME-TEAMS/FORME.OAR/commit/9898a1e944685b3c8b3942f5ddce69d9249be208): FID-01a Brisbane 2019 catalogue metadata; FID-02c seven source segments/two stops, 61 pinned static assertions and two independent audits; reference-only, no geometry change, 0/3029 accepted. Local independent XY/Z/width/access and contract review remain blockers.
- CLIENT application/runtime unchanged by the shared register update. Cross-repository contracts remain DRAFT. No product readiness increase is claimed from this documentation-only checkpoint.

## CLIENT P0 About floater evidence — 2026-12-29
- Pinned source HEAD `2701eb68dfb4d6df3e595a9ec3383e2789c01215`: two of 323 [native floater source rows](FORME_CLIENT_NATIVE_FLOATER_CATALOG_3.0.csv) traced to interactive registration, English/Russian XUI and the user-triggered support-editor callback. 26/26 bounded source assertions passed; proposed PARTIAL / ADAPT only. Remaining opening route, consumers, external behavior and native runtime UNKNOWN; preserve support diagnostics and attribution.
- No runtime files changed or deleted; no compile, clipboard, live network or game acceptance performed. Native C++ UI estimate remains 34% (0 percentage points). Cross-repository contracts remain DRAFT.


## P0 / FID source-evidence checkpoint • 29.12.2026 13:48 MSK
- CLIENT [fd3cfe1](https://github.com/FORME-TEAMS/FORME.CLIENT/commit/fd3cfe1b6121b3636bc1831ec7f7edaf95bc7abc): two existing About floater source rows PARTIAL; 26 bounded static checks, two independent audits; actual open route and runtime acceptance unverified. UI estimate 34%, unchanged.
- SERVER [67809f0](https://github.com/FORME-TEAMS/FORME.SERVER/commit/67809f0a143b907ce673279bc5b9befdecc40878): 4 source +1 project +2 config rows PARTIAL, cumulative 15/1883 +5/161 +2/98, 23 static conditions and two independent audits. No actual config, native compile, data or runtime acceptance.
- OAR [0e1498f](https://github.com/FORME-TEAMS/FORME.OAR/commit/0e1498f9aefe0c860a73997df983bbb4baeca583): GC01 historic metadata with AHD/ellipsoidal LAS caveat; 4 existing CC0 material manifests (20 declared maps, 116 static checks, two independent audits). No new image bytes, field geometry or runtime. 0/3029 accepted.
- Contracts DRAFT; source evidence does not raise readiness. Continue only canonical P0 and source research until the affected contract gates are approved, no obsolete backlog or parallel roadmap.

## CLIENT P0 camera floater evidence — 2026-12-29
- Previous About evidence: 2/323 native floater source rows PARTIAL; current pinned source HEAD `ef90d13a72340f83708826fdd38a32909b69c2e9` adds 2/323 (4/323 cumulative), proposed PARTIAL / KEEP for protected C-018. Three registration keys mapped to camera class, Camera Controls menu dispatch traced, movement and reset bindings mapped to XUI and existing callbacks; 41/41 bounded source assertions passed.
- Full consumers, remaining routes/locales, platform and runtime acceptance unverified. No runtime files changed or deleted, no native build or game acceptance. Native C++ UI estimate remains 34% (0 percentage points). Next: continue canonical P0, contracts remain DRAFT.


## P0 source-evidence checkpoint • 29.12.2026
- CLIENT [cd39db6](https://github.com/FORME-TEAMS/FORME.CLIENT/commit/cd39db67ddd7fe5d79997a7373ef4cc07632e308): camera and movement dependencies, cumulative 4/323 native floater source rows PARTIAL; 41 bounded static checks plus two independent reviews. No native build or visual acceptance. Native C++ UI estimate remains 34%.
- SERVER [6270c15](https://github.com/FORME-TEAMS/FORME.SERVER/commit/6270c15e60d3666d869a1914259785500c7e4cd1): EnvironmentModule/interface/Scene and existing config dependencies; cumulative 17/1883 source, 5/161 projects, 2/98 config PARTIAL; 17 static checks plus two independent reviews. Actual activation, storage and runtime unverified.
- OAR remains at [0e1498f](https://github.com/FORME-TEAMS/FORME.OAR/commit/0e1498f9aefe0c860a73997df983bbb4baeca583), 0/3029 accepted.
- No status promotion or implementation acceptance. Contracts remain DRAFT. Continue new canonical P0 discovery and contract evidence only.

## CLIENT P0 folder-scoped inventory evidence — 2026-12-29
- Previous About and camera tranches totalled 4/323 native floater source rows PARTIAL; pinned source HEAD `20680f038b792c66822bb9a9d699d6958b91ce12` adds 2/323 (6/323 cumulative), proposed PARTIAL / KEEP for protected C-006. Folder context action, generic bridge dispatch, folder-rooted panel/filter/title and active inventory selection traced; 35/35 bounded source assertions passed. Shared Marketplace dispatcher coupling preserved.
- Full consumers, remaining routes/locales, native platform, data and Marketplace regression unverified. No runtime files changed or deleted, no data/settings changes, no native build or game acceptance. Native C++ UI estimate remains 34% (0 percentage points). Next: canonical P0, contracts remain DRAFT; no obsolete feature backlog or production integration resumed.


## P0 source-evidence checkpoint • 29.12.2026 14:00 MSK cycle
- CLIENT [7532f90](https://github.com/FORME-TEAMS/FORME.CLIENT/commit/7532f90ee589883aab3f8d66f76ac5494e4aeecf): folder-scoped inventory UI and shared Marketplace dispatcher, cumulative 6/323 native floater source rows PARTIAL; 35 bounded static checks plus two independent reviews. No native build or data/UI/visual acceptance. Native C++ UI estimate remains 34%.
- SERVER [7c0e245](https://github.com/FORME-TEAMS/FORME.SERVER/commit/7c0e245b66853a98bbb5aef8c2986a56790dd9d0): AvatarFactory/interface/Scene/ScenePresence and existing config dependencies; cumulative 20/1883 source, 5/161 projects, 2/98 config PARTIAL; 15 static checks plus two independent reviews. Actual activation, effective configuration, data persistence and multi-client runtime unverified.
- OAR remains at [0e1498f](https://github.com/FORME-TEAMS/FORME.OAR/commit/0e1498f9aefe0c860a73997df983bbb4baeca583), 0/3029 accepted.
- No status promotion or implementation acceptance. Contracts remain DRAFT. Continue new canonical P0 discovery and contract evidence only.

## CLIENT P0 inventory helper cluster — 2026-12-29
- Previous tranches totalled 6/323 native floater source rows PARTIAL; pinned source HEAD `0872d097d90a88e20556f00cde4fc60650dc6a28` adds 8/323 (14/323 cumulative), proposed PARTIAL / KEEP for thumbnail and properties helpers and PARTIAL / ADAPT for inventory settings. Four registration mappings, menu/consumer declarations and existing EN XUI callback bindings traced; 100/100 bounded source assertions passed. Inventory settings ok_btn lookup versus inspected EN XML remains unresolved, not a demonstrated runtime error.
- Protected inventory/creator/resource/Marketplace paths preserved. No runtime edits/deletion, data/settings changes, callback invocation, native build or game acceptance. Native C++ UI estimate remains 34% (0 percentage points). Next: canonical P0, contracts remain DRAFT; no obsolete feature backlog or production integration resumed.


## P0 source-evidence checkpoint • 29.12.2026 14:10 MSK cycle
- CLIENT [10593cd](https://github.com/FORME-TEAMS/FORME.CLIENT/commit/10593cd10768057440a07a35549ff57ed0ede428) published 14:15 MSK: four inventory helper floaters, cumulative 14/323 native floater source rows PARTIAL; 100 bounded static checks plus two independent reviews. Unresolved ok_btn lookup is not runtime failure evidence. No native build or data/UI/visual acceptance. Native C++ UI estimate remains 34%.
- SERVER [f70b2ac](https://github.com/FORME-TEAMS/FORME.SERVER/commit/f70b2ac1922439981757e9b7d9ac5d13300abf86) published 14:15 MSK: attachment/inventory/asset/avatar service registration and tracked config profile dependencies; cumulative 31/1883 source, 6/161 projects, 4/98 config PARTIAL; 40 static checks plus two independent reviews. Actual activation, effective configuration, provider/data persistence and multi-client runtime unverified.
- OAR remains at [0e1498f](https://github.com/FORME-TEAMS/FORME.OAR/commit/0e1498f9aefe0c860a73997df983bbb4baeca583), 0/3029 accepted. Source research cycle started 14:15 MSK.
- No status promotion or implementation acceptance. Contracts remain DRAFT. Continue new canonical P0 discovery and contract evidence only.


## OAR FID source-evidence checkpoint • 29.12.2026 14:15 MSK cycle
- OAR [9a437c7](https://github.com/FORME-TEAMS/FORME.OAR/commit/9a437c70ed9d524d3117e4b05d01287f4d10fad2): inspected Queensland LiDAR coverage-index metadata, six municipal document labels and two GIS services in EPSG:28356; Pram Ramp point schema has no Z/M. Two independent source reviews. No local coverage/measurements, assets or geometry added; source-specific rights not established. 0/3029 accepted.
- CLIENT and SERVER runtime, readiness and source evidence unchanged by this OAR-only registry checkpoint. Contracts remain DRAFT. No native build, package import, game or acceptance claims.


## SERVER P0 build graph checkpoint • 29.12.2026 14:30 MSK cycle
- SERVER [9e925ce](https://github.com/FORME-TEAMS/FORME.SERVER/commit/9e925cefcb0227026f742152c14b6724abe6bdd5) published 14:33:04 MSK: eight physics csproj metadata mappings, 30 normalized declared direct references and five assembly metadata records. 73 bounded static checks and two independent reviews; cumulative 36/1883 source, 14/161 project, 4/98 config PARTIAL. No actual MSBuild, native library loading, effective configuration, physics algorithm or runtime acceptance.
- CLIENT and OAR runtime and readiness unchanged. Shared register only by this checkpoint. Contracts remain DRAFT. No status/readiness promotion.


## SERVER P0 framework build graph checkpoint • 29.12.2026 14:40 MSK cycle
- SERVER [d26703c](https://github.com/FORME-TEAMS/FORME.SERVER/commit/d26703c9550701d199b6a4937b71c48cb3cf09c2) published 14:44:39 MSK: eight framework/utility csproj metadata mappings, 24 declared direct references and three assembly metadata records. 62 bounded static checks and two independent reviews; cumulative 39/1883 source, 22/161 project, 4/98 config PARTIAL. No actual MSBuild, effective configuration, installation or runtime acceptance.
- CLIENT and OAR runtime and readiness unchanged. Shared register only by this checkpoint. Contracts remain DRAFT. No status/readiness promotion.


## SERVER P0 / OAR FID source-evidence checkpoint • 29.12.2026
- OAR 14:45 cycle [b6ec149](https://github.com/FORME-TEAMS/FORME.OAR/commit/b6ec149fac0010a41ed6622ef273d66150bee695) published 14:49:56 MSK: six MSQ reference PSM identifiers, three historical water observation archive catalogues and local QPD/AHD datum rules, verified metadata only with two independent reviews. No raw CSV, acquired current AHD, local measurements, geometry or acceptance. 0/3029.
- SERVER 14:50 cycle [4a58dd9](https://github.com/FORME-TEAMS/FORME.SERVER/commit/4a58dd9e333bf2ffeb16b495f4696200cea3e0bf) published 14:53:09 MSK: nine standalone qualification/diagnostic csproj declarations, 53 explicit Compile and four ProjectReference paths verified against catalogues; 112 bounded static assertions and two independent reviews. Cumulative 39/1883 source, 31/161 project, 4/98 config PARTIAL; no actual MSBuild, DLL/native loading, test execution or runtime acceptance.
- CLIENT runtime and readiness unchanged. Shared register only by this checkpoint. Contracts remain DRAFT. No status/readiness promotion.


## CLIENT P0 protected avatar controls checkpoint • 29.12.2026
- [ba25da3](https://github.com/FORME-TEAMS/FORME.CLIENT/commit/ba25da3b648f0f1b5d37d4ec76ef3d8993289129): traced two protected avatar UI components (full/mini compass and per-account avatar display exceptions), four native floater source/header rows changed UNKNOWN → PARTIAL/KEEP. Evidence includes active CMake entries, registrations, Viewer menu route, XUI callbacks, startup persistence initialization and LLVOAvatar render consumers. Seven locale resources exist for each compass layout; ten for the render-exception floater. No runtime code or user data changed. No build or game acceptance. Contracts remain DRAFT; continue canonical P0.


## CLIENT P0 social contacts checkpoint • 29.12.2026
- [56e04f7](https://github.com/FORME-TEAMS/FORME.CLIENT/commit/56e04f722ef4932e1da3d9de1aa006e0bc17cf21): traced contacts/friends/groups UI, two native floater source/header rows changed UNKNOWN → PARTIAL/KEEP. Evidence: active CMake, registry and startup observer initialization, Viewer menu route, EN/RU tab resources, friend/group callbacks, contact sets and explicit rights confirmation path. No user data or runtime code changed. No build or game acceptance. Contracts remain DRAFT; continue canonical P0.


## CLIENT P0 player safety checkpoint • 29.12.2026
- [57c7843](https://github.com/FORME-TEAMS/FORME.CLIENT/commit/57c78436b3e364dbb5cbc1abd8fbaa1aeb5f2b40): blocklist and abuse-report source/header rows changed UNKNOWN → PARTIAL/KEEP. Evidence: active CMake/registry/menu routes, server mute-list protocol and agent-scoped cache lifecycle, granular mute flags and limits, EN/RU XUI, abuse-category capability, screenshot evidence upload, capability and legacy report submission paths. Component C-019 added to component register. No runtime source/data changed. No build or moderation acceptance.


## CLIENT P0 social identity and communication checkpoint • 29.12.2026
- [c31f0a2](https://github.com/FORME-TEAMS/FORME.CLIENT/commit/c31f0a2a50000d2dc1e61b4933ccb01a22d9fb78): 12 native floater source/header catalog rows advanced UNKNOWN → PARTIAL / KEEP after CMake, registry, route, XUI and consumer trace. Includes profile container and supporting profile texture, conversation history, IM session/session-tab foundations and tabbed notification well.
- Added C-020 for profile, messaging, notifications and conversation history. Profile flow, AgentProfile capability and unsaved-change protection traced; active IM shell confirmed as FSFloaterIM/FSFloaterIMContainer (legacy `impanel` registration commented out); notification well conditionally selects tabbed or legacy implementation; notification storage preserves LLSD records/responders and legacy filename migration; conversation log filter/sort/history actions mapped.
- Native floater inventory remains 323 total: 285 UNKNOWN, 38 PARTIAL (32 KEEP, 6 ADAPT). This is evidence classification, not implementation completion.
- Native C++ UI readiness remains 34% (change 0 percentage points): no profile/chat/notification native C++ screen was implemented or wired in this tranche. Existing profile XUI is already FORME-styled, but still uses XUI. No runtime source, user data or settings changed/deleted. No compile, CI or game acceptance performed.
- Open acceptance: server profile/friend-rights contract, IM delivery/reconnect/order, notification persistence privacy/retention, conversation history source/deletion policy, all entrypoints/locales and two-client runtime.


## CLIENT P0 active communication and group checkpoint • 29.12.2026
- [d71f073](https://github.com/FORME-TEAMS/FORME.CLIENT/commit/d71f073a37d243c9a70c773268665eebcdaf5480): five additional native floater source/header rows classified PARTIAL (four KEEP, one ADAPT). Active FSFloaterIM/Container and FSFloaterNearbyChat routes confirmed; legacy IM and nearby registrations commented out. Session observers, typing/unread, restore-open-IM, tab lifecycle, chat history/search/mentions/emoji and RLV restrictions traced. Active group floater and group-title role management traced; region-specific title assignment marked ADAPT for future world/building/interior context.
- Native floater inventory: 323 total, 280 UNKNOWN, 43 PARTIAL (36 KEEP, 7 ADAPT). C-020 updated. This is classification, not implementation completion.
- Native C++ UI readiness remains 34% (change 0 pp). No native C++ UI vertical slice wired, no runtime source/data/settings changed or deleted. No build, CI or game acceptance performed.
- Open: server group/role contract, real restart/reconnect restore, offline delivery/order, multi-client behavior, locale parity and migration of group title location semantics.


## CLIENT P0 FORME inventory and fitting-room checkpoint • 29.12.2026
- [886b696](https://github.com/FORME-TEAMS/FORME.CLIENT/commit/886b69638303949b453ec9d14c4dab4623d6afd4): four FORME inventory/fitting-room source/header entries added to catalog, all PARTIAL / KEEP. `forme_inventory` and `forme_fitting_room` are compiled and actively registered; EN/RU XUI layouts and their C++ action bindings traced. Inventory navigation/search/sort/favorites/apply/animation preview and avatar preview; fitting-room worn list, outfit save/wear/compare, lookbook metadata/favorites/filter/delete and capture; asynchronous wear request/session guard and recoverable Trash semantics traced.
- Native floater inventory: 327 total, 280 UNKNOWN, 47 PARTIAL (40 KEEP, 7 ADAPT). C-006 updated. These are XUI-backed LLFloaters with C++ behavior, not accepted native C++ UI framework screens.
- Lookbook metadata uses a same-directory temporary write and replacement, rejects unreadable existing metadata, and deletes a photo after catalogue update only when its path matches the expected UUID filename and is not shared. Synthetic regression passed; platform runtime, concurrent writers, interruption recovery and durable power-loss behavior remain unverified.
- Native C++ UI readiness remains 34% (change 0 pp): no approved native framework screen was integrated in this tranche. No runtime source, user data or settings deleted/changed. No build, CI or game acceptance performed.
- Marketplace infrastructure and navigation were left untouched. Open: full inventory permissions/account migration, asset fetch/transfer acceptance, native UI port, atomic lookbook persistence and end-to-end multi-client acceptance.

## CLIENT P0: социальные контекстные меню — локальная проверка
- PARTIAL: 5 пар исходников меню поиска аватаров, блокировок, друзей, имён участников и параметров чата; проверены CMake, показанные в инвентаре потребители и EN/RU наличие XUI. Социальные права, блокировки и функции доступности сохраняются; region/land-связанные действия остаются ADAPT и требуют отдельного анализа.
- Это статические свидетельства без сборки и runtime; P0 не завершён, контракты и приёмка остаются открыты. Готовность собственного UI 34%, без изменения.

## CLIENT P0: меню инвентаря, объектов и ближайших игроков
- PARTIAL: CMake и выбранные потребители пяти пар menu source/header, включая общую базу контекстных меню, инвентарь, attachment points, поиск объектов и радар. См. CLIENT inventory и каталог; социальные, аватарные, инвентарные и авторские функции защищены от попутного удаления.
- Не подтверждены все runtime-маршруты, права, локализации и сборка. Оставшиеся десять строк native menu каталога по-прежнему UNKNOWN. Готовность собственного UI 34%, без изменения.

## CLIENT P0: базовые меню и файловые диалоги
- Последние пять пар исходников native menu каталога переведены UNKNOWN → PARTIAL после ограниченной проверки CMake и выбранных потребителей. Все 30 строк PARTIAL, но это не означает завершения P0 и не разрешает массовое удаление. Защищены файловые диалоги, загрузка ресурсов, действия аватара, объектов и контактов.
- Региональный navmesh rebake существует и связан с lifecycle/status UI; целевая необходимость для инструментов и физики ещё не выяснена. NPC не входят в область проекта. Runtime и сборка не проверены; готовность собственного UI 34%, без изменения.

## CLIENT: исправление оставшихся ссылок удалённых окон
- Убраны ссылки на отсутствующие заголовки и классы старой покупки/владения землёй, покупки валюты и старого поиска. Сохранены групповой `PlacesReply`, существующий FS-поиск, covenant-панели и функциональность Marketplace.
- Прошли проверки `check_retired_floater_routes.py`, `check_removed_features.py`, `check_inventory_workspace.py`; ограниченный скан не нашёл отсутствующих прямых floater includes в `indra/newview/*.cpp`. Полная сборка/платформенный runtime не проводились; 34% готовности собственного UI, без изменения.

## CLIENT: upload и блокер сборки окружения
- Исправлены остаточные ссылки на удалённое окно покупки валюты: недостаток средств при загрузке или импорте сообщает стоимость и останавливает действие; старый обработчик покупки участка больше не вызывает отсутствующий API. Реальные платежи/серверный upload не проверены.
- Проверено: `check_retired_floater_routes.py`, `check_removed_features.py`, `check_inventory_workspace.py` — PASS. Проверки путей upload статические; целевой PlacesReply тест компилирует извлечённую функцию с заглушками.
- BLOCKED: отсутствуют `llpanelenvironment.h` и `llfloatereditenvironmentbase.h`, при том что на них ссылаются активные source/CMake. Полная сборка не выполнялась. Готовность собственного UI 34%, без изменения.

### CLIENT P0: статические окна редактирования и XUI Copy/Paste (29.12.2026)
Проверен live HEAD `3b4ad303fc4e503e1810216c618cae801a1253b0`. Два независимых пакета, без удаления функций или ресурсов и без изменений кода.

- Native floater: [каталог](FORME_CLIENT_NATIVE_FLOATER_CATALOG_3.0.csv) — шесть файлов build options, color picker, object inspector; 30/30 ограниченных статических проверок. Build options и Inspect имеют подтверждённые регистрации и статические маршруты открытия; Color Picker непосредственно создаётся LLColorSwatchCtrl, не найден как регистрация в проверенном llviewerfloaterreg.cpp. Текущий каталог 327 путей, 53 PARTIAL (46 KEEP, 7 ADAPT), 274 UNKNOWN; прежние 323/38 относятся к прошлому снимку. Нативная работа, CMake build и конечное применение цвета/данные инспектора ещё не проверены.
- XUI/XML: [каталог](FORME_CLIENT_XUI_RESOURCE_CATALOG_3.0.csv) — восемь английских меню Copy/Paste редактора, 22 item/click и 14 enable declarations, 72/72 ограниченных статических проверок. Регистраторы точных имён в llpanelobject.cpp и llpanelface.cpp закомментированы; в проверенном llpanelvolume.cpp не найдено точных строк. Выборочная проверка двух ресурсов и трёх файлов не показывает фактический opening route и не доказывает dead code. 7 828 путей: 9 PARTIAL, 7 819 UNKNOWN; 8 новых PARTIAL / disposition UNKNOWN, защитить функции редактора, не RETIRE до полной трассировки. По rot первая операция copy-all явно связана с enable rot_paste, это не доказанный дефект.
- C-003 ADAPT, C-009 KEEP/PARTIAL без продвижения статусов. Контракты DRAFT, native UI 34% (последняя опубликованная оценка без изменения); полный build/рантайм/локализация/проверка регрессии не выполнялись. Каталожные проценты не готовность клиента.
- Live branch snapshots при старте этого блока: SERVER `ef3575f8093d5c248ef1aebd3d7cea656758dabc` (125/1883 исходников, 102/161 проектов), OAR `2b11afa1a7a596408aa46d3ae9149e82d00926d7` (0/3029 принятых ячеек); это не подтверждение сборки/приёмки.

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

### CLIENT P0: три существующих окна снимков (29.12.2026)
На HEAD `2b2f4fccc8570d33e6ed0ed7f066dfde32151756` проверены шесть ранее UNKNOWN исходников/заголовков в [native catalogue](FORME_CLIENT_NATIVE_FLOATER_CATALOG_3.0.csv). `CMakeLists.txt` (`c6c14a9f09cbe92b272279fc1fbac407bda70445`) содержит шесть записей, `llviewerfloaterreg.cpp` (`5c3a03889172b19863b571c32c575e3790f12ede`) — регистрации `360capture` L364, `snapshot` L545 и `simple_snapshot` L546. Это декларации, не выполненная компиляция или запуск.
- 360 Capture: четыре пары точных имён C++/EN XUI в `floater_360capture.xml` (`a26b3395d6cec19a9ac3f3697739e8d2f6e2fc63`): capture_button, save_local_button, 360capture_contents, 360_quality_selection. `llfloatersnapshot.cpp:1338` содержит ссылку `showInstance` на зарегистрированное имя 360capture. Реальная съёмка, media, сохранение, приватность и renderer не проверены.
- Simple Snapshot: четыре пары `new_snapshot_btn`, `save_btn`, `cancel_btn`, `thumbnail_placeholder` в `floater_simple_snapshot.xml` (`ad04bbfdf703f6d36e999abcabf31ffcafd64ed2`). `llfloatersimplesnapshot.h:38` наследует `LLFloaterSnapshotBase`, объявленный в `llfloatersnapshot.h:39`; это общая зависимость, не доказательство корректной работы редактора или записи ресурса.
- Snapshot: 15 выбранных точных пар в `floater_snapshot.xml` (`96e83691cae995d5246c262c4fe6140f7553066c`): new_snapshot_btn, refresh_lbl, succeeded_panel, failed_panel, ui_check, hud_check, layer_types, freeze_frame_check, auto_snapshot_check, no_post_check, retract_btn, extend_btn, 360_label, filters_combobox, thumbnail_placeholder. Это выборочная сверка, не исчерпывающий аудит всех lookup/callback/настроек. Полный scope регистрации, consumers, locale/platform, данные, разрешения, экспорт и фактический рендер не подтверждены.
- 54/54 ограниченных статических проверок: 18 per-file (6×3: unique old UNKNOWN row, explicit CMake entry, SHA shape), 3 регистрации, 3 class declarations, 3 header postBuild declarations, 23 C++/EN XUI control-name+line matches (4+4+15), 2 внутренние ссылки (360capture route и общий base), 1 aggregate unique-path count, 1 DRAFT. Native catalogue: 71/327 PARTIAL (21,71% против 65/327=19,88%, +1,83 п.п.), 56 KEEP, 7 ADAPT, 8 disposition UNKNOWN, 256 status UNKNOWN. В шести новых строках disposition UNKNOWN, не RETIRE и не утверждение окончательного пользовательского UI. C-003 ADAPT и C-009 KEEP/PARTIAL без продвижения; защищённые resource/creator/avatar/inventory paths сохраняются, UI 34% — прежняя опубликованная оценка. Контракты DRAFT; сборка, запуск, регрессии, runtime/contract tests и игровая съёмка отсутствуют. Следующий шаг — дальнейшие P0 dependency traces и отдельная acceptance. Процент только статическое покрытие каталога.

### CLIENT P0: контекстные и круговые XUI-меню объектов и attachments (29.12.2026)
На HEAD `2b2f4fccc8570d33e6ed0ed7f066dfde32151756` в [каталоге XUI](FORME_CLIENT_XUI_RESOURCE_CATALOG_3.0.csv) дополнены шесть ранее UNKNOWN ресурсов `menu_object.xml`, `menu_pie_object.xml`, `menu_attachment_self.xml`, `menu_attachment_other.xml`, `menu_pie_attachment_self.xml`, `menu_pie_attachment_other.xml` из `skins/default/xui/en`. Зафиксированы 235 деклараций `menu_item_call/check/pie_slice`, 235 click, 163 enable, 3 check, 33 visible и 43 вложенных context/pie menu (комментарии и separators исключены). В `llviewermenu.cpp` (`b36fcc3b0604df413253128b4857461d05f88216`) найдены шесть буквальных `createFromFile` маршрутов: L596–597, L602–605, L626–627, L633–636. Выборочно сопоставлены 13 имён обработчиков осмотра, взаимодействия и attachments, 42 соответствия уникальных в пределах каждого ресурса XML-функций литералам add/addMenu; другие имена не трассировались. Это не доказательство зарегистрированного runtime UI, активного меню, выдачи разрешений или успешного изменения аватара/объекта. 113/113 ограниченных статических проверок: 66 per-resource (6×11: old unique row, SHA shape, root, item count, nested menu count, четыре callback counts, путь ресурса, число выборочных соответствий), 42 выбранных совпадения литералов, 5 aggregate catalogue/DRAFT. Всего 7828 путей, 29 PARTIAL (1 ADAPT, 28 disposition UNKNOWN), 7799 UNKNOWN; +6 строк, 0,370% вместо 0,294%, +0,077 п.п. по неокруглённым значениям. Защищённые creator/avatar/inventory/resource/permissions foundations сохраняются, статус компонентов не повышается. Остальные callbacks, фактическое использование контекстных/круговых меню, locale/platform, настройки и данные требуют отдельных проверок. Следующий шаг — dependency tracing и согласование native UI, позднее отдельная runtime acceptance. DRAFT, сборка/контрактные тесты/запуск не выполнялись; UI34% — прежняя оценка. Процент только статическое покрытие каталога.

Согласованный снимок других репозиториев для отчётности: SERVER `9603449bf8b58cc82c58eb8b7d3bb7200a6a8ca8` (142/1883 исходников, 102/161 проектов, 4/98 конфигураций PARTIAL, 64 ограниченных статических проверки; без native запуска), OAR `c5607737a2246de4ed42fd33eb539f6bbd46c47b` (кадастровая основа и дорожные материалы, 23 проверки новизны; 0/3029 принятых ячеек). Это опубликованные факты, не утверждение о совместной готовности.

### CLIENT P0: три существующих вспомогательных окна UI и редактора (29.12.2026)
На HEAD `dead97812a9e5e2091baa7e1803c7f28b671ef4b` проверены шесть ранее UNKNOWN исходников/заголовков в [native catalogue](FORME_CLIENT_NATIVE_FLOATER_CATALOG_3.0.csv). `CMakeLists.txt` (`c6c14a9f09cbe92b272279fc1fbac407bda70445`) содержит шесть записей. `llviewerfloaterreg.cpp` (`5c3a03889172b19863b571c32c575e3790f12ede`) содержит регистрации `font_test` L413 и `new_feature_notification` L463; Go to Line использует непосредственный builder `llfloatergotoline.cpp:43`, не требуется делать вывод о registry. Только статические декларации, не выполненная компиляция.
- Font Test — в `floater_font_test.xml` (`a65df519923dcc9cfcb7a55560ea88c5379d2ec2`) 31 сырое вхождение text и 29 атрибутов font с комментариями (header_font не считался); без комментариев 29 text tag и 28 font attributes; `menu_viewer.xml:4790-4791` (`39b080ebf119660bc1052ada565bf119366af68a`) содержит `Floater.Show` с параметром `font_test`. Это статическая декларация диагностического окна, не доказательство корректной типографики/рендера или его фактической доступности. Disposition UNKNOWN.
- Go to Line — два точных имени C++/EN XUI в `floater_goto_line.xml` (`d00d658587995b34268fd21ee408017deba73a8e`): goto_line (C++ L63/XML L40), goto_btn (C++ L67/XML L17); `llfloatergotoline.cpp:85/88` содержит direct construction/openFloater, `llpreviewscript.cpp:852-853` (`58769e1da5eda44550f2d046d1c673ba032c8a0e`) связывает меню Go to line с callback `LLFloaterGotoLine::show`. KEEP — сохранить имеющуюся зависимость редактора без решения о финальном legacy UI; фактическое перемещение курсора, input, locale/platform и runtime не проверялись.
- New Feature Notification — три точных имени C++/EN XUI в `floater_new_feature_notification.xml` (`66c229e6981c606d5ec688f36176ed433cf31e61`): close_btn (C++ L44/XML L57), title_txt (C++ L48/XML L33), description_txt (C++ L49/XML L47). Использование переменных title/description подтверждено L54-55, но все callers, notification content, формат, настройки и actual display не проверены. Disposition UNKNOWN, не RETIRE.
- 39/39 ограниченных статических проверок: 18 per-file (6×3: unique old UNKNOWN row, explicit CMake entry, SHA shape), 3 route builders/registrations, 3 class declarations, 2 header postBuild declarations, 5 C++/EN XUI control-name pairs, 2 font XML counts, 2 menu/consumer routes, 2 internal links, 1 aggregate unique-path count, 1 DRAFT. Native catalogue: 77/327 PARTIAL (23,55% против 71/327=21,71%, +1,83 п.п. по неокруглённым значениям), 58 KEEP, 7 ADAPT, 12 disposition UNKNOWN, 250 status UNKNOWN. В шести строках две interim KEEP и четыре disposition UNKNOWN, не повышение component status. C-003 ADAPT и C-009 KEEP/PARTIAL без продвижения; protected creator/avatar/inventory/Marketplace paths сохраняются, UI 34% — ранее опубликованная оценка. Контракты DRAFT; runtime, native build, regression/contract tests и фактическое использование окна не подтверждены. Следующий шаг — дальнейшие P0 dependency traces и отдельная acceptance. Процент только статическое покрытие каталога.

### CLIENT P0: XUI-меню мест и закладок (29.12.2026)
На HEAD `dead97812a9e5e2091baa7e1803c7f28b671ef4b` в [каталоге XUI](FORME_CLIENT_XUI_RESOURCE_CATALOG_3.0.csv) дополнены шесть ранее UNKNOWN ресурсов `menu_place.xml`, `menu_landmark.xml`, `menu_place_add_button.xml`, `menu_places_gear_folder.xml`, `menu_places_gear_landmark.xml`, `menu_places_gear_sorting.xml` из `skins/default/xui/en`. Зафиксированы 36 деклараций `menu_item_call/check`, 36 click, 26 enable, 1 check, 5 visible; вложенные меню отсутствуют, комментарии и separators не учитывались. `llpanelplaces.cpp` (`c704826927c48a546822457aa221eec796db05ce`) содержит два литеральных `createFromFile` маршрута L341/351, два callback-литерала L337/339; `llpanellandmarks.cpp` (`aecc91a583a881355f79f3c0c20373fc31cd3242`) содержит четыре маршрута L523–526 и шесть callback-литералов L517–522. 17 соответствий имён XML-функций литералам `.add`, уникальных в пределах каждого ресурса (повторяющиеся между ресурсами имена учитывались отдельно). Это документация текущих деклараций, не доказательство зарегистрированного runtime UI, фактического действия, полномочий, сохранения данных, перехода в мир или контракта локации. 85/85 ограниченных статических проверок: 60 per-resource (6×10: old unique row, SHA shape, root, item count, четыре callback counts, no nested menu, literal route); 17 точных совпадений, 5 aggregate catalogue/DRAFT, 3 проверки гипотетического обновления (ровно 6 строк, порядок путей, итоговые статусы). Всего 7828 путей, 35 PARTIAL (1 ADAPT, 34 disposition UNKNOWN), 7793 UNKNOWN; +6 строк, 0,447% вместо 0,370%, +0,077 п.п. Защищённые creator/avatar/inventory/resource/permissions foundations сохраняются, статус компонентов не повышается. Дальше — dependency tracing, локализации, настройки/данные/permissions и отдельная runtime acceptance. DRAFT, сборка/контрактные тесты/запуск не выполнялись; UI34% — прежняя оценка. Процент только статическое покрытие каталога.

Согласованный снимок других репозиториев для отчётности: SERVER `83717fc0a3c0dd2c0447079ff6f24cf57de3971d` (148/1883 исходников, 102/161 проектов, 4/98 конфигураций PARTIAL, 66 ограниченных статических проверок; без native запуска), OAR `c5607737a2246de4ed42fd33eb539f6bbd46c47b` (кадастровая основа и дорожные материалы, 23 проверки новизны; 0/3029 принятых ячеек). Это опубликованные факты, не утверждение о совместной готовности.

### CLIENT P0: три существующих вспомогательных окна редакторов (29.12.2026)
На HEAD `8289aacf8bbab7bfaaef49db193677435cee91a3` проверены шесть ранее UNKNOWN исходников/заголовков в [native catalogue](FORME_CLIENT_NATIVE_FLOATER_CATALOG_3.0.csv). `CMakeLists.txt` (`c6c14a9f09cbe92b272279fc1fbac407bda70445`) содержит шесть записей. `llviewerfloaterreg.cpp` (`5c3a03889172b19863b571c32c575e3790f12ede`) содержит четыре регистрации `script_debug` L531, `script_debug_output` L532, `search_replace` L609 и `script_recover` L611. Это декларации, не выполненная компиляция или запуск.
- Script Recover — три точных пары C++/EN XUI в `floater_script_recover.xml` (`92a460d2d4b2697bb261b726af5df8b1082f64ad`): recover_btn (C++ L82/XML L54), cancel_btn (L83/L62), script_list (L90/L36). `llfloaterscriptrecover.cpp:193-194` содержит условный `showInstance` для `script_recover`. Реальное восстановление файлов, сохранение, permissions/persistence и работа с пользовательскими данными не проверялись.
- Search Replace — семь точных пар в `floater_search_replace.xml` (`33d7a3485d5f83880c6450d942982e8df2297f7c`): search_text (C++ L46/XML L90), replace_text (L50/L101), case_text (L52/L17), find_previous (L54/L26), search_btn (L56/L35), replace_btn (L60/L45), replace_all_btn (L63/L55). `llfloatersearchreplace.cpp:141/172/180` содержит get/open/find instance route. Это наличие редакторской зависимости, не доказательство корректности поиска/замены, input, settings, locale/platform или runtime.
- Script Debug/Output — две регистрации и классы в одной паре файлов; проверены литеральные пути host/output show (`llfloaterscriptdebug.cpp:130/136`), `floater_script_debug.xml` (`c27264e18ec4e20d534e8eea9e4a0712b6d424e1`) содержит декларацию multi_floater, одно точное имя `Chat History Editor` в `floater_script_debug_panel.xml` (`9f4413aa0b211694ca9e1f9eb7ded7e3ce8b22f9`, C++ L275/XML L20). Только статические декларации; реальные сообщения, права, приватность, отображение, выполнение скриптов и runtime не проверялись.
- 46/46 ограниченных статических проверок: 18 per-file (6×3: unique old UNKNOWN row, explicit CMake entry, SHA shape), 4 регистрации, 4 class declarations, 4 header postBuild declarations, 11 C++/EN XUI control-name+line matches (3+7+1), 3 внутренние route checks, 1 aggregate unique-path count, 1 DRAFT. Native catalogue: 83/327 PARTIAL (25,38% против 77/327=23,55%, +1,83 п.п.), 64 KEEP, 7 ADAPT, 12 disposition UNKNOWN, 244 status UNKNOWN. В шести строках interim KEEP — сохранить имеющиеся creator/editor dependencies, не окончательное решение о пользовательском legacy UI. C-009 KEEP/PARTIAL без продвижения, protected creator/avatar/inventory/Marketplace paths сохраняются, UI 34% — ранее опубликованная оценка. Контракты DRAFT; runtime, native build, regression/contract tests, actual consumers, permissions, данные и восстановление/выполнение скриптов не проверены. Следующий шаг — дальнейшие P0 dependency traces и отдельная acceptance. Процент только статическое покрытие каталога.

### CLIENT P0: XUI-меню панелей инструментов и редактирования (29.12.2026)
На HEAD `8289aacf8bbab7bfaaef49db193677435cee91a3` в [каталоге XUI](FORME_CLIENT_XUI_RESOURCE_CATALOG_3.0.csv) дополнены шесть ранее UNKNOWN ресурсов `menu_toolbars.xml`, `menu_toolbars_horizontal.xml`, `menu_toolbars_vertical.xml`, `menu_text_editor.xml`, `menu_edit.xml`, `menu_lsl_font_size.xml` из `skins/default/xui/en`. Зафиксированы 51 декларация `menu_item_call/check`, 51 click, 15 enable, 25 check (из них три `LockToolbars` control, не function), 5 visible; вложенные меню отсутствуют, комментарии и separators не учитывались при подсчёте XML. `lltoolbar.cpp` (`122b10598bb658e23a1f850d2def116549fdf1bc`) L194/200 выбирает горизонтальный/else вариант имени, L210 передаёт переменную в `createFromFile`; прямой старый маршрут L209 закомментирован. Три/семь/пять имён Toolbar callback соответственно совпадают с литералами `.add` L183/184/187/195/196/202/203; другие два имени (Floater.Show/ToggleControl) здесь не трассировались по области регистрации. `lltexteditor.cpp` (`d1261f1e460e65e26f682df7f67ab27746bf9927`) L2474 и `llviewermenu.cpp` (`b36fcc3b0604df413253128b4857461d05f88216`) L587 содержат соответственно литеральные маршруты редактора текста и Edit menu; в последнем источнике найдены 16/16 совпадений уникальных в пределах каждого ресурса XML-функций с литералами `addMenu`/`.add` (L11564–11594), без доказательства области выполнения. В `llpreviewscript.cpp` (`58769e1da5eda44550f2d046d1c673ba032c8a0e`) L634–635 и L637–639 декларации FontSize.Set/Check и маршрут меню font size закомментированы. Это два подтверждённых комментария, не полная проверка неиспользуемости. 115/115 ограниченных статических проверок: 60 per-resource (6×10: old unique row, SHA shape, root, item count, четыре callback counts, no nested menu, exact literal route/comment status), 49 совпадений уникальных в пределах ресурса имён XML с регистраторами (47 незакомментированных деклараций и 2 комментария), 1 проверка переменной toolbar load, 5 aggregate catalogue/DRAFT. Всего 7828 путей, 41 PARTIAL (1 ADAPT, 40 disposition UNKNOWN), 7787 UNKNOWN; +6 строк, 0,524% вместо 0,447%, +0,077 п.п. Защищённые creator/avatar/inventory/resource/permissions foundations сохраняются, статус компонентов не повышается. Не доказаны реальное открытие, фокус/редактирование, locale/platform, область регистрации, настройки/данные, разрешения, либо необходимость удаления. Следующий шаг — dependency tracing и согласование минимального native UI, позднее отдельная acceptance. DRAFT, сборка/контрактные тесты/запуск не выполнялись; UI34% — прежняя оценка. Процент только статическое покрытие каталога.

Согласованный снимок других репозиториев для отчётности: SERVER `f56a460c2762a9398df93194af8b8e8a97ff1f0e` (154/1883 исходников, 102/161 проектов, 4/98 конфигураций PARTIAL, 62 ограниченные статические проверки; без native запуска), OAR `93eac45caf3b5c15dbf02488eabc10cd1a0799c4` (землепользование и общественные объекты, 33 проверки новизны; 0/3029 принятых ячеек). Это опубликованные факты, не утверждение о совместной готовности.
