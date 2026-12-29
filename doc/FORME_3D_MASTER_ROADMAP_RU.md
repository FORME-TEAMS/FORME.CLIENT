# FORME.3D — MASTER PRODUCT & ENGINEERING ROADMAP v2
**Дата:** 29.12.2026 | **Область:** FORME.OAR, FORME.CLIENT, FORME.SERVER | **Статус:** обязательная целевая архитектура.

## 0. Решение о перезапуске
FORME.3D — самостоятельная multiplayer social open-world game. Приостановить добавление неутверждённых пользовательских функций до инвентаризации и очистки legacy-продукта. Не строить новый функционал поверх старых UI, настроек и region-first архитектуры.

Строить чистые целевые слои FORME World Client Runtime и FORME World Runtime внутри существующих репозиториев. Существующий клиент/сервер использовать как источник проверенных доменных систем и временный compatibility layer. Не переписывать всё вслепую: renderer, physics и runtime выбираются через измеримый vertical-slice benchmark. Но legacy Viewer UI и пользовательские регионы не должны диктовать новую архитектуру.

## 1. Что берём у других продуктов, что создаём сами

### Majestic — только продуктовые сценарии open world
Берём как ориентир: большой непрерывный мир, города/пригороды/природа/побережье, свободное перемещение пешком и на транспорте, автомобили, дороги, перекрёстки, парковки, гаражи, городские общественные места, roleplay, seamless streaming и масштабирование симуляции. Не копируем карту, код, модели, текстуры, интерфейсы, названия, протоколы или закрытые данные.

### 3DXChat — только социальные сценарии
Берём как ориентир: аккаунт и профиль, редактор внешности, аватары, скелет, одежда, волосы, аксессуары, attachments, анимации, эмоции, жесты, взаимодействия, друзья, группы, личные/общие чаты, клубы, комнаты, приватность, инвентарь, предметы и права. Не копируем закрытые ресурсы, исходники, интерфейс, протоколы или внутреннюю структуру чужих файлов.

### Собственная разработка FORME
Собственные: глобальный мир и World Runtime, клиентский runtime/renderer, серверный authoritative runtime и сетевой протокол, координаты/entity identity/streaming/package contracts, дизайн-система и нативный C++ UI, транспорт и физика, инструменты создания/публикации мира, безопасность, модерация, экономика и FORME Shop.

## 2. Продуктовая цель
Игрок устанавливает FORME.CLIENT, входит в аккаунт и сразу появляется в мире. Он бесшовно перемещается пешком или на автомобиле по Brisbane и Gold Coast, посещает здания, пляжи, клубы и общественные пространства, встречает игроков, общается, настраивает аватар, использует гардероб и инвентарь. Игрок не выбирает серверный регион и не видит технических границ мира. Территория реальная, 1:1, расширяется в любом направлении без заранее заданного внешнего размера.

## 3. Целевая архитектура

### CLIENT
Чистый startup/login flow; собственная нативная C++ UI; FORME World Runtime; renderer capability layer; global coordinates binary64 + local render binary32; origin rebasing; local World Package index/cache/streaming/predictive prefetch; terrain/mesh/texture streaming, LOD/HLOD, occlusion, instancing; vehicle/physics adapter, prediction/interpolation; avatar rendering/appearance/clothing/attachments/animation; social/chat/friends/groups/inventory/wardrobe/rooms; weather/water/sky/vegetation/lighting/audio; telemetry/crash recovery/graphics profiles.

### SERVER
Account/auth/session/presence; profiles/friends/groups/chat/notifications/moderation; avatar/wearable/inventory/ownership/permissions; authoritative World Runtime; global coordinates/stable entity IDs; dynamic hidden simulation cells; interest management/replication; single-writer authority leases/continuous handoff; authoritative vehicle physics/interactions; time/weather/tide; persistence/recovery/audit/asset delivery; creator rights and FORME Shop/Marketplace.

### OAR / WORLD DATA
Global geography and source datasets; LiDAR/DEM/coastline/hydrology/roads/buildings/interiors/vegetation; object passports/licensing/provenance; authoring tiles, not gameplay regions; reproducible World Package builder/validator/manifests/hashes/versioning. OAR is a compatibility import/export bridge, not the target open-world runtime.

