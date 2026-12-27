# FORME.CLIENT — план перехода к социальному open-world клиенту

**Целевая концепция:** FORME.3D Master Roadmap  
**Рабочая ветка:** fix/forme-ui-visual-acceptance  
**Статус:** план миграции; этапы не считаются выполненными без проверок.

## 1. Роль клиента

FORME.CLIENT должен стать нативным игровым клиентом с бесшовным открытым миром уровня современных roleplay-игр и социальной системой FORME с аватарами, редактором внешности, одеждой, инвентарём, друзьями, чатами, комнатами и взаимодействиями.

## 2. Аудит существующей базы

### Сохранить
- Нативную C++ UI-систему и утверждённый визуальный язык FORME.
- Авторизацию, login/session lifecycle и подключение к FORME.SERVER.
- Рендеринг аватаров, скелет, appearance, attachments, анимации и жесты.
- Inventory model, личный инвентарь, fitting room, outfit links и asset cache.
- Друзей, профили, группы, диалоги, чат, уведомления.
- Камеру, управление, world picking, медиа и необходимые creator-инструменты.
- PBR/material/texture infrastructure, resource manager, audio и пригодные части текущего renderer.
- FORME Shop/Marketplace и все текущие связанные компоненты — до отдельного решения владельца.

### Адаптировать
- Legacy region viewer → World Runtime adapter и единая глобальная система координат.
- Region map → глобальная карта мира, маршруты и world index.
- Region crossing → seamless spatial-cell transition.
- Render pipeline → world streaming, LOD/HLOD, culling, asynchronous resource pipeline.
- Текущие water/sky shaders → новая Environment Runtime после benchmark.
- Avatar/network updates → устойчивые entity IDs, interpolation, interest management и reconnect.
- Vehicle support → полноценный транспортный runtime, если существующая реализация не обеспечивает физику и мультиплеер.

### Вывести после проверки зависимостей
- Старые UI/окна/маршруты функций, ранее согласованных к удалению.
- Land auction/sale/holdings и устаревшую parcel-commerce логику.
- Неиспользуемые Firestorm/Viewer пользовательские функции, не нужные входу, аватарам, социальным сценариям, инвентарю, миру, creator tools и marketplace.
- Дублирующие environment editor UI: ручное управление погодой/временем игроком не возвращать; визуализация серверной среды остаётся обязательной.
- Демонстрационные Home/Dashboard элементы: после входа игрок попадает сразу в мир.

Удаление выполняется по dependency graph, с поиском C++/XML/localization/assets/CMake/tests/runtime references. Нельзя удалять renderer, resource loaders или сетевые environment handlers только потому, что пользовательские настройки окружения уже удалены.

## 3. Критический архитектурный gate: пригодность текущего viewer

Текущая база содержит OpenGL/GLSL viewer renderer и существующие avatar/social/network systems. Нельзя заранее объявлять его достаточным для мира масштаба GTA-like open world.

### C0 — воспроизводимый baseline
- Полная сборка текущей ветки на поддерживаемых Windows/macOS targets.
- Базовые сцены и GPU/CPU/VRAM/RAM/frame-time measurements.
- Анализ threading, asset cache, texture upload, terrain/mesh pipeline, physics integration.
- Список renderer limitations и поддерживаемых GPU capabilities.

### C1 — open-world feasibility prototype
- Тестовый локальный world package: terrain, highway, junction, city block, coast.
- Глобальные координаты и floating origin/origin rebasing prototype.
- Background IO/decode/upload; запрет blocking asset loads в render/game thread.
- Terrain/mesh/texture LOD и HLOD.
- Асинхронная подготовка road collision ahead of vehicle.
- 30-minute continuous drive stress test.
- Сравнение текущего viewer renderer/physics с альтернативной архитектурой.

**Основание C1:** подготовлено чистое преобразование глобальных координат binary64 (метры, правая система X — восток, Y — север, Z — вверх) в локальные render binary32 после вычитания origin в binary64. Нечисловые/бесконечные входы и переполнение при вычитании либо выход разности за конечный диапазон float отклоняются; обычное округление float сохраняется. Advisory-порог строго больше 10 000 м в трёхмерном пространстве не выбирает origin, не меняет global coordinates, physics, IDs, authority или legacy region. Проверки включают golden T0306, отрицательные/предельные значения, nextafter и 16 641 сценарий для двух render origin. Интеграция в renderer, загрузка пакета и реальная поездка ещё не реализованы/не проверены.

**World Origin service (C-AUD-001, source):** single-owner attachment/incarnation и возрастающий frame sequence; начальный origin в global camera, далее strict C1 rebase >10 км. Полная value snapshot одной generation содержит камеру и до 65 536 render-only proxies с уникальными непрозрачными ID, рассчитанными из предоставленных global binary64 positions. Ошибочный/устаревший кадр сохраняет предыдущую snapshot; detach и повторное attach не допускают старый handle, отдельный opaque owner token исключает смешение разных экземпляров сервиса. Не меняет глобальное/физическое состояние, не подключён к legacy LLAgent/region, renderer или network; интеграция требует явного world context/новой runtime scene. Не является атомарным межпоточным сервисом. Отдельная C++ проверка: python3 -B tests/forme/check_world_origin.py.

