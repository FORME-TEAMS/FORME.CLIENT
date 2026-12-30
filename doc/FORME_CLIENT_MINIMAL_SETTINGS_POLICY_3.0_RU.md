# FORME.CLIENT — MINIMAL PLAYER SETTINGS POLICY 3.0
**Status:** ADAPT / implementation planned after settings dependency inventory.  
**Binding decision:** the shipped player-facing settings surface must be minimal. This is not permission to delete engine/runtime settings or config keys without tracing consumers.

## 1. Product principle
FORME.3D is a game client, not a general-purpose legacy viewer. A player should not be exposed to hundreds of technical toggles. The interface offers a small, understandable set of controls; internal engine settings remain managed by safe defaults, server policy, platform capability and automatic quality selection.

## 2. Player-visible settings whitelist
1. Account & security: account actions, password/session security, logout.
2. Graphics: one recommended Auto mode plus a small supported quality preset selector; optional resolution/display mode only where platform needs it.
3. Audio: master, effects, voice only if voice is shipped.
4. Controls: key bindings and mouse sensitivity; restore defaults.
5. Accessibility: UI scale, subtitles/text scale and essential accessibility options.
6. Notifications & privacy: player-visible notification and privacy controls.
7. Language: client language if multiple translations are shipped.

The final list is a whitelist, not a requirement to expose every item in every release. Remove categories with no shipped user-facing feature.

## 3. Not exposed as ordinary player settings
- Manual world time, weather, wind, climate, tides and environment simulation; server/world authoritative.
- Region/parcel/server administration, simulator selection, grid management and legacy travel controls.
- Debug consoles, network packet controls, HTTP/CAPS diagnostics, internal cache/database switches, developer toggles.
- Duplicate graphics toggles that conflict with supported quality profiles; unsupported renderer options.
- Legacy viewer/Firestorm feature preferences that are outside the FORME product whitelist.
- Internal protocol, asset pipeline, streaming, physics and package settings.

Developer diagnostics may remain in a developer-only build/profile and must not leak into the normal player settings UI.

## 4. Existing settings inventory evidence
At snapshot:
- `settings.xml`: 2,303 unique setting entries (26,683 lines; corrected source-key catalogue).
- `settings_per_account.xml`: 120 unique entries (1,380 lines).
- `settings_firestorm.xml`: 24; `settings_hybrid.xml`: 36; `settings_modern.xml`: 19; `settings_phoenix.xml`: 47; `settings_v3.xml`: 27. Overlay files overlap; counts are not additive unique totals.
- `settings_files.xml`: file persistence definitions; not the same as user-visible preferences.
- `quick_preferences.xml`, `graphic_preset_controls.xml`, `settings_crash_behavior.xml`, `settings_text.xml` and other app_settings files need separate classification.
- Tree contains 7,828 skin/XUI XML paths. This count includes different resource types/skins/localizations and is not the count of active settings panels.

## 5. Required classification for every setting
For every key record: source file, key, type, default, persistence scope, owning subsystem, read references, write references, UI control/floater, server/client authority, platform restrictions, whether shipped, disposition KEEP/ADAPT/RETIRE/DEFER/UNKNOWN, replacement and tests.
Classify into:
- PLAYER_VISIBLE_KEEP
- INTERNAL_RUNTIME_KEEP
- DEVELOPER_ONLY
- LEGACY_RETIRE_CANDIDATE
- DUPLICATE_OVERLAY
- UNKNOWN_REQUIRES_TRACE

No setting may be deleted solely because no XUI label is found; C++ reads, XML indirection, scripts, command line, per-account persistence and platform code must be traced.

## 6. Migration order
1. Build a machine-readable inventory of all settings files and keys.
2. Extract C++/script readers and writers and map each key to owning subsystem.
3. Map settings to XUI/native UI controls and localization.
4. Approve minimal player-visible whitelist.
5. Replace the settings window with native C++ FORME UI.
6. Retire only unused UI controls and dead keys in coherent vertical slices.
7. Run startup, login, graphics, audio, controls, account, privacy and crash/recovery regression on supported platforms.

