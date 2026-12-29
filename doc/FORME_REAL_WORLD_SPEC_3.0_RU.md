# FORME.3D — REAL-WORLD PRODUCT & SIMULATION SPECIFICATION 3.0
**Дата:** 29.12.2026  
**Статус:** нормативная продуктовая спецификация; реализация запрещена до прохождения contract gate.  
**Область действия:** FORME.OAR, FORME.CLIENT, FORME.SERVER.  
**Единственный источник требований:** этот документ и утверждённые версионированные cross-repository contracts.

## 0. Обязательные решения владельца продукта

1. FORME.3D — самостоятельный multiplayer social open-world продукт, реальный мир Brisbane и Gold Coast, Австралия, в масштабе 1:1.
2. **Пешеходы/NPC отсутствуют.** Не проектировать, не добавлять и не реализовывать пешеходных NPC, толпы, автономных людей, civilian AI, ambient human population, NPC schedules, NPC services или NPC-driven traffic. Население мира — реальные подключённые игроки. В городском трафике используются только управляемые игроками транспортные средства; любые исключения требуют отдельного явного решения владельца.
3. Не добавлять животных/живую фауну как автономных игровых агентов без отдельного утверждения; природные визуальные эффекты и растительность остаются частью мира.
4. Игрок входит в аккаунт и попадает в мир без выбора технического региона. Границы streaming tiles и server simulation cells не видны.
5. Сначала спецификация, затем архитектура и контракты, только затем реализация. Ни один агент не вправе начинать новую продуктовую подсистему на основе предположений.
6. Нельзя считать концепт, blockout, helper class, API stub, offline render или неинтегрированный прототип завершённой функцией.
7. Сохранять собственные/лицензированные ресурсы, происхождение, лицензии и исходники. Не копировать закрытые код, ресурсы, интерфейсы или протоколы Majestic/3DXChat/других продуктов.
8. FORME Shop/Marketplace, аккаунты, аватары, инвентарь, социальные функции, creator tools и пользовательские данные защищены от случайного удаления.

## 1. Продуктовая концепция и функциональный состав

### 1.1 Open world
Реальная география Brisbane и Gold Coast; CBD, пригороды, дороги, мосты, побережье, пляжи, реки, каналы, парки, общественные места и доступные интерьеры. Полное покрытие расширяется последовательно по измеренным источникам, не сжимая расстояния между городами. Реальная карта и масштаб 1:1; игрок свободно перемещается пешком и на транспорте.

### 1.2 Social/avatar product
Аккаунт, профиль, редактор аватара, пропорции/внешность, скелет, skinning, волосы, одежда, обувь, аксессуары, attachment points, гардероб, сохранённые образы, эмоции, facial animation, жесты, танцы, синхронизированные взаимодействия, друзья, группы, приватные/общие сообщения, голосовая связь (отдельный технический контракт), комнаты, приватность, блокировки, модерация, инвентарь и разрешения.

### 1.3 User-created spaces
Создание/редактирование помещений и пользовательских объектов, размещение, transform, permissions, ownership, публикация, версии, восстановление и совместное редактирование. Все форматы и pipeline проходят отдельный security/asset contract. Сервер поддерживает только утверждённые пользовательские форматы .world, .avatar и третий формат после отдельного решения; не добавлять server-side FBX/OBJ/GLB/glTF.

### 1.4 Explicitly out of scope
Пешеходы/NPC и любая автономная человеческая популяция; NPC traffic; автономные гражданские расписания/службы; автономные игровые животные; фермы/производственные цепочки/заводы и broad civic simulation до отдельного решения. Не создавать для них API, схемы данных, runtime, дорожные задачи или скрытые флаги.

## 2. География, геоданные и мир
- CRS, datum, вертикальная система высот, геоид, единицы и координатные преобразования задаются единым Geo Contract.
- Сохранять исходные LAS/LAZ, DEM/DTM/DSM, ортофото, береговые линии, гидрологию, road centerlines, cadastral/building footprints и метаданные.
- Каждому объекту: stable ID, координаты, размеры, дата источника, владелец/лицензия, точность, confidence, способ получения и review status.
- Различать measured, authoritative open data, photogrammetric, inferred и placeholder данные. Нельзя выдавать inferred geometry за измеренную.
- Геометрия дороги, тротуара, рельефа, берега, мостов и зданий проверяется по независимым контрольным точкам и сечениям.
- Сохранять provenance и цепочку преобразования до каждого финального world asset.