## 4. Пространственная модель — без обязательных регионов 256×256
- Мир имеет глобальные координаты и неограничиваемый заранее extent.
- Нет одного гигантского server region и нет обязательных пользовательских регионов.
- Legacy 256×256 не является целевым world contract.
- OAR production tiles — авторинг/хранение/поставка; сетка 1024 м не ограничивает размер будущего мира.
- Client streaming tiles, OAR production tiles и server simulation cells независимы.
- Server cells динамически делятся/объединяются по плотности игроков, объектов, физической нагрузке и latency.
- Глобальные позиции/ID не меняются при миграции entity между cells.
- Origin rebasing меняет только локальную систему рендеринга/физического backend, не persistent global coordinates.
- Длинные дороги/мосты сохраняют единый logical identity через границы тайлов.
- Cell boundary не сбрасывает скорость, импульс, посадку, animation, ownership или vehicle state.

## 5. Очистка продукта: что удалить, сохранить, адаптировать

### CLIENT — RETIRE после dependency audit
Устаревшие Viewer/Firestorm панели и меню, не включённые в утверждённую матрицу; дублирующие Home/Dashboard/Destinations/region travel; ручное управление игроком серверным временем/погодой; land auction/sale/holdings и parcel-commerce UI, уже согласованные к удалению; obsolete внешние интеграции; дублирующие/неиспользуемые preferences и debug screens; orphan XML/localization/assets/registrations/tests/build rules.

### CLIENT — KEEP
Login/auth/session; native C++ FORME UI; avatar renderer/appearance/skeleton/animation; wearables/hair/attachments; inventory/wardrobe/fitting room/saved looks; chat/friends/groups/profile/notifications; camera/input/audio; creator/world editing tools; resource manager/cache; PBR/shader/material/texture infrastructure; water/sky/environment rendering до benchmark/replacement; FORME Shop и ВСЯ marketplace-инфраструктура; нужные system/network/support settings.

### CLIENT — ADAPT
Legacy region viewer/context/map; terrain/geometry pipeline; renderer backend; physics/vehicle; environment receive path; world package/asset loading; graphics preferences в компактные поддерживаемые quality profiles; утверждённые XML windows портировать в native C++ UI с сохранением поведения.

### SERVER — RETIRE после замены
User-facing region/parcel administration, несовместимая с единым миром; adjacent-region teleport как основной travel; одобренные land sale/auction/holdings endpoints; duplicate/dead modules, routes, jobs, configs, schemas/DB tables только после dependency proof и миграции; старые environment endpoints только после нового versioned contract и live tests.

### SERVER — KEEP
Auth/account/session/presence/security/moderation; avatar/wearable/attachments; inventory/ownership/permissions; social/chat/groups/friends/profile; asset storage/cache/creator grants/user content; WorldStore/stable IDs/revisions/write fences; persistence/recovery; physics foundations до выбора backend; FORME Shop/Marketplace/money/ledger и пользовательские данные; backups/migrations/operations.

### SERVER — ADAPT
Robust/Regions как временный compatibility adapter; global coordinates/entity identity; dynamic cells; authority handoff; interest management; vehicle physics; environment state; persistence across workers; region/parcel permissions в world/building/interior/object permissions.

### DEFER
Voice, complex NPC/animal ecosystems, agriculture/industrial production, broad civic simulation and unapproved secondary systems.

### Не считать автоматически мусором
Engine settings, shader parameters, input mappings, graphics quality controls, cache limits, network timeouts, database configuration, telemetry/recovery options. Классифицировать как player-facing, operator-facing, developer-only или obsolete. Удалять только obsolete/unsupported/duplicate после анализа реального runtime usage.

### Обязательный алгоритм удаления
Инвентаризация UI entrypoints/settings/configs/modules/APIs/schemas/jobs/DB/localization/assets/build/tests; поиск references и runtime registration; KEEP/ADAPT/RETIRE/DEFER; доказательство отсутствия нужных зависимостей или замена; удаление полного vertical slice; data migration/rollback; build/focused regression/smoke; проверка защищённых систем; cleanup ledger с SHA и доказательствами.

