# FORME.CLIENT — фактический инвентарь проекта 3.0
**Ветка аудита:** `fix/forme-ui-visual-acceptance`  
**Дата снимка:** 29.12.2026  
**Источник:** Git tree текущей ветки + `doc/FORME_CLIENT_FULL_TECHNICAL_AUDIT_RU.md` и `doc/FORME_3D_ARCHITECTURE_AUDIT_RU.md`.  
**Ограничение:** дерево показывает наличие файлов, а не активность функций. 27 624 записи — не 27 624 активных компонента; 7 828 XML — не 7 828 открываемых окон. Это inventory baseline, не построчный аудит каждого файла и не runtime acceptance.

## 1. Структура репозитория
- `indra/newview` — основной viewer/game client source (25 697 tree entries под каталогом).
- `indra/llui` — UI framework и native FORME UI foundations.
- `indra/llrender`, `indra/llimage`, `indra/llprimitive`, `indra/llmath`, `indra/llcharacter`, `indra/llappearance`, `indra/llaudio`, `indra/llinventory`, `indra/llmessage`, `indra/llfilesystem`, `indra/llcorehttp` — базовые runtime subsystems.
- `protocol/` — versioned protocol schemas/fixtures.
- `tests/` — client and FORME tests (132 tree entries at snapshot).
- `scripts/` — build, validation, asset, packaging, testing and performance tools.
- `doc/` — architecture, audits, UI concepts, execution plans and acceptance evidence.
- UI resources: XUI/XML remains widely present across skins/localizations; 7 828 XML paths matched skin/XUI scope at snapshot. Must map actual registrations before retiring.

## 2. Подтверждённые функциональные системы
### Product systems to preserve
- Login/auth/session and client startup lifecycle.
- Avatar appearance, skeleton, animation, attachments, wearables, hair and fitting-room foundations.
- Inventory, wardrobe, saved looks, inventory folder navigation and asset transfer/cache.
- Friends, groups, chat, profiles, notifications, gestures and social interactions.
- Camera, input, audio and core network/protocol support.
- Creator/world/object/avatar editing foundations and resource upload/loading.
- Permissions/ownership integrations required by world objects and creator tools.
- FORME Shop and complete Marketplace infrastructure, listings, publishing, policies, client bridges and tests.
- Existing renderer, OpenGL/GLSL, PBR, terrain, sky, water and material foundations pending renderer benchmark.
- Environment/climate/wind/wetness/furniture support foundations pending end-to-end verification.

### World-runtime foundations (not yet a complete runtime)
- `formeworldcoordinates.h`: global double coordinates/local float conversion helpers; renderer lifecycle rebasing not confirmed.
- `formeworldreplica.h`: replication still includes region/epoch/cursor expectations; replace contract only after compatibility design.
- `formeworldpackageindex.h`: typed source-bootstrap metadata; audit states runtimeReady/integrityVerified false.
- `formeworldpackagedirectory.*`: POSIX-only path implementation at audit time; Windows implementation required.
- Package integrity helpers: supplied-file SHA-256 checks do not equal signed publisher trust, atomic install or runtime readiness.
- Local predictive world streaming, collision prefetch, complete package activation/rollback and long seamless driving remain unverified/not implemented per audit.

## 3. UI / settings inventory that agents must build
Every screen, floater, panel, menu, context action, toolbar, setting, XML/XUI definition, native window, localization key and registration must be catalogued with:
- path + symbol + user-visible label;
- registration/opening route and feature owner;
- settings/config keys read and written;
- callbacks, network endpoints, data tables and asset dependencies;
- usage evidence (static refs + runtime navigation);
- KEEP / ADAPT / RETIRE / DEFER;
- replacement, migration, tests and deletion commit.

Do not infer that an XML file is active from its presence. Do not infer that an XML file is dead because its screen is being replaced.

## 4. Explicit pedestrian/NPC distinction
No pedestrian/NPC human entities, crowds or autonomous human agents are in product scope. However pedestrian-area infrastructure is not an NPC system: paths, promenades, sidewalks, pavement projection, walkable surfaces, pedestrian crossings and collision/navigation geometry are part of the real city and must be retained. Current tree includes `formeworldpedestrianpavement.h` and `formeworldpedestrianprojection.h`; inspect their consumers before any disposition. They are not grounds to add NPCs.

## 5. Initial disposition
- KEEP: all protected product systems listed above.
- ADAPT: legacy Viewer UI to approved native C++ FORME UI; legacy region context to world context; graphics preferences to supported quality profiles; package/streaming/rendering paths to World Runtime.
- RETIRE only after proof: duplicate legacy home/dashboard/destination/region travel UI; old land sale/auction/holdings UI already approved for removal; obsolete manual environment/time/weather controls; obsolete external integrations; duplicate/unused developer/debug panels; orphan XML/localizations/assets/registrations/tests.
- DEFER: only explicitly deferred product systems from Feature Matrix. NPCs are OUT OF SCOPE, not deferred.

## 6. Current known risks
1. Legacy UI/XML still coexists with native C++ foundations; migration is incomplete.
2. Viewer-derived renderer exists, but AAA world-scale capabilities are not proven by code presence.
3. Region-oriented replication and request context remain.
4. World package bootstrap is not runtime-ready; signed install/activation/rollback and Windows path implementation need completion.
5. Presence of old panels/settings does not establish that they are safe to delete; trace consumers first.
6. Marketplace, avatar editor, inventory, creator tools and resource loading are protected.


