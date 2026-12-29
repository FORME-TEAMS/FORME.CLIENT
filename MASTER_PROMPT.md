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
