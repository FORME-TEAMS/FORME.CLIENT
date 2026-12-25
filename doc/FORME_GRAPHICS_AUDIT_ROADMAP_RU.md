# FORME.CLIENT — графический аудит и дорожная карта

Дата аудита: 25 декабря 2026  
Базовая ветка клиента: `feature/forme-world-rws006`  
Базовый commit клиента: `7cc4b296504b3bf0be72e6d01d392e1a3fbb644c`  
Проверенная ветка сервера: `FORME-TEAMS/FORME.SERVER:fix/rws006-avatar-mass-parity`  
Вершина ветки сервера на момент аудита: `ae32947117d3fe81dccaf5502cd55d42a9f67fff`

Документ фиксирует аудит исходников и имеющихся тест-планов. Наличие реализации в коде не считается доказательством её корректной работы на реальном GPU. Визуальная приёмка и измерения производительности требуют собранного клиента и целевого оборудования.

## 1. Итог аудита

| Направление | Подтверждено исходниками | Не подтверждено |
|---|---|---|
| OpenGL / GLSL | Да: OpenGL CMake discovery/linking, llrender, GLSL shader manager | Полная runtime-матрица драйверов и shader compile на целевых устройствах |
| Deferred Rendering | Да: pipeline и deferred shader families | Полный визуальный проход на macOS и Windows |
| PBR | Да: glTF metallic/roughness shaders, PBR terrain shaders и тест-планы | Корректность всех материалов и профилей на реальных сценах |
| Reflection Probes | Да: LLReflectionMapManager, probe shaders и настройки | Качество, стабильность обновления и бюджет GPU в реальном мире |
| Post-processing | Да: llpostprocess, deferred tonemap, glow, CAS и AA shaders | Визуальная приёмка и сравнение качества/стоимости |
| Аватары | Да: LLVOAvatar, LLDrawPoolAvatar, avatar/deferred shaders, eye shaders | Визуальное качество кожи, волос, глаз, одежды и теней на тестовых аватарах |
| Окружение | Да: вода, небо, terrain, tree и environment shader paths | Согласованность материалов, воды, растительности и освещения в готовых мирах |
| Производительность | Есть LL_PROFILE/LLFastTimer/LLTrace instrumentation и настройки LOD/texture/probe budgets | Повторяемые FPS/frame-time/VRAM benchmarks на Mac M1 и Windows |
| Графическая roadmap | Создана этим документом | Этапы закрываются только после прохождения критериев ниже |

**Вывод:** графический стек не пустой и не требует замены целиком. Следующий безопасный шаг — измеряемая модернизация существующего renderer. Сейчас нельзя честно объявить графику «современной» только по факту наличия PBR и deferred shaders: нет зафиксированного набора runtime captures и целевых benchmark результатов.

## 2. Этап 1 — аудит графического движка

### Найденные подсистемы

- `indra/cmake/OpenGL.cmake` — поиск и конфигурация OpenGL.
- `indra/llrender/CMakeLists.txt` — библиотека llrender связывает OpenGL и GLU.
- `indra/llrender/llgl.cpp`, `llglslshader.cpp`, `llshadermgr.cpp` — GL state, GLSL shader compilation/management.
- `indra/newview/pipeline.cpp` — основной rendering pipeline.
- `indra/newview/llviewershadermgr.cpp` — viewer shader families, включая deferred, avatar, water и utility passes.
- `indra/newview/llreflectionmapmanager.cpp` — reflection probe lifecycle/update.
- `indra/llrender/llpostprocess.cpp` — post-processing infrastructure.
- `indra/newview/app_settings/shaders/class1/gltf/` — PBR metallic/roughness shaders.
- `indra/newview/app_settings/shaders/class1/deferred/` — deferred, PBR terrain, shadows, SSAO, SSR и tonemapping shaders.

### Важные ограничения конфигурации macOS

В `indra/newview/featuretable_mac.txt`:

- Профиль `all` содержит deferred rendering, SSAO, shadows, reflection probes и SSR.
- Для профилей High, HighUltra и Ultra SSR задан выключенным.
- Для ряда профилей PBR terrain detail остаётся на базовом уровне.
- Маска `TexUnit16orLess` снижает PBR terrain detail; тест-план отдельно документирует отсутствие emissive terrain textures на устройствах с ограничением в 16 texture units.
- В конфигурации есть отдельные параметры Apple GPU и многопоточной обработки.