## 6. Новая последовательность дорожной карты

### PHASE 0 — Product freeze & baseline
Остановить неутверждённые функции. Зафиксировать branch/base SHA, entrypoints, menus, settings, configs, DB schemas, APIs, modules, dependencies, builds/tests/runtime baseline, existing user data and rollback. Выход: полная матрица KEEP/ADAPT/RETIRE/DEFER.

### PHASE 1 — Clean Product Surface (первый приоритет)
CLIENT: инвентаризировать каждое меню, floater, XML definition, native panel, setting, callback, localization, asset и registration. Оставить login → world, native FORME UI и утверждённые социальные/аватарные/инвентарные сценарии. Удалить устаревшие пользовательские функции полными блоками. SERVER: инвентаризировать modules/endpoints/console commands/config keys/jobs/schemas/tables; удалить мёртвые дубли только после dependency/data proof. Не добавлять новые игровые функции до завершения критических cleanup gates. Выход: clean product shell, cleanup ledger, no orphan registrations, regression.

### PHASE 2 — Cross-repository contracts
Versioned contracts: global coordinate, entity identity, world package/tile index, asset IDs, avatar/inventory/social schemas, network messages, physics state, environment state, permissions, persistence/recovery. C++/C# golden vectors и schema compatibility tests.

### PHASE 3 — Renderer & client runtime decision
Benchmark current OpenGL viewer: 4K/HDR, PBR, texture/geometry streaming, LOD/HLOD, GI, shadows, reflections, water, memory, frame-time, target hardware. Сравнить модернизацию с clean FORME renderer/runtime. Если текущая база не проходит agreed gates, создать отдельный clean FORME World Client Runtime в CLIENT repo и переносить доказанно пригодные avatar/social/inventory/resource modules через adapters. Не переписывать всё без benchmark. Выход: renderer ADR, clean runtime target, buildable startup, input/camera/world shell.

### PHASE 4 — Global World Runtime & regionless server
Global coordinates, stable entity IDs, dynamic cells, spatial directory, interest management, authority lease, cross-cell references, persistence/recovery. Legacy Regions скрыты за compatibility adapter. Выход: движение entities между cells без видимого transfer, reconnect/recovery сохраняют состояние.

### PHASE 5 — Physics, vehicles & continuous travel
Выбрать backend по benchmark. Vehicle authority, wheel/suspension/friction, collisions, cross-cell contacts, prediction/interpolation, road graph, traffic lights, parking/garage/passenger states. Выход: multi-client continuous drive без reset/teleport/tunneling/jumps.

### PHASE 6 — World Package & local streaming
Signed/versioned package, manifests, global index, checksums, installation/update/rollback/cache/dependencies. Background IO/decode/upload; prefetch по направлению/скорости/маршруту/тормозному пути. Static world geometry локальная, не загружается из сети во время обычной поездки. Выход: clean install, update/rollback, continuous route без blocking loads/seams.

### PHASE 7 — World production: Brisbane & Gold Coast
Пилоты: Brisbane CBD/Story Bridge/Brisbane River/Howard Smith Wharves; Gold Coast/Surfers Paradise/Q1/Cavill Avenue/beach/ocean. Затем связная дорожная сеть, пригороды и природа. Real geospatial source, measurements, licenses, 1:1, native 8K source textures (до 16K hero assets), detailed geometry/PBR/interiors where source permits. Выход: два принятых vertical-slice districts; затем расширение районами.

### PHASE 8 — Environment, water & vegetation
Server authoritative time/weather/tide; client atmosphere/clouds/sun/rain/wetness/ocean/foam/river/beach/vegetation/audio. Различать ocean, estuary, river, inland water. Выход: day/night/rain/tide acceptance в реальном клиенте.

### PHASE 9 — Avatar & social integration
Login, avatar creation/appearance, wardrobe, inventory, attachments, animation, gestures, friends, groups, chat, rooms, privacy, permissions, creator workflows. Сохранить user data и stable asset IDs. FORME Shop/Marketplace остаётся. Выход: end-to-end multi-client social play sessions.

### PHASE 10 — Authoring, publishing & operations
World editor/creator tools, permissions, asset validation, moderation, telemetry, backups, package publishing, migrations, crash recovery and operator console. Не показывать engine settings обычным игрокам.

