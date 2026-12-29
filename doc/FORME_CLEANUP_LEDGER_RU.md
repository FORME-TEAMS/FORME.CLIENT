# FORME.3D — CLEANUP LEDGER & PRODUCT WHITELIST
**Дата:** 29.12.2026. Этот документ — реестр решений, а не утверждение, что исходники уже удалены.

## Правила
Никакого слепого удаления XML/config или каталогов. Для каждой находки фиксировать пути/symbols, runtime registration, references, consumers, replacement, data impact, tests и commit SHA. Статусы KEEP / ADAPT / RETIRE / DEFER. Удалять целые vertical slices. Сохранять миграцию/rollback пользовательских данных. Marketplace, avatar, social, inventory, creator permissions, asset/resource loading и account/session foundations защищены.

## CLIENT whitelist
KEEP: login/auth/session; native C++ FORME UI; avatar appearance/render/skeleton/animation; wearables/hair/attachments; inventory/wardrobe/fitting room/saved looks; friends/groups/chat/profile/notifications; camera/input/audio; creator/world editor tools; resource manager/cache; PBR/shader/material/texture infrastructure; water/sky/environment rendering до renderer benchmark; FORME Shop и вся Marketplace infrastructure; необходимые system/network/support settings.
ADAPT: legacy region viewer/context/map; terrain/geometry pipeline; rendering backend; physics/vehicle; environment receive path; world package/asset loading; graphics preferences в минимальные supported quality profiles; утверждённые XML windows портировать в native C++ UI.
RETIRE после proof: obsolete Viewer/Firestorm panels; duplicate home/dashboard/destination/region travel; ручное управление серверным временем/погодой; land sale/auction/holdings и parcel commerce ранее одобренные к удалению; obsolete external integrations; duplicate/unused preferences/debug screens; orphan XML/localization/assets/registrations/tests.
DEFER: voice, agriculture/industrial simulation, broad civic simulation. Pedestrians/NPCs and autonomous human populations are OUT OF SCOPE, not deferred.

## SERVER whitelist
KEEP: account/auth/session/presence/security/moderation; avatar/wearable/attachment; inventory/ownership/permissions; social/chat/groups/friends/profile/notifications; assets/cache/creator grants; WorldStore/stable IDs/revisions/write fences; persistence/recovery; physics foundations до backend decision; FORME Shop/Marketplace/money/ledger; backups/migrations/operations.
ADAPT: Robust/Regions в temporary compatibility adapter; global coordinates; entity identity; spatial cells; authority handoff; interest management; vehicle physics; environment state; persistence across workers; region/parcel permissions в world/building/interior/object permissions.
RETIRE после proof: user-facing region/parcel administration и adjacent-region teleport; approved land sale/auction/holdings endpoints; duplicate/dead modules/configs/jobs/routes; old environment endpoints после versioned contract и live tests.
DEFER: farms, production chains, factories and advanced city utilities. Pedestrians/NPCs, NPC traffic and autonomous human agents are OUT OF SCOPE; do not create server modules or schemas for them.

## OAR
KEEP: source datasets, provenance, licenses, geospatial transforms, terrain generators, building/road/vegetation/water authoring, object passports, tests, package builder/validator.
ADAPT: 1024m planning grid — только authoring/production tiles; OAR — compatibility import/export; world index/manifests — signed/versioned World Package.
RETIRE: не удалять исходники/tiles только из-за слова region; legacy region-first packaging выводить после acceptance нового package pipeline.

## Initial cleanup work packages
1. CLN-C-001: enumerate all client menus, floaters, panels, XML definitions, native C++ windows, settings and runtime registrations; map to whitelist.
2. CLN-C-002: enumerate settings XML and classify player-facing, graphics/runtime, developer-only, obsolete, duplicate; trace reads/writes before removal.
3. CLN-S-003: enumerate server modules, endpoints, console commands, config keys, DB schemas/tables, jobs and runtime registrations; classify.
4. CLN-C-004: remove obsolete client UI vertical slices and orphaned resources after focused tests.
5. CLN-S-005: retire obsolete server endpoints/modules/config only after dependency and data migration proof.
6. CLN-X-006: cross-repo orphan scan for dead registrations, stale localization, unreferenced assets, obsolete docs and duplicate settings.
7. CLN-A-007: clean install/login/world entry smoke; account/avatar/inventory/chat/marketplace regression; rollback verification.

