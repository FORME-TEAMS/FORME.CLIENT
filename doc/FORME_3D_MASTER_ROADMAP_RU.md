# FORME.3D — единая продуктовая архитектура и главная дорожная карта

**Версия:** 1.0  
**Дата:** 27.12.2026  
**Статус:** целевое направление; реализация требует поэтапной проверки.

## 1. Продуктовая цель

FORME.3D — самостоятельная многопользовательская социальная игра с большим бесшовным открытым миром.

Объединяем:
- масштаб, города, дороги, транспорт, природу и свободное перемещение по миру уровня современных open-world roleplay-игр (ориентир пользовательского опыта — Majestic);
- социальные функции, аватары, редактор внешности, одежду, гардероб, инвентарь, друзей, чаты, комнаты, эмоции, жесты и взаимодействия (ориентир социальных сценариев — 3DXChat);
- собственные сервер, сетевой протокол, игровые данные, визуальную систему, контент и бренд FORME.

Это ориентиры по пользовательским сценариям и качеству, а не копирование закрытого кода, протоколов, карт, моделей, текстур, интерфейсов или иных защищённых ресурсов сторонних продуктов.

## 2. Главный пользовательский сценарий

Игрок запускает FORME.CLIENT, входит в аккаунт и сразу попадает в живой мир. Он может пешком или на автомобиле перемещаться по дорогам между районами, городами и природными зонами без экранов загрузки и заметных остановок. В мире находятся другие игроки, транспорт и интерактивные объекты. Игрок общается, заводит друзей, посещает клубы и общественные места, использует свой аватар, одежду, инвентарь и сохранённые образы.

Социальная система не теряет функциональность из-за перехода на открытую карту. Открытый мир не ограничивается устаревшей концепцией отдельных пользовательских регионов.

## 3. Архитектурные принципы

1. **Один воспринимаемый мир.** Пользователь не управляет регионами и не видит границы технических симуляционных зон.
2. **Нет загрузочных экранов при обычном перемещении.** Статические данные основного мира устанавливаются локально вместе с клиентом/базовым пакетом мира. Ресурсы заранее подготавливаются и подгружаются с локального накопителя в фоне.
3. **Сервер авторитетен.** Позиции, владение, инвентарь, транспорт, физические взаимодействия, погода и социальные данные подтверждает сервер.
4. **Технические ячейки скрыты.** Сервер и клиент могут использовать spatial cells, streaming tiles, interest areas и simulation zones, но это внутренние механизмы, а не отдельные игровые регионы.
5. **Плавная непрерывность.** Передача симуляционной ответственности, LOD, коллайдеров и ресурсов не должна создавать скачки позиции, остановки автомобиля или потерю состояния.
6. **Социальные функции — ядро продукта.** Аватары, внешний вид, гардероб, инвентарь, друзья, чат, комнаты и права — обязательные части игры.
7. **Сначала доказательство, затем массовая миграция.** Любая замена движка, сетевого слоя или серверного runtime проходит вертикальный прототип и сравнительные измерения.
8. **Никаких фиктивных процентов готовности.** Документация, заглушки, генераторы и изолированные тесты не считаются готовой игровой функцией без интеграции и приёмки.

## 4. Целевая архитектура

### FORME.CLIENT
- нативная C++ оболочка и UI;
- игровой runtime и графический рендерер;
- world data index и локальные пакеты карты;
- асинхронный локальный world streaming и predictive prefetch;
- Terrain/Geometry/Texture LOD, HLOD, occlusion и culling;
- транспорт, управление, камера и клиентская интерполяция;
- визуализация аватаров, одежды, волос, аксессуаров и анимаций;
- социальные функции, чат, друзья, инвентарь, гардероб и комнаты;
- вода, атмосфера, облака, погода, сезоны и окружающий звук.

### FORME.SERVER
- аккаунты, аутентификация, сессии и присутствие;
- профили, друзья, группы, чат и социальные права;
- аватарные данные, одежда, инвентарь и владение предметами;
- авторитетный World Runtime с глобальной системой координат;
- spatial partitioning, interest management и непрерывная передача авторитета;
- серверная физика и взаимодействия;
- транспорт, владение автомобилями, посадка/высадка и трафик;
- авторитетное состояние времени и погоды;
- сохранение мира, объектов и пользовательских изменений;
- модерация, безопасность, Creator-инструменты и FORME Shop/Marketplace.