## 7. Acceptance
- Normal player can access all required settings from one compact native C++ panel.
- No obsolete region/grid/weather/debug/admin options in normal UI.
- Graphics choices are supported on the actual device; Auto selects a safe profile.
- Settings survive restart where expected and remain account-scoped where appropriate.
- No setting removal breaks startup, rendering, input, audio, avatar, inventory, social, login or recovery.
- No hidden required setting becomes inaccessible to support/developers in diagnostic builds.


## Machine-readable key catalogue
The [complete source-key catalogue](FORME_CLIENT_SETTINGS_KEY_CATALOG_3.0.csv) contains 2,641 settings entries from nine settings files: 2,303 global, 120 per-account, 24 Firestorm, 36 Hybrid, 19 Modern, 47 Phoenix, 27 V3, 4 crash-behavior and 61 text entries. Overlay files overlap. All rows start UNKNOWN; classify them by source references before assigning RETIRE or deleting.


## 8. XML declaration extraction completed — 2026-12-29
The machine-readable catalogue now includes declared Comment, Persist, Type and Value metadata extracted from the nine settings XML files. Exact extracted counts:

| Source | Declared keys |
|---|---:|
| settings.xml | 2,303 |
| settings_per_account.xml | 120 |
| settings_firestorm.xml | 24 |
| settings_hybrid.xml | 36 |
| settings_modern.xml | 19 |
| settings_phoenix.xml | 47 |
| settings_v3.xml | 27 |
| settings_crash_behavior.xml | 4 |
| settings_text.xml | 61 |
| **Total declarations** | **2,641** |

Declared type totals: Boolean 1,356; U32 162; S32 317; F32 384; String 328; Color4 42; Vector3 17; Vector3D 5; LLSD 21; Rect 4; Quaternion 1; Color3 4. Persist flag: 2,376 set to 1, 253 set to 0, 12 absent/unknown.

This extraction reads declarations only. It does NOT identify C++ readers/writers, UI reachability, runtime activation, whether a feature is shipped, or whether a key is safe to retire. The earlier preliminary count of 2,304 global keys was one too high; the current source parse finds 2,303 in settings.xml. The catalogue has been corrected to 2,641 actual declarations and the accidental nested Value pseudo-key removed. No setting was deleted from runtime.


## 9. Legacy quick preferences and graphics preset dependencies
Source review found 9 entries in quick_preferences.xml and 108 keys in graphic_preset_controls.xml. New catalogues: [quick preferences](FORME_CLIENT_QUICK_PREFERENCES_CATALOG_3.0.csv) and [graphics preset members](FORME_CLIENT_GRAPHICS_PRESET_CATALOG_3.0.csv).

Quick preferences currently include draw distance, particle cap, avatar physics LOD, volume LOD, max visible avatars, name-tag offset/mode and two debug display controls (LookAt Target, Color Under Cursor). The two Debug controls are developer diagnostics, not ordinary player settings. The remaining controls are legacy low-level tuning candidates; they must not automatically become the FORME player settings surface. In particular, max visible avatars concerns rendering real connected players and must not be interpreted as permission to add NPCs.

The 108 graphic-preset members are renderer/profile inputs, not 108 user-facing options. Preserve the supported internal controls required by renderer profiles; expose only a small approved preset selector in normal UI. No quick preference or preset key has been deleted.


## 10. C++ source-reference and XUI binding pass — 2026-12-29
Six implementation files were inspected for explicit settings accessor calls: quickprefs.cpp (15 unique keys; 16 catalogue row matches), llfloaterpreference.cpp (118 unique keys; 165 row matches), llfloaterpreferencesgraphicsadvanced.cpp (7 unique keys; 8 row matches), llfloaterpreferenceviewadvanced.cpp (3 keys), llfloaterperformance.cpp (7 unique keys; 8 row matches), and llpresetsmanager.cpp (8 keys). The settings catalogue now contains separate columns for matches in each inspected source file. A missing match means only “not found in these six files”, never “unused in the entire client”.

