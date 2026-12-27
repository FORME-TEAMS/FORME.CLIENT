# FORME.CLIENT — полный технический аудит open-world готовности

**Дата:** 27.12.2026  
**Ветка:** `fix/forme-ui-visual-acceptance`  
**Проверенный HEAD при аудите:** `3410911fa6c95df5f20e4911b45da7bfb99ba4b5`  
**Размер дерева:** 26 870 файлов (Git tree, без checkout/build).  
**Тип проверки:** subsystem inventory, build wiring, targeted source review и test-surface review. Это полный аудит целевых подсистем по найденным исходникам, но не построчная проверка всех 26 870 файлов и не runtime acceptance.

## 1. Итог

Клиент содержит значительный объём пригодной viewer-инфраструктуры, социальные и inventory-компоненты FORME, native C++ UI foundations, PBR/terrain/water/sky shaders и первые типизированные World Package/coordinate contracts.

**Однако текущая ветка пока не является open-world runtime.** Обнаруженные новые компоненты в основном являются валидаторами, контрактами и тестовыми fixtures. Они не доказывают локальную установку карты, streaming геометрии, origin rebasing в реальном renderer, collision prefetch или бесшовную поездку на автомобиле.

Нельзя считать замену региональной архитектуры выполненной.

## 2. Состояние подсистем

| Подсистема | Фактическое состояние | Решение | Приоритет |
|---|---|---|---|
| Login/session | Существующая viewer-система и FORME login foundations | KEEP / ADAPT | P1 |
| Native C++ UI | `formeui_core`, `formeui_login` включены в `indra/llui/CMakeLists.txt` | KEEP / EXPAND | P1 |
| Полная замена XML UI | В дереве остаются XUI/XML окна и панели, включая inventory/workspace | ADAPT; не объявлять завершённой | P1 |
| Avatar/appearance | Существующие avatar, wearable, attachment, animation pipelines | KEEP | P1 |
| Inventory/fitting room | `fsformeinventory.*`, `fsforme_fittingroom.*`, тесты и XUI | KEEP / ADAPT | P1 |
| Friends/chat/groups | Существующие viewer subsystems и FORME integrations | KEEP | P1 |
| Shop/Marketplace | Политики, listing UI, tests and client bridges | KEEP; не удалять | P1 |
| OpenGL renderer | Существующий renderer, Deferred/PBR/terrain pipeline | BENCHMARK / ADAPT | P0 |
| Sky/water | Существующие sky/water draw pools, GLSL, environment classes | KEEP / REWORK | P1 |
| Global coordinates | `formeworldcoordinates.h` — математические функции, advisory rebase check | ADAPT; runtime hookup отсутствует | P0 |
| Entity replication | `formeworldreplica.h` хранит region/epoch/cursor и требует expected region UUID | REPLACE CONTRACT | P0 |
| Request context | Binding содержит agent/session/region/capability; invalidation привязана к region/capability | ADAPT TO WORLD/CELL | P0 |
| World Package index | Typed v1 metadata index, `source-bootstrap` only | ADAPT | P0 |
| Package readiness | `Index::runtimeReady()` и `integrityVerified()` явно возвращают false | NOT IMPLEMENTED | P0 |
| Package integrity | SHA-256 supplied-file inventory checks | KEEP / EXTEND | P0 |
| Package directory | POSIX-only implementation; unsupported platforms fail | ADD WINDOWS IMPLEMENTATION | P0 |
| Package installer/loader | Не обнаружен end-to-end install, activation, rollback и runtime resource loader | IMPLEMENT | P0 |
| Local streaming | Не обнаружен интегрированный predictive streaming pipeline для world tiles | IMPLEMENT | P0 |
| LOD/HLOD/culling | Части legacy render pipeline есть; нет доказательства world-scale tile LOD/HLOD orchestration | BENCHMARK / IMPLEMENT | P0 |
| Collision streaming | Нет подтверждённого asynchronous road/bridge/tunnel collision prefetch | IMPLEMENT | P0 |
| Vehicle runtime | Есть legacy vehicle protocol/physics hooks; непрерывный FORME open-world driving path не подтверждён | PROTOTYPE | P0 |
| Environment runtime | Есть sky/water/terrain render foundations; полноценный weather-to-surface response не подтверждён | ADAPT | P1 |

## 3. Конкретные технические находки

### C-AUD-001 — координаты не подключены к renderer
`formeworldcoordinates.h`:
- хранит global XYZ как double;
- конвертирует координату относительно render origin в float;
- содержит advisory `needsRebase`;
- не выбирает origin, не меняет scene transforms и не подключён к реальному camera/renderer lifecycle.

**Решение:** реализовать отдельный World Origin service и безопасный rebasing всех render/physics proxies, не изменяя серверные authority coordinates.