## Path-level catalogues 3.0
- [All 7,828 skin/XUI XML paths](FORME_CLIENT_XUI_RESOURCE_CATALOG_3.0.csv) — every row currently UNKNOWN until active screen/registration/consumer is traced; not a delete list.
- [Native floater source paths](FORME_CLIENT_NATIVE_FLOATER_CATALOG_3.0.csv) (323 paths).
- [Native menu source paths](FORME_CLIENT_NATIVE_MENU_CATALOG_3.0.csv) (30 paths).
- [Native UI framework paths](FORME_CLIENT_NATIVE_UI_CATALOG_3.0.csv) (236 paths).
- [Settings key catalog](FORME_CLIENT_SETTINGS_KEY_CATALOG_3.0.csv) (2,642 source entries across global, per-account, overlays, crash and text settings). Each entry is UNKNOWN pending reader/writer trace.

Counts are from the Git tree snapshot and represent paths/keys, not active features. The settings catalogue contains 2,303 global keys and 120 per-account keys; overlays overlap. The preliminary 2,304 global count was corrected by the nine-file declaration parse recorded in the minimal-settings policy.


## Quick preferences and graphics presets
- [9 legacy quick preference entries](FORME_CLIENT_QUICK_PREFERENCES_CATALOG_3.0.csv), including 2 developer diagnostic controls.
- [108 graphics preset member keys](FORME_CLIENT_GRAPHICS_PRESET_CATALOG_3.0.csv). These are internal renderer/profile inputs, not a public settings menu.
- [2,641 settings declarations](FORME_CLIENT_SETTINGS_KEY_CATALOG_3.0.csv) now include XML declaration metadata and trace columns.
All 117 quick/preset entries remain pending source/UI/runtime dependency trace. No runtime keys removed.


## Preferences implementation linkage
- [Complete English preferences UI bindings](FORME_CLIENT_PREFERENCES_ALL_BINDINGS_3.0.csv): 669 bindings across all 21 English preference XUI screens, 623 distinct setting keys.
- [Per-screen preferences inventory](FORME_CLIENT_PREFERENCES_PANEL_INVENTORY_3.0.csv): 21 screens, file size, binding counts, labels and callback names.
- Settings catalogue now includes reference matches in six C++ implementation files: quickprefs, main preferences, advanced graphics, advanced view, performance and presets manager.
- These are bounded source scans. Missing match is not proof of dead code. Full-repository reference tracing and translated skin inventory remain outstanding.


## Full English preference panel audit
- 21 English preference XUI files catalogued in [panel inventory](FORME_CLIENT_PREFERENCES_PANEL_INVENTORY_3.0.csv).
- 669 control bindings / 623 distinct keys in [complete bindings catalogue](FORME_CLIENT_PREFERENCES_ALL_BINDINGS_3.0.csv).
- Proposed panel-level dispositions in [preference panel disposition register](FORME_CLIENT_PREFERENCES_PANEL_DISPOSITION_3.0.csv).
- Translation variants, runtime registration, and complete C++ reader/writer trace remain open. No runtime files deleted.


## Translation and runtime registration evidence
- [Coverage matrix](FORME_CLIENT_PREFERENCES_TRANSLATION_COVERAGE_3.0.csv): 21 English screens; 232 translated copies across 12 locales; 20 locale/screen combinations missing (concentrated in Danish, Spanish and Turkish).
- [Widget parity sample](FORME_CLIENT_PREFERENCES_TRANSLATION_WIDGET_PARITY_SAMPLE_3.0.csv): selected Russian, German and Chinese screens; localized widget IDs are not necessarily one-to-one with English controls.
- [Runtime registration matrix](FORME_CLIENT_PREFERENCES_RUNTIME_REGISTRATION_3.0.csv): actual floater keys, classes, XUI and registration status.
- Important unresolved path: `prefs_graphics_advanced` registration is commented out while several C++ call sites remain.

## About floater dependency evidence (P0)
- Base Git HEAD `2701eb68dfb4d6df3e595a9ec3383e2789c01215`: two rows in [native floater catalogue](FORME_CLIENT_NATIVE_FLOATER_CATALOG_3.0.csv) advance from UNKNOWN to PARTIAL / proposed ADAPT. CMakeLists.txt:308,1159 lists both files; llviewerfloaterreg.cpp:357-365 invokes registration except in noninteractive mode; llfloaterabout.cpp:435-438 registers `sl_about` with `floater_about.xml`.
- llfloaterabout.cpp:125-138,310-316 binds the user-triggered `copy_btn` to the support editor copy callback; English XUI contains support_editor and copy_btn (46,53); Russian localized XUI contains copy_btn (8). Existing support diagnostics, attribution and update/API dependencies are preserved without invocation or modification.
- Opening-route evidence remains UNKNOWN: no literal `sl_about` in the inspected English menu_viewer.xml/menu_login.xml and llviewermenu.cpp; indirect routes, other translations, full consumers, external behavior and actual platform usage are unverified. No dead-code inference or deletion authorized.
- 26/26 bounded source assertions passed; no compilation, clipboard operation, live network calls, runtime or visual acceptance. No runtime edits; readiness unchanged.