Created [Complete English Preferences UI Bindings catalogue](FORME_CLIENT_PREFERENCES_ALL_BINDINGS_3.0.csv): 669 control bindings across all 21 English preference XUI screens, covering 623 distinct setting keys. [Panel inventory](FORME_CLIENT_PREFERENCES_PANEL_INVENTORY_3.0.csv) provides per-screen counts, labels and callbacks. The catalogue records screen, widget type, setting key and label. It does not yet include every translated skin or every panel in the repository.

### Architecture implications
- The existing Performance Preferences page exposes a compact quality tier plus draw distance, shadows, transparent water and object detail. This is a useful interaction pattern to replace with a FORME-native quality profile, not a reason to keep the legacy UI.
- The full Graphics panel exposes many renderer internals (reflection probes, shader levels, VRAM overrides, camera/DoF and low-level LOD). These should remain internal engine/profile controls unless explicitly approved for a small advanced diagnostics surface.
- The Advanced panel exposes multi-viewer, grid selection, advanced/developer menus, WMI probing and background yield. These are not ordinary player settings; grid selection must be governed by the FORME deployment contract, while developer diagnostics belong in a developer-only build/configuration.
- Quick Preferences source has environment preset and manual control paths. Player-facing manual environment selection is incompatible with server-authoritative world time/weather. Preserve engine implementation needed to render authoritative server environment, but retire player controls only after the new server environment contract and native UI replacement are accepted.
- Quick Preferences also contains settings-inventory collection code that explicitly excludes the Marketplace listings folder. Preserve this protection and all FORME Shop / Marketplace infrastructure; do not clean it as part of UI retirement.

No runtime C++ or XUI was modified in this pass. This is a source-reference inventory, not a complete whole-repository dead-code proof.

### Перекрытие имён ключей настроек (C-004)

Снимок `6a00ec741bb5248cbdd0746ea0027909e52ee15b`, [каталог настроек](FORME_CLIENT_SETTINGS_KEY_CATALOG_3.0.csv), blob `76ca523c8e132da6e4ef74918c4ef5d513e9a8de`.

Сравнение точных имён с учётом регистра, без анализа значений настроек.

| Источник | Деклараций | Совпадений имён с global |
|---|---:|---:|
| Global | 2 303 | — |
| Per-account | 120 | 0 |
| Firestorm | 24 | 24 |
| Hybrid | 36 | 34 |
| Modern | 19 | 19 |
| Phoenix | 47 | 47 |
| V3 | 27 | 26 |
| Crash/recovery | 4 | 0 |
| Text | 61 | 58 |

- 153 декларации пяти overlays содержат 71 уникальное имя: 68 присутствуют в global, 3 отсутствуют в global. 27 имён встречаются в нескольких overlay-файлах.
- Global и overlays вместе содержат 2 306 уникальных имён.
- Во всех девяти файлах: 2 641 декларация, 2 433 уникальных имени, 105 имён повторяются между файлами; 208 записей сверх числа уникальных имён. Внутри одного файла повторов пары «файл, имя» нет.
- Per-account и crash/recovery не пересекаются по именам с остальными файлами. Из 61 text-ключа 58 совпадают с global; 21 одновременно присутствует в global и overlays, 3 отсутствуют в обеих группах.

Совпадение имени не доказывает дублирование поведения, одинаковость значений, порядок загрузки, приоритет, отсутствие потребителей или допустимость удаления. Для каждого кандидата необходима отдельная проверка области действия, чтения, записи, UI и сохранения данных. RETIRE не назначается. C-004 остаётся UNKNOWN; процент готовности не повышается.