**Связанный frame controller (C-AUD-001/C3, source):** single-owner контроллер принимает явную ожидаемую identity source-bootstrap (world/package/version/scope), проверяет её с сохранённой identity валидированного Index и владеет его копией. Один входной camera XYZ/proxy snapshot используется Origin service и tile plan (XY); гистерезис только из предыдущего принятого плана. Сначала полностью строится plan, затем Origin service принимает кадр, после успеха plan публикуется без бросающего перемещения; обе стадии отклонения сохраняют предыдущие sequence/generation/plan. Value snapshot содержит identity, origin и plan того же sequence; detach очищает оба, прежний handle недействителен. Базовый metadata-frame путь не выполняет IO, activation, geometry, renderer/legacy scene, network/physics/authority, не является playable runtime или межпоточной атомарностью. Проверка: python3 -B tests/forme/check_world_frame.py.

**Decision gate:** если текущий renderer/physics не проходит измеримые критерии, разработать отдельный FORME World Runtime/renderer и переносить пригодные avatar/social/inventory/network systems через адаптеры. Не начинать тотальную перепись без доказательства.

## 4. Этапы

### C2 — World Package Runtime
- Signed/versioned manifest, world coordinate index, tile dependency graph.
- Установка базового пакета мира вместе с клиентом или отдельным обязательным локальным пакетом.
- Дополнительные world packs устанавливаются/обновляются до игры или фоново с запасом.
- Во время обычной поездки не загружать базовую геометрию мира по сети.
- Проверка checksum, rollback и несовместимых версий.

**Основание C2:** типизированная проверка согласованности координатных метаданных v1 source-bootstrap и пространственного индекса; поиск только объявленных тайлов по полуоткрытым XY-границам. Не читает JSON/файлы, не проверяет hashes/signatures и не допускает runtime-world. Статус тайла — исходные метаданные, не readiness. Ограничения: Tyyxx до 100×100, 16384 файловых идентификатора длиной до 512 байт, точные binary64 границы при размере 128..floor(2^53/100) метров; действующий ENU-профиль/threshold C1. Проверка JSON, package integrity и runtime загрузка остаются отдельными этапами.

**Декодирование C2 (source):** ограниченный парсер двух предоставленных UTF-8 JSON текстов на штатном Boost.JSON 1.90; SAX проверяет decoded duplicate keys до DOM, размер 32 MiB/документ, глубина 16, объект 32, массив 16 384, ключ 64 и строка 512 байт, число 128 байт, общий бюджет 1 000 000 событий начала контейнера, завершённого ключа или скалярного значения (не всех callback); оба прохода используют number_precision::precise для согласованного binary64 округления. Затем точные v1 поля и типы проецируются в существующий Index; integer-поля требуют целых JSON-токенов. Никаких файлов, сети или проверки хешей; дополнительные метаданные проверяются по форме, не являются доказательством целостности. Source-bootstrap не является runtime-world. Отдельная проверка: `python3 -B tests/forme/check_world_package_json.py` (с уже установленными Boost.JSON 1.90 headers, `BOOST_INCLUDE_DIR` при необходимости). Локальная компиляция ожидает этой зависимости.

**Проверка содержимого C2:** штатный OpenSSL EVP SHA-256 сверяет предоставленные буферы с заявленной инвентаризацией (до 16 384 файлов, 32 MiB/файл, 256 MiB суммарно), исключая сам world/world.manifest.json. Проверяется точное множество имён и отсутствие дубликатов; совпадение не подтверждает канонический hash манифеста или подпись. Независимая сверка active metadata требует точного source-bootstrap package_id/version/заявленного hash и относительного layout packages/<id>/<version>. Ни один путь не открывается и пакет не активируется. Отдельная проверка: python3 -B tests/forme/check_world_package_integrity.py (C++20 и OpenSSL dev). Подключение JSON-метаданных, безопасное чтение с диска и runtime-world остаются отдельными этапами.

**Локальная проверка C2 (POSIX):** отдельный read-only helper принимает явно переданный уже открытый дескриптор эксклюзивно контролируемого каталога текущего UID (не путь и не active.json). Проверяет точный наблюдаемый инвентарь файлов, ограниченные глубину16/записи32768/размеры, обычные файлы без hardlinks, открытие относительно удерживаемых directory FD с O_NOFOLLOW, UID/mode и st_dev. Вложенный world/world.manifest.json обязателен как обычный файл, но не читается и не проверяется; переданные декларации сверяются существующим SHA-256 helper. Не выбирает установленный пакет/каталог, не активирует, не проверяет подпись или manifest hash. Требует отсутствие конкурентной модификации тем же UID/администратором и исключительного контроля каталога (не атомарное доказательство против враждебной гонки; UID/mode не заменяют полный ACL-аудит; одинаковый st_dev не доказывает отсутствие bind mounts или других mount aliases, каталог должен не содержать таких вложенных монтирований). Windows fail closed, отдельный handle-relative no-reparse reader ещё не реализован. Отдельная проверка: python3 -B tests/forme/check_world_package_directory.py на POSIX с OpenSSL dev; только сгенерированные временные fixtures.