### C-AUD-002 — replication всё ещё region-first
`ForMeWorldProtocol::Page` содержит `region`, `epoch`, `cursor`; `Replica::apply` требует один expected region UUID. Это не единый world snapshot/delta stream и не доказательство seamless cell transition.

**Решение:** версия world protocol должна оперировать world ID, stable entity ID, authority epoch, sequence/revision и relevance scope. Cell ID — routing/interest metadata, не persistent entity identity. Переходный adapter сохраняет legacy region protocol до миграции.

### C-AUD-003 — World Package только metadata/bootstrap foundation
`formeworldpackageindex.h` ограничивает поддержку typed schema v1 профилем `source-bootstrap`. В нём явно заявлено:
- runtimeReady = false;
- integrityVerified = false.

Это корректно обозначает незавершённость, но не является готовым индексом для игрового клиента.

**Решение:** ввести production package schema, dependency closure, tile bounds, render/collision/audio resources, version compatibility, signature/trust policy, install activation and rollback.

### C-AUD-004 — нет переносимой проверки каталога
`formeworldpackagedirectory.h` документирует POSIX-only API и отказ на unsupported platforms. `formeworldpackagedirectory.cpp` использует openat/O_NOFOLLOW/fstatat/dirent; отдельная Windows implementation не обнаружена.

**Решение:** добавить Windows implementation с эквивалентной защитой от path traversal, symlink/reparse point, hardlink и concurrent mutation. Общие тест-векторы должны проходить на Windows и macOS.

### C-AUD-005 — integrity не равно доверенной установке
Текущий integrity helper сравнивает предоставленные байты с объявленным SHA-256 inventory. Он не подтверждает сам по себе:
- доверенный издатель пакета;
- подпись manifest;
- атомарную установку;
- активный package pointer;
- отсутствие TOCTOU после проверки;
- runtime resource readiness.

**Решение:** подписанный manifest, доверенный keyring, content-addressed store, staging directory, атомарное переключение active version, rollback и повторная проверка при открытии ресурса.

### C-AUD-006 — UI migration неполная
Native C++ UI source files включены в сборку llui, но дерево всё ещё содержит значительное число legacy XUI/XML panels и смешанные UI routes. Наличие core/login files и unit tests не подтверждает замену всех игровых окон.

**Решение:** провести screen-by-screen inventory; native UI внедрять функциональными блоками с сохранением callbacks, accessibility, input, localization and regression. Не трогать Marketplace и утверждённый avatar editor.

### C-AUD-007 — графические foundations не равны open-world renderer
В клиенте присутствуют OpenGL/GLSL sky, water, terrain и PBR компоненты. Не подтверждены world-scale streaming, large-world precision, seamless tile stitching, HLOD, road collision prefetch и длинный driving stress test.

**Решение:** vertical benchmark обязателен до решения о замене renderer.

## 4. Что сохранять

- Avatar/appearance/wearables/attachments/animation and gestures.
- Inventory, fitting room, saved looks and asset cache.
- Friends, groups, chat, profiles and notifications.
- Login/session/network lifecycle.
- FORME Shop and all Marketplace paths.
- Creator permissions, upload and approved resource loading.
- Existing sky/water/terrain/PBR renderer foundations.
- Existing legacy viewer functionality until dependency and replacement tests pass.

Не удалять общий renderer, terrain, water/sky shaders или asset loaders вслед за удалением старых environment settings panels.

## 5. План закрытия P0

1. C0: воспроизводимая сборка и CI baseline на точном HEAD.
2. C1: согласованный C++/C# world coordinate and identity contract.
3. C2: Windows/macOS portable package verification and signed package manifest.
4. C3: local package install, activation, rollback and resource resolver.
5. C4: actual renderer origin rebasing and tile streaming.
6. C5: terrain/mesh/texture LOD, HLOD and collision prefetch.
7. C6: vehicle driving vertical slice and 30-minute continuous route.
8. C7: two-client replication and reconnect across internal cell boundaries.

## 6. Приёмка

Этап нельзя закрыть только Python source check или standalone C++ header fixture. Нужны:
- Release build на заявленной платформе;
- unit/integration tests;
- actual viewer runtime;
- profiler evidence for frame-time, memory and streaming;
- long-drive test with road collision;
- two-client server integration;
- exact client/server commit SHAs.

## 7. CI evidence at audit time

Последние полученные Actions runs для клиента:
- `ForMe.World — проверки`: success на SHA `b31263ed3a0d8aa90092e1561dce16cf6c3d5251`;
- `ForMe.World — macOS`: cancelled/failure before job steps (steps array empty) на том же SHA.

Эти runs не совпадают с HEAD `3410911fa6c95df5f20e4911b45da7bfb99ba4b5`, поэтому не являются доказательством сборки текущего HEAD. На момент аудита свежая сборка текущего HEAD не подтверждена.