## 3. Пространственная архитектура и streaming
- Глобальные persistent coordinates и stable entity IDs не зависят от server cell, OAR tile или client streaming tile.
- Нет единого гигантского региона и нет фиксированного игрового размера 256×256.
- OAR production tiles, client streaming tiles и server simulation cells — три независимые сетки.
- Server cells могут динамически split/merge/rebalance; handoff сохраняет entity ownership, contacts, impulses, vehicle state, attachments, seat occupancy и persistence.
- Origin rebasing меняет локальные render/physics coordinates, но никогда persistent global coordinates.
- World packages имеют manifest, dependencies, version, hashes, signatures, collision/LOD metadata, rollback and compatibility declaration.
- Prefetch учитывает скорость, направление, маршрут и braking distance; ordinary travel не должен блокироваться сетевым скачиванием статической геометрии.
- Требуются continuous travel, seam tests, high-speed vehicle tests, reconnect и crash recovery.

## 4. Архитектура, здания и интерьеры
- Значимые здания воспроизводить по реальным прототипам и измерениям: пропорции, фасады, балконы, рамы, стекло, двери, крыши, инженерные системы, водостоки и наружные детали.
- Запрещены простые объёмы с фотографией фасада как финальный объект.
- Интерьеры создаются по доступным планам/фото/обмерам с фиксацией точности; окна имеют корректное стекло/отражения и интерьеры, видимые с улицы.
- Двери, окна, лифты, лестницы, гаражи и доступные интерактивные элементы имеют коллизии, pivot/constraints, состояния и права.
- Реализовать indoor/outdoor transitions, помещения, акустические зоны, освещение, экспозицию, укрытие от дождя/ветра и навигационные collision volumes.
- Недоступные для измерения части маркировать inferred/blocked, не придумывать детали как подтверждённую реальность.

## 5. Графика, материалы и визуальная достоверность
- Цель — минимум GTA VI по опубликованным официальным демонстрационным материалам; стремиться превзойти по детализации и согласованности.
- Исходные текстуры 8K, до 16K для hero assets; upscale низкого разрешения не считается native 8K.
- PBR наборы по необходимости: Base Color, Normal, Roughness, Metallic, AO, Height/Displacement, Opacity, Emissive, Detail Normal, Micro Detail, Wetness/Dirt/Salt/Sand masks.
- Реалистичные micro-details, texel density, scale, anti-tiling, decals, weathering, edge wear, dust, scratches and physical surface response.
- GI, dynamic lighting, reflections/ray tracing where supported, alternatives, shadows, HDR, exposure, volumetrics and temporal stability.
- Проверять крупный план 30 см, человеческий рост, автомобиль, aerial view и все сезоны/погодные состояния.
- Все материалы несут physical metadata: surface type, friction, restitution, wetness response, roughness, collision profile, water absorption where relevant.

## 6. Климат, погода и атмосфера
- Географически обоснованный субтропический климат Queensland; сезонные профили, солнечный цикл, температура, влажность, давление/фронты при наличии данных, ветер/порывы, облачность, дождь, грозы, туман, дымка.
- Погода — пространственно-временное непрерывное поле; локальные микроклиматы побережья, рек, улиц, затенённых дворов, высот и интерьеров.
- Солнце по координатам/дате/часовому поясу; рассвет, сумерки, golden hour, ночное небо и сезонная длина дня.
- Облака имеют объём, высоту, структуру, движение, плотность и тени; дождь/гроза изменяют видимость и освещение.
- Туман бывает речным, прибрежным, утренним, низинным и дождевым; не использовать плоскую fog plane.
- Снег/град технически поддерживаются, но не являются обычной погодой Brisbane/Gold Coast; включать только в обоснованных сценариях.
- SERVER авторитетен для параметров и событий; CLIENT выполняет визуальную/высокочастотную симуляцию; OAR поставляет географические данные и физические маски.