65/65 ограниченных документальных проверок PASS. Исходные XML, значения настроек, код, сборка и runtime не исследовались.

### Покрытие существующих меток accessor (C-004)

Снимок `f886a57062366d021bd2ff5fd785a00b8d008d59`, [каталог настроек](FORME_CLIENT_SETTINGS_KEY_CATALOG_3.0.csv), blob `76ca523c8e132da6e4ef74918c4ef5d513e9a8de`.

Проверено наличие ранее опубликованных отметок в шести колонках C++ accessor references, без нового анализа исходников.

| Источник | Деклараций | Строк с отметкой | Отметок |
|---|---:|---:|---:|
| Global | 2 303 | 102 | 120 |
| Per-account | 120 | 25 | 25 |
| Firestorm | 24 | 9 | 9 |
| Hybrid | 36 | 9 | 9 |
| Modern | 19 | 8 | 8 |
| Phoenix | 47 | 9 | 9 |
| V3 | 27 | 11 | 11 |
| Crash/recovery | 4 | 0 | 0 |
| Text | 61 | 13 | 17 |
| Итого | 2 641 | 186 | 208 |

Не менее одной отметки имеют 186/2641 деклараций (7,04%) и 128/2433 различных точных имён (5,26%). Без отметок остаются 2455 деклараций. Одна отметка имеется в 173 строках, две — в пяти, три — в семи, четыре — в одной.

Статусы MATCHED_IN_SCANNED_CPP_FILES и NOT_FOUND_IN_SCANNED_CPP_FILES согласуются с наличием и отсутствием отметок соответственно. Среди отмеченных имён 17 присутствуют в нескольких декларациях; наличие отметки одинаково во всех строках каждого такого имени. Это не доказывает конкретную область чтения или записи.

Во всех 2641 строках отдельные поля reader_references, writer_references и ui_binding остаются UNKNOWN. Отметки подтверждают только результаты прежнего ограниченного поиска по шести файлам. Отсутствие отметки не является доказательством отсутствия потребителя, а её наличие не подтверждает runtime-вызов или необходимость сохранения пользовательского контрола.

C-004 остаётся UNKNOWN. RETIRE не назначается. Каталог, статус готовности и runtime не меняются. 78/78 ограниченных документальных проверок PASS.

### Панели без декларативных привязок: обязательные решения C-004

Снимок `adb9f5784f972a6ec642e155fdfd4593b494bf70`. Сопоставлены существующие [инвентаризация панелей](FORME_CLIENT_PREFERENCES_PANEL_INVENTORY_3.0.csv), blob `71ea41fa6a8d8f4af831bed3959833d2bc4b3de6`, и [реестр предлагаемых решений](FORME_CLIENT_PREFERENCES_PANEL_DISPOSITION_3.0.csv), blob `966dbba7061069016f9db95dcd3471b2b65c65f9`.

Для всех 21 панели найдено ровно одно существующее решение.

Три панели имеют ноль декларативных привязок, уникальных ключей и callbacks в ранее опубликованной выборке EN-интерфейса. Это не означает отсутствия функциональности:

| Панель | Меток | Действующее предложение | Обязательное условие миграции |
|---|---:|---|---|
| Controls | 6 | KEEP / ADAPT | Сохранить управление, назначение клавиш, чувствительность мыши и сброс настроек согласно whitelist. |
| Crash Reports | 5 | KEEP / ADAPT | Сохранить явное согласие пользователя и контроль передаваемых диагностических данных согласно политике конфиденциальности. |
| Uploads | 1 | ADAPT | Сохранить необходимые редакторам workflows загрузки ресурсов; согласовать поддерживаемые форматы и серверные лимиты, не расширяя обычные настройки игрока. |

В нативном интерфейсе необходимы подтверждённые эквиваленты защищённых функций. Нулевые метрики декларативных привязок сами по себе не разрешают RETIRE, удаление файлов или изменение пользовательских данных.