## Camera floater dependency evidence (P0)
- Base Git HEAD `ef90d13a72340f83708826fdd38a32909b69c2e9`: two rows in [native floater catalogue](FORME_CLIENT_NATIVE_FLOATER_CATALOG_3.0.csv) advance from UNKNOWN to PARTIAL / KEEP (protected C-018). CMakeLists.txt:322,1176 lists both files; interactive-only registration in llviewerfloaterreg.cpp:357-362,386,388,608 maps camera/fs_camera_small/phototools_camera to LLFloaterCamera. The three matching English XUI files declare CameraPresets.ChangeView; llfloatercamera.cpp:587-589 binds the action and related preset callbacks.
- English menu_viewer.xml:474-481 declares Camera Controls; llviewermenu.cpp:11847-11848 registers its listeners and :11674-11690 chooses camera/fs_camera_small using FSUseSmallCameraFloater. Cameratools menu:1319-1326 declares Floater.Toggle phototools_camera (generic dispatcher not fully traced). This is a static path, not demonstrated navigation.
- llfloatercamera.cpp:601-611 forwards walk/run/fly to moveview mode buttons and binds Reset; matching English/Russian camera widget names verified. llviewerfloaterreg.cpp:462 registers moveview; English floater_moveview.xml:101-103 has matching mode buttons; llmoveview.cpp:132-139 binds their handlers. Camera mouselook and movement-unlock-on-close source branches also identified. Preserve camera/input and avatar editing coupling.
- 41/41 bounded source assertions passed; full consumers, other routes/locales, native platform behavior and visual acceptance remain UNKNOWN. No runtime edits/deletion, no setting changes, no compilation or runtime acceptance. Next P0: continue independent protected dependency traces; no feature implementation.

## Folder-scoped inventory floater dependency evidence (P0)
- Base Git HEAD `20680f038b792c66822bb9a9d699d6958b91ce12`: two rows in [native floater catalogue](FORME_CLIENT_NATIVE_FLOATER_CATALOG_3.0.csv) advance from UNKNOWN to PARTIAL / KEEP (protected C-006). CMakeLists.txt:134,976 lists cpp/header; llviewerfloaterreg.cpp:586 registers fs_partial_inventory / floater_fs_partial_inventory.xml under FSFloaterPartialInventory, after the noninteractive early return at 357-362.
- English menu_inventory.xml:653-659 declares Show in new Window with Inventory.DoToSelected / show_in_new_window; llinventorypanel.cpp:194,232,2538-2545 maps menu, registrar and LLInventoryAction dispatch; llpanelmaininventory.cpp:179,648-651 registers and forwards the same action. llinventoryfunctions.cpp:3491,4054-4061 dispatches selected bridge actions; llinventorybridge.cpp:3887,4203-4205 maps folder action to the floater with start_folder_id and start_folder_name.
- fsfloaterpartialinventory.cpp:35-38,42-57,62-66 consumes the folder key, constructs an LLInventoryPanel in the wrapper, binds the search filter and formats the title. English XUI:7,15,22,26 confirms floater/title/filter/wrapper; Russian overlay:3-4 preserves the title placeholder and filter name. llinventorypanel.cpp:2213,2264-2277 includes visible partial inventories in active-panel z-order selection via getInventoryPanel (header:44). Shared dispatcher also contains Marketplace update call at llinventoryfunctions.cpp:4073-4074; do not remove or alter this protected coupling.
- 35/35 bounded source assertions passed. Actual navigation, full consumers/locales, native platform behavior, data and Marketplace regression remain UNKNOWN. No data, settings or runtime edits/deletion, no callback invocation, build or game acceptance. Next P0: continue independent protected dependency traces; legacy product-feature backlog not resumed.

## Inventory helper floater dependency evidence (P0)
- Base Git HEAD `0872d097d90a88e20556f00cde4fc60650dc6a28`: eight existing [native floater catalogue](FORME_CLIENT_NATIVE_FLOATER_CATALOG_3.0.csv) rows advance to PARTIAL (C-006 with protected creator/resource/Marketplace dependencies). Four source/header pairs appear in CMakeLists.txt and interactive LLViewerFloaterReg mappings: inventory_settings (354/1208; reg:438), inventory_thumbnails_helper (355/1209; reg:435), change_item_thumbnail (324/1174; reg:391), properties (390/1320; reg:510).
- Inventory settings: EN gear menu:31-39 declares Floater.Visible/Toggle; llpanelmaininventory.cpp:2276-2277 loads gear menu, :2749 hides settings. llfloaterinventorysettings.cpp:37-38,48-59 maps existing color controls (EN XUI:230-247). Source :46 looks up ok_btn, not declared by name in inspected EN floater XML; inherited/alternate widget and native runtime unverified, not a proven failure. Proposed ADAPT, subject to approved minimal-player-settings policy, no keys removed or modified.
- Batch thumbnail helper: EN menu_viewer.xml:4606-4612 declares Floater.Show with inventory_thumbnails_helper; llfloaterinventorythumbnailshelper.cpp:55-81 maps list/log and five callbacks to seven EN XUI widget names. Actual menu visibility and generic Floater.Show dispatcher path remain unverified. Item thumbnail: EN context menu:589-595 declares thumbnail action; llinventorybridge.cpp:1989-1993,3901-3905 and llinventoryfunctions.cpp:4029-4043 open change_item_thumbnail; llfloaterchangeitemthumbnail.cpp:130-156 maps six EN XUI buttons (:104-164), header:42 also carries inventory observer interfaces. Proposed KEEP for both pending full resource/consumer trace.
- Item properties: EN context menu:573-579 declares properties action; llinventorybridge.cpp:1969-1972,466-480 forwards item profile; llinventoryfunctions.cpp:1013-1015,1032-1034 uses legacy properties route only when FSUseLegacyObjectProperties is selected. llfloaterproperties.cpp:156-183 maps thirteen metadata, creator/owner, permissions and sale widgets in EN XUI. Proposed KEEP pending complete protected inventory/creator/Marketplace dependencies and native acceptance; no permission or data change.
- 100/100 bounded static source assertions passed. Opening declarations and conditional paths are not live UI tests. Full consumers, remaining routes/locales, native platform, external behavior, inventory/data/permissions and Marketplace regression UNKNOWN. No callback invoked, clipboard/upload/write/clear/transaction operations, settings changes, build or game acceptance. Next P0: continue independent protected dependency traces; old product-feature backlog not resumed.