**Сквозной source-bootstrap smoke:** отдельный tests/forme/check_world_package_crossrepo.py --oar-root <explicit source export> проверяет 15 pinned Git blobs OAR 6d5e78657d36da6334739153afdb8c84b7e5cb9b, копирует только их в новый временный каталог, реально запускает штатный builder/verify/installer/verify-installed. Клиентский C++ POSIX FD reader сверяет фактический инвентарь и active pointer metadata, затем контроллер frame работает с двумя typed tiles, все координатные поля которых проверены Python на соответствие pinned данным; повреждение фиксированного временного файла отклоняется, восстановленный пакет повторно проверяется. Это source-export verification, не доказательство локального Git HEAD; Python fixture bridge не является native Boost JSON decoder. Не проверяет подписанный manifest, постоянную установку, actual runtime scene/geometry или игровую готовность. Нужны POSIX, C++20, OpenSSL dev и установленный jsonschema; по умолчанию preflight не запускает этот crossrepo smoke.

**Локальный результат 27.12.2026:** реальные штатные build/verify/install/verify-installed прошли, JSON Schema validator 4.26.0, GCC 14.2 / OpenSSL 3.5.10. Проверены 15 закреплённых source blobs и 11 файлов содержимого. SHA-256 архива `818482aa1e23eaae2aaa4782a112cdf61116a4081fd6a64a90b455098b7e2da3`, manifest hash `1426f951617fb7de47dada173467b9e70928d0cbd61b19e9a21efd58913ff3ec`; нативная проверка содержимого отклонила повреждение и прошла после восстановления, два typed tile кадра проверены. RuntimeReady=false; Boost JSON и игровой рендерер не исполнялись.

### C3 — локальный World Streaming
- Predictive prefetch по скорости, направлению и маршруту.
- Terrain LOD, mesh LOD, HLOD, texture mip streaming.
- Asynchronous IO/decode/upload и memory budget.
- Road/bridge/tunnel geometry и collision имеют приоритет.
- Graceful fallback при медленном накопителе или нехватке памяти.

**Основание C3:** детерминированный metadata-план выбора объявленных тайлов по global XY камеры и скорости. Явные параметры horizon 0..60 с, enter/exit radius (exit≥enter), budget 1..10000; консервативный swept AABB, не точная траектория или тормозной путь. Приоритеты: текущий полуоткрытый tile, ближайшие в enter radius, прогнозируемый коридор, предыдущие в exit radius от прогнозируемого swept AABB; затем расстояния и ID, ограничение числа. Гистерезис даёт право остаться кандидатом, но не гарантирует сохранение при переполнении бюджета. Отсутствие тайла не означает отсутствие геометрии, статусы source-bootstrap не readiness. Нет чтения ресурсов, сетевых запросов, коллайдеров, render/scene integration или обещания производительности. Отдельная чистая C++ проверка: python3 -B tests/forme/check_world_tile_plan.py.

**Terrain source geometry (C3/C4):** декодирование предоставленных OAR RAW32 IEEE-754 float32 little-endian, строки юг→север, столбцы запад→восток; только профиль 1024×1024 м, N 256..4096 кратно 256, точный размер N²×4, конечные высоты в Z bounds валидированного Index. Mesh stride сохраняет 0 и N−1, global binary64 XY по шагу 1024/(N−1), точные края, CCW +Z треугольники; до 1 048 576 вершин и 6 291 456 индексов. Совпадающие исходные граничные образцы дают одинаковые края при одинаковом resolution/stride, смешанное LOD stitching, normals/materials/collision и renderer не реализованы. Нет IO/activation/network. Чистый synthetic test: `python3 -B tests/forme/check_world_terrain.py`; optional `--t0102-raw32 <явно предоставленный generated test artifact>` проверяет только pinned SHA-256 e98c0b505c4b1cb6a5bdef49b0466e2f3a073b715d856f435d3d4db952e58cce, не игровой ресурс. Source-bootstrap не включает RAW32 и не runtime-ready. Фактически пройдена отдельная C++ проверка синтетических данных и созданного FORME.OAR T0102 RAW32 1024²; полная сборка viewer и игровой renderer не проверены.

**Controller-owned generated RAW32 retention (C3/C4):** `Frame::Controller` принимает явные bytes, resolution и ожидаемый SHA-256 от вызывающего кода только для выбранного тайла текущего принятого attachment/sequence. Повторно использует OpenSSL `contentsMatch` для одного инертного имени и `Heightfield::decode` с принадлежащим контроллеру Index. Это generated source, НЕ файл подтверждённого source-bootstrap inventory и НЕ подпись. Неизменные digest/resolution pins сохраняются до detach, в том числе после eviction; несовместимая подмена отвергается. Резидентный бюджет 16 тайлов / 64 MiB логических декодированных samples (32 MiB/переданный файл по существующему helper). Только успешный новый frame удаляет samples больше не выбранных тайлов, retained tiles переживают rebase; ранее отклонённый кадр не меняет cache. Detach очищает metadata и samples. Возвращаются независимые копии по текущему owner/sequence/tile/digest/resolution; память копий, входных буферов и container overhead вне бюджета, копии не являются frame-bound renderer packets и не отзываются. Проверка: `python3 -B tests/forme/check_world_terrain_sources.py` отдельно с OpenSSL dev; фактически GCC14.2 C++20 -Werror + OpenSSL 3.5.10 synthetic PASS: текущий Frame, оба rollback, digest/immutable reload, eviction/rebase, реальные tile/byte limits и existing RAW32 C4 attributes. Повторно PASS отдельные существующие frame, package integrity и mixed-LOD attributes tests. Основной preflight по-прежнему не требует OpenSSL dev; полная native сборка не подтверждена. Нет IO/activation, trust, GL, загрузчика или gameplay runtime.