Действующие решения не изменены. C-004 остаётся UNKNOWN. Новые чтения исходного кода, XML, значений настроек, runtime и сборки не выполнялись. 80/80 ограниченных документальных проверок PASS.

### Граница восстановления настроек и авторитетного входа (C-004/C-016)

Снимок `ffbaf279d50442af24862f38470c5877e702d628`. Основания: [реестр решений по панелям](FORME_CLIENT_PREFERENCES_PANEL_DISPOSITION_3.0.csv), [политика минимальных настроек](FORME_CLIENT_MINIMAL_SETTINGS_POLICY_3.0_RU.md), [контракт последнего безопасного положения и спауна](FORME_LAST_SAFE_LOCATION_AND_WORLD_SPAWN_3.0_RU.md).

| Панель | Действующее решение | Сохраняем | Заменяем |
|---|---|---|---|
| General | KEEP / ADAPT | Необходимые настройки аккаунта и языка согласно whitelist | Устаревший выбор места входа — на серверное разрешение позиции. |
| Backup | KEEP / ADAPT | Резервное копирование и восстановление локальных глобальных и account-scoped настроек, безопасность миграции | Устаревший интерфейс резервного копирования; не переносить управление местом входа в локальные настройки. |

Локальное восстановление клиентских настроек не должно изменять авторитетное последнее положение игрока или мировой спаун. Восстановление серверной БД и миграция аккаунтов — отдельные операции: они должны сохранять действительную серверную позицию либо явно отмечать её отсутствие.

Обязательные условия приёмки миграции:
- После восстановления допустимой локальной резервной копии место входа по-прежнему определяется SERVER.
- Приоритет: действительная сохранённая позиция, затем настроенный мировой спаун. При отсутствии допустимого спауна — явная ошибка.
- Сохраняются изоляция настроек аккаунтов, защита от устаревших сессий, перезапуск и восстановление настроек.

Фактические данные резервных копий не исследовались; наличие в них устаревшего параметра позиции не установлено. Новые RETIRE не назначены. C-004 остаётся UNKNOWN, C-016 — PLANNED. Изменения исходников, удаление, сборка и runtime-проверки не выполнялись.

33/33 ограниченных документальных проверок PASS.

### Граница обслуживания подключения и локальных пакетов (C-004)

Снимок `995c8e93e4d3c49ea8853e585407199cf4dfce94`. Основания: существующий [реестр решений по панелям](FORME_CLIENT_PREFERENCES_PANEL_DISPOSITION_3.0.csv), минимальная политика настроек и Master Roadmap.

| Панель | Решение | Сохраняем | Заменяем |
|---|---|---|---|
| Proxy | ADAPT | Поддерживаемую сетевую функциональность | Пользовательский интерфейс только при подтверждённой необходимости развёртывания. |
| Setup | ADAPT | Операции обслуживания и восстановления | Расширенные настройки файловых путей и кэша выводим из обычного интерфейса игрока. |

Перед переносом операций очистки кэша необходимо определить область воздействия: временный кэш, локальные индексы и данные World Package, установленные пакеты, данные восстановления и пользовательские данные. Не считать их взаимозаменяемыми или одинаково допустимыми для удаления.

Условия приёмки: сохранение поддерживаемого подключения и входа, загрузки локальных пакетов, восстановления, обновления и отката, а также доступа необходимых операций для поддержки.

Общие упоминания Proxy в двух панелях не доказывают общие обработчики, настройки или дублирование реализации. Не установлено, затрагивает ли существующая операция очистки данные World Package.

Новые RETIRE не назначены. C-004 остаётся UNKNOWN. Исходники, значения настроек, XML, сборка и runtime не исследовались. 31/31 документальных проверок PASS.

### Граница уведомлений и решений о приватности (C-004)

Снимок `e4885893b70e4b40046523e2977fba36f7843e56`. Основания: существующий [реестр решений по панелям](FORME_CLIENT_PREFERENCES_PANEL_DISPOSITION_3.0.csv), минимальная политика настроек, Master Roadmap и Cleanup Ledger.

