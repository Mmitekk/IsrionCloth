# IsrionCloth (Unreal Engine 5.8)

Интерактивный плагин автоматической симуляции тканей на базе нативного **Chaos Cloth** для **Unreal Engine 5.8** (создан для проекта `KingdomOfIsrion`).

- **8 физических пресетов тканей:** Тюль / Вуаль, Лёгкая штора, Плотная штора (бархат), Лёгкая одежда, Плотная одежда, Простыня / Скатерть, Покрывало / Одеяло, Флаг / Знамя.
- **Интерактивный редактор прямо в Static Mesh Editor** (как в `IsrionAutoRig`): автоматический анализ геометрии, сварка UV-швов, теплокарта весов, ручная кисть (`Paint`, `Smooth`, `Pin`, `Fill`) с Undo/Redo и сохранением JSON-разметки.
- **Живой предпросмотр (Live Preview):** синхронная симуляция Chaos Cloth прямо во вьюпорте Static Mesh Editor с регулируемым ветром и турбулентностью.
- **Режим укрытия — «Обволакивать персонажа» (Hide & Drape):** CCD против протыкания, увеличенный зазор, трение, запас хода и защитная сфера головы/плеч — персонаж может спрятаться за шторой или под покрывалом, и сетка тела не проглядывает наружу.
- **Кастомные каналы коллизии:** поддержка любых стандартных и кастомных каналов из *Project Settings → Collision* (`InteractionCollisionChannels`, `ClothCollisionObjectType`).
- **Русские подсказки (`ToolTip`)** на всех полях модуля, включая `DA_*_ClothProfile` и Blueprint-узлы.
- **Встроенное обновление с GitHub:** кнопка **«Обновить плагин с GitHub»** прямо в панели плагина.

---

## Быстрая установка

1. Скопируйте папку плагина в `ВашПроект/Plugins/IsrionCloth` (или клонируйте напрямую):
   ```bash
   git clone https://github.com/Mmitekk/IsrionCloth.git Plugins/IsrionCloth
   ```
2. Убедитесь, что в `.uproject` включены стандартные плагины `GeometryScripting` и `ChaosCloth`, а также сам `IsrionCloth`.
3. Пересоберите проект (`Build.bat <Project>Editor Win64 Development`) или откройте `.uproject` в Unreal Engine 5.8 для автоматической сборки.

---

## Быстрый старт (за 1 минуту)

1. Откройте любой `StaticMesh` (штору, тюль, флаг, покрывало, одежду) в **Static Mesh Editor**.
2. Нажмите кнопку **Isrion Cloth** на верхней панели инструментов.
3. Выберите **Пресет ткани** и настройте ползунки **Вес ткани (0..1)**, **Сила симуляции (0..1)** и **Макс. ход (см)**.
4. При необходимости подкрасьте закреплённые/подвижные зоны **Кистью** (пурпурный = закреплено `0.0`, белый = свободно `1.0`).
5. Нажмите **«Включить Live Preview»**, чтобы увидеть живую физику и ветер в реальном времени.
6. Нажмите **«Сгенерировать Cloth Asset»**, а затем **«Поместить Cloth Actor на активную сцену»** (или перетащите `DA_*_ClothProfile` из Content Browser прямо в уровень).

---

## Генерируемые ассеты

| Ассет | Тип | Назначение |
| --- | --- | --- |
| `SKM_<Name>_Cloth` | `USkeletalMesh` | Скелетная сетка с привязанным нативным Chaos Cloth, сваренными UV-швами и пересчитанными тангентами. |
| `SK_<Name>_Cloth` | `USkeleton` | Минимальный однокостный скелет (`root`), требуемый для `USkeletalMesh` с Chaos Cloth. |
| `DA_<Name>_ClothProfile` | `UIsrionClothProfileAsset` | **Профиль (паспорт) ткани:** хранит ссылки на `SKM_*_Cloth` и `StaticMesh`, пресет, ползунки, каналы коллизии, режим укрытия и карту весов. **Перетаскивайте именно его на уровень** — редактор автоматически создаст готовый `AIsrionClothActor`. |

---