## P0 registration trace — advanced graphics floater (2026-12-29)
- Component: legacy `prefs_graphics_advanced` / `LLFloaterPreferenceGraphicsAdvanced`.
- Evidence: `llviewerfloaterreg.cpp:494` has the only `LLFloaterReg::add` registration commented out. The source and header files remain in the tree, but their CMakeLists.txt entries at 386 and 1316 are commented out; `floater_preferences_graphics_advanced.xml` remains present. Callers remain in `llfloaterpreference.cpp` (hide/find/show paths including 1103, 1512, 1592, 1700, 2356, 3030, 3582, 4073, 4115) and `llfloaterperformance.cpp:546`.
- Registry behavior was traced in `indra/llui/llfloaterreg.cpp`: `add()` populates `sBuildMap/sGroupMap` (57-69); `findInstance()` depends on `sGroupMap` (158-178); `getInstance()` builds only when an `sBuildMap` entry exists (182-210); `showInstance()` returns the result of `getInstance()` (309-326). Therefore current callers cannot create/find this floater; show/find returns null and hide is a no-op. This is a confirmed stale registration/caller mismatch, not merely a potential risk.
- Product disposition: `ADAPT`. Do not restore this legacy advanced-toggle surface as the permanent player settings design. Replace the supported player path with the approved small graphics quality profile in the native settings surface; keep renderer controls and internal runtime settings. No XML, setting key, C++ implementation or user data was deleted or changed in this audit.
- Scope limitation: this is one confirmed floater trace only. It does not complete the 2,641-setting reader/writer trace, all 21 preference panels, translated XUI variants or the full native floater registration inventory. Component C-004 remains `UNKNOWN` overall; no cleanup gate is passed by this bounded trace.


## P0 — source inventory reconciliation (2026-12-29)
- Active branch snapshot: `fix/forme-ui-visual-acceptance`; Source/runtime snapshot HEAD: `7883bc8cd4b6214652c4e214a0f850188d5eee4e`; subsequent commits in this evidence cycle update only catalogues and documentation. (subsequent commits are listed in Git history).
- Catalogue row counts verified from the checked-in machine-readable inventories: 7,828 XUI/XML resource paths (7,827 UNKNOWN, 1 PARTIAL); 327 native floater source/header paths (280 UNKNOWN, 47 PARTIAL: 40 KEEP, 7 ADAPT); 30 native menu source/header paths (all UNKNOWN); 236 native UI source/header paths (230 UNKNOWN, 6 PARTIAL/ADAPT); 2,641 settings declarations across nine settings XML files.
- Preferences baseline: 21 English preference panels and 669 control bindings (623 distinct setting keys). This proves declarations and bindings only; it does not prove runtime reachability or complete C++ reader/writer ownership.
- Settings count reconciliation: the global `settings.xml` catalogue contains 2,303 setting keys, not 2,304. The 2,304 figure was a preliminary overcount and is superseded by the corrected declaration catalogue and current project status. The complete nine-file catalogue remains 2,641 rows; overlay files are not additive unique keys.
- One registration trace is now confirmed: `prefs_graphics_advanced` has a commented-out registration, commented-out CMake source/header entries, a retained English XUI resource and live show/find/hide callers. The registry implementation confirms that unregistered names cannot be instantiated; details are recorded in the runtime-registration CSV and the trace above.
- P0 exit is NOT met: most path catalogues remain UNKNOWN; translated XUI coverage, complete floater/menu routes, settings reader/writer references, and native UI runtime registration are incomplete. No broad deletion is authorized. Next work remains evidence-led P0 tracing, then approved P1 vertical slices only.


## P0 — native login/runtime integration trace (2026-12-29)
- indra/llui/CMakeLists.txt includes formeui_core.cpp, formeui_login.cpp and their public headers in the llui target. This confirms compilation into the library, not that the UI is active in the product.
- indra/newview/llstartup.cpp:3187 still calls FSPanelLogin::show(...) in login_show(). The old LLPanelLogin call is commented. The inspected llstartup.cpp and llviewerwindow.cpp startup/initialization paths contain no FORMEUI::LoginScreen invocation or native login attachment. llviewerwindow.cpp still creates the legacy main_view.xml and login_panel_holder.
- Disposition: ADAPT. formeui_* is a compiled native UI foundation, but C-001 is not an integrated login screen and C-002 is not a production-wide replacement UI. Preserve the existing authentication/session flow; do not replace the live login path until credential persistence, keyboard/text input, focus, rendering, resize, accessibility, error handling and server-auth callback wiring have production acceptance.
- Scope limitation: this is a targeted trace of the login startup path, not an exhaustive repository-wide call-site scan. Other possible FORMEUI consumers must still be inventoried before claiming there are none. No runtime login code, credentials or user data were changed.