## Completion gates
Every discovered component has disposition and owner; no unexplained settings or UI entry points; no orphan registrations; supported builds and focused regressions pass; Marketplace/protected systems remain intact; clean startup enters FORME flow; no production DB/user data mutated without approved migration.


## Additional protected simulation foundations — never classify as obsolete by appearance alone
KEEP/ADAPT and verify end-to-end: Environment/Climate Engine (weather curves, wind fields, seasonal/solar cycles, rain/wetness, water/tides); avatar skeleton/IK/colliders/weight transfer; hair strand geometry and dynamic wind response; cloth topology/deformation and wind/body response; furniture support/compression state, seat/mattress zones and pillow load; world physics/contact/interaction. Existing helper classes are not proof of completed features, but they are protected foundations. Remove or replace only after tracing consumers and proving an accepted replacement. Required product behavior: seats compress under seated avatar load without avatar clipping through; hair and clothing react to wind/movement; climate is geographically plausible and synchronized; rain/wetness affects materials and vehicle grip; these are mandatory acceptance items, not optional polish.


## CLIENT preferences — evidence-based disposition proposal (2026-12-29)
| Surface | Proposed disposition | Evidence | Gate before removal |
|---|---|---|---|
| Legacy Quick Preferences player-facing editor | RETIRE UI / ADAPT backend | quickprefs.cpp handles sky, water, day-cycle presets and user-defined controls | Server-authoritative environment contract, replacement UI, references and regression tests |
| Legacy environment preset selectors | RETIRE player control / KEEP renderer receive path | QuickPrefs callbacks explicitly select sky/water/day-cycle presets | Prove client receives and renders authoritative environment state without local override |
| Graphics preference pages | ADAPT | 68 control bindings in graphics1 panel and five in Performance Preferences | Implement tested quality profiles with internal safe defaults and fallback |
| Advanced preference panel | RETIRE from player UI / KEEP developer diagnostics separately | Exposes multi-viewer, grid selection, advanced/developer menus and platform VRAM probing | Separate production/developer build paths; verify grid/auth deployment contract |
| Debug LookAt / Color Under Cursor | DEVELOPER ONLY | Two quick preference diagnostics | Ensure unavailable in production UI, retain developer diagnostic path if needed |
| Marketplace settings collection protection | KEEP | FSSettingsCollector excludes Marketplace listings folder | Preserve FORME Shop/Marketplace integration and tests |

The settings catalogue now contains 2,641 declarations, 89 XUI bindings across five English screens, and bounded C++ accessor references from six implementation files. These proposed dispositions do not authorize deletion until full repository reference tracing and native replacement acceptance.


## Complete English preference-panel audit — 2026-12-29
All 21 English preference XUI files were inspected. Machine-readable evidence:
- [Per-panel inventory](FORME_CLIENT_PREFERENCES_PANEL_INVENTORY_3.0.csv)
- [All 669 control bindings](FORME_CLIENT_PREFERENCES_ALL_BINDINGS_3.0.csv), covering 623 distinct setting keys.
- [Proposed KEEP / ADAPT / RETIRE decisions for all 21 panels](FORME_CLIENT_PREFERENCES_PANEL_DISPOSITION_3.0.csv).

Summary of proposed dispositions:
- KEEP / ADAPT: alerts, backup, chat, controls, crash report consent, general/account essentials, movement/camera, privacy, sound.
- ADAPT: graphics, advanced graphics, proxy/network configuration, view/camera advanced, UI/accessibility, setup/cache maintenance, uploads.
- RETIRE from production player UI or replace: advanced developer/multi-viewer controls, legacy Firestorm-only panel (after feature-by-feature split), arbitrary multi-grid manager, legacy skin switcher.
- Main preferences floater is replaced by the native FORME settings hub.

These are proposals, not executed deletions. The inventory covers English XUI only; translated skins and source registration/consumers still require verification. The Marketplace and FORME Shop are protected. Backup/restore, privacy consent, crash reporting, creator upload functions and renderer foundations must not be discarded as incidental legacy UI.