Это не следует «исправлять» простым включением всех эффектов. Ограничения могут быть намеренными: необходимо сначала проверить shader capability, число texture units, память и frame time на конкретных Mac GPU. Изменение feature table без runtime-тестов может привести к чёрным материалам, shader failures или резкому падению FPS.

### Состояние этапа

**Анализ исходников — выполнен. Runtime-валидация — не выполнена.**  
До закрытия этапа нужны shader compilation logs, runtime screenshots и проверка переключения профилей на macOS и Windows.

## 3. Этап 2 — аудит аватаров

### Найденные подсистемы

- `indra/newview/llvoavatar.cpp` — жизненный цикл и обновление viewer-аватара.
- `indra/newview/lldrawpoolavatar.cpp` — отрисовка аватара.
- `indra/llappearance/` — appearance, joints и local texture objects.
- `indra/newview/app_settings/shaders/class1/avatar/` — avatar skinning, avatar material и eyeball shaders.
- `indra/newview/app_settings/shaders/class1/deferred/` — deferred avatar, avatar eyes и avatar shadow shaders.
- `doc/AVATAR_RESOURCES_AUDIT_RU.md` — прежний аудит встроенных ресурсов.

Предыдущий ресурсный аудит зафиксировал восстановление 91 удалённого файла встроенной геометрии/текстур и исправление 85 ссылок в avatar_lad.xml. Он также явно указывает, что preflight и syntax checks не являются полной macOS сборкой или визуальной приёмкой аватара.

### Что ещё проверить

1. Skin: diffuse/albedo, normal, specular/roughness, тон кожи и освещение лица.
2. Hair: alpha sorting, прозрачность, края прядей, тени и overdraw.
3. Eyes: отражения, роговица, зрачок, корректность при разных источниках света.
4. Clothing: материалы, normal maps, прозрачность, clipping и attachments.
5. Shadows: self-shadowing, контакт с землёй и стабильность при движении.
6. LOD/impostors: отсутствие резких визуальных скачков и чрезмерной потери деталей.

### Состояние этапа

**Исходные подсистемы и ресурсы подтверждены; визуальное качество не принято.**  
Нужна фиксированная тестовая группа аватаров: базовый, с длинными волосами, со сложной одеждой, с прозрачными элементами и с несколькими attachment objects.

## 4. Этап 3 — аудит окружения

### Найденные подсистемы

- `indra/newview/llvowater.cpp`, `lldrawpoolwater.cpp` и environment water shaders — вода.
- `indra/newview/llvosky.cpp`, `llvowlsky.cpp` и sky shaders — небо и атмосферные эффекты.
- `indra/newview/llreflectionmapmanager.cpp` — отражения окружения.
- `indra/llinventory/llsettingssky.*` и `llsettingswater.*` — настройки неба и воды.
- `app_settings/shaders/class1/deferred/pbrterrain*.glsl` — PBR terrain.
- `doc/testplans/pbr_materials.md` и `pbr_terrain_appearance.md` — частичные существующие визуальные тест-планы.

Существующий PBR test plan описывает KHR texture transforms offset/rotation/scale, normal-map lighting и ограничения texCoord. Terrain test plan отдельно описывает швы соседних регионов, UV orientation, triplanar mapping и ограничения emissive/alpha материалов.

### Что ещё проверить

- Вода: отражение, прозрачность, волны, береговая линия, вид сверху/под водой.
- Небо: переход времени суток, солнце/луна, облака, атмосферная дымка.
- Terrain: швы соседних регионов, нормали, triplanar, PBR maps.
- Растительность: alpha sorting, ветер, LOD, тени.
- Материалы: стекло, металл, дерево, камень и emissive surfaces.
- Reflection probes: корректность захвата, обновления, исключения аватаров/динамических объектов и стоимость.

### Состояние этапа

**Код и отдельные тест-планы есть; сквозная визуальная приёмка окружения отсутствует.**

## 5. Этап 4 — аудит производительности

В исходниках обнаружены профилируемые зоны и подсистемы учёта времени/ресурсов: LL_PROFILE, LLFastTimer, LLTrace, texture discard/virtual-size management, LOD controls и управляемые budgets reflection probes. Это полезная основа, но она не заменяет повторяемые benchmarks.

### Обязательная benchmark-матрица