## 7. Вода, океан, реки и гидрология
- Океан: дальний swell, локальные wind waves, multi-directional waves, period/height/direction, глубина и рельеф дна, shoaling, refraction, breaking, swash/backwash, foam lifecycle, spray, sea mist.
- Прибой формирует пену по физическим причинам; пена движется, распадается и исчезает. Не использовать постоянную белую полосу.
- Вода имеет Fresnel reflections, refraction, depth/turbidity absorption, shallow-water color, underwater caustics where appropriate, volumetric appearance and shoreline interaction.
- Учитывать приливы/отливы, уровень моря, bathymetry, береговой профиль и затопляемые участки.
- Brisbane River, эстуарии Gold Coast, каналы, озёра и бассейны — отдельные water models: current, flow direction, speed, depth, turbidity, tidal influence, bank interaction.
- Вода реагирует на ветер, суда/транспорт, аватаров и объекты; поддерживать плавучесть, сопротивление, splash/ripples и следы.
- Береговая зона: мокрый/сухой песок, капиллярное насыщение, стекание/высыхание, footprints/tyre tracks и deformation.
- Не допускать water leaks через берега/мосты, неправильное течение, z-fighting и видимые tile seams.

## 8. Дождь, снег, град и воздействие на мир
- Дождь: частицы разных масштабов/дистанций, ветер меняет траекторию, collision/splash на поверхностях, стекле, воде, листьях, крышах, одежде и машинах.
- Runoff и дренаж зависят от уклона, покрытия, ливневых систем и интенсивности осадков; лужи не распределяются равномерно по всем поверхностям.
- Гроза: пространственные облака, молния с освещением окружения, гром с задержкой по расстоянию, шквалы и дождь.
- Снег/град: accumulation, melt, slush, bounce, collision and sound по температуре поверхности/материалу/ветру/укрытию; не включать неправдоподобно для региона.
- Дождь влияет на visibility, tire grip, braking, footsteps, surface sound and material wetness.

## 9. Ветер, растительность и экосистема
- Непрерывное wind field с направлением, скоростью, gusts, turbulence, высотным профилем и влиянием городской застройки/берега/рельефа.
- Региональные виды Queensland: ствол, кора, ветви, листва, возраст/размер/цветовые различия, translucency, сезонные/погодные реакции.
- Ветер влияет на отдельные ветви/листья, пальмы, траву, кустарники, флаги, волосы, одежду, волны, дождь и частицы; не вращать дерево целиком.
- Растительность не должна выглядеть повторяющимися клонами; распределение связано с биомом, почвой, влагой, освещением и антропогенной средой.
- Автономные игровые животные/NPC исключены без отдельного утверждения.

## 10. Аватары, человеческая физика и анимация
- Правдоподобные gait cycles, acceleration/deceleration, turns, jumps, stops, balance, center of mass and weight transfer.
- IK для стоп/рук/позвоночника/головы; корректный foot placement на неровностях и лестницах; grounded contacts.
- Состояния standing/sitting/lying/swimming/vehicle entry-exit с плавными переходами и pose constraints.
- Facial animation, gaze, blink, lipsync-ready interfaces, expressions, gestures and synchronized emotes.
- Avatar colliders согласованы с skeleton/pose и не проходят через стены, мебель, одежду и другие аватары сверх допустимых случаев.
- Клиент симулирует high-frequency secondary motion; сервер синхронизирует gameplay state, pose/action identifiers, timestamps and interaction authority, а не каждый bone transform без необходимости.

## 11. Волосы, одежда, кожа и намокание
- Hair strands/groups реагируют на ветер, ускорение, поворот головы, бег, прыжок, воду и контакт с телом; wet hair clumps where appropriate.
- Cloth simulation: gravity, inertia, folds, stretch, wind, body collision, layer collision, attachments, LOD.
- Fabric-specific profiles: cotton, denim, wool, leather, synthetics, footwear and layered garments.
- Wetness state: absorption, saturation, runoff, wet mass, darkening, roughness/specular change, altered drape and drying.
- Drying зависит от fabric, thickness, temperature, humidity, wind, sunlight, rain exposure, immersion and shelter.
- Salt/sand/mud/dust/wear may accumulate and be cleaned; freshwater and seawater differ.
- SERVER synchronizes meaningful wetness/exposure/persistent state; CLIENT simulates detailed local cloth/hair and material appearance; OAR/asset authoring supplies physical profiles.
- Acceptance: dry → rain soak → indoor/outdoor drying; ocean immersion → salt/sand residue; different fabrics/layers; no unacceptable clipping.