## Translation coverage and runtime registration audit — 2026-12-29
- Default XUI contains 21 English preference screens. Across 12 non-English locales there are 232 translated screen files; 20 expected locale/screen pairs are absent. Coverage by locale: az 21/21, da 10/21, de 21/21, es 20/21, fr 21/21, it 21/21, ja 21/21, pl 21/21, pt 21/21, ru 21/21, tr 13/21, zh 21/21.
- Evidence: [translation coverage matrix](FORME_CLIENT_PREFERENCES_TRANSLATION_COVERAGE_3.0.csv).
- A widget-ID comparison sample was performed for 5 screens in ru/de/zh. The localized files often intentionally omit renderer internals, but there are also new FORME UI IDs missing from older German/Chinese floater_preferences files (including FORME scale/font/navigation controls). Treat differences as REVIEW REQUIRED, not automatic defects or automatic removal. Evidence: [widget parity sample](FORME_CLIENT_PREFERENCES_TRANSLATION_WIDGET_PARITY_SAMPLE_3.0.csv).
- [Runtime registration matrix](FORME_CLIENT_PREFERENCES_RUNTIME_REGISTRATION_3.0.csv) records active, commented-out and duplicate performance implementations.
- Critical finding: registration of `prefs_graphics_advanced` is commented out in llviewerfloaterreg.cpp, while llfloaterpreference.cpp and llfloaterperformance.cpp still call show/hide/find for that key. The old class remains in source. This is a stale-registration/runtime-path risk; do not delete the class or XML until all call sites and runtime fallback behavior are resolved.
- The active `performance` key is registered to FSFloaterPerformance using floater_fs_performance.xml. The legacy LLFloaterPerformance registration is commented out. QuickPrefs and PhotoTools are separate registrations sharing FloaterQuickPrefs implementation.

No translation or runtime code was modified in this audit pass. No deletion authorized. Next vertical slice: resolve the graphics advanced stale-registration path, then implement the native settings shell and migrate one safe player-facing settings group with regression coverage.


## P0 evidence updates — 2026-12-29

### CLIENT — advanced graphics floater
- Disposition: ADAPT; do not restore the legacy advanced-toggle window as the permanent player settings surface.
- Evidence: registry entry is commented out in llviewerfloaterreg.cpp:494; source/header CMake entries are commented out in indra/newview/CMakeLists.txt:386,1316; the English XUI resource remains; LLFloaterReg::getInstance only builds registered names, so retained show/find calls return null and hide is a no-op. Callers remain in preferences/performance code.
- Required replacement: the approved native settings hub exposes a small supported graphics quality profile. Keep internal renderer settings, capability checks and developer diagnostics separately. Do not delete the XML/class/keys until replacement, references, translations and regression are complete.

### CLIENT — native login UI
- Disposition: ADAPT; native FORMEUI login foundations are not yet the active login surface.
- Evidence: llui CMake compiles formeui_core.cpp and formeui_login.cpp, but llstartup.cpp:3187 still opens FSPanelLogin from login_show(); no FORMEUI login invocation was found in the inspected startup/viewer-window path.
- Required replacement: wire the native login surface to the existing auth/session callbacks and prove credentials, keyboard/text input, focus, rendering, resize, accessibility, errors and login-to-world flow before switching the production entry point. Preserve the existing authentication/session implementation.

These are bounded source traces, not a completed repository-wide dependency audit. They do not authorize bulk deletion or close P0. All other unknown catalog entries remain UNKNOWN until individually traced.


### CLIENT — protected avatar controls (P0 evidence, 2026-12-29)
- Disposition: KEEP / PARTIAL. The full/mini avatar compass and per-account avatar display exceptions are protected avatar/social/runtime functionality; do not retire as obsolete Viewer surface.
- Compass evidence: CMake includes both source/header, active registry keys avatar_align/avatar_align_mini, Viewer menu dispatch and XUI callbacks for compass rotation and nearest-avatar facing. Agent rotation sends an update and synchronizes avatar body transforms. Seven language resources per layout; RU compass files absent, English fallback currently used.
- Avatar render exception evidence: active fs_avatar_render_settings registration and Viewer menu route; startup initializes FSAvatarRenderPersistence; account-scoped XML stores UUID → visual render mode; LLVOAvatar reads and applies these values in render paths. EN/RU UI and add/context menu actions inspected.
- Native FORME UI migration must preserve rotation/face-nearest behavior, per-account exception list, avatar picker, Always/Never/Normal modes and persistence migration. No source or data deletion is approved by this trace.
- Evidence is source/XUI-only. Runtime persistence, all consumers, platform behavior, translation parity and native visual acceptance remain open. No build was run.