## P0 — protected avatar controls dependency trace (2026-12-29)
- Source snapshot: ba25da3b648f0f1b5d37d4ec76ef3d8993289129; branch fix/forme-ui-visual-acceptance. No build was run.
- Avatar compass/alignment: fsfloateravataralign.cpp/.h are included in CMakeLists.txt:120/975; llviewerfloaterreg.cpp:619-620 actively registers full and mini variants; menu_viewer.xml:455 and llviewermenu.cpp:12239-12253 wire open/visibility/face-nearest. EN full and mini XUI callbacks map rotation increments, cardinal snap and nearest-avatar facing. Rotation path resets agent axes, sends an agent update, and synchronizes local/remote avatar body transforms. EN/DE/FR/JA resources were checked; tree inventory shows seven locales for each layout (de/en/fr/ja/pl/pt/zh). Russian compass XML is absent in the tree and English fallback is currently relied upon; translation gap remains a localization task, not a reason to remove the feature.
- Avatar display exceptions: fsfloateravatarrendersettings.cpp/.h are included in CMakeLists.txt:121/962; llviewerfloaterreg.cpp:575 actively registers fs_avatar_render_settings; menu_viewer.xml:1381-1385 exposes the window. llstartup.cpp:2083 initializes FSAvatarRenderPersistence. The persistence manager loads/saves avatar UUID → visual render mode in per-account avatar_render_settings.xml. LLVOAvatar reads the saved setting during initialization (llvoavatar.cpp:817), applies Always/Never behavior in rendering paths (4460, 4464, 9623, 9669, 9725, 13100, 13104) and writes changes through setVisualMuteSettings (12929-12937). EN/RU window resources and add/context menus were inspected; window uses the avatar picker and supports Always full detail, Never full detail and removal from exceptions. This is real-player avatar rendering policy, not NPC functionality.
- Disposition: PARTIAL / KEEP for all four source/header rows. Protect compass orientation and per-account avatar display exceptions; these are valid avatar/social/runtime controls and are not legacy parcel/region administration. Native UI migration can replace their presentation only after equivalent behavior and per-account state migration are specified.
- Limits: static source and XUI trace only. Full consumers, all translated callback parity, platform behavior, actual persistence across restart, multi-client behavior and native visual acceptance remain unverified. No runtime source, user data or settings were modified.


## P0 — contacts/friends/groups dependency trace (2026-12-29)
- Evidence commit: 56e04f722ef4932e1da3d9de1aa006e0bc17cf21 on fix/forme-ui-visual-acceptance. No build was run.
- fsfloatercontacts.cpp/.h are compiled through CMakeLists.txt:124/966, actively registered as imcontacts at llviewerfloaterreg.cpp:598, and included by the startup path which eagerly instantiates the floater at llstartup.cpp:2077-2087 to register its LLAvatarTracker observer. menu_viewer.xml:824-840 exposes Friends, Contacts and Contact Sets routes. English and Russian XUI define Friends, Groups and Contact Sets tabs.
- Source callback trace confirms friend selection, IM/conference, profile, teleport offer, map, pay, add/remove, drag/drop, filters and display/sort preferences. Group actions include chat, info, activate, favorite, leave, create, search, titles and invite. Contact-set change callbacks and avatar-name-cache callbacks are connected. Relationship permission updates include online/map-location and modify-object grants; modify-object grants/revokes require explicit confirmation before sending GrantUserRights.
- Disposition: PARTIAL / KEEP for fsfloatercontacts.cpp/.h. This is core social graph functionality, not obsolete viewer administration. Preserve contacts/friends/groups/contact-set behavior and rights semantics through native UI migration.
- Limits: source/XUI only; full server-side permission contract, all entrypoints/locales, platform behavior, two-client runtime, persistence and data migration remain unverified. No social/user data or runtime code changed.