### FORME.OAR
- производство и хранение исходных материалов карты;
- единая глобальная география и координатная система;
- terrain, дороги, здания, интерьеры, растительность, материалы и метаданные;
- генераторы, валидаторы, тесты, лицензии и provenance;
- сборка локально устанавливаемых world data packages;
- OAR сохраняется как legacy/compatibility import-export путь на период миграции, но не является целевой моделью бесшовного мира.

## 5. Что сохраняем, адаптируем и выводим из продукта

### Сохраняем как продуктовые возможности
- аккаунты, авторизацию, профиль и безопасность;
- аватары, appearance, wearable/attachment, анимации и жесты;
- личный инвентарь, гардероб, сохранённые образы;
- друзья, группы, текстовый чат, уведомления и социальные сценарии;
- загрузку и кэш ресурсов, разрешённые пользовательские форматы;
- права создателя и инструменты авторства;
- FORME Shop и существующую marketplace-инфраструктуру до отдельного решения владельца;
- модерацию, баны, аудит и защиту данных.

### Адаптируем, не удаляя без замены
- региональную модель OpenSim → скрытые spatial/simulation cells;
- локальные координаты → глобальные координаты мира и origin rebasing;
- region crossing/teleport handoff → непрерывная передача физического и сетевого авторитета;
- parcel/region permissions → права на мировые зоны, здания, помещения и объекты;
- OAR region bundles → глобальный индекс и локальные world packages;
- существующую физику → проверка пригодности для транспорта, больших расстояний и непрерывных зон;
- viewer renderer → обязательный feasibility benchmark; сохранить пригодные системы аватаров/материалов/ресурсов, но не считать текущий renderer заранее достаточным для open world.

### Выводим из целевого продукта после проверки зависимостей
- отдельные игровые миры/регионы как основной пользовательский способ перемещения;
- обязательные загрузочные переходы между соседними областями;
- parcel-first пользовательские сценарии, не нужные открытому миру;
- устаревшие пользовательские панели и дублирующие legacy UI, уже исключённые согласованной очисткой;
- старые land sale/auction/land-holdings механики, ранее согласованные к удалению;
- неиспользуемые OpenSim/Firestorm функции, внешние интеграции и демонстрационные экраны после доказательства отсутствия зависимостей.

### Не включаем в базовый релиз без отдельного решения
- фермы, производство, промышленная экономика и сложные utility networks;
- симуляция животных и массовых NPC с автономными потребностями;
- полноценная экономика реального города и сложная система общественных служб;
- голосовая связь;
- произвольное исполнение пользовательского кода на сервере.

Это не запрет навсегда. Это защита базового продукта от расползания объёма. Транспорт, базовый городской трафик и интерактивные NPC могут войти в продукт после вертикального прототипа и определения реальной необходимости.

## 6. Главная дорожная карта

### Фаза 0 — аудит и фиксация фактов
Инвентаризировать клиентские подсистемы, серверные модули, протоколы, данные, форматы и зависимости. Для каждой функции отметить KEEP / ADAPT / RETIRE / DEFER. Зафиксировать базовые метрики сборки, FPS, frame time, загрузки ресурсов, CPU/GPU/VRAM/RAM, сетевого трафика и server tick. Проверить реальные возможности OpenSim region grid, физики и OAR.
**Выход:** подтверждённая карта зависимостей и список рисков. Код не удаляется по одному названию файла.

### Фаза 1 — техническая проверка open-world основы
Создать тестовую карту с дорогой, перекрёстком, городским кварталом, холмами и берегом. Проверить глобальные координаты, точность физики на больших расстояниях и origin rebasing. Проверить загрузку terrain/mesh/textures из локального пакета без сетевой загрузки во время поездки. Проверить непрерывное движение автомобиля через несколько внутренних ячеек. Сравнить текущий renderer/physics runtime с альтернативой; принять решение о сохранении, глубокой переработке или постепенной замене.
**Выход:** работающий прототип и документированное решение по engine path.

### Фаза 2 — единая география и World Data Pipeline
Утвердить единые мировые координаты, единицы, высоты и геодезические ограничения. Создать World Manifest, tile index, asset manifests и dependency graph. Собирать базовую карту в локально устанавливаемые пакеты с версиями и контрольными суммами. Поддержать обновления/дополнительные территории отдельными пакетами до запуска игры или в фоне с достаточным запасом.
**Выход:** воспроизводимый пакет карты, который клиент использует без постоянной загрузки геометрии из сети.