## 12. Soft-body, furniture and contact interaction
- Seats, sofas, cushions, mattresses, pillows and blankets deform locally under avatar mass/pose; compression, stiffness, damping, max displacement and recovery are material-defined.
- Avatar pelvis/legs/spine/feet conform to deformed support surface; no body-seat intersection, floating or clipping through backrest.
- Multiple occupants create combined load fields and stable independent seating positions.
- Furniture has consistent collision/contact model; visual deformation and physical support cannot diverge.
- Doors, drawers, switches, handles and movable objects use correct pivots, constraints, mass, friction and interaction states.
- State/occupancy is synchronized and persisted only where needed; protect against forged mass/load and physics abuse.

## 13. Vehicles and road simulation
- Vehicle physics: mass, center of gravity, engine/torque, transmission, drivetrain, wheel/suspension, tire model, steering, braking, ABS/traction where supported.
- Surface-dependent grip: dry/wet asphalt, concrete, gravel, sand, mud and standing water; hydroplaning envelope and water spray.
- Collision, deformation/damage only if product-approved, lights, indicators, mirrors, windows, doors, trunk and dashboard interactions.
- Player driver/passenger seating, entry/exit, occupancy, seatbelts if designed, synced animations and authority transfer.
- Road graph: lane geometry, grade, banking, intersections, signs, signals, markings, parking, garages, tram corridors and crossings.
- No autonomous NPC traffic. Vehicles are player-controlled; traffic rules/signals/infrastructure can exist as world systems.
- Continuous multi-kilometre drive across cells with no teleport, velocity reset, ownership split or collision discontinuity.

## 14. Architecture, interior and object interaction
- Real building geometry and accessible interiors with provenance, dimensions, materials, windows, roofs, services, fixtures and collision.
- Indoor/outdoor lighting, exposure, weather shelter, acoustic zones and room reverb.
- Interactive doors/windows/elevators/lights/appliances where explicitly included in approved feature matrix.
- User-created furniture/objects support transform, placement, permissions, ownership, persistence, versioning and moderation.
- No fake interiors or flat facade cards as accepted final content.

## 15. Audio, acoustics and voice
- Spatial 3D audio with distance attenuation, occlusion, obstruction, diffraction approximations and room reverberation.
- Material-specific footstep, collision and object interaction sounds.
- Weather, water, wind, traffic/player vehicles and city ambience respond to world state and location.
- Indoor/outdoor transitions and sound transmission through walls/windows/doors are modelled.
- Voice chat, moderation, privacy, codec, bandwidth and abuse controls require a dedicated versioned contract before implementation.

## 16. Multiplayer, networking, identity and social
- Stable identity for players, objects, assets, rooms and world entities.
- Server authority for ownership, permissions, inventory, economy, significant physics and world persistence.
- Client prediction/interpolation with server correction; interest management; rate limits; anti-cheat; replay-safe commands; timestamps/revisions.
- Social functions: friends, groups, profile, text/voice chat, private/public rooms, privacy, block/report/moderation.
- Shared actions/emotes/sitting/vehicles and object interactions remain consistent across clients.
- No NPC population or AI human entities.

## 17. Creator tools, assets, economy and moderation
- World/object editing, room furnishing, transform/placement, permissions, publishing, versioning, rollback and collaborative workflows.
- Asset pipeline validates file type, dimensions, texture resolution, polygon/LOD/collision budgets, scripts/metadata, provenance and licence.
- User-generated content has ownership, creator grants, moderation, reporting, revocation and audit.
- Preserve FORME Shop/Marketplace and its data; economy/ledger operations require idempotency, audit and recovery.
- No unapproved format support or import of unlicensed proprietary resources.

## 18. Persistence, security, operations and recovery
- Durable account/avatar/inventory/social/room/world/vehicle/ownership state as applicable.
- Versioned schemas, migrations, backup/restore, idempotency, write fences, transaction boundaries and recovery after crash/network loss.
- Secure auth/session, permissions, rate limits, validation, abuse controls, anti-cheat boundaries and privacy.
- Asset/package integrity, hashes/signatures, rollback and compatibility checks.
- Observability: structured logs, metrics, traces, crash dumps, health/readiness and operator diagnostics.
- Secrets are never stored in source or logs. User data is never deleted as part of cleanup without approved migration and backup.