### CLIENT — contacts/friends/groups social surface (P0 evidence, 2026-12-29)
- Disposition: KEEP / PARTIAL. The contacts floater is actively registered and opened from the Viewer menu; startup eagerly creates it to attach to LLAvatarTracker. It contains Friends, Groups and Contact Sets tabs and connects avatar tracker, group actions, contact-set and avatar-name callbacks.
- Protected behavior includes IM/conference, profile, teleport offer, map, pay, friend add/remove, drag/drop, group chat/info/activate/favorite/leave/create/search/titles/invite, friend visibility/location/object-modification rights and explicit confirmation for modifying-object grants/revokes.
- EN/RU XUI exists. Native FORME UI migration must preserve relationship permissions and server-backed action semantics, not just visual tabs. No data or runtime source was removed.
- Static source/XUI evidence only. Full server contract, all entrypoints/locales, runtime, platform and multi-client acceptance remain open. No build was run.


### CLIENT — player safety, blocklist and abuse reports (P0 evidence, 2026-12-29)
- Disposition: KEEP / PARTIAL. The blocklist and report-abuse flow are core player safety/moderation capabilities, not obsolete administration. Preserve during cleanup and native UI migration.
- Blocklist: active fs_blocklist registration and People-menu route; server-backed mute list, agent-scoped cache/fallback state, by-name legacy entries, resident/object types, self/Linden/limit/duplicate guards, granular text/particle/object-sound flags, reliable add/remove messages, observers, picker and profile actions. External mutes remain local-only.
- Abuse report: active menu/avatar/object entrypoints; capability-based category retrieval and SendUserReport submission, optional screenshot upload, legacy UserReport fallback, required-field validation and copyright/IP warning gate.
- Required native migration must preserve state machine and moderation semantics, not just recreate the visible list/form. No runtime or user data deletion approved.
- Static source/XUI evidence only. Server protocol and category ownership, capability/upload lifecycle, backend acceptance, platform/localization and two-client runtime remain open. No build was run.