| Сценарий | Что измерять |
|---|---|
| Пустой регион | CPU/GPU frame time, базовая память |
| Сложный интерьер | draw calls, lights, shadows, reflection cost |
| Открытый ландшафт | terrain, trees, far clip, texture streaming |
| 1 локальный аватар | skinning, materials, shadows |
| 10/25/50 аватаров | frame time, impostors, texture/VRAM pressure |
| Быстрый поворот камеры | texture upload stalls, shader/LOD transitions |
| Длительная сессия 30–60 минут | рост RAM/VRAM, стабильность, деградация FPS |

### Целевые платформы

- macOS Apple Silicon: минимум MacBook M1, native arm64 build.
- Windows: одна интегрированная и одна дискретная GPU.
- Linux: дополнительная проверка OpenGL driver compatibility, если платформа остаётся в матрице поставки.

Для каждого прогона сохранять build SHA, модель устройства, разрешение, graphics preset, версию ОС/драйвера, средний FPS, 1% low, CPU/GPU frame time, RAM/VRAM и shader errors. Численные пороги производительности устанавливать после первого baseline, а не угадывать заранее.

### Состояние этапа

**Инструменты профилирования в коде есть; benchmark baseline отсутствует.**

## 6. Этап 5 — графическая дорожная карта

Работы выполняются в следующем порядке. Каждый этап должен завершаться кодом, проверками и артефактами приёмки.

### GFX-00 — воспроизводимая базовая сборка и captures (P0)

- [ ] Зафиксировать точный commit клиента и согласованный commit сервера.
- [ ] Получить успешную universal macOS сборку и Windows build.
- [ ] Снять baseline screenshots в одной и той же тестовой сцене.
- [ ] Сохранить shader compilation logs и runtime graphics capability report.
- [ ] Подготовить одинаковые настройки и тестовые аккаунты/аватары.

**Критерий:** чистая сборка и повторяемая сцена; без неё нельзя доказать графический прогресс.

### GFX-01 — capability matrix и профили (P0)

- [ ] Зафиксировать фактические GL version/profile, extensions, texture units, render targets и shader limits.
- [ ] Сопоставить capability report с featuretable_mac.txt и профилями Windows/Linux.
- [ ] Проверить безопасные fallback paths для PBR, SSR, probes, SSAO и shadows.
- [ ] Не включать эффекты принудительно до подтверждения возможностей и бюджета GPU.

**Критерий:** каждый профиль включает только проверенные функции; shader failure не ломает вход в мир.

### GFX-02 — материалы и освещение (P1)

- [ ] Проверить PBR prim materials и terrain PBR.
- [ ] Проверить normal maps, roughness/metallic, gamma/color-space и texture transforms.
- [ ] Проверить image-based lighting и probes на стандартной тестовой сцене.
- [ ] Исправлять только подтверждённые visual defects.

**Критерий:** эталонные материалы визуально согласованы при нескольких источниках света и graphics presets.

### GFX-03 — аватары (P1)

- [ ] Пройти тестовую группу аватаров из раздела 3.
- [ ] Исправить skin/hair/eye/clothing shading и shadow defects.
- [ ] Проверить alpha sorting, attachment rendering, impostors и LOD.
- [ ] Сохранить appearance/network behavior и серверные контракты без изменений.

**Критерий:** все тестовые аватары корректно выглядят и двигаются на поддерживаемых профилях.

### GFX-04 — окружение (P1)

- [ ] Пройти тесты воды, неба, terrain, растительности и материалов.
- [ ] Проверить seams между регионами и переходы между окружениями.
- [ ] Проверить reflection probe update/culling и отсутствие заметных артефактов.

**Критерий:** нет визуальных разрывов, чёрных поверхностей, некорректных отражений и заметных скачков LOD.

### GFX-05 — постобработка (P2)

- [ ] Проверить tone mapping, exposure, bloom/glow, anti-aliasing и CAS.
- [ ] Проверить SSAO/SSR отдельно на каждой целевой GPU.
- [ ] Добавлять новые эффекты только с переключателем и fallback.

**Критерий:** улучшение качества подтверждено сравнительными captures и не превышает утверждённый frame-time budget.

### GFX-06 — производительность и финальная приёмка (P0/P1)

- [ ] Выполнить benchmark-матрицу на Mac M1 и Windows.
- [ ] Проверить 1/10/25/50 аватаров и длительную сессию.
- [ ] Установить реальные пороги FPS/frame time после baseline.
- [ ] Пройти CI, сборку, запуск и визуальную регрессию.
- [ ] Опубликовать отчёт с графиками и captures.

