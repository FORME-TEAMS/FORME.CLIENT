# FORME.3D — межклиентский/серверный контракт глобального мира

**Статус:** целевой контракт для реализации; не утверждение, что текущий runtime уже ему соответствует.  
**Связанные документы:** Master Roadmap, CLIENT Full Technical Audit, SERVER Full Technical Audit.

## 1. Координатная система

- Единицы: метры.
- Тип координат в authoritative/persistent world state: IEEE-754 binary64 / C# double.
- Оси: X — восток, Y — север, Z — вверх.
- Система: правая.
- Global world origin: постоянная точка мира; её нельзя сдвигать при render rebasing.
- Render origin: локальное начало координат клиента, может перемещаться для точности float-rendering.
- Simulation coordinates: серверные координаты сущностей; не должны зависеть от render origin.
- Region/local coordinates: только compatibility adapter для legacy runtime.

Клиентский `formeworldcoordinates.h` уже описывает метры, RH X east/Y north/Z up. Серверный `WorldVector` использует double, но persisted TransformComponent сейчас по умолчанию имеет `Space="region"`. До реализации миграции эти различия должны быть явно представлены в versioned schema.

## 2. Идентификаторы

| Поле | Семантика | Стабильность |
|---|---|---|
| WorldId | Идентификатор игрового мира | Постоянный |
| EntityId | Идентификатор сущности | Постоянный при смене cell/region |
| CellId | Текущая серверная simulation cell | Временная маршрутизация |
| TileId | Единица производства/локального хранения мира | Не равен CellId |
| AuthorityEpoch | Монотонная версия владельца симуляции | Увеличивается при передаче authority |
| EntityRevision | Версия состояния сущности | Монотонная |
| StreamSequence | Порядок обновления в конкретной подписке | Область действия — subscription |
| PackageId/Version | Идентификатор поставки статического мира | Версионируется независимо от EntityId |

Запрещено использовать RegionId, CellId или TileId как замену постоянного EntityId. Перемещение между ячейками не создаёт новую сущность и не меняет владельца/инвентарь/родителя.

## 3. Серверная авторитетность

- Сервер подтверждает глобальную позицию, скорость, владение транспортом, физические взаимодействия, инвентарь и права.
- Клиент может предсказывать движение и интерполировать snapshots, но сервер корректирует расхождения.
- На одну динамическую сущность в конкретный момент существует ровно один authoritative simulation owner.
- Handoff: prepare → destination-ready → authority-commit → source-release → receipt/recovery.
- Старый владелец не может записывать состояние после commit новой AuthorityEpoch.
- Cell handoff не должен сбрасывать velocity, angular velocity, constraints, seat state, script state, ownership or persistent identity.

## 4. Replication

Целевой snapshot/delta envelope:
- protocolVersion;
- worldId;
- subscriptionId / interest scope;
- streamSequence;
- entityId;
- entityRevision;
- authorityEpoch;
- global transform and motion state;
- component changes / tombstone;
- server timestamp or simulation tick.

RegionId может присутствовать в compatibility metadata, но не должен быть обязательным ключом Replica или условием применения всех snapshots. CellId — optional routing metadata.

## 5. World Package и server cell

- World Package содержит статическую геометрию, terrain, материалы, текстуры, render LOD/HLOD, collision LOD, road graph, аудио и зависимости.
- Server simulation cell содержит динамическую симуляцию и interest/authority ownership.
- Размер/границы World Tiles не обязаны совпадать с границами server cells.
- Базовая геометрия, дороги и collision должны быть локально доступны клиенту до начала поездки.
- Сервер не отправляет статическую карту каждый раз при перемещении игрока.

## 6. Environment

- Сервер авторитетен для мирового времени, климатических зон, погодных фронтов и gameplay-relevant water state.
- Клиент визуализирует небо, облака, дождь/снег, волны, пену, отражения, туман, мокрые поверхности и локальные эффекты.
- Региональные/ячейковые weather samples должны вычисляться из общей мировой модели и иметь стабильные event IDs/seed, чтобы границы не вызывали резких скачков.
- Визуальная вода не означает серверную гидродинамику. Сервер реализует только требуемые gameplay interactions.

## 7. Миграция

1. Зафиксировать golden coordinate vectors на C++ и C#.
2. Добавить versioned world-space transform alongside legacy region-space transform.
3. Реализовать stable entity identity independent of region/cell.
4. Ввести world/cell directory and spatial index.
5. Перевести durable authority journal на CellId с совместимым Region adapter.
6. Перевести replication envelope с region-bound cursor на world/subscription sequence.
7. Выполнить dual-read/dual-write только на переходном этапе с reconciliation tests.
8. Удалять legacy region-only contract только после rollback-tested data migration и двухклиентской приёмки.

## 8. Golden vectors / обязательные случаи

- Origin (0,0,0), positive and negative axes.
- Large coordinates with small local offsets (precision after render-origin subtraction).
- Cell boundary at exact min/max (half-open bounds).
- Tile boundary distinct from cell boundary.
- Entity moves cell while EntityId/parent/owner/inventory remain unchanged.
- AuthorityEpoch increases exactly once on commit; old epoch writes rejected.
- Reconnect obtains a fresh snapshot without duplicate entities.
- Two clients see identical authoritative vehicle state across multiple cell transitions.
- Render-origin rebasing never changes server coordinates or network payloads.
