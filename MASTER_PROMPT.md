# MASTER PROMPT — FORME.OAR | AAA NEXT-GEN GRAPHICS

**Статус:** обязательный межпроектный стандарт FORME.OAR, FORME.CLIENT и FORME.SERVER.  
**Приоритет:** обязателен для всех агентов, разработчиков, подрядчиков и автоматизированных рабочих процессов. При конфликте с локальными упрощёнными требованиями действует этот стандарт.

## 1. Главная цель

Создать открытый фотореалистичный игровой мир на основе реальных городов Brisbane и Gold Coast, Австралия. Минимальная целевая планка визуального качества — уровень GTA VI по опубликованным официальным демонстрационным материалам; стремиться превзойти его по детализации архитектуры, материалов, освещения, воды, растительности и городской среды. Использовать исключительно собственные разработки и ресурсы с подтверждёнными лицензиями. Мир должен восприниматься как современная Австралия, в которой игрок действительно находится.

## 2. Обязательные технические требования

| Параметр | Требование |
|---|---|
| Уровень графики | AAA Next-Gen; визуальная цель — GTA VI или выше |
| Масштаб мира | 1:1 |
| Единица измерения | 1 метр |
| Исходные текстуры | 8K, 8192 × 8192 |
| Ключевые объекты | До 16K при необходимости |
| Материалы | Physically Based Rendering (PBR) |
| Освещение | Dynamic Global Illumination |
| Отражения | Ray Tracing с качественными альтернативами на неподдерживаемом оборудовании |
| Тени | Динамические, контактные, мягкие |
| Геометрия | Высокополигональная с автоматической оптимизацией |
| Рельеф | Реальные LiDAR и DEM |
| Растительность | Трёхмерная, динамическая |
| Погода | Физически правдоподобная |
| Вода | Динамическая симуляция |
| Загрузка мира | Бесшовный стриминг |
| Целевая частота | 60+ FPS на согласованном целевом оборудовании |
| Разрешение | Поддержка 4K и HDR |

## 3. Архитектура и здания

Каждое значимое здание воспроизводить по реальному прототипу. Учитывать реальные архитектурные размеры; фасады и конструктивные особенности; балконы, перила, оконные рамы; толщину и физические свойства стекла; входные группы и автоматические двери; кондиционеры, вентиляцию, водостоки; крыши и техническое оборудование; видимые через окна интерьеры; отражения окружающих зданий; индивидуальное освещение помещений; загрязнения, потёртости и естественный износ. Запрещено сдавать простые геометрические объёмы с натянутыми фотографиями фасадов в качестве готовых зданий.

## 4. Текстуры и материалы

Для каждого материала создавать полноценный набор карт с учётом физических свойств: Base Color, Normal, Roughness, Metallic, Ambient Occlusion, Height, Displacement, Opacity, Emissive, Detail Normal, Micro Detail, Wetness Mask и Dirt Mask. Обязательны микродетализация, устранение заметной повторяемости текстур и реалистичная реакция материалов на освещение и погоду. На близком расстоянии должны различаться песчинки, трещины бетона, поры асфальта, царапины металла, пыль и капли воды. Запрещено выдавать искусственно увеличенные текстуры низкого разрешения за оригинальные 8K.

## 5. Океан, реки и пляжи

Океан — одна из главных визуальных особенностей FORME. Реализовать динамические волны различной высоты, физически правдоподобное движение воды, прибрежный прибой, образование и исчезновение морской пены, прозрачность в зависимости от глубины, подводную каустику, преломление света, отражения солнца и городской застройки, брызги и водяную пыль, приливы и отливы, реакцию воды на персонажей и транспорт, намокание и высыхание песка, следы ног и шин, деформацию рыхлого песка. Для Brisbane River создать отдельную модель воды с характерными цветом, течением и отражениями.

## 6. Растительность

Использовать реальные виды растений Queensland. Крупные деревья должны иметь детализированный ствол и объёмную кору, индивидуальную структуру ветвей, физически правдоподобное расположение листьев, просвечивание солнечного света, реакцию на ветер и дождь, естественные различия цвета, возраста и размеров. Пальмы, кустарники, газоны, дюны и прибрежная растительность должны формировать естественную экосистему.

## 7. Освещение и атмосфера

Реализовать динамическую систему среды: физически корректное положение солнца; реальные координаты Австралии; синхронизацию с серверным временем; рассветы и закаты; объёмные облака; атмосферное рассеивание; объёмный туман; солнечные лучи; контактные тени; непрямое освещение; ночное освещение небоскрёбов и рекламных конструкций; отражения городских огней на мокрых дорогах; реалистичную адаптацию экспозиции. Сохранять высокое визуальное качество в любое время суток.

