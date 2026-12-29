# FORME.CLIENT — инструкции агентам

Перед работой читать [MASTER_PROMPT.md](MASTER_PROMPT.md), [REAL_WORLD_FIDELITY.md](REAL_WORLD_FIDELITY.md), [GEOMETRY_QUALITY.md](GEOMETRY_QUALITY.md), [MATERIAL_TEXTURE_QUALITY.md](MATERIAL_TEXTURE_QUALITY.md), [VISUAL_ACCEPTANCE.md](VISUAL_ACCEPTANCE.md), [главную дорожную карту](doc/FORME_3D_MASTER_ROADMAP_RU.md) и [план клиента](doc/FORME_CLIENT_EXECUTION_PLAN_RU.md).

FORME.CLIENT отвечает за реальное отображение мира: геометрию, PBR, материалы, динамическое освещение, GI, отражения, тени, океан/реку, погоду, растительность, LOD/HLOD, texture/geometry streaming, бесшовность, 4K HDR и производительность. Проверять не только наличие API/шейдера, но и фактическую работу в игровом runtime на согласованном оборудовании.

Никаких размытых текстур при приближении, плоских фотофасадов, заметных LOD-переключений, пропадающих деталей или фиктивных скриншотов. Финальная приёмка только в клиенте на реальных пакетах мира. Офлайн-рендеры, концепты и Blender-сцены не доказывают интеграцию. Для каждого этапа хранить парные исходные фото/рендеры с одинаковой камерой и условиями, метрики FPS/frame time/RAM/VRAM и результаты переходов.

Если текущий renderer/engine не достигает требований, измерить ограничение, сравнить архитектурные варианты и добавить конкретный migration/roadmap task. Не объявлять текущий renderer пригодным без benchmark. Не снижать цель GTA VI или выше.

## Mandatory product reset roadmap
Before any feature work, read [FORME.3D Master Product & Engineering Roadmap v2](doc/FORME_3D_MASTER_ROADMAP_RU.md) and [Cleanup Ledger](doc/FORME_CLEANUP_LEDGER_RU.md). PHASE 0/1 cleanup is the first priority. Do not add unapproved features or delete protected avatar/social/inventory/creator/resource/Marketplace systems. Classify every UI, XML, setting and runtime component KEEP/ADAPT/RETIRE/DEFER and prove dependencies before deletion.