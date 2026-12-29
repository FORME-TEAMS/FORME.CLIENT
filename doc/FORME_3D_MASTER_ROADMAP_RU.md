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
Voice, agriculture/industrial production, broad civic simulation and unapproved secondary systems. Pedestrians/NPCs and autonomous human populations are explicitly excluded, not deferred.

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


## 15. MASTER PROMPT — FORME REALISTIC ENVIRONMENT, WEATHER & WATER SIMULATION

**Обязательный стандарт для FORME.OAR, FORME.CLIENT и FORME.SERVER.** Окружающая среда должна выглядеть и вести себя как реальный физический мир. Недостаточно наложить погодный эффект, анимировать плоскость воды или включить частицы дождя. Все эффекты должны быть согласованы с географией, климатом, временем, физическими свойствами материалов, рельефом и состоянием мира.

### 15.1 Единая модель окружающей среды
- SERVER хранит авторитетное состояние времени, погоды, климатических параметров, ветровых полей, осадков, водных уровней, приливов и значимых мировых событий.
- CLIENT визуализирует состояние с помощью собственного renderer: атмосфера, облака, освещение, туман, дождь/снег, вода, пена, брызги, мокрые поверхности, частицы и звук. Высокочастотные визуальные/физические детали могут рассчитываться локально, но должны получать согласованные входные параметры.
- OAR готовит географические данные, климатические зоны, высоты, береговые линии, гидрологию, материалы, физические маски, источники и provenance.
- Погода и ветер являются непрерывными пространственными полями и плавно переходят между районами и внутренними simulation cells. Нельзя допускать сброса погоды, волн, ветра или уровня воды на границах tile/cell.
- Использовать реальные координаты, высоту, дату, местное солнечное время и сезонные климатические профили Brisbane и Gold Coast. Снег и заморозки не должны случайно появляться в субтропических прибрежных районах; редкие экстремальные события допускаются только при обоснованных климатических данных и выбранном сценарии.

### 15.2 Океан, прибой и морские волны
- Не использовать одну синусоидальную плоскость как готовую океанскую систему. Нужна многомасштабная модель волн: дальний swell, локальные ветровые волны, короткая рябь, пересекающиеся направления волн и мелкая детализация поверхности.
- Высота, длина, направление, период и энергия волн должны зависеть от ветра, продолжительности его действия, открытой акватории, глубины, рельефа дна и береговой геометрии.
- Реализовать физически правдоподобное распространение и затухание волн, shoaling, refraction, diffraction и breaking в пределах возможностей выбранного runtime; ограничения и аппроксимации документировать.
- При подходе к берегу волны должны менять форму и скорость, подниматься/ломаться, формировать swash/backwash, прибойную пену и следы её распада. Пена должна появляться по причинам (breaking, столкновение потоков, береговая турбулентность), двигаться с течением/ветром и постепенно исчезать, а не быть постоянной белой полосой.
- Вода должна иметь корректные отражения неба/объектов, Fresnel response, преломление, поглощение цвета и прозрачность в зависимости от глубины и мутности, подводную каустику там, где она физически уместна, объёмный вид и реалистичный переход мокрого/сухого песка.
- Реализовать брызги, водяную пыль, капли, следы движения персонажей и транспорта, локальные возмущения поверхности и взаимодействие с береговыми объектами. Не симулировать дорогую полную гидродинамику каждого пикселя; использовать масштабируемую комбинацию физической модели, GPU simulation и проверенных приближений.
- Учитывать приливы/отливы, уровень моря, береговой профиль, локальную bathymetry и временную метку геоданных. Береговая линия и зона намокания меняются с уровнем воды.

### 15.3 Реки, эстуарии, каналы и внутренние водоёмы
- Brisbane River, эстуарии Gold Coast, каналы, озёра и бассейны — отдельные типы водных систем, не копия океанского шейдера.
- Учитывать течение, направление потока, скорость, глубину, мутность, отражения, ветер, приливное влияние там, где оно применимо, и взаимодействие с берегами/опорами мостов.
- Не допускать визуального течения против заданного направления потока, пересечения воды сквозь берега, плавания объектов без корректной плавучести или затопления тротуаров при обычном уровне воды.
- Поддерживать локальные волны от ветра, судов и контактов; у мостов и набережных — правдоподобные отражения, тени и контакт воды с конструкциями.

### 15.4 Дождь, ливни и грозы
- Дождь должен иметь масштаб и глубину: ближние капли, дальние дождевые слои, наклон по направлению ветра, неодинаковую плотность, видимость по расстоянию и правдоподобную реакцию на укрытия.
- Капли взаимодействуют с землёй, водой, стеклом, крышами, листьями, одеждой и транспортом: splash, ripples, runoff, капание с карнизов, водостоки и потоки по поверхностям.
- Сила дождя влияет на мокроту поверхностей, накопление воды и луж, видимость, звук, торможение и сцепление шин в рамках физической модели. Учитывать дренаж, уклон и тип поверхности; не покрывать все поверхности одинаковыми лужами.
- Реализовать постепенное намокание и высыхание материалов, одежды, волос, песка, дорог и растительности. Учитывать материал, интенсивность/длительность дождя, температуру, влажность, ветер, солнечное излучение и наличие укрытия.
- Грозы должны включать пространственно-временную структуру облаков, вспышки молний с освещением сцены, задержку грома по расстоянию, порывистый ветер и осадки; не использовать случайную одинаковую вспышку по всему миру.