### Фаза 3 — клиентский Open World Runtime
Локальный streaming из SSD, predictive prefetch по скорости и маршруту, Terrain/Mesh/Texture LOD, HLOD, occlusion/distance culling. Фоновые потоки чтения/декодирования и безопасная передача ресурсов GPU. Асинхронная подготовка коллайдеров впереди транспортного средства. Управление памятью и приоритетами: дорога/коллайдеры > ближайшая сцена > дальние декорации.
**Выход:** стабильная поездка без blocking loads, пропавших дорог и коллайдеров.

### Фаза 4 — серверный World Runtime
Глобальные координаты, stable entity identity, spatial partitioning, скрытые simulation cells с непрерывной передачей authority, interest management, сохранение состояния независимо от внутренней ячейки, recovery после disconnect.
**Выход:** серверный мир не зависит от того, в какой технической ячейке находится объект.

### Фаза 5 — физика и транспорт
Модель автомобиля, колёса, подвеска, сцепление, торможение и столкновения. Серверный authority над автомобилем. Посадка/высадка, владение, хранение и восстановление. Передача автомобиля между simulation cells без телепортации/сброса скорости. Дороги, lane graph, перекрёстки, развязки, мосты и тоннели. Базовый AI-трафик только после подтверждения бюджета CPU.
**Выход:** длительная поездка и multiplayer acceptance без потери физического состояния.

### Фаза 6 — создание открытого мира
Производственная география и рельеф, дороги, дорожные объекты, городские кварталы, жилые зоны, общественные места и интерьеры, пригороды, леса, горы, побережья, растительность, материалы, освещение и LOD.
**Выход:** цельная карта, а не набор пустых tile или демонстрационных blockout.

### Фаза 7 — социальная система и аватары
Сохранить и завершить редактор внешности, аватарную модель, скелет, одежду, волосы, аксессуары и анимации. Инвентарь, гардероб, сохранённые образы, друзья, группы, чат, профили, эмоции, жесты, танцы и социальные взаимодействия. Посадка в транспорт и синхронизированные позы.
**Выход:** социальные сценарии работают в открытом мире и внутри помещений.

### Фаза 8 — окружение
Небо, атмосфера, солнце, луна, облака, океан, волны, пена, отражения, прозрачность, дождь, снег, туман, грозы, ветер, мокрые/заснеженные поверхности, время суток, климатические зоны и сезоны.
**Выход:** согласованная Environment Runtime.

### Фаза 9 — социальные места, комнаты и контент
Клубы, пляжи, отели, дома и общественные пространства. Комнаты и приватные зоны без устаревшего region-first UX. Интерактивные объекты, Creator tools, asset validation. Сохранить FORME Shop/Marketplace.
**Выход:** устойчивые социальные сценарии и безопасный контентный pipeline.

### Фаза 10 — масштаб, безопасность и релиз
Нагрузочные тесты по игрокам, автомобилям, объектам и активным областям. Потеря сети, reconnect, server restart, cell handoff и recovery. Anti-cheat, server authority, permissions, moderation, audit и security gates. Windows/macOS build acceptance, package integrity и update/rollback. Длительные тестовые поездки.
**Выход:** релизная готовность подтверждена реальными тестами, не только компиляцией.

## 7. Обязательные вертикальные приёмочные сценарии

1. Пеший игрок проходит через город, интерьер и улицу без сброса сессии.
2. Автомобиль 30 минут движется по непрерывному маршруту через город, шоссе, мост, лес и побережье.
3. Автомобиль пересекает много внутренних spatial cells без скачка позиции, скорости, физики или владения.
4. Второй клиент видит тот же транспорт и аватар с допустимой сетевой интерполяцией.
5. Игрок выходит из машины, открывает инвентарь, меняет образ и возвращается в мир.
6. Друзья общаются и встречаются в клубе/общественном месте.
7. Дождь/ночь/шторм синхронно меняют окружение обоих клиентов.
8. После disconnect/reconnect транспорт, аватар и владение восстанавливаются без дублирования.
9. Обновление world package не ломает сохранённые координаты, ID объектов и пользовательские данные.

## 8. Производительность и отсутствие подлагиваний

Нельзя обещать нулевые задержки без целевого оборудования и измерений. Требуется измеряемая цель:
- нет синхронной загрузки крупных ресурсов в render/game thread;
- нет пропуска физического покрытия дороги перед движущимся автомобилем;
- frame-time и server tick имеют установленный бюджет и телеметрию;
- заранее подготавливаются ближайшие дорожные сегменты, коллайдеры и junctions;
- streaming prioritizes direction, speed, braking distance and route;
- локальная загрузка мира не зависит от сетевого RTT;
- сетевые обновления динамических сущностей ограничены interest management;
- проверяются worst-case городские перекрёстки, дождь, трафик и несколько клиентов.