### PHASE 11 — Scale, performance & release
Stress tests: many players/vehicles, dense city, coastline, rain/night, high-speed travel, long sessions. 4K/HDR, 60+ FPS на согласованном железе, RAM/VRAM, bandwidth, server tick, recovery, security, upgrade/rollback. Release candidate только после critical gates.

## 7. Definition of Done
Функция завершена только при интеграции в target runtime, наличии commit/build/test evidence, проверенной миграции/восстановления, performance/security measurements, FORME UI acceptance и реальной игровой приёмки. Статусы: DISCOVERED, KEEP, ADAPT, RETIRE_PENDING, REMOVED_VERIFIED, DEFERRED, IMPLEMENTED, INTEGRATED, ACCEPTED, BLOCKED. Только ACCEPTED засчитывается как готовое.

## 8. Репозитории и правила
CLIENT branch: fix/forme-ui-visual-acceptance. SERVER: fix/no-control-plane-runtime. OAR: main. Не создавать посторонние ветки. Не удалять Marketplace/avatar/social/inventory/creator/user data без явного решения. Не вводить отдельный Control Plane. Не использовать закрытый сторонний код/assets/protocols. Server user formats: только утверждённые .world, .avatar и третий пока не названный формат; не добавлять FBX/OBJ/GLB/glTF. MASTER PROMPT AAA NEXT-GEN GRAPHICS обязателен. Работать крупными функциональными блоками.

## 9. Факты и ограничения аудита
Аудит 27.12.2026 подтвердил полезные avatar/social/inventory/resource systems и native C++ UI foundations в CLIENT; legacy Viewer UI/settings и region-centric code остаются обширными. SERVER содержит Robust/Regions и ForMe.World Core/ServiceHost/Installer, identity/social/inventory/world/physics/weather foundations. OAR содержит global coordinates, 1024m planning tiles, terrain/source pipelines. Origin/package foundations ещё не являются полноценным playable runtime. Это не полный line-by-line dependency graph и не доказательство clean build/runtime. PHASE 0/1 должны создать исполняемые dependency scans до destructive deletion.

## 10. Обязательные живые реестры
CLEANUP_LEDGER.md — disposition/removal evidence; ARCHITECTURE_DECISIONS.md — renderer/physics/world runtime; CROSS_REPO_CONTRACTS.md — versioned contracts; ACCEPTANCE_MATRIX.md — build/runtime/visual/performance gates; execution plans — задачи, зависимости, тесты, branch и acceptance evidence.


## 11. Обязательные реалистичные симуляции — восстановленные требования полной концепции

Эти требования являются частью базового продукта, а не необязательным визуальным polish. Их нельзя потерять при очистке legacy-кода. Существующие заготовки проверять, интегрировать и развивать; не объявлять готовыми до приёмки в реальном клиенте.

### 11.1 Climate & Environment Simulation (обязательный Environment Engine)
- Единая серверно-авторитетная мировая модель климата и времени, а не независимая случайная погода каждого legacy region.
- Географически обоснованные климатические зоны Brisbane/Gold Coast: сезонные профили, температура, влажность, давление/атмосферные фронты, ветер (направление, скорость, порывы), облачность, осадки, туман, грозы и молнии; снег только там, где он физически/географически уместен, не как случайный эффект для субтропического побережья.
- Пространственно-временная погода и локальные микроклиматы: побережье, открытая вода, городские улицы, затенённые дворы, возвышенности и закрытые интерьеры. Соседние зоны имеют плавные переходы, а не резкие скачки погоды на границе технической cell.
- Реальный солнечный цикл по географическим координатам и дате: рассвет, сумерки, высота/азимут солнца, длина дня, ночное небо и сезонные изменения освещения.
- Ветер взаимодействует с волосами, одеждой, деревьями, травой, флагами, частицами и поверхностью воды. Дождь влияет на мокроту материалов, лужи, сцепление шин, тормозной путь, видимость и звук. Температура/влажность влияют на материалы и визуальные эффекты в рамках физически обоснованных моделей.
- Океан: волны, swell, ветер, приливы/отливы, пена, прибой, отражения и взаимодействие с берегом. Реки/эстуарии/озёра имеют отдельные параметры течения и поверхности.
- Климатические состояния синхронизируются между игроками; client renderer визуализирует authoritative environment state. Интерьеры имеют отдельную экспозицию/защиту от осадков и ветра.
**Приёмка:** одинаковые погодные условия у нескольких клиентов; плавные пространственные/временные переходы; проверка реального времени/сезонов/координат; влияние дождя на поверхности и транспорт; климат и вода проверены в фактическом FORME.CLIENT.