**Cache → RAW32 C4 (C3/C4):** opt-in `ForMeWorldTerrainAttributes::buildCachedRawLod` строит уже существующий frame-bound AttributedPacket из текущего Controller, явно переданных attachment/sequence, digest/resolution/stride центра и четырёх необязательных соседей W/E/S/N. Снимок берётся только из текущего контроллера; каждый указанный сосед должен быть точным выбранным смежным тайлом и иметь resident source с совпадающим pin. Нет скрытого fallback (пропущенный edge означает прежнюю one-sided политику), несовместимые явные соседи отклоняются. Не более пяти различных копий Heightfield, суммарно до 64 MiB логических samples из resident cache; временные source copies и указатели уничтожаются по возврату. Отдельно ограниченные существующие mesh/projection buffers, snapshot и overhead не входят в лимит source copies. Возвращаемый packet сохраняет существующую frame identity и требует matchesFrame перед будущим использованием. Это не package trust, material binding, renderer activation, GL или collision. Проверка: расширена существующая `python3 -B tests/forme/check_world_terrain_sources.py` с OpenSSL dev. Фактически GCC14.2 C++20 -Werror/OpenSSL 3.5.10 PASS: точный паритет direct/cached arrays, reciprocal mixed anchors, отсутствующие/неверные pins, несовпадающий shared border при валидных pins, both-stage rollback, rebase/eviction и две 2816² source copies. Повторно PASS standalone mixed-LOD attributes и frame tests без libcrypto. Полная native сборка не проверена.

### C4 — бесшовный World Renderer

**Road ribbon source projection (C3/C4):** typed supplied OAR v1 `draft-road-ribbon-source-geometry` with ROAD-* ID, world global metres and authored UV U=0/1, V chainage metres; exact two vertices/station, increasing chainage from 0, canonical CCW XY triangles [a,b,c]/[b,d,c] and finite bounded global XYZ. Whole source validated even for an explicit contiguous section interval; no more than 32767 stations (65534 vertices, U16), each section XY AABB span ≤128m (actual generated ROAD-COAST-01 maximum 28.795m), global XY in [0,102400) under existing 1024m tile profile, |Z|≤1e6m, V≤1e7m. Selected tiles must cover conservative section XY AABB with inclusive maximum (a section ending exactly at tile boundary also requires the tile at that maximum); no clipping or auto selection. Only chosen interval projected to existing render origin via binary64 subtraction/F32; reject XY winding collapse and chainage collapse after narrowing, retain source chainage (not renormalized), generate local U16 triangle indices. Packet bound to Frame identity/attachment/sequence/generation/origin and required selected tile set; matchesFrame before future use. No hidden IO, trusted manifest, native JSON parser, materials/GL, collision or activation. Test `python3 -B tests/forme/check_world_road_projection.py` and optional explicit `--coast-strip <generated artifact>` pinned SHA bb181101753bbb3f24f3308098d5759c695035f607649705df58ae87de328d7d (Python typed fixture bridge only). Фактически GCC14.2 C++20 -Werror synthetic + реальный generated OAR SHA-pinned artifact PASS: 770 stations / 1538 triangles, полный ribbon и interval 200 sections, rebase, U16 max/boundaries, selected coverage и invalid topology/UV/F32 collapse. Default synthetic test и прежний frame test отдельно PASS. Shoulder strips added as complementary source stage below; no readiness claim.

**Road shoulders source projection (C3/C4):** `projectShoulders` принимает отдельно типизированные OAR v1 `draft-road-shoulder-source-geometry`, обе стороны left outer/inner и right inner/outer и исходную валидированную ribbon. Проверяет точные XYZ/chainage/road vertex index внутренних границ, наружные role/tile ID по XY и offset=innerZ−outerZ, Z0..1200, authoring offset≤20m и объявленный max. Ширина3m — номинальный параметр, не измеренная ширина miter. Все четыре точки поперечного сечения коллинеарны с OAR EPS_AREA=1e-7 и строго упорядочены, все shoulder quads выпуклы CCW с каноническими triangles. Заявленный source-strip SHA сравнивается только с явным ожидаемым текстом, НЕ доказательство hash/signature/trust. Собственных UV в OAR плечах нет: выводится явно derived U0/1 слева→направо на каждой стороне и V точной исходной road chainage. Общая geometry validation/explicit interval frame projection сохраняет прежний ribbon API; выход различает Ribbon/LeftShoulder/RightShoulder, обе стороны возвращаются только после успеха каждой, до двух bounded arrays по 65534 vertices, selected AABB coverage, U16 и F32 noncollapse. Это не проверка фактического terrain sampling, общей глобальной self-intersection, trusted package, native JSON, GL, collision или активации. Проверка: существующий `check_world_road_projection.py` + `--coast-strip <pinned artifact> --shoulders <pinned artifact>` SHA 899c5bf713a69e3c4cf734b6c45706430f322b50404c9a727582a82918a76ec3, Python typed bridge only. Фактически GCC14.2 C++20 -Werror synthetic + обе реальные generated SHA-pinned OAR fixtures PASS: 770 stations / 1540 внутренних совпадающих anchors / 3076 shoulder triangles, полная и 200-section interval projection, rebase. Регенерация из восьми pinned blobs OAR dfeeb9af и 9 реально используемых RAW32 (32-bit samples, по 4194304 bytes, exact SHA/finite extrema) воспроизвела оба прежних artifact SHA. Conservative shoulder AABB coverage требует 10 selected tiles (дополнительный T0006 относительно 9 RAW32 sampled tiles), а ribbon только 8; отсутствие T0106 или T0006 отклоняет pair без влияния на ribbon. Native runtime не проверен.