## 8. Дороги и городская детализация

Детализировать разные типы асфальта, дорожную разметку с естественным износом, бордюры и тротуарную плитку, люки, ливневые решётки, светофоры, дорожные знаки, остановки, контактные сети трамваев, провода и опоры освещения, парковки и въезды в гаражи, ограждения и пандусы, уличную мебель, мусорные контейнеры, витрины и декоративные элементы. Каждая улица должна обладать индивидуальным характером.

## 9. Оптимизация

Предусмотреть LOD/HLOD, Virtual Texturing, Texture Streaming, Geometry Streaming, GPU Instancing, Occlusion Culling, динамическую плотность геометрии, асинхронную загрузку районов, предварительную загрузку по направлению движения, бесшовное перемещение между регионами, оптимизацию RAM/VRAM, масштабируемые настройки качества и Floating Origin для большого мира. Оригинальные материалы максимального качества сохранять в исходной библиотеке проекта.

## 10. Источники информации

Приоритетные источники: Queensland Government Spatial Data; Gold Coast Open Data; Brisbane City Council Open Data; Geoscience Australia; Digital Earth Australia; ELVIS Elevation Data; LiDAR Queensland; Translink; официальные архитектурные бюро; лицензированные фотограмметрические сканы; Poly Haven; ambientCG; собственные фотографии и измерения. Для каждого объекта фиксировать источник, координаты, размеры, лицензию, дату получения и степень точности.

## 11. Контроль качества

Каждый завершённый участок проверять: при ярком солнце, в пасмурную погоду, на рассвете, на закате, ночью, под сильным дождём и после дождя на мокрых поверхностях; с высоты человеческого роста, из автомобиля, с воздуха и крупным планом с расстояния 30 см. Предоставлять реальные рендеры разработанной сцены, сравнительные изображения с прототипами и результаты проверки производительности.

## 12. Критерии готовности объекта

Объект нельзя считать завершённым, пока не подтверждены реальные размеры и географическое положение; не завершена детальная геометрия; не подготовлены оригинальные текстуры 8K и PBR-материалы; не проверены дневное и ночное освещение и реакция на погоду; не подготовлены коллизии и LOD; не проверена производительность; не подтверждена работа в игровом клиенте; не пройдена визуальная приёмка.

## 13. Главное правило для всех агентов

Запрещено снижать целевое качество ради ускорения разработки. Если движок, клиент, сервер или формат хранения мира ограничивает достижение качества, зафиксировать ограничение, предложить техническое решение и включить его в дорожную карту. Не засчитывать прототипы, предварительную геометрию, концепт-арты и технические демонстрации как завершённую игровую графику. Все агенты обязаны продолжать работу по единому стандарту качества.

**Конечная цель:** фотореалистичный, живой, бесшовный открытый мир Brisbane и Gold Coast с графикой уровня GTA VI или выше. Это целевой критерий, а не утверждение о текущем достигнутом качестве. Все ограничения и компромиссы должны быть явно задокументированы; компромисс реализации не меняет целевую планку.


## 14. Clothing, hair, skin and fabric environmental simulation (mandatory)
Clothing and worn accessories are dynamic physical materials, not static textures. Rain, ocean water, swimming, sweat/ambient humidity and splashes must drive per-garment wetness state using material-specific absorption, saturation, runoff and drying parameters. Wet garments darken and change roughness/specular response, cling/fold/drape differently within physically safe limits, gain appropriate wet mass and respond differently to wind and motion. Drying depends on solar exposure, ambient temperature, humidity, wind, garment thickness, fabric type and shelter/interior conditions. Different layers dry at different rates; transitions are gradual and synchronized consistently between nearby clients. Salt residue, sand, mud, dust, dirt and wear may accumulate by contact/environment and require appropriate cleaning/removal interactions. Hair can become wet, clump into strands and change secondary motion; skin and footwear receive appropriate wetness/water effects. Use masks and material parameters, not a single global wet shader. Persist only meaningful long-lived state; simulate high-frequency detail locally. Acceptance: dry → rain-soaked → sheltered drying → sun/wind drying; ocean swim with salt/sand; multiple fabric types and layers; close-up visual captures in actual client; no clipping or unacceptable performance.