### 15.5 Туман, дымка и атмосферная перспектива
- Различать радиационный/утренний туман, речной/прибрежный туман, влажную дымку, дождевую видимость и локальный туман в низинах.
- Плотность, высота, цвет и видимость зависят от влажности, температуры, ветра, рельефа, времени суток и близости воды. Туман должен иметь объём и глубину, корректно взаимодействовать со светом, фарами, фонарями и солнцем.
- Не закрывать всю карту одинаковым серым слоем и не использовать плоскую fog plane. Поддерживать локальные слои/объёмы, плавное движение и растворение тумана при изменении условий.
- Атмосферная перспектива должна корректно менять контраст и цвет удалённых объектов без потери читаемости ближних объектов и без резких границ видимости.

### 15.6 Облака, солнце и освещение
- Объёмные облака должны иметь многоуровневую структуру, изменяемую плотность, высоту, форму, скорость и направление движения; облачность влияет на прямое и рассеянное освещение.
- Солнце и небо рассчитываются по географическим координатам, дате, часовому поясу и серверному времени: азимут, высота, цветовая температура, рассвет/закат, сумерки и ночная экспозиция.
- Обеспечить согласованное GI/ambient lighting, облачные тени, контактные тени, отражения в воде и мокрых поверхностях, экспозицию и адаптацию камеры.
- Ночная сцена должна сохранять физически правдоподобный баланс городского освещения, неба, окон, фар и отражений.

### 15.7 Снег, град и температурные осадки
- Система должна технически поддерживать снег/град, накопление, таяние, мокрый снег и температурные переходы, но включать их только в географически и климатически правдоподобных условиях или в явно выбранном тестовом сценарии.
- Снег должен реагировать на температуру поверхности, осадки, ветер, уклон, укрытия, солнечное излучение и время; накопление не должно происходить одинаково на асфальте, траве, крышах, воде и тёплых поверхностях.
- Для Brisbane/Gold Coast не создавать регулярную снежную погоду как типичную особенность. Снег — поддерживаемая возможность движка, а не обязательный погодный пресет этой локации.
- Град и сильные осадки должны иметь корректные столкновения, отскок/распад, звук и влияние на видимость/поверхности в рамках бюджета производительности.

### 15.8 Ветер и взаимодействие с миром
- Ветер задаётся непрерывным полем скорости/направления с порывами, турбулентностью, высотным профилем и локальным влиянием зданий, улиц, побережья и рельефа.
- Ветер влияет на волны, пену, дождь, туман, облака, деревья, траву, пальмы, флаги, волосы, одежду, частицы и локальные звуки.
- Деревья и растительность должны иметь разную реакцию по массе/гибкости/виду; не вращать целое дерево как жёсткий объект.
- Волосы и одежда реагируют на порывы и движение аватара; использовать устойчивую физическую симуляцию и LOD, исключать заметное clipping.

### 15.9 Производительность и уровни качества
- Высококачественная симуляция должна масштабироваться: hero/near-field, mid-distance и far-field уровни; GPU/CPU budgets; temporal stability; async compute/streaming, culling и deterministic state inputs.
- Разделять authoritative world state, локальную визуальную симуляцию и косметические эффекты. Не отправлять по сети частицы, каждую каплю или каждую вершину волны; синхронизировать параметры и значимые события.
- Система обязана сохранять непрерывность при streaming, origin rebasing, переходе между server cells и reconnect.
- Исходные текстуры/карты высокого разрешения хранить в библиотеке; runtime mip/virtual texture не должен подменять исходный 8K материал низкокачественным источником.

### 15.10 Обязательная матрица визуальной и физической приёмки
Каждый принятый район и водный/погодный сценарий проверять в фактическом FORME.CLIENT:
1. Чистый ясный день и жёсткое полуденное солнце.
2. Переменная облачность и сплошная облачность.
3. Рассвет, золотой час, закат и сумерки.
4. Ночь с городским освещением и отражениями.
5. Лёгкий дождь, сильный ливень и гроза.
6. Мокрые поверхности во время дождя и после него, постепенное высыхание.
7. Утренний/прибрежный/речной туман и его рассеивание.
8. Разные ветровые режимы и порывы.
9. Океан: дальний swell, локальный ветер, breaking waves, foam, swash/backwash, tide states.
10. Brisbane River и эстуарии: течение, мутность, отражения и приливное влияние.
11. Пляж: сухой/влажный/затопляемый песок, следы, брызги и пена.
12. Снег/град только в контролируемом климатически обоснованном тесте; отдельно проверить отсутствие неправдоподобного снега в типичной погоде Brisbane/Gold Coast.
13. Вид с уровня человека, крупный план 30 см, из автомобиля и панорама с воздуха.
14. Несколько клиентов одновременно наблюдают одну погоду/воду и не расходятся по состоянию.
15. Измерить FPS/1% low/frame time, CPU/GPU, RAM/VRAM, сетевой трафик, streaming hitches и стабильность длительного прогона.