## P0 — player safety, blocking and abuse-report dependency trace (2026-12-29)
- Evidence commit: 57c78436b3e364dbb5cbc1abd8fbaa1aeb5f2b40 on fix/forme-ui-visual-acceptance. Source/runtime snapshot: 7883bc8cd4b6214652c4e214a0f850188d5eee4e. No build was run.
- Blocklist UI: fsfloaterblocklist.cpp/.h are compiled (CMakeLists.txt:123/964) and registered as fs_blocklist (llviewerfloaterreg.cpp:577). The standalone floater hosts FSPanelBlockList; People > Blocked route chooses standalone or People panel based on FSUseStandaloneBlocklistFloater (llviewermenu.cpp:5260-5280). EN/RU standalone XUI and EN blocklist panel, add/view/gear/context menus inspected.
- Blocklist actions: enumerate server mute-list entries; filter and sort; add resident via avatar picker; add object by name; unblock; open resident profile; granular block/unblock of text, particles and object sounds. LLMuteList protects self and Linden text-mute cases, enforces MuteListLimit, rejects empty/invalid/duplicate by-name entries, supports partial mute flags, notifies observers and sends reliable UpdateMuteListEntry/RemoveMuteListEntry messages. External mutes are local only. Per-account cache is agent-scoped; request state distinguishes server-authoritative, server-cache, fallback and failed states. Cache writes are avoided from degraded fallback. These semantics must be preserved.
- Abuse reports: llfloaterreporter.cpp/.h are registered as reporter (llviewerfloaterreg.cpp:527); menu complaint route (llviewermenu.cpp:8416-8420), avatar and object report routes (:4490, :12221/:12270) were traced. EN/RU report XUI inspected. Report gathers reporter, abuser, region/location, category, summary/details, object identity, position and screenshot. Required fields are validated; category list can be requested via AbuseCategories capability; submission uses SendUserReport / SendUserReportWithScreenshot capabilities or legacy UserReport message and screenshot-upload path. Copyright/IP warning gate is part of submit flow. Preserve moderation/reporting contract and evidence pipeline.
- Disposition: PARTIAL / KEEP for fsfloaterblocklist.cpp/.h and llfloaterreporter.cpp/.h; new component C-019 tracks the wider safety/moderation contract. No code or user data removed.
- Limits: source/XUI trace only. Server protocol support, report-category ID ownership, capability availability, screenshot upload result handling, moderation backend, every menu/pie entrypoint, all locales, platform and multi-client acceptance remain open. No build was run.


## P0 — профили, сообщения, уведомления и история диалогов (2026-12-29)
- Evidence commit: c31f0a2a50000d2dc1e61b4933ccb01a22d9fb78; source snapshot 7883bc8cd4b6214652c4e214a0f850188d5eee4e. Twelve native floater source/header catalog rows advanced from UNKNOWN to PARTIAL / KEEP after CMake and consumer inspection.
- Profile: `profile` and `profile_details` are registered to LLFloaterProfile; avatar actions and profile SLURL route into profile. Existing FORME-styled EN/RU profile XUI includes About, Feed, Places, 1st Life, Notes, Message and Details. LLPanelProfileSecondLife handles AgentProfile capability requests, profile image/name, description edits, groups/contact sets, friend actions, block/unblock, IM/pay/teleport, permissions and unsaved-change protection. Profile texture loader/control is a supporting asset component, not a standalone feature.
- Messaging: active shell is FSFloaterIM/FSFloaterIMContainer (`fs_impanel` / `fs_im_container`); legacy `impanel` and `im_container` registrations are commented out. FSFloaterIM routes message send, typing, chat search/history, emoji, profile/friend, teleport/share and group actions. Shared session-tab/model code remains compiled. EN/RU IM resources exist.
- Notifications: notification well is selected conditionally by FSInternalLegacyNotificationWell; active tabbed well groups system, transaction, group-invite and group-notice notifications. It consumes notification screen channels, supports unread/read state, unread-only filtering, mark-read, delete/collapse, counters and item responder callbacks. Persistent notification storage reads/writes LLSD XML, migrates legacy filename on successful read and recreates registered responders; malformed files are removed by existing code. Do not remove or alter this persistence behavior without a migration plan.
- Conversation history: `conversation` is actively registered. UI supports name filtering, name/date sorting, friends-first, blocked-history visibility and nearby-chat history preview. EN/RU XUI exists.
- Disposition: PARTIAL / KEEP for 12 catalog rows (conversationlog 2, IM session/session-tab 4, notification tabbed 2, profile 2, profile texture support 2). Component C-020 added. No runtime source, user data or settings changed/deleted.
- Limits: source/CMake/registration/XUI trace only. Full server profile and friend-rights contract, offline/profile consistency, IM delivery/reconnect/order, notification persistence privacy/retention, conversation-history source/deletion policy, all entrypoints/locales and two-client runtime remain open. No build or native UI acceptance.


## P0 — active IM, nearby chat and group management trace (2026-12-29)
- Evidence commit: d71f073a37d243c9a70c773268665eebcdaf5480; source snapshot: 7883bc8cd4b6214652c4e214a0f850188d5eee4e. Five additional native floater source/header rows advanced UNKNOWN → PARTIAL: four KEEP and one ADAPT.
- Active IM: FSFloaterIM and FSFloaterIMContainer are compiled and registered as `fs_impanel` / `fs_im_container`; legacy `impanel` / `im_container` registrations are commented out. Session model handles P2P/group/conference/invite; send/receive, unread counters, typing state, participant add/invite, group actions, snooze, search/history and emoji. Container observes session lifecycle, restores open IMs, owns tabs, reorder/tear-off/host state, unread flashing and FORME conversation filters/routes.
- Nearby chat: active `fs_nearby_chat` registration; legacy `nearby_chat` route commented. Input, send/type selector, autocomplete, mentions, emoji/recent emoji, history/search, focus/typing and RLV restrictions are wired in `FSFloaterNearbyChat`. Preserve restrictions and message path.
- Groups: active `fs_group` registration and stable UUID-keyed open/close/find lifecycle. `FSFloaterGroup` hosts group panel. Group titles floater observes LLGroupMgr, lists roles/titles, supports activation/default/filter/refresh/info; also includes region-specific title assignment via FSGroupTitleRegionMgr. Classification PARTIAL / ADAPT: preserve group role/title identity and activation, migrate region mapping to world/building/interior context before region-first removal.
- EN/RU XUI resources checked for the active IM, nearby chat and group floater surfaces. No source/runtime, user data or settings changed/deleted.
- Limits: source/CMake/registration/XUI only; server group contract, open-IM restoration after real restart/reconnect, offline delivery/order, multi-client behavior, notification persistence privacy/retention, every locale and native UI acceptance remain open. No build/CI/game run.