**Native road CPU staging (C3/C4):** `ForMeWorldRoadNative::Stage` move-only, отдельно от terrain. `buildRibbon` принимает только явно переданную ribbon; `buildCorridor` требует успеха существующих typed `project` и `projectShoulders` на одном frame/interval, возвращает только полный набор `[Ribbon,LeftShoulder,RightShoulder]`, не fallback. Приватный converter принимает только валидированные результаты, сверяет kind/order, frame binding каждого surface, road ID/interval/counts. Конвертация в штатные aligned LLVector4a positions (w=0), LLVector2 authored/derived UV, U16 indices; освобождает backing storage прежних CPU positions/UV, переносит indices; каждая поверхность хранит только небольшую packet metadata и typed vectors. `matchesFrame` проверяет все surfaces, включая дополнительные selected tile coverage плеч; moved-from Stage пуст. Нативный TUT target `INTEGRATION_TEST_formeworldroadnative` подготовлен с фактическими LL types для паритета всех lanes/UV/indices, alignment, kind/identity/interval, exact linked anchors, malformed pin/source, missing shoulder-only tile (ribbon still works), move/owner/rebase. Нет native normals/tangents/materials, VBO/GL/drawable, collision, package trust или activation; Фактически повторно GCC14.2 C++20 -Werror PASS portable synthetic + обе реальные SHA-pinned OAR fixtures (770 stations, 1538 ribbon / 3076 shoulders triangles, exact boundaries, interval/rebase); это не native test. Полная native сборка/TUT не подтверждены (CMake/GLM/Boost/tracy отсутствуют в доступной среде).

**Opt-in road shading basis (C3/C4):** существующие geometry-only `project`, `projectShoulders`, `Stage::buildRibbon`, `Stage::buildCorridor` сохраняют прежнее поведение (basis arrays пусты). Новые `projectAttributed` / `projectAttributedShoulders` и `Stage::buildAttributedRibbon` / `Stage::buildAttributedCorridor` требуют конечный согласованный basis для каждого выбранного vertex. Нормаль — сумма ориентированных векторных площадей всех incident canonical triangles из полной исходной поверхности (включая соседние секции за границей интервала); tangent — поперечная authored U хорда станции, ортогонально спроецированная на normal plane. Binary64 global XYZ, затем F32 с проверкой unit/orthogonality/upward normal и положительной ориентации `cross(N,T)` относительно взвешенного по площади increasing-V направления (сумма нормализованных longitudinal chords); tangent.w=+1 следует существующей native convention (`llvolume.cpp` uses sign of dot(cross(N,T), V derivative)), это не MikkTSpace. При вырожденном/несогласованном basis новый builder возвращает отказ, без изменения старых builders. Каждая поверхность имеет собственные normals/tangents (без выдуманной smooth seam между ribbon/shoulders); равные source vertices внутри одной поверхности имеют побайтно одинаковый F32 basis при contiguous subinterval/rebase. Native typed arrays LLVector4a normal.w=0, tangent.w=+1; приватный converter сохраняет transactional corridor из трёх поверхностей и освобождает исходные backing arrays. Фактически GCC14.2 C++20 -Werror synthetic + обе реальные SHA-pinned OAR fixtures PASS: 1 540 ribbon и 3 080 shoulder basis, independent full-triangle accumulation and handedness oracle, nonplanar interval boundaries, rebase, U16 max 65 534 vertices; extreme-twist geometry проходит old builder, но отклоняется opt-in basis builder. Native TUT дополнен actual typed parity/alignment/W lanes, interval/rebase/move и invalid corridor checks, не компилировался/не запускался (CMake/GLM/Boost/tracy отсутствуют). Material/GL/renderer activation, collision, game acceptance и native build остаются открытыми.