**Критерий:** все целевые платформы проходят функциональные и графические проверки без регрессий.

## 7. Что намеренно не изменено в этом аудите

Не включались принудительно SSR, дополнительные texture units, terrain emissive, новые shader paths или более высокие graphics presets. Их безопасность и производительность на Apple Silicon пока не подтверждены. Не менялись сервер, сетевой протокол, avatar appearance payloads и существующие ресурсы.

Это осознанное решение: случайное повышение графических настроек может сделать картинку красивее на одной машине и сломать рендеринг или производительность на другой.

## 8. Состояние CI и сборки на момент аудита

Workflow `.github/workflows/forme-macos.yml` содержит полноценные этапы configure, universal application compile и bundle. Workflow `.github/workflows/forme-policy.yml` выполняет preflight и отдельные policy/UI regression checks, но сам по себе не доказывает runtime rendering correctness.

macOS run #80 для commit `7cc4b296504b3bf0be72e6d01d392e1a3fbb644c`, attempt 3, завершился failure; job имеет conclusion `cancelled`. Логи job через доступный GitHub endpoint не получены. Поэтому успешная macOS сборка этого commit не подтверждена. Никаких графических runtime checks этот запуск не подтверждает.

## 9. Связанные документы и исходники

- `doc/FORME_RWS006_RU.md`
- `doc/FORME_WORLD_VISUAL_BASELINE_RU.md`
- `doc/FORME_UI_REDESIGN_ROADMAP_RU.md`
- `doc/AVATAR_RESOURCES_AUDIT_RU.md`
- `doc/testplans/pbr_materials.md`
- `doc/testplans/pbr_terrain_appearance.md`
- `indra/llrender/`
- `indra/newview/pipeline.cpp`
- `indra/newview/llviewershadermgr.cpp`
- `indra/newview/llreflectionmapmanager.cpp`
- `indra/newview/featuretable_mac.txt`



## 10. Уточнение по диагностике GPU

При дополнительной проверке обнаружено, что отдельный новый сборщик базовых GL-сведений на первом проходе не нужен:

- `indra/llrender/llgl.cpp` уже получает и журналирует `GL_VENDOR`, `GL_RENDERER`, `GL_VERSION`.
- Там же запрашивается `GL_MAX_TEXTURE_IMAGE_UNITS`; это значение используется как часть возможностей GL.
- `indra/newview/llfeaturemanager.cpp` содержит проверку минимального целевого GL version.
- `indra/newview/pipeline.cpp` уже содержит профилируемые блоки для geometry, terrain, trees, water, sky, avatars, deferred shading, post/deferred и pipeline.
- `indra/newview/llreflectionmapmanager.cpp` содержит профилируемые зоны обновления reflection maps.

Следовательно, GFX-01 следует начинать не с дублирования диагностики, а с извлечения этих существующих данных в единый воспроизводимый отчёт запуска и проверки, что они попадают в диагностический пакет macOS/Windows. Для полной capability matrix дополнительно нужно подтвердить GLSL version, extensions, render-target limits и реальные результаты shader compilation. Нельзя считать, что все эти значения уже сохраняются в одном доступном отчёте.


## 11. Реализация GFX-01 — расширение диагностического отчёта

В отдельной ветке добавлено небольшое изменение существующей GL-диагностики:

- `indra/llrender/llgl.cpp`: `getGLInfo()` теперь экспортирует версию GLSL в структурированном блоке `GLInfo`; headless-режим явно сообщает, что GLSL недоступен.
- `LLGLManager::asLLSD()` теперь включает `glsl_version`, `max_varying_vectors` и `max_uniform_block_size` рядом с уже существующими сведениями о GPU, VRAM, OpenGL и texture limits.
- `getGLInfoString()` выводит строку `GLSL_VERSION`, чтобы версия попадала в обычный диагностический текст.
- `tests/forme/check_graphics_diagnostics.py` и шаг в `.github/workflows/forme-policy.yml` защищают наличие этих полей от регрессии.

Это расширяет уже существующую диагностику, не создавая новый renderer subsystem и не меняя графические настройки. Тест является статической проверкой экспорта полей; он не доказывает, что значения соответствуют конкретному GPU в runtime. Для этого по-прежнему требуется запуск приложения на Mac/Windows и проверка реального отчёта.

**Приёмка изменения:** ожидает прохождения PR CI и полной macOS сборки. Изменение не включено в основную ветку.