## P0 — FORME inventory and fitting-room dependency trace (2026-12-29)
- Evidence commit: 886b69638303949b453ec9d14c4dab4623d6afd4; source snapshot: 7883bc8cd4b6214652c4e214a0f850188d5eee4e. Four FORME floater source/header rows added to native floater catalog and classified PARTIAL / KEEP.
- `forme_inventory` is compiled and actively registered to FSForMeInventoryBrowser. EN/RU XUI layouts verified. C++ callbacks cover inventory observer, search, categories, sort, paging, favorites, folder navigation, item selection/application, animation preview and live avatar preview. Item and folder operations are guarded against stale selection and invalid folder ancestry.
- `forme_fitting_room` is compiled and actively registered to FSForMeFittingRoom. EN/RU XUI layouts verified. C++ callbacks cover worn-item list/removal, outfit save/wear/compare, lookbook metadata/favorites/filter/sort/delete, image capture and avatar preview. Async wear path checks request generation, agent session and avatar validity before applying an outfit. Outfit removal moves to recoverable inventory Trash.
- Both screens are LLFloater + XUI layouts with substantial C++ behavior; neither proves integration with the approved standalone native C++ UI framework. Do not count them as native UI completion.
- Lookbook metadata resides under the OS user app directory in `ForMeLookbook/lookbook.xml`. Malformed XML is logged and existing file is preserved; however save currently opens the target with `wb` directly, so a crash/short write can truncate metadata. Atomic temp-write/flush/replace and recovery validation are a follow-up hardening item. No file was written or modified during this audit.
- Marketplace navigation/registration is present alongside the inventory screen; no Marketplace files, listings, data, settings or routes were modified. No runtime source or user data deleted.
- Updated catalog: 327 native floater source/header rows (280 UNKNOWN, 47 PARTIAL: 40 KEEP, 7 ADAPT). Static trace only; full permissions/account-data/migration/runtime acceptance remains open. No build, CI or game run.


### Lookbook persistence hardening (2026-12-29)
- C-006 / KEEP / PARTIAL: metadata writes use a unique temporary file in the same directory, check write/flush/close and replace the target; unreadable, malformed or empty existing metadata blocks updates. Photo removal occurs only after catalogue replacement succeeds.
- Synthetic local filesystem/serializer-stub regression covers missing, valid, failed replacement, corrupt and empty metadata; existing fitting room and compare checks passed. This does not demonstrate a viewer build or Windows/macOS runtime, power-loss durability, concurrency safety, backup recovery, or end-to-end file-deletion failure handling.

- Deletion hardening: remove a photo file only when the metadata path exactly matches the generated UUID-based Lookbook path and no remaining entry references it; otherwise retain the file and notify the player. Static guard checks only; end-to-end filesystem/UI behavior requires runtime validation.

### CLIENT P0: социальные контекстные меню (локальный аудит)

| Компонент | Найденные подключения | Поведение и статус |
|---|---|---|
| `fsavatarsearchmenu` | `llfloateravatarpicker.cpp`, `fsfloatersearch.cpp`; одиночное и множественное меню | Профиль, IM/конференция, друзья, приглашения, блокировка, передача предметов и оплата. KEEP социальную семантику; перемещение ADAPT. |
| `fsblocklistmenu` | `fspanelblocklist.cpp`; `menu_fs_block_list.xml` | Делегирует действия, проверки доступности и видимости панели блокировок. KEEP функции безопасности. |
| `fscontactsfriendsmenu` | `fsfloatercontacts.cpp`; одиночное и множественное меню | Профиль, друзья, сообщения и история, контактные группы, действия перемещения. KEEP социальные функции; перемещение ADAPT. |
| `fsnamelistavatarmenu` | `llpanelgrouproles.cpp`, `llpanelgroupgeneral.cpp`, `llfloaterland.cpp` | Общее меню списков участников и земельных списков. KEEP групповые и социальные действия; старые земельные и region-сценарии требуют отдельного анализа. |
| `fschatoptionsmenu` | `fsfloaternearbychat.cpp`, `fsfloaterim.cpp`; `menu_fs_chat_options.xml`, `menu_forme_chat_actions.xml` | Настройки размера шрифта, уведомлений, открытие блокировок и зависимая от контекста видимость. ADAPT к минимальным настройкам, сохранив доступность и выбранные функции. |

Все пять пар `.cpp` / `.h` включены в `indra/newview/CMakeLists.txt`; десять строк в [каталоге меню](FORME_CLIENT_NATIVE_MENU_CATALOG_3.0.csv) переведены в PARTIAL. Девять рассмотренных XUI-файлов имеют варианты `az,de,en,fr,it,ja,pl,pt,ru,zh`; наличие перевода не доказывает совпадение пунктов. Это ограниченная статическая трассировка: runtime, все входы, права, серверные контракты и полная проверка локализаций не подтверждены. Файлы и пользовательские данные не удалялись; все остальные UNKNOWN остаются без изменений.