**Opt-in decorative road coverage (C3/C4, OAR W2):** точный typed v1 `ForMeWorldRoadPaint::Profile` из авторского OAR `draft-road-paint-source-geometry`: canonical ROAD-COAST-01 strip, matching road/coordinates, число исходных граней, три упорядоченных band и их ID / material ID / U bounds / dash metadata, declared source-strip SHA совпадает с явно переданным expected SHA text (это не authenticated package/source proof). Дополнительно ограничены producer coordinates 0…8192 / Z 0…1200, ≤2048 stations, chainage ≤20000 м и шаг ≤128 м. Не потребляем coplanar overlay triangles: вместо них `build` возвращает исходный attributed ribbon и один bounded linear RG8 coverage mask (R=two continuous edge accents, G=centre dashed accent) либо отказ. U=0…1, V=source horizontal chainage; U bands .045–.055 / .495–.505 / .945–.955, центральный V on 4m/period 10m. Процедурный integer box intersection в U-thousandths и V-period-tenths, exact texel averages с round-half-up U8 quantization; resolution power-of-two 16…1024 по обеим осям, max 2 MiB. Row zero начинается с фазы 0; целевой будущий sampler U clamp / V=authored V divided by 10 repeated, channels linear coverage (не sRGB). Никакого GPU sampler, texture/material binding, mip/filtering или decal draw пока нет. ID edge/centre — авторские ссылки, не реальные материалы. `Stage::buildPaintedRibbon` / `Stage::buildPaintedCorridor` явно сохраняют этот mask только на ribbon, старые Stage paths возвращают no mask; painted corridor по-прежнему требует все три attributed source surfaces на одном frame/interval; перенос владения убирает mask у moved-from Stage. Нет дополнительной overlay mesh/слiver triangle discretization, не заявляем rendered result или z-fighting acceptance. Фактически восстановлены только канонические OAR coast-strip SHA bb181101753bbb3f24f3308098d5759c695035f607649705df58ae87de328d7d и markings SHA c26367a54b3b349b3c73d4d7916cce115a8dd7fe0af9d9a9ffcbc8755b1d6991 (3 412 512 байт, 8736 source triangles); independent Python UV area/period check каждого source triangle PASS. GCC14.2 C++20 -Werror synthetic + real pinned coast/markings PASS: 256×128 mask 65 536 bytes, SHA-256 896d22202f717bd1c23748c087c5edf15ded52189e4ff02e221cdb5607f2bd3d, exact independent Fraction oracle, min/max mask dimensions, per-texel quantization, source metadata failures, interval/rebase/stale selection. Тест `python3 -B tests/forme/check_world_road_projection.py --coast-strip <path> --markings <path>`; реальные shoulder artifacts в этой среде не восстанавливались, synthetic shoulder regressions PASS. Native TUT fixture дополнен painted ownership/reference/invalid profile/missing shoulder-only selected tile/rebase, но native compile/TUT не выполнялись (CMake/GLM/Boost/tracy отсутствуют). GL, actual materials, collision, game acceptance, runtime packages остаются открытыми.
- Global coordinates и floating origin.
- Terrain stitching, seamless material/normal/height boundaries.
- Occlusion/distance culling, impostors и дальние городские HLOD.
- Стабильные тени, освещение и материалы при смене LOD.
- Визуальная приёмка на длинном маршруте.

**CPU terrain projection (C4):** отдельный адаптер принимает complete source Mesh и Frame snapshot с выбранным тайлом, проверяет exact grid/топологию/XY-границы, проецирует global binary64 positions в origin-relative F32 и отклоняет collapse/overflow. Делит сетку до 1024×1024 на блоки максимум 255×255 вершин с U16 indices и общими границами (до 25 блоков, 1 056 784 позиций после дублирования, суммарные треугольники неизменны). Пакет связывает identity, opaque owner attachment, frame sequence, origin generation и tile bounds; соответствие текущему кадру проверяется `matchesFrame`. Типы соответствуют CPU позициям/индексам LLVertexBuffer, но это не drawable, не вызовы LLVOSurfacePatch/LLDrawPoolTerrain, не GL upload, normals/materials/collision или actual renderer integration. Проверка: `python3 -B tests/forme/check_world_terrain_projection.py`.

**CPU terrain attributes (C4):** вычисление unit +Z normals по finite slopes глобальной сетки (central differences внутри, one-sided на границе без соседа); явно переданные same-resolution/stride neighbor strips проверяют точный shared XYZ, adjacent TileId и inward XY. Reciprocal согласованные strips дают одинаковые normals внутри общего края; совпадение углов дополнительно требует одинаковой transverse derivative/boundary policy и согласованных ортогональных соседних samples. Тест отдельно проверяет угол с двумя edge sets. Смешанные LOD, отсутствующие/несогласованные соседи и сложные геометрические стыки не считаются исправленными. World-repeat UV используют явный постоянный global XY origin и metres_per_repeat, binary64→F32 с проверкой overflow/collapse, не render origin; это НЕ штатные legacy tex0 ownership/tex1 composition. Атрибуты вычисляются один раз по source grid и дублируются в CPU U16 chunks с прежней frame identity. Нет material/shader/GL upload/drawable/renderer/collision. Synthetic test: `python3 -B tests/forme/check_world_terrain_attributes.py`; optional `--t0102-raw32` и `--t0103-raw32` только явно переданные pinned generated SHA test artifacts. Фактически C++ standalone проверка синтетических данных и двух исходных RAW32 T0102/T0103 прошла: 17 общих LOD-отсчётов (stride 64) дали идентичные normals/UV, включая углы с одинаковой поперечной политикой; реальный рендер не проверен.