Точные FPS, tick rate, количество игроков и дистанции streaming фиксируются после benchmark на целевых машинах.

## 9. Управление миграцией и запрет опасного удаления

- Не удалять legacy-код только по названию или потому, что он относится к OpenSim.
- Сначала построить dependency map, тесты и замену.
- Не удалять аватары, inventory, wearable, chat, social, creator permissions, asset cache, authentication и FORME Shop/Marketplace.
- Не менять пользовательские форматы .world и .avatar без отдельного решения; третий формат остаётся неуточнённым. Не добавлять серверную поддержку FBX/OBJ/GLB/glTF.
- Не менять production DB, аккаунты, региональные данные и реальные пользовательские assets во время архитектурного аудита.
- Не вводить отдельный Control Plane.
- Каждое удаление сопровождается поиском ссылок, сборкой, регрессией и проверкой миграции данных.

## 10. Источники истины

- Этот документ — продуктовая цель и общая последовательность.
- FORME.CLIENT execution plan — клиентские задачи, код, тесты и acceptance.
- FORME.SERVER execution plan — серверные задачи, API, данные, миграция и acceptance.
- FORME.OAR world production plan — география, ресурсы, world packages и сборка.
- Технические спецификации, audit reports и test reports сохраняют доказательства уже выполненной работы; они не являются конкурирующими продуктовыми дорожными картами.

**Главный критерий:** FORME.3D реализован, когда игрок может бесшовно жить и перемещаться в большом открытом мире, пользоваться полноценной социальной системой и взаимодействовать с другими игроками без потери состояния.


## 11. Актуальные технические аудиты и общий контракт

- [Полный технический аудит клиента](FORME_CLIENT_FULL_TECHNICAL_AUDIT_RU.md).
- [Полный технический аудит сервера](https://github.com/FORME-TEAMS/FORME.SERVER/blob/fix/no-control-plane-runtime/doc/real-world/FORME_SERVER_FULL_TECHNICAL_AUDIT_RU.md).
- [Межрепозиторный контракт World Runtime](FORME_WORLD_RUNTIME_CROSS_REPO_CONTRACT_RU.md).

Ни одна фаза Open World не считается завершённой, пока P0 блокеры из обоих аудитов не закрыты сборками и вертикальными runtime-проверками.


## Обязательное расширение: реальная геометрия и visual acceptance

Цель рендерера и runtime — воспроизводить реальные Brisbane и Gold Coast, а не только демонстрировать абстрактную поддержку графических технологий. Обязательные стандарты: [MASTER_PROMPT.md](../../MASTER_PROMPT.md), [REAL_WORLD_FIDELITY.md](../../REAL_WORLD_FIDELITY.md), [GEOMETRY_QUALITY.md](../../GEOMETRY_QUALITY.md), [MATERIAL_TEXTURE_QUALITY.md](../../MATERIAL_TEXTURE_QUALITY.md), [VISUAL_ACCEPTANCE.md](../../VISUAL_ACCEPTANCE.md).

Добавить в клиентскую дорожную карту следующие gates:
- **R0 Renderer Capability Matrix:** фактически подтверждённые GPU API, shader model, GI, reflections/RT, shadows, HDR, texture formats, virtual/streaming textures, geometry streaming, async upload, instancing, occlusion и memory budgets. Для каждой функции — hardware, scene, capture, benchmark; неподтверждённое помечать NOT VERIFIED.
- **R1 Hero Asset Runtime:** загрузить из world package Story Bridge и Q1 Tower с полной геометрией/материалами; проверить реальные масштабы, силуэт, close-up детали и collision.
- **R2 Texture/Geometry Streaming:** доказать mip/UDIM/mesh LOD/HLOD без видимой пикселизации, blur, pop-in или блокирующей загрузки на повторяемом маршруте.
- **R3 Environment Fidelity:** дневной/ночной цикл, дождь, мокрые материалы, океан/река, береговой прибой, отражения и растительность; отделить server state от client rendering.
- **R4 In-Client Acceptance:** matched source/client captures, 30 cm/1 m/10 m, пеший и автомобильный ракурс, aerial, day/night/rain, FPS/1% low/frame time/RAM/VRAM/hitch metrics.
- **R5 District Scale-Out:** только после R1–R4 расширять карту на новые районы; не маскировать ограничения renderer низкодетализированными ассетами.

Только статус ACCEPTED в VISUAL_ACCEPTANCE.md засчитывается как завершение. Blender, offline render, концепт и наличие шейдера сами по себе не подтверждают игровое качество.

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