| Панель | Решение | Сохраняем | Заменяем |
|---|---|---|---|
| Alerts | KEEP / ADAPT | Необходимые уведомления, обратную связь и существующую семантику ответа | Устаревшее представление — на нативные настройки уведомлений FORME. |
| Privacy | KEEP / ADAPT | Правила блокировки, согласия, предложений инвентаря, конфиденциальности истории и журналов | Устаревшее представление — на компактные настройки приватности. |

При миграции необходимо отдельно сохранить управление представлением уведомлений и принятие решений о приватности. Изменение видимости уведомления не должно само по себе изменять согласие, блокировку, принимать или отклонять предложение инвентаря либо менять настройки хранения истории.

Проверить при нативной приёмке сохранение существующих значимых действий, состояния уведомлений, правил конфиденциальности и настроек после перезапуска.

Это условие миграции, а не утверждение о выявленной ошибке существующего клиента. Новые RETIRE не назначены. C-004 остаётся UNKNOWN. Исходники, значения настроек, XML, сборка и runtime не исследовались. 31/31 документальных проверок PASS.

### Доступность настроек в переходе вход → мир (C-004/C-017)

Снимок `70ffcfc1c19c766c97c65380eaf7e6478531547f`. Основания: существующее решение ADAPT для панели UI, политика минимальных настроек и условия приёмки C-001, C-002, C-017.

Сохраняются необходимые настройки масштаба интерфейса, текста, субтитров и доступности. Устаревшее представление заменяется нативным интерфейсом FORME.

Перед заменой действующего интерфейса проверить:
- Экран входа и доступные настройки читаемы и пригодны для использования без обращения к персональным настройкам предыдущего аккаунта.
- После авторизации поддерживаемые настройки масштаба и доступности сохраняют предусмотренное действие при переходе в мир, изменении размера окна и перезапуске.
- Соблюдается установленная область хранения настроек; необходимые controls не исчезают при миграции.

Конкретная реализация хранения и текущее поведение интерфейса не исследовались. Новые RETIRE не назначены. C-004 — UNKNOWN, C-017 — ADAPT, C-001/C-002 — PARTIAL. Исходники, значения настроек, XML, сборка и runtime не исследовались.

28/28 документальных проверок PASS.

### Доступность построчных метаданных Persist/Type (C-004)

Снимок `e4f4d43e0000b2d2952a442ab7f786fe430f1770`, [каталог настроек](FORME_CLIENT_SETTINGS_KEY_CATALOG_3.0.csv), blob `76ca523c8e132da6e4ef74918c4ef5d513e9a8de`.

Проверено содержание доступного ответа коннектора каталога: 2 641 запись, девять файлов, 27 колонок.

| Поле | Результат в доступном ответе |
|---|---:|
| comment | 2 641 пустое |
| persist | 2 641 пустое |
| declared_type | 2 641 пустое |
| value_type | 2 641 UNKNOWN |

Это не согласуется с историческим отчётом раздела 8 о заполнении декларационных метаданных и распределении Persist: 2 376 / 253 / 12.

Исторические результаты извлечения не отменяются, но их соответствие текущим доступным построчным сведениям каталога не подтверждено. Причина расхождения не установлена; отсутствие этих сведений в доступном ответе не доказывает потерю данных в репозитории.

До решения KEEP/ADAPT/RETIRE для настроек, зависящих от типа или сохранения данных, необходимо восстановить проверяемое соответствие построчных метаданных ранее опубликованному доказательству. Пустое поле Persist не означает, что настройка не сохраняется.

C-004 остаётся UNKNOWN; исторический этап извлечения и текущая доступность метаданных учитываются отдельно. Значения настроек, исходный XML, код и runtime не исследовались. Каталог не изменялся. 48/48 документальных проверок PASS.