**CPU tangent basis (C4):** в существующих BatchAttributes один F32 tangent (xyz,w) на вершину для world-repeat UV: smooth heightfield +U east, +V north, T=(N.z,0,-N.x)/hypot(N.x,N.z), w=+1. Проверяются конечность, unit normal/tangent/bitangent, ортогональность и положительное направление reconstructed bitangent north. Tangents вычисляются один раз по source grid и дублируются в те же CPU chunks; reciprocal seam, matched corner и смена render origin сохраняют basis. Это не triangle-averaged legacy/Mikk, не применение legacy tex0/tex1 и не actual LLVertexBuffer/GL upload или материал. Фактически тот же standalone C++ test прошёл на синтетических данных и двух закреплённых RAW32 T0102/T0103: все 17 LOD-граничных отсчётов дали одинаковые tangent/normal/UV. Реальный renderer не подключён.

**Native CPU terrain staging (C4):** `formeworldterrainnative.cpp/.h` включены в реальные исходники newview, используют штатные LLVector4a (position/normal w=0, tangent w сохранён), LLVector2 world-repeat UV и U16 indices с явным конструированием скаляров и проверяемым alignment. Move-only Stage строится исключительно через существующий validated Mesh/Frame/Attributes pipeline, сохраняет profile/neighbor flags и frame owner/sequence/generation; исходные CPU batch arrays освобождаются после конвертации. Соответствие frame проверяется перед будущим использованием. Это не создание LLVertexBuffer, не legacy terrain tex0/tex1, не drawable/material/shader/GL upload и не runtime activation. Подготовлен native regression `INTEGRATION_TEST_formeworldterrainnative` при LL_TESTS (паритет всех lanes/indices, alignment, move, invalid mesh/profile, другой owner и rebase); полная нативная сборка и выполнение теста пока не подтверждены.

**Nested LOD source seam (C3/C4):** `formeworldterrainlod.h` строит новую fine Mesh из существующего Heightfield и явно переданных coarse соседей (та же RAW32 resolution, stride кратен и строго больше fine, exact adjacent tile/bounds). Сравнивается каждый отсчёт общего полного RAW32-края, даже не представленный в выбранных LOD. Внутренние точки fine-края получают линейную высоту между неизменными coarse anchors по глобальным XY; углы, XY, индексы и внутренности fine mesh сохраняются. Несовместимый сосед отклоняет весь результат; сырой рельеф не изменяется. Результат совместим с существующими frame-bound CPU projection/attributes с локальными one-sided normals. Это source geometry conformance, не T-junction topology stitching, mixed-LOD normals, проверка GPU rounding, collision, runtime activation или доказательство доверенности соседнего пакета. Проверка: `python3 -B tests/forme/check_world_terrain_lod.py`, фактически отдельная C++20 синтетическая проверка четырёх краёв, anchors, rollback и существующего CPU pipeline прошла (GCC, -Wall -Wextra -Werror). Optional T0102/T0103 только SHA-pinned generated fixtures, не запускались в этой среде.

**RAW32 anchor basis (C3/C4):** opt-in `ForMeWorldTerrainAttributes::buildRawLod` использует переданные Heightfields и выбранные соседние strides (равный, finer или coarser при вложенности). Проверяется весь общий исходный RAW32 край, точная соседняя геометрия и вместе строится conformed Mesh; normals/tangents вычисляются по фиксированному RAW32 stencil в один исходный отсчёт, независимо от mesh stride и render origin. Это shading basis исходного RAW32 (`BasisSource::RawSampleSlope`), не производная изменённой conformed поверхности. Совпадающие reciprocal coarse/fine anchors имеют одинаковые normal/tangent/UV, углы требуют одинаковой поперечной политики и совместимых ортогональных соседей. Не гарантируется совпадение интерполированных coarse normals между anchors, отсутствует решение T-junction topology/GPU/collision. Существующий `build` остаётся mesh-slope mode с прежними проверками и поведением; chunk staging общий, native Stage/GL не расширены. Проверка: `python3 -B tests/forme/check_world_terrain_lod_attributes.py`. Фактически GCC14.2 C++20 -Werror synthetic reciprocal anchor/corner/raw derivative/rejection/chunk/rebase PASS; также предыдущие отдельные LOD conformance, attributes и projection synthetic tests PASS. Optional real RAW32 pins не запускались в этой среде.

**Native RAW32 LOD staging (C3/C4):** opt-in `ForMeWorldTerrainNative::Stage::buildRawLod` получает исходные Heightfields и выбранные strides, вызывает существующую `ForMeWorldTerrainAttributes::buildRawLod` и передаёт исключительно её валидированный результат в общий приватный native converter. Сохраняются move-only владение, frame owner/sequence/generation, профиль, neighbor flags и явный `BasisSource` (RawSampleSlope или прежний MeshSlope). Обе ветки используют одинаковые штатные LLVector4a/LLVector2/U16 без GL, создания VBO, draw call, material binding или runtime activation. Подготовлен дополнительный native TUT `test<2>` для паритета всех native lanes/индексов, reciprocal смешанных anchors, default MeshSlope, invalid stride/profile, move/rebase. Native compile/TUT execution не подтверждены (в доступной Linux-среде отсутствуют CMake/GLM/Boost/tracy); повторно фактически PASS три отдельные GCC14.2 C++20 -Werror synthetic source tests: RAW mixed-LOD basis, nested LOD conformance, прежние terrain attributes. Это не выполнение native stage.