### 11.2 Avatar, Hair, Clothing & Soft-Body Simulation
- Волосы состоят из авторских прядей/групп с физически правдоподобной динамикой: ветер, ускорение/торможение, поворот головы, бег, прыжки, танцы, контакт с телом/одеждой и столкновения. Нужны уровни детализации и стабильная производительность; волосы не должны хаотично проходить сквозь лицо/плечи.
- Одежда имеет cloth simulation: гравитация, ветер, движение тела, складки, натяжение, столкновения с телом и другими слоями одежды; слои/аксессуары учитывают clipping и collision. Для дальних аватаров — упрощённые режимы.
- Мягкие ткани/части аватара могут иметь контролируемую secondary motion, но не заменяют корректный скелет, skinning, pose и collision.
- Скелет, IK, hand/foot placement, gaze, facial expressions, body weight transfer, sitting/standing transitions и синхронизированные gestures/actions должны быть согласованы с физическим окружением.
- Клиент отвечает за качественную визуальную симуляцию с детерминированными параметрами; сервер подтверждает значимые gameplay состояния и interaction events, а не передаёт каждый hair/cloth vertex по сети.
**Приёмка:** ветер и движение заметно влияют на волосы/одежду; нет систематического clipping; LOD/CPU/GPU budgets соблюдены; несколько клиентов видят согласованное состояние позы/действия.

### 11.3 Adaptive Furniture, Seats, Mattresses & Contact Physics
- При посадке аватара сиденье действительно продавливается под его массой и позой; поверхность деформируется локально и плавно, а не просто проигрывает общую анимацию.
- Таз/бедро/ноги аватара корректно располагаются относительно деформированной поверхности. Запрещено прорезание тела через сиденье, зависание над ним, проникновение в спинку или некорректное положение стоп.
- Поддерживаются зоны нагрузки, распределение веса, жёсткость, максимальная глубина, скорость реакции и восстановление формы после вставания.
- Для диванов/кресел возможны независимые места; для кроватей/матрасов — распределённая деформация по поверхности, положение головы/подушки и несколько одновременно лежащих персонажей.
- Состояние мебели, occupancy и существенные деформации синхронизируются для наблюдающих игроков и сохраняются там, где это требуется. Должны быть ограничения против подделки массы/нагрузки и DoS.
- Collision geometry должна соответствовать деформированной поверхности или иметь безопасную контактную модель; визуальная деформация не должна создавать ложные коллизии.
**Приёмка:** посадка аватара разной массы/позы, смена позы, несколько пользователей, вставание и восстановление поверхности; автоматические проверки отсутствия body-seat intersection и видимая проверка в клиенте.

### 11.4 Physical World Interaction
- Единая модель контактов для аватаров, мебели, дверей, интерактивных объектов и транспорта.
- Двери/ручки/ящики/сиденья/предметы реагируют на взаимодействия с корректными pivot, constraint, mass и collision.
- Объекты имеют физические свойства: масса, плотность, трение, упругость, жёсткость, тип поверхности и допустимые interaction states.
- Звук и визуальные реакции зависят от материала и силы контакта; шаги различаются на песке, асфальте, бетоне, дереве и плитке.
- Непрерывная физика при пересечении server simulation cells: сохраняются импульс, velocity, contact, attachment, seat state и ownership.

### 11.5 Full Environment/Avatar Acceptance Gate
Ни один из перечисленных пунктов не считается завершённым по наличию математического helper или API. Нужны интеграция в target runtime, real-time profiling, multi-client tests, visual captures из фактической сборки, collision tests, quality tiers и документированные ограничения. Все эти системы являются обязательными направлениями дорожной карты.