## 19. Graphics, performance and quality tiers
- 4K HDR and 60+ FPS on agreed target hardware; define exact CPU/GPU/RAM/VRAM/storage/network matrix before performance acceptance.
- Dynamic GI, shadows, reflections, water, volumetrics and temporal quality are tiered by hardware.
- LOD/HLOD, virtual texturing, texture/geometry streaming, GPU instancing, occlusion, async IO/decode/upload, predictive prefetch and memory budgets.
- Near/mid/far simulation tiers for hair, cloth, vegetation, water, particles, physics and audio.
- Profile average FPS, 1% lows, frame time, CPU/GPU, RAM/VRAM, bandwidth, server tick, cell handoff and streaming stalls.
- No resolution-upscaled low-resolution source may be labelled native 8K/16K.

## 20. Verification and Definition of Done
Every feature must pass:
1. Requirements and design review against this specification.
2. Contract schema/version and compatibility tests.
3. Unit/property/fuzz tests for algorithms and input validation.
4. Integration tests in the target CLIENT/SERVER/OAR pipeline.
5. Multi-client and network impairment tests where applicable.
6. Visual/physical acceptance in actual game client with captured build/version/commit.
7. Performance, memory, bandwidth and long-session profiling.
8. Boundary tests: streaming tiles, server cells, origin rebasing, reconnect and recovery.
9. Data provenance/licence/security review.
10. Owner acceptance and evidence recorded in Acceptance Matrix.

A helper class, shader, API stub, DCC render, blockout, placeholder, concept art or isolated demo is not ACCEPTED. Use statuses DISCOVERED, SPECIFIED, CONTRACT_DRAFT, CONTRACT_APPROVED, IMPLEMENTED, INTEGRATED, VERIFIED, ACCEPTED, BLOCKED. Only ACCEPTED counts as done.

## 21. Contract-first implementation gate — mandatory stop condition
No feature implementation begins until the following are complete and reviewed:
- Product feature matrix and explicit exclusions (including no pedestrians/NPC).
- Global coordinate/geospatial contract.
- Entity identity, lifecycle and authority contract.
- World package/tile/manifest/asset contract.
- Network replication, timestamps, revisions, prediction and handoff contract.
- Physics/vehicle/contact/furniture contract.
- Climate/weather/water/environment contract.
- Avatar/appearance/animation/cloth/hair/wetness contract.
- Social/chat/voice/privacy/moderation contract.
- Inventory/ownership/permissions/Marketplace contract.
- Persistence/schema migration/recovery contract.
- Client renderer/runtime capability and performance budgets.
- Creator content/file validation and licence/provenance contract.
- Cross-repository compatibility matrix and acceptance tests.

Each contract must define: owner repository, source of truth, schema/types/units/coordinate frames, versioning, authority, lifecycle, validation/error semantics, backward compatibility, security, performance/bandwidth budgets, observability, test vectors and acceptance criteria. All three repositories must reference the same approved contract revision. Unresolved decisions are BLOCKED; agents must not invent defaults. Only after the owner-approved contract baseline is tagged may implementation phases begin.

## 22. Repository ownership
- **FORME.OAR:** geospatial source of truth, terrain/roads/buildings/interiors/vegetation/water authoring, physical material metadata, asset passports, provenance/licensing, world package build/validation.
- **FORME.SERVER:** accounts/sessions/social/inventory/permissions, authoritative global world state, dynamic simulation cells, physics authority, vehicle state, climate/time/tide state, persistence/recovery, moderation and economy.
- **FORME.CLIENT:** native C++ UI, renderer, avatar presentation/animation, local hair/cloth/soft-body visual simulation, water/weather rendering, audio presentation, prediction/interpolation, local package cache/streaming and visual acceptance.
- Cross-cutting schemas and contracts are versioned centrally and mirrored by immutable revision in all three repos.

## 23. Required companion documents
- `CROSS_REPO_CONTRACTS_3.0.md` — contract registry, owners, schemas, versions, approval status.
- `FEATURE_MATRIX_3.0.md` — in-scope/out-of-scope feature matrix.
- `ACCEPTANCE_MATRIX_3.0.md` — test scenarios, target hardware, evidence and acceptance.
- `ARCHITECTURE_DECISIONS_3.0.md` — renderer, physics, world runtime and unresolved decisions.
- `MIGRATION_AND_CLEANUP_LEDGER.md` — KEEP/ADAPT/RETIRE/DEFER and data-safe migration evidence.

Until these documents are reviewed and approved, status is SPECIFICATION IN PROGRESS; no production implementation phase is authorized.