**Native cache → RAW32 staging (C3/C4):** `Stage::buildCachedRawLod` вызывает только существующий валидированный Controller/cache/RAW32 attributes helper и общий приватный converter в штатные LLVector4a/LLVector2/U16. Прежние Stage::build/buildRawLod и move-only ownership, frame binding, BasisSource, профиль и neighbor flags сохранены; нет публичного ingress произвольных пакетов. Нативный TUT test<3> подготовлен с фактическим mixedTerrainBytes и независимо вычисленными SHA-256, паритетом всех native lanes/индексов, reciprocal anchors, missing/mismatched pin, stale owner/frame, rollback, move/rebase/eviction/detach. Два fixture SHA независимо совпали с Python и фактически сгенерированным C++20 byte stream; повторно GCC14.2 C++20 -Werror PASS existing cache/RAW32 attrs test (OpenSSL 3.5.10) и mixed-LOD attributes standalone. Тестовый CMake target дополнительно компилирует существующий formeworldpackageintegrity.cpp и использует уже штатный ll::openssl; полной нативной сборки и выполнения TUT пока нет (в доступной Linux-среде отсутствуют CMake/GLM/Boost/tracy). Нет GL/VBO, material, drawable, activation, policy trust или gameplay runtime.

### C5 — транспорт и дорожная сцена
- Управление автомобилем, камера, посадка/высадка.
- Vehicle interpolation и prediction согласно серверному контракту.
- Road graph, junctions, bridges, tunnels, signs, street lighting.
- Динамические объекты и трафик.
- Никакой видимой загрузки коллайдера после появления дороги на экране.

### C6 — Social/Avatar integration
- Сохранить editor, appearance, wearables, attachments, animations, inventory, fitting room, saved looks.
- Сохранить friends, groups, chat, notifications, profiles.
- Синхронизировать seat/vehicle poses, animations, gestures и interaction events.
- Сохранить creator permissions и FORME Shop/Marketplace.
- UI после login сразу открывает world HUD.

### C7 — Environment Engine
- Атмосфера, sky, clouds, sun/moon.
- Water/ocean, waves, foam, reflections/refraction, underwater.
- Rain/snow/fog/storm/wind and surface response.
- Server-authoritative clock/weather; client-side rendering.
- Audio ambience.

### C8 — качество, производительность и релиз
- Low/Medium/High/Ultra/Custom.
- Multi-platform graphics fallbacks.
- Long-drive tests, multi-client tests, reconnect and asset package update.
- Capture frame-time spikes, memory peaks, streaming misses and GPU upload stalls.
- Windows/macOS build, launch and live world acceptance.

## 5. Обязательные клиентские тесты

- 30 минут движения по маршруту через город/шоссе/мост/лес/побережье.
- 60/120/180 км/ч test profiles, если эти скорости поддерживаются физикой.
- Стресс поворотов, развязок и смены направления.
- Проверка disk IO, texture upload и shader compilation spikes.
- Нет видимой дороги без готового collider.
- Нет пропавших текстур/мешей и скачков LOD на стыках.
- Два клиента видят согласованное движение автомобилей и аватаров.
- Из машины можно выйти, открыть inventory, сменить outfit и продолжить игру.
- Reconnect восстанавливает состояние без дублирования сущностей.

## 6. Текущие ограничения и запреты

- Не удалять Marketplace/FORМE Shop.
- Не менять редактор аватара без отдельного утверждения.
- Не возвращать старый Home/Dashboard после авторизации.
- Не возвращать ручные пользовательские настройки времени/погоды.
- Не считать существующие water shaders/legacy region renderer доказательством open-world readiness.
- Не заменять renderer до feasibility comparison.
- Не менять серверные wire contracts без совместных тестов.

## 7. Definition of Done

Каждый этап требует кода, сборки, automated regression, live visual acceptance, измерений и точных SHA клиента/сервера. Скриншоты концептов не являются доказательством runtime. Отчёт должен отдельно указывать подтверждённые платформы и неподтверждённые проверки.


## 8. Полный технический аудит — обязательные P0 блокеры

Актуальный аудит: [FORME_CLIENT_FULL_TECHNICAL_AUDIT_RU.md](FORME_CLIENT_FULL_TECHNICAL_AUDIT_RU.md). Межрепозиторный контракт: [FORME_WORLD_RUNTIME_CROSS_REPO_CONTRACT_RU.md](FORME_WORLD_RUNTIME_CROSS_REPO_CONTRACT_RU.md).

До закрытия open-world milestone необходимо:
- подключить global coordinates and render-origin rebasing к фактической камере, renderer, scene objects и physics proxies;
- заменить region-bound replica/request context версионированным world/subscription protocol;
- реализовать production World Package manifest, подпись, trust policy, installer, activation, rollback and resource resolver;
- реализовать Windows и macOS одинаковую безопасную проверку package directory;
- подключить tile streaming, LOD/HLOD, collision prefetch и memory budget к реальному renderer;
- выполнить long-drive + two-client acceptance.
Текущие typed metadata validators и standalone tests не закрывают эти пункты.