### CLIENT — профили, сообщения, уведомления и история диалогов (P0, 2026-12-29)
- Disposition: KEEP / PARTIAL. Profile, IM, notification and conversation-history systems are core social capabilities. Do not remove as obsolete UI.
- Profile: registered profile/profile_details route; profile panels and AgentProfile capability; profile image/name, biography, picks/places, groups/contact sets, friend actions, permissions and unsaved-change protection. Existing profile XUI already carries FORME styling; preserve that approved direction. Profile texture controls remain supporting infrastructure.
- IM: active visible implementation is FSFloaterIM/FSFloaterIMContainer. Legacy LLFloaterIMSession registration is commented out, but shared session/model code remains compiled and consumed. Preserve message transport, typing state, unread updates, participant actions, history search and emoji.
- Notifications: conditional tabbed notification well and legacy well option. Preserve system/transaction/group invite/group notice classification, screen-channel callbacks, read/unread state, responder actions, persistent LLSD storage and legacy filename migration.
- Conversation log: active registration with filtering, sorting, friends-first, blocked-history option and nearby-chat preview. Preserve history and privacy semantics.
- Evidence: [c31f0a2](https://github.com/FORME-TEAMS/FORME.CLIENT/commit/c31f0a2a50000d2dc1e61b4933ccb01a22d9fb78), C-020 added. Twelve native floater source/header rows are PARTIAL / KEEP. No runtime source, user data or settings deleted.
- Static source/CMake/registration/XUI evidence only. Full server profile/friend-rights contract, IM delivery/reconnect/order, notification retention/privacy, conversation-history source/deletion policy, all entrypoints/locales and two-client runtime remain open. Native C++ UI screens not yet wired; build not run.


### CLIENT — active IM, nearby chat and group management (P0, 2026-12-29)
- Disposition: KEEP / PARTIAL for active FSFloaterIM, FSFloaterIMContainer, FSFloaterNearbyChat and FSFloaterGroup. Group-title floater is PARTIAL / ADAPT: retain group roles/titles/activation, migrate region-specific assignment to world/building/interior context before retiring region-first semantics.
- Active IM registrations are fs_impanel/fs_im_container; legacy impanel/im_container are commented out. Preserve session model, P2P/group/conference/invite, message delivery, typing, unread, participant actions, snooze, search/history, emoji, session observer and open-session restore.
- Nearby chat active route is fs_nearby_chat; preserve chat send/type, autocomplete, mentions, emoji, history/search, focus and RLV restrictions.
- Group management active route fs_group keyed by stable group UUID; preserve membership/roles, panel lifecycle and actions. Group title UI also includes region-title assignment and must be adapted, not silently deleted.
- Evidence: [d71f073](https://github.com/FORME-TEAMS/FORME.CLIENT/commit/d71f073a37d243c9a70c773268665eebcdaf5480). No runtime source, user data or settings deleted. Static trace only; server contracts, reconnect/offline/multi-client and locale acceptance remain open. No build run.


### CLIENT — FORME inventory and fitting room (P0, 2026-12-29)
- Disposition: PARTIAL / KEEP for FSForMeInventoryBrowser and FSForMeFittingRoom source/header. Active floater registrations `forme_inventory` / `forme_fitting_room`, CMake inclusion and EN/RU XUI resources verified. Preserve inventory IDs, shared dispatcher/Marketplace integration, permissions, saved outfit links, lookbook metadata, async session guard and recoverable Trash behavior.
- Inventory screen supports search/category/sort/page/favorite/folder navigation, item apply and direct animation preview; fitting room supports worn items, outfit save/wear/compare, lookbook metadata/favorites/filter/delete and photo capture.
- Both are XUI-backed LLFloaters with C++ behavior; they are not yet screens implemented through the approved standalone native C++ UI framework.
- Risk: `saveFormeLookbook` opens `lookbook.xml` directly in `wb` mode. Add atomic temp-write, flush/close validation, replace and recovery before claiming durable metadata persistence. No existing data changed.
- Evidence: [886b696](https://github.com/FORME-TEAMS/FORME.CLIENT/commit/886b69638303949b453ec9d14c4dab4623d6afd4). Static source trace only; no build or runtime acceptance.

### CLIENT: ссылки на уже удалённые окна — исправление сборочных зависимостей
- В `llviewerfloaterreg`, `llviewermessage`, `llviewerwindow`, `llviewermenufile`, `llviewermenu`, `llstartup` и `llpanelplaces` оставались include или вызовы классов отсутствующих окон покупки/владения землёй, покупки валюты и старого поиска. Удалены остаточные ссылки; это исправление прежней очистки, а не новое удаление Marketplace.
- `PlacesReply` с нулевым идентификатором больше не вызывает удалённый обработчик личного land holdings; групповой ответ по-прежнему направляется в `LLPanelGroupLandMoney`. Данные covenant продолжают передаваться существующим панелям и профилям; удалены только вызовы отсутствующего `LLFloaterBuyLand`.
- Регистрация поиска на всех ветках компиляции использует существующий `FSFloaterSearch`; Ctrl-F в Places больше не зависит от удалённого `LLFloaterDirectory`. Сохранены file picker, Marketplace и инфраструктура инвентаря.
- Проверки: `check_retired_floater_routes.py` (включая компиляцию вырезанного реального диспетчера с тестовыми зависимостями), `check_removed_features.py`, `check_inventory_workspace.py`; поиск отсутствующих прямых include floater в `indra/newview/*.cpp`. Полная сборка и runtime, включая разные сборочные конфигурации, не проверены.

### CLIENT: удалённая покупка валюты и оставшиеся зависимости окружения
- Исправлены четыре оставшихся include отсутствующего `llbuycurrencyhtml.h`. В двух путях загрузки ресурсов и в импорте при недостатке средств используются существующие уведомления `ErrorCannotAffordUpload` с суммой; прерывание операции и возврат элементов управления импортёра сохранены. Старый обработчик покупки участка больше не вызывает удалённые покупку земли и валюты. Общие средства загрузки, баланс и Marketplace не удалены.
- `check_retired_floater_routes.py` проверяет ограниченный набор оставшихся ссылок и наличие обработчиков отказа, а также выполняет синтетический тест маршрутизации `PlacesReply`. `check_removed_features.py` и `check_inventory_workspace.py` прошли. Проверки загрузки средств выполняют статический анализ исходника, а не реальный платёж или upload.
- BLOCKED: полная сборка не подтверждена. Исходник `llfloaterland.cpp` наследует отсутствующий `LLPanelEnvironmentInfo` из удалённого `llpanelenvironment.h`; включённые в CMake `llpaneleditsky.cpp` и `llpaneleditwater.cpp` используют отсутствующий `llfloatereditenvironmentbase.h`. Нужно отдельно восстановить или заменить необходимые зависимости, сохранив серверное управление окружением и авторские инструменты, затем собрать и проверить runtime. Не считать оба файла безопасными для удаления по одному имени.