## Размещение на сцене и кастомные каналы коллизии

> **Важно:** перетаскивание напрямую `SKM_*_Cloth` создаёт обычный `ASkeletalMeshActor` без логики взаимодействия с персонажами. Используйте кнопку **«Поместить Cloth Actor на активную сцену»**, перетаскивайте **`DA_*_ClothProfile`** либо добавляйте компонент **`UIsrionClothComponent`** в любой Blueprint.

- В панели Static Mesh Editor в списке **«Канал коллизии»** доступны стандартные (`Pawn`, `PhysicsBody`, `WorldDynamic`, `Vehicle`) и любые **кастомные каналы** из *Project Settings → Engine → Collision*.
- В Details у `UIsrionClothComponent` и `DA_*_ClothProfile`:
  - `ClothCollisionObjectType` — объектный канал самой ткани.
  - `InteractionCollisionChannels` — список каналов, объекты на которых взаимодействуют с тканью (`USkeletalMeshComponent` с `PhysicsAsset`, `UCapsuleComponent`, `USphereComponent`, `UBoxComponent`, `UStaticMeshComponent`).

---

## Режим укрытия — «Обволакивать персонажа» (Hide & Drape)

Включается галочкой **«Обволакивать персонажа (укрытие)»** (`bDrapeOverCharacters = true`) в редакторе, профиле или компоненте:
- включает **CCD** (`bUseCCD = true`), чтобы при быстром движении персонаж не протыкал ткань;
- увеличивает толщину коллизии на `DrapeClearanceCm` (по умолчанию `+6 см`), трение (`>= 0.85`), итерации (`>= 4`) и подшаги (`>= 2`);
- увеличивает запас хода (`DrapeMaxDistanceBoost = 1.6x`) и `TetherScale = 1.06`, позволяя шторе мягко огибать корпус игрока;
- добавляет защитную сферу в зоне головы и плеч поверх капсулы персонажа.

> **Совет для пряток за шторой:** включите на материале шторы **Two Sided**, а `Макс. ход` задайте в пределах `80–120 см`.

---

## Работа с Nanite

- Если **Nanite выключен**, плагин читает исходный `SourceModel` LOD 0 (чистая цельная топология).
- Если **Nanite включён**, плагин читает `RenderData` LOD 0 (*Nanite Fallback Mesh*), чтобы не загружать в память многомиллионную HiRes-геометрию, и сразу запускает топологическую сварку `FMergeCoincidentMeshEdges` (`bWeldAttrsOnMergedEdges = false`) для сшивки UV-швов без искажения текстур.
- Для ассетов до ~100–200 тыс. треугольников рекомендуется оставлять Nanite выключенным (либо повышать качество Fallback в *Nanite Settings*).

---

## Обновление плагина прямо из Unreal Editor

В нижней части панели **Isrion Cloth** есть кнопка **«Обновить плагин с GitHub»**:
1. Проверяет актуальную версию `IsrionCloth.uplugin` в ветке `main` (`https://github.com/Mmitekk/IsrionCloth`).
2. После подтверждения обновляет `Source/`, `IsrionCloth.uplugin`, `README.md`, `README.html` (через `git pull --ff-only`, если папка — git-репозиторий, либо напрямую через ZIP без установленного Git), не трогая занятые DLL редактора.
3. После загрузки достаточно перезапустить Unreal Editor / пересобрать проект.

---

## Blueprint и C++ API (`UIsrionClothComponent`)

```cpp
ClothComponent->LoadFromProfile(MyClothProfile, true);
ClothComponent->SetFabricPreset(EIsrionClothFabricPreset::HeavyCurtain, false);
ClothComponent->SetFabricWeight(0.75f);
ClothComponent->SetSimulationStrength(0.90f);
ClothComponent->SetDrapeOverCharacters(true, 6.0f);
ClothComponent->SetInteractionCollisionChannels({ ECC_Pawn, ECC_GameTraceChannel1 });
ClothComponent->ApplyClothParameters();
ClothComponent->ResetClothSimulation();
```

Полная иллюстрированная офлайн-документация также доступна в файле [`README.html`](README.html) в корне плагина.