### CLIENT P0: контекстные меню инвентаря, объектов и ближайших игроков

| Пара исходников | Статическая связь | Решение на этапе P0 |
|---|---|---|
| `llinventorygallerymenu` | `LLInventoryGallery` создаёт два меню; XUI `menu_gallery_inventory.xml`; обработчики папок, восстановления, удаления, передачи и папки загрузки | KEEP / ADAPT: сохранить инвентарь, права и пользовательские данные; проверить поведение до переноса. |
| `llviewerattachmenu` | `llinventorypanel.cpp` вызывает `attachObjects`; код использует attachment points, inventory links, права владельца и копирование библиотечных предметов | KEEP / ADAPT: не удалять опору гардероба и крепления аксессуаров. |
| `lllistcontextmenu` | Общий базовый класс списков аватаров, гардероба, инвентаря и блокировок; загружает XUI через фабрику | KEEP: общая инфраструктура защищённых функций до проверенной замены. |
| `fsareasearchmenu` | `fsareasearch.cpp` подключает меню результатов; обработчики делегированы панели поиска объектов | KEEP / ADAPT: сохранить применимые функции работы с объектами и авторские сценарии; полный граф использования не проверен. |
| `fsradarmenu` | `fspanelradar.cpp` подключает и открывает меню; одиночные и множественные действия | KEEP / ADAPT: сохранить социальные действия, блокировки и управление отображением; land/estate-команды оценивать отдельно, не удалять общий код целиком. |

Все 10 `.cpp` / `.h` строк включены в CMake и переведены в PARTIAL в [каталоге меню](FORME_CLIENT_NATIVE_MENU_CATALOG_3.0.csv). Это статическая проверка выбранных маршрутов; наличие исходника или XUI не доказывает runtime, сохранность прав и работу локализаций. Сборка и защищённые пользовательские сценарии остаются непроверенными. Удалений не было.

### CLIENT P0: базовое меню, загрузка ресурсов и region navmesh

| Пара исходников | Найденные связи | Предварительное решение |
|---|---|---|
| `llviewermenu` | Создаёт menu holder, login и viewer menu, контекстные меню аватара, объекта и attachments; содержит общие регистрации действий | KEEP / ADAPT: переносить действия по отдельности; удаление файла целиком затронет защищённые функции. |
| `llviewermenufile` | Файловые диалоги и `upload_new_resource` вызываются загрузчиками изображений/звуков/анимаций и многочисленными редакторами | KEEP / ADAPT: сохранить загрузку и выбор файлов; разбирать отдельные legacy-команды, не удалять общий код. |
| `piemenu` | `pie_menu` зарегистрирован в UI; viewer создаёт меню аватара, объекта и attachments; задействован в обработке взаимодействия | KEEP / ADAPT до подтверждённой замены интеракций собственным UI. |
| `llpanelpeoplemenus` | Меню назначается спискам контактов/друзей и вызывается кнопкой; прямое подключение к nearby list закомментировано | KEEP / ADAPT: сохранить социальные действия, права и безопасность; региональные сценарии рассматривать отдельно. |
| `llmenuoptionpathfindingrebakenavmesh` | Viewer window вызывает initialize/quit; меню и location control вызывают запрос; status bar читает состояние | ADAPT / DEFER: это существующий региональный сервис, а не доказанная необходимость NPC. Выяснить зависимости редактора и физики до решения о замене или удалении. Новые NPC запрещены. |

Все 30 строк каталога меню теперь имеют **PARTIAL**, то есть для каждой пары найден ограниченный статический контекст. Это не полная инвентаризация всех пунктов, обратных ссылок, локализаций или выполнение PHASE 0. Не доказаны чистая сборка, runtime, действия с сервером и перенос на нативный UI; удалений не выполнялось.

### Исправление зависимостей после удаления старых окон
Обнаружены и устранены остаточные подключения к отсутствующим заголовкам старых окон покупки/владения землёй, покупки валюты и старого поиска. Удалены вызовы отсутствующего `LLFloaterBuyLand`, при этом получатели covenant на панелях региона и мест сохранены. `PlacesReply` группы продолжает поступать в `LLPanelGroupLandMoney`; поиск зарегистрирован через имеющийся `FSFloaterSearch`. `LLPanelPlaces` сохраняет фильтр Ctrl-F без проверки удалённого класса. См. cleanup ledger; это не подтверждение полной сборки или runtime и не разрешение удалять Marketplace.

### Платежи загрузки и зависимости окружения — проверка после очистки
- Оставшиеся ссылки на удалённый `LLBuyCurrencyHTML` удалены из upload/import и профиля места. Недостаток средств в upload/import направляется в существующее уведомление с ценой, а операция не продолжается. Это статически проверено; сетевой upload, списание, реальные балансы и действия Marketplace не испытывались.
- Выявлен BLOCKED для сборки: активный `llfloaterland.cpp` зависит от отсутствующей `llpanelenvironment.h`, а два файла редактора неба/воды в CMake — от отсутствующей `llfloatereditenvironmentbase.h`. Требуется раздельный dependency audit и корректный repair без возврата игроку ручной настройки серверной погоды. Сборка не проводилась.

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