### 15.11 Definition of Done
Нельзя принимать систему по одному шейдеру, particle effect, offline render, математическому helper или скриншоту из DCC. Требуются: документированная физическая/географическая модель и источники; интеграция CLIENT/SERVER/OAR по контрактам; фактический запуск в клиенте; проверка нескольких клиентов; визуальные доказательства всех применимых сценариев; профилирование; отсутствие заметных швов/скачков на границах streaming/cells; корректные взаимодействия с материалами, аватарами, транспортом и геометрией; regression tests. Все приближения и ограничения фиксировать явно. Целевое качество не снижать.


## 2026-12-29 — Specification 3.0 supersedes feature-level implementation plans

The binding [FORME.3D Real-World Product & Simulation Specification 3.0](https://github.com/FORME-TEAMS/FORME.CLIENT/blob/fix/forme-ui-visual-acceptance/doc/FORME_REAL_WORLD_SPEC_3.0_RU.md), [Cross-Repository Contracts 3.0](https://github.com/FORME-TEAMS/FORME.CLIENT/blob/fix/forme-ui-visual-acceptance/doc/CROSS_REPO_CONTRACTS_3.0.md), [Feature Matrix](https://github.com/FORME-TEAMS/FORME.CLIENT/blob/fix/forme-ui-visual-acceptance/doc/FEATURE_MATRIX_3.0.md), [Acceptance Matrix](https://github.com/FORME-TEAMS/FORME.CLIENT/blob/fix/forme-ui-visual-acceptance/doc/ACCEPTANCE_MATRIX_3.0.md) and [Architecture Decisions](https://github.com/FORME-TEAMS/FORME.CLIENT/blob/fix/forme-ui-visual-acceptance/doc/ARCHITECTURE_DECISIONS_3.0.md) are now the normative product baseline.

**Explicit product exclusion:** no pedestrians, NPCs, crowds, autonomous human agents, civilian AI/schedules/services or NPC traffic. Do not design or implement their entities, APIs, schemas, configs or content. The world population consists of real connected players. Autonomous animal agents are also excluded pending separate explicit approval.

**Implementation stop gate:** do not start production feature implementation, destructive migrations or cross-repository integration until the complete specification is reviewed, all affected contracts are drafted and reviewed, architecture decisions and target hardware budgets are resolved, schema/golden-vector/compatibility tests pass, and the product owner explicitly approves and tags an immutable contract baseline. Until then, work is limited to inventory, specification, profiling, isolated experiments and non-committing tests. Existing feature phase order becomes executable only after this gate.


## Inventory and cleanup baseline 3.0
See [CLIENT Inventory](FORME_CLIENT_INVENTORY_3.0_RU.md) and [cross-project priority cleanup plan](FORME_PROJECT_INVENTORY_AND_CLEANUP_3.0_RU.md). P0 is exhaustive inventory/dependency mapping; only then proceed to approved, tested P1 removal slices. Do not bulk-delete XML. Protected features and rollback rules are defined in the cleanup plan.


## Binding project-state and login requirements (2026-12-29)
Use [Component Status Register 3.0](FORME_COMPONENT_STATUS_REGISTER_3.0_RU.md) and [Current Project Status](FORME_CURRENT_PROJECT_STATUS_3.0_RU.md) for all agent handovers. CLIENT settings reduction follows [Minimal Player Settings Policy](FORME_CLIENT_MINIMAL_SETTINGS_POLICY_3.0_RU.md). Login follows [Last Safe Location & World Spawn Contract](FORME_LAST_SAFE_LOCATION_AND_WORLD_SPAWN_3.0_RU.md): server-resolved last safe global location first; configured world spawn if no valid saved position. Do not mark complete before multi-session and runtime tests.


## Единая документация и статусы (29.12.2026)
Начальная точка для всех агентов — [FORME Documentation Index](FORME_DOCUMENTATION_INDEX_RU.md). Это единственная глобальная дорожная карта продукта; SERVER и OAR имеют только связанные с ней рабочие планы своих областей: [SERVER execution roadmap](https://github.com/FORME-TEAMS/FORME.SERVER/blob/fix/no-control-plane-runtime/doc/real-world/FORME_SERVER_EXECUTION_PLAN_RU.md) и [OAR production roadmap](https://github.com/FORME-TEAMS/FORME.OAR/blob/main/seq/ROADMAP_RU.md). Компонентный статус — [единый реестр](FORME_COMPONENT_STATUS_REGISTER_3.0_RU.md). Не создавать конкурирующие roadmap/status/backlog. Исторические отчёты и технические спецификации не являются активными планами. Для входа игрока действует [Last Safe Location & World Spawn Contract](FORME_LAST_SAFE_LOCATION_AND_WORLD_SPAWN_3.0_RU.md); настройки клиента ограничиваются [Minimal Player Settings Policy](FORME_CLIENT_MINIMAL_SETTINGS_POLICY_3.0_RU.md).