## 14. Dynamic clothing, hair and wearable material simulation — mandatory across CLIENT/SERVER/OAR
Clothing, footwear, hair and wearable accessories must react physically to rain, immersion, splashes, humidity, temperature, wind, sunlight and shelter. Each material/fabric/layer has its own absorption, saturation, runoff and drying parameters. Wet garments gradually darken and change roughness/specular response, gain appropriate wet mass and alter drape/secondary motion; different fabrics and layers must not share one generic wetness response. Drying depends on material thickness/type, solar exposure, temperature, humidity, wind and indoor/outdoor shelter. Hair can become wet, clump into strands and change motion. Salt residue, sand, mud, dirt and wear may accumulate through contact and have appropriate cleaning/removal behavior. CLIENT renders high-frequency cloth/hair/material response; SERVER synchronizes authoritative exposure and meaningful gameplay/persistent state; OAR/asset pipeline authors and validates physical material profiles and provenance. Do not treat a wet shader, a single scalar moisture value or a helper function as a complete system. Acceptance requires actual-client dry → rain-soaked → indoor/outdoor drying, ocean swim with salt/sand, different fabrics/layers, multi-client consistency, close-up captures and performance measurements.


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


# BINDING 3.0 SPECIFICATION & CONTRACT-FIRST GATE

This repository is governed by the [FORME.3D Real-World Product & Simulation Specification 3.0](https://github.com/FORME-TEAMS/FORME.CLIENT/blob/fix/forme-ui-visual-acceptance/doc/FORME_REAL_WORLD_SPEC_3.0_RU.md), [Cross-Repository Contract Register 3.0](https://github.com/FORME-TEAMS/FORME.CLIENT/blob/fix/forme-ui-visual-acceptance/doc/CROSS_REPO_CONTRACTS_3.0.md), [Feature Matrix 3.0](https://github.com/FORME-TEAMS/FORME.CLIENT/blob/fix/forme-ui-visual-acceptance/doc/FEATURE_MATRIX_3.0.md), [Acceptance Matrix 3.0](https://github.com/FORME-TEAMS/FORME.CLIENT/blob/fix/forme-ui-visual-acceptance/doc/ACCEPTANCE_MATRIX_3.0.md) and [Architecture Decisions 3.0](https://github.com/FORME-TEAMS/FORME.CLIENT/blob/fix/forme-ui-visual-acceptance/doc/ARCHITECTURE_DECISIONS_3.0.md). These are the binding product baseline; older documents are historical input where they conflict.

**Explicit exclusion: pedestrians and NPCs.** Do not design, scaffold, implement or schedule pedestrian NPCs, crowds, autonomous human agents, civilian AI/schedules/services or NPC traffic. The world population consists of real connected players. Do not introduce hidden NPC schemas, APIs, runtime flags or placeholder agents. Autonomous animal agents are also excluded pending separate explicit approval.

**Mandatory order:** (1) complete specification review; (2) draft and review every affected cross-repository contract; (3) resolve architecture decisions and target hardware budgets; (4) run contract/schema/golden-vector/compatibility tests; (5) obtain explicit product-owner approval and tag an immutable approved contract baseline; (6) only then begin implementation phases. Until that gate is passed, only inventory, documentation, profiling, isolated experiments and non-committing tests are allowed. Do not begin new production feature implementation, destructive migration or cross-repository integration based on draft contracts. Never invent unresolved interface details.


## Project inventory and cleanup baseline 3.0
The factual subsystem inventory is [FORME.CLIENT Inventory 3.0](doc/FORME_CLIENT_INVENTORY_3.0_RU.md). The binding first-priority cleanup register is [FORME Project Inventory & Priority Cleanup Plan 3.0](doc/FORME_PROJECT_INVENTORY_AND_CLEANUP_3.0_RU.md). Agents must use these as the starting baseline, update evidence/status when new facts are found, and complete exhaustive UI/settings/XML/registration/dependency inventory before deleting. No bulk XML removal. Protect Marketplace/FORME Shop, avatar editor, inventory, fitting room, social, creator tools, resource loading and world/physics foundations. Sidewalks/prom enades are world infrastructure, not NPCs.


## Component status and agent handover (mandatory)
Use `doc/FORME_COMPONENT_STATUS_REGISTER_3.0_RU.md` and `doc/FORME_CURRENT_PROJECT_STATUS_3.0_RU.md`. Every component has a stable ID and status. Every agent report must state what is DONE, what is VERIFIED with evidence, what is IN_PROGRESS, what remains, what is BLOCKED/UNKNOWN, next action, commit SHA and readiness estimate. Update the register in the same functional work package. Minimal settings follow `doc/FORME_CLIENT_MINIMAL_SETTINGS_POLICY_3.0_RU.md`; last-location restore follows `doc/FORME_LAST_SAFE_LOCATION_AND_WORLD_SPAWN_3.0_RU.md`.
