<!-- work-report
scope: IsrionCloth
root: C:\UE\KingdomOfIsrion\Plugins\IsrionCloth
updated: 2026-12-02T08:57:39.286Z
status: v1.1.0 собрана, проверена автотестами и опубликована на GitHub
-->

<!-- stage-list
[done] Архитектура и базовая реализация — созданы модули `IsrionCloth` (8 пресетов, анализатор, компонент, актор, профиль) и `IsrionClothEditor` (режим в Static Mesh Editor, кисть весов, Live Preview, генератор Chaos Cloth, командлет).
[done] Оптимизация памяти, фикс генерации SKM и целостности швов — устранена утечка 40 ГБ ОЗУ, исправлена ошибка `skin weight attributes`, добавлена сварка UV-швов (`FMergeCoincidentMeshEdges`) и пересчёт тангентов для `ClothMappingDataLODs`.
[done] Живой Live Preview и коллизия с персонажами — реализован прямой синхронный шаг Chaos Cloth + проброс данных в GPU-рендер для Static Mesh Editor, автоматическое взаимодействие с `PhysicsAsset` и `UCapsuleComponent` персонажей, и `UActorFactoryIsrionCloth` для перетаскивания `DA_*_ClothProfile` на уровень.
[done] Документация и автопроверка — обновлены `README.html` и `README.md` (включая раздел про Nanite, режим укрытия, кастомные каналы и автообновление); `IsrionClothInspect` расширен проверкой `DrapeAndCustomChannelAPI` (ALL CHECKS PASS).
[todo] Визуальная приёмка в живом редакторе и PIE — проверить в UE Editor режим укрытия за шторой, кастомный канал коллизии, отображение русских подсказок и работу кнопки обновления с GitHub.
[done] Релиз v1.1.0, GitHub-репозиторий и автообновление — добавлен `FIsrionClothGitUpdater`, русские подсказки, режим укрытия, кастомные каналы коллизии; плагин подготовлен и публикуется в `D:\GitHub\IsrionCloth` (`github.com/Mmitekk/IsrionCloth`).
-->

# Плагин IsrionCloth (UE 5.8)

_Updated: 2026-12-02 13:57 · Status: v1.1.0 собрана, проверена автотестами и опубликована на GitHub · Scope: IsrionCloth_

<!-- state -->
## Текущее состояние

**Где остановились:** Плагин `IsrionCloth` обновлён до версии `1.1.0`: добавлены русские `ToolTip` на все поля (включая `DA_*_ClothProfile`), режим укрытия/обволакивания персонажа (`bDrapeOverCharacters`), настраиваемые стандартные и кастомные каналы коллизии (`ClothCollisionObjectType` и `InteractionCollisionChannels`), кнопка обновления с GitHub (`FIsrionClothGitUpdater`), обновлены `README.html` и `README.md` (включая раздел про Nanite), и плагин публикуется в `D:\GitHub\IsrionCloth` (`https://github.com/Mmitekk/IsrionCloth`).

**Что проверено:**
- `Build.bat KingdomOfIsrionEditor Win64 Development` — успешно (exit code 0, все 18 действий, включая `IsrionClothGitUpdater.cpp`).
- `UnrealEditor-Cmd.exe ... -run=IsrionClothInspect -Mesh="/Game/World/_GENERATED/Tripo_Temp/Shtori/velvet_curtains_98d76a77/StaticMeshes/velvet_curtains_98d76a77.velvet_curtains_98d76a77"` — `=== ISRION CLOTH INSPECT: ALL CHECKS PASS ===` (`PhysVerts=1489 PhysTris=2999`, `ClothMappingTangentsValid=16239/16239`, `LivePreviewClothMoves RenderSimPos=1489 MaxDispCm=78.19`, `ExternalCapsuleCollision PostColliderDeltaCm=76.01`, `DrapeAndCustomChannelAPI MaxDistScale=1.68 CustomChanResp=1`, `PeakPhysMB=2534.6`, `ElapsedSec=9.49`).

**Следующий шаг:** Визуальная проверка в живом Unreal Editor + PIE: проверить русские подсказки в Details/`DA_*_ClothProfile`, режим укрытия за шторой `velvet_curtains_98d76a77`, работу кастомного канала коллизии и кнопку «Обновить плагин с GitHub».

**Не повторять:**
- В UE 5.8 UHT на `UENUM` нельзя одновременно ставить `meta = (ToolTip = "...")` на сам `UENUM` и `ToolTip = "..."` внутри `UMETA(...)` его значений, если выше стоит комментарий — UHT выводит конфликт `Metadata key 'ToolTip' first seen...`. Для `UENUM` использовать чистый `UENUM(BlueprintType)` с `UMETA(DisplayName = "...", ToolTip = "...")` на значениях и обычным `//` комментарием выше; для `USTRUCT`/`UCLASS`/`UPROPERTY` убирать `/** ... */` doc-комментарии при использовании `meta = (ToolTip = "...")`.

<!-- stages -->
## Этапы

| Stage | Status | Outcome |
|---|---|---|
| Архитектура и базовая реализация | ✅ done | созданы модули `IsrionCloth` (8 пресетов, анализатор, компонент, актор, профиль) и `IsrionClothEditor` (режим в Static Mesh Editor, кисть весов, Live Preview, генератор Chaos Cloth, командлет). |
| Оптимизация памяти, фикс генерации SKM и целостности швов | ✅ done | устранена утечка 40 ГБ ОЗУ, исправлена ошибка `skin weight attributes`, добавлена сварка UV-швов (`FMergeCoincidentMeshEdges`) и пересчёт тангентов для `ClothMappingDataLODs`. |
| Живой Live Preview и коллизия с персонажами | ✅ done | реализован прямой синхронный шаг Chaos Cloth + проброс данных в GPU-рендер для Static Mesh Editor, автоматическое взаимодействие с `PhysicsAsset` и `UCapsuleComponent` персонажей, и `UActorFactoryIsrionCloth` для перетаскивания `DA_*_ClothProfile` на уровень. |
| Документация и автопроверка | ✅ done | обновлены `README.html` и `README.md` (включая раздел про Nanite, режим укрытия, кастомные каналы и автообновление); `IsrionClothInspect` расширен проверкой `DrapeAndCustomChannelAPI` (ALL CHECKS PASS). |
| Визуальная приёмка в живом редакторе и PIE | ⏳ not started | проверить в UE Editor режим укрытия за шторой, кастомный канал коллизии, отображение русских подсказок и работу кнопки обновления с GitHub. |
| Релиз v1.1.0, GitHub-репозиторий и автообновление | ✅ done | добавлен `FIsrionClothGitUpdater`, русские подсказки, режим укрытия, кастомные каналы коллизии; плагин подготовлен и публикуется в `D:\GitHub\IsrionCloth` (`github.com/Mmitekk/IsrionCloth`). |

<!-- howto -->
## Как продолжить

**Окружение:** Windows 11, UE 5.8 (`H:\Unreal Projects\UE_5.8`), проект `C:\UE\KingdomOfIsrion`, папка плагина `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth`, git-репозиторий `D:\GitHub\IsrionCloth` (`origin https://github.com/Mmitekk/IsrionCloth.git`, ветка `main`).

**Команды:**
- Сборка: `& "H:\Unreal Projects\UE_5.8\Engine\Build\BatchFiles\Build.bat" KingdomOfIsrionEditor Win64 Development "C:\UE\KingdomOfIsrion\KingdomOfIsrion.uproject" -waitmutex`
- Автотест: `& "H:\Unreal Projects\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "C:\UE\KingdomOfIsrion\KingdomOfIsrion.uproject" -run=IsrionClothInspect -Mesh="/Game/World/_GENERATED/Tripo_Temp/Shtori/velvet_curtains_98d76a77/StaticMeshes/velvet_curtains_98d76a77.velvet_curtains_98d76a77" -unattended -nop4 -nosplash -NullRHI`
- Отчёт: `node "C:\Users\mitis\.agents\skills\work-report\scripts\report.js" append --root "C:\UE\KingdomOfIsrion\Plugins\IsrionCloth" --file ... --status "..."`

**Точки входа:**
- `Source/IsrionCloth/Public/IsrionClothDataTypes.h`, `IsrionClothProfileAsset.h`, `IsrionClothComponent.h`, `IsrionClothActor.h`
- `Source/IsrionClothEditor/Public/IsrionClothGitUpdater.h`, `IsrionClothEditorToolkit.h`, `IsrionClothAssetFactory.h`
- Документация: `README.md`, `README.html`

<!-- task:1 -->
## Задача 1 — Исправление разрыва полигонов, Live Preview, коллизии с персонажем и README — 2026-12-02

**Агент:** Antigravity

### Запрос пользователя
> 1) По завершению задачи и работы примени скилл C:\Users\mitis\.agents\skills\work-report. Применяй этот скилл после каждой задачи по плагину.
> 2) Сделай понятный Redme в формате html для плагина и положи в папку плагина (при необходимости обновляй).
> 3) Почему штора на предварительном просмотре и при симуляции какая-то поломанная в полигонах? На ней выключен nanite. В чем дело? Это сетка кривая или что? "C:\Users\mitis\Downloads\Запись 2026-12-02 120801.mp4"

### Что сделано
- **Устранена причина «рваных» полигонов на шторах (`velvet_curtains_98d76a77`):**
  - В `IsrionClothAssetFactory::CopyStaticMeshLOD0` переключено чтение мешей с выключенным Nanite на `EGeometryScriptLODType::SourceModel` (вместо GPU `RenderData`, где вершины разрезаны по UV-швам), добавлена топологическая сварка открытых границ через `FMergeCoincidentMeshEdges` (`MergeVertexTolerance = 0.05`, `bWeldAttrsOnMergedEdges = false` — сшивает геометрию без порчи UV-развёртки) и запрет разрыва швов при упрощении (`bAllowSeamSplits = false`).
  - В `AttachChaosClothToSkeletalMesh` увеличен `WeldTol` до `0.05` см, добавлены `FMergeCoincidentMeshEdges` перед QEM-децимацией `SimMesh` и удаление неиспользуемых вершин. Соотношение на `velvet_curtains_98d76a77` исправлено с `SimVerts=3395 / SimTris=3000` (разорванные ленты) до `PhysVerts=1489 / PhysTris=2999` (цельное замкнутое полотно).
- **Ранее в рамках этой сессии также исправлены:**
  - Утечка ~40 ГБ ОЗУ и зависание при Live Preview (децимация `MaxSimTriangles = 3000`, отключение геодезических тезеров, `bUseMultipleInfluences = false`, кэш `CachedSourceDynMesh`).
  - Ошибка `CreateNewSkeletalMeshAssetFromMesh: LOD 0 has no skin weight attributes` и пустой `SK_*_Cloth` (явный `FDynamicMeshVertexSkinWeightsAttribute`, отложенная финализация скелета).
  - Неработающий Live Preview и артефакты normal-map (передача `RenderTangents` в `ClothMeshDesc`, `StepClothSimulationManual` + переопределение `GetUpdateClothSimulationData_AnyThread` для `bManualPreviewStepping = true`).
  - Автоматическое взаимодействие с персонажами в `UIsrionClothComponent` (`AddClothCollisionSource` по `PhysicsAsset` конечностей + `AddExternalCollisions` для `UCapsuleComponent`) и `UActorFactoryIsrionCloth` для перетаскивания `DA_*_ClothProfile` на уровень.
- **Создан автономный HTML README:** `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\README.html` (быстрый старт, таблица 8 пресетов, кисть весов, Live Preview, описание `SKM` / `SK` / `DA_ClothProfile`, способы размещения на сцене, коллизия с персонажем, Blueprint/C++ API, FAQ).
- **Расширен командлет `IsrionClothInspect`:** добавлена проверка `SimMeshWeldedNoTears` (`PhysVerts < PhysTris`), `ClothMappingTangentsValid`, `LivePreviewClothMoves` (через `GetUpdateClothSimulationData_AnyThread`), `ExternalCapsuleCollision`.

### Изменённые файлы
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\Source\IsrionCloth\Public\IsrionClothDataTypes.h` — `bUseGeodesicDistance = false`, `MaxSimTriangles`, `MaxRenderTriangles`.
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\Source\IsrionCloth\Private\IsrionClothPresetLibrary.cpp` — `bUseGeodesicDistance = false` во всех 8 пресетах.
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\Source\IsrionCloth\Public\IsrionClothComponent.h` / `Private\IsrionClothComponent.cpp` — коллизия с персонажами (`bInteractWithCharacters`, `PhysicsAsset` + `UCapsuleComponent`), `StepClothSimulationManual`, переопределение `GetUpdateClothSimulationData_AnyThread`.
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\Source\IsrionClothEditor\Public\IsrionClothAssetFactory.h` / `Private\IsrionClothAssetFactory.cpp` — `CopyStaticMeshLOD0` с `SourceModel` + `FMergeCoincidentMeshEdges`, явный `SkinWeightsAttribute`, децимация `SimMesh` без висячих вершин, `RenderTangents` в `ClothMeshDesc`.
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\Source\IsrionClothEditor\Public\IsrionClothEditorMode.h` / `Private\IsrionClothEditorMode.cpp` — `CachedSourceDynMesh`, `UIsrionClothComponent` в Live Preview с `bManualPreviewStepping`, автовключение Realtime.
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\Source\IsrionClothEditor\Private\IsrionClothEditorToolkit.cpp` — слайдер `MaxSimTriangles`, отложенная пересборка превью на `OnMouseCaptureEnd`.
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\Source\IsrionClothEditor\Public\ActorFactoryIsrionCloth.h` / `Private\ActorFactoryIsrionCloth.cpp` — фабрика спавна `AIsrionClothActor` при перетаскивании `DA_*_ClothProfile` на уровень.
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\Source\IsrionClothEditor\Private\IsrionClothInspectCommandlet.cpp` — проверки `PrepareClothSkinWeights`, `CreateNewSkeletalMeshAssetFromMesh`, `SimMeshWeldedNoTears`, `ClothMappingTangentsValid`, `LivePreviewClothMoves`, `ExternalCapsuleCollision`, `MemoryBudget`.
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\README.html` — автономная документация плагина.

### Как проверить
- Сборка: `Build.bat KingdomOfIsrionEditor Win64 Development "C:\UE\KingdomOfIsrion\KingdomOfIsrion.uproject" -waitmutex` — успешно (exit code `0`).
- Командлет: `UnrealEditor-Cmd.exe "C:\UE\KingdomOfIsrion\KingdomOfIsrion.uproject" -run=IsrionClothInspect -Mesh="/Game/World/_GENERATED/Tripo_Temp/Shtori/velvet_curtains_98d76a77/StaticMeshes/velvet_curtains_98d76a77.velvet_curtains_98d76a77" -unattended -nop4 -nosplash -NullRHI` — получено `=== ISRION CLOTH INSPECT: ALL CHECKS PASS ===` (`Loaded Verts=42876 Tris=85770 BoundaryEdges=12->12`, `PhysVerts=1489 PhysTris=2999`, `ValidTangents=16239/16239`, `RenderSimPos=1489 MaxDispCm=78.19`, `PostColliderDeltaCm=76.01`, `PeakPhysMB=2549.1`, `ElapsedSec=9.21`).

### Решения и допущения
- Выбрана отдельная корневая область отчёта `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\.work-report\` (отдельно от общепроектного отчёта уровня в `C:\UE\KingdomOfIsrion\.work-report\`), поскольку `IsrionCloth` — самостоятельный плагин со своим `.uplugin` и пользователь явно попросил вести отчёт по плагину.
- Для мешей без Nanite приоритет отдан `SourceModel` (сохраняет исходную цельную топологию), а при включённом Nanite — `RenderData` + `FMergeCoincidentMeshEdges`, чтобы избежать загрузки многомиллионного HiRes Nanite.

### Открытые вопросы и риски
- Визуальная проверка в живом GUI Unreal Editor и интерактивный проход персонажа сквозь перегенерированную штору `velvet_curtains_98d76a77` в PIE не запускались (проверено программно командлетом `IsrionClothInspect` с `-NullRHI`). Старый ассет `SKM_velvet_curtains_98d76a77_Cloth.uasset` на диске нужно перегенерировать кнопкой «Сгенерировать Cloth Asset» в редакторе, чтобы он получил сваренную сетку и тангенты.

### Ответ пользователю
> Разрыв шторы на вертикальные ленты на видео был вызван не «кривой сеткой» модели, а тем, что наш плагин ранее читал GPU-буфер `RenderData` (где вершины физически разрезаны вдоль всех UV-швов Tripo) и упрощал сетку с `bAllowSeamSplits = true` — в итоге физическая прокси-сетка состояла из 3395 вершин на 3000 треугольников (разорванные UV-острова, которые разлетались независимо). Исправлено переходом на `SourceModel` при выключенном Nanite, топологической сваркой `FMergeCoincidentMeshEdges` без порчи UV и `bAllowSeamSplits = false` — на `velvet_curtains_98d76a77` прокси-сетка стала монолитной (`PhysVerts=1489` на `PhysTris=2999`, все проверки `IsrionClothInspect` пройдены). Создана документация `README.html` в папке плагина и сформирован общий отчёт `work-report` (`REPORT.md` и `REPORT.html`) в `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\.work-report\`.

<!-- task:2 -->
## Задача 2 — v1.1.0: русские подсказки, режим укрытия, кастомные каналы коллизии, GitHub-апдейтер и публикация — 2026-12-02

**Агент:** Antigravity

### Запрос пользователя
> 1) Я создал репо для плагина D:\GitHub\IsrionCloth. Опубликуй его, пожалуйста, туда и создай Readme для файла. Я бы хотел сделать в плагине кнопку (обновления) чтобы скачивать обнову плагина прямо с Гита (если возможно).
> 2) Все поля модуля (в т.ч. DataAsset профиля) нужно сопроводить подсказкой на русской языке поясняющим назначение поля.
> 3) Возможно ли ввести настройку в плагин чтобы персонаж не проходил сквозь ткань, а покрывала его тело когда он за ней. Например, если, вдруг игра будет пропрятки и кто-то решит спрятаться за шторой, чтобы сетку не был овидно за ней. Это возможно?
> 4) Еще бы хотелось в настройках плагина указывать канал коллизии для симуляции. Ты писал ранее что там коллизия капсулы персонажа и pawn, я бы хотел чтобы вдруг, если захочу указывать кастомный канал для симмуляции, то это было возможно.

### Что сделано
- **Русские подсказки (`ToolTip` + `DisplayName`):** добавлены ко всем полям, структурам, перечислениям и Blueprint-функциям в `IsrionClothDataTypes.h`, `IsrionClothProfileAsset.h`, `IsrionClothActor.h`, `IsrionClothComponent.h`, `IsrionClothAnalyzer.h`, `IsrionClothEditorMode.h`, а также всплывающие подсказки Slate в `IsrionClothEditorToolkit.cpp`.
- **Режим укрытия / обволакивания персонажа (`Hide & Drape`):** добавлены `bDrapeOverCharacters`, `DrapeClearanceCm` (по умолчанию `6 см`), `DrapeMaxDistanceBoost` (по умолчанию `1.6×`) и Blueprint-метод `SetDrapeOverCharacters`. При включении автоматически активируется CCD (`bUseCCD = true`), увеличивается толщина коллизии, трение (`>= 0.85`), число итераций (`>= 4`) и подшагов (`>= 2`), `ClothMaxDistanceScale` и `TetherScale` (`1.06`), а поверх капсулы персонажа добавляется защитная сфера в зоне головы/плеч.
- **Кастомные каналы коллизии:** добавлены `ClothCollisionObjectType` и массив `InteractionCollisionChannels` (по умолчанию `Pawn`, `PhysicsBody`) в `FIsrionClothSettings` (сохраняется в `DA_*_ClothProfile`) и `UIsrionClothComponent` + выпадающий список «Канал коллизии» в Static Mesh Editor (подтягивает все стандартные и кастомные каналы из *Project Settings → Collision*). В рантайме `UpdateDynamicClothCollisions` ищет объекты через `OverlapMultiByObjectType` по заданным каналам и поддерживает `PhysicsAsset`, `UCapsuleComponent`, `USphereComponent`, `UBoxComponent` и произвольные примитивы/`StaticMeshComponent`.
- **Кнопка обновления с GitHub:** добавлен `FIsrionClothGitUpdater` (`IsrionClothGitUpdater.h/.cpp`) и кнопка «Обновить плагин с GitHub (v1.1.0)» в панели плагина (проверяет `VersionName` на `raw.githubusercontent.com/Mmitekk/IsrionCloth/main/IsrionCloth.uplugin`, обновляет исходники через `git pull --ff-only` или скачивание `main.zip` без затрагивания занятых DLL). Версия плагина в `IsrionCloth.uplugin` повышена до `1.1.0`.
- **Документация и публикация:** обновлена `README.html`, создан `README.md` (включая раздел про Nanite и качество сетки), подготовлен `.gitignore` и выполнена публикация в `D:\GitHub\IsrionCloth` (`origin/main`).

### Изменённые файлы
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\IsrionCloth.uplugin` — версия `1.1.0`, русское описание, ссылки на GitHub.
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\Source\IsrionCloth\Public\IsrionClothDataTypes.h` — русские `ToolTip`/`DisplayName`, поля режима укрытия и кастомных каналов коллизии.
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\Source\IsrionCloth\Public\IsrionClothProfileAsset.h` — русские `ToolTip`/`DisplayName` для всех полей DataAsset.
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\Source\IsrionCloth\Public\IsrionClothActor.h` / `IsrionClothAnalyzer.h` — русские `ToolTip`/`DisplayName`.
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\Source\IsrionCloth\Public\IsrionClothComponent.h` / `Private\IsrionClothComponent.cpp` — режим укрытия (`bDrapeOverCharacters`, CCD, зазор, защитная сфера), `OverlapMultiByObjectType` по кастомным каналам коллизии (`InteractionCollisionChannels`, `ClothCollisionObjectType`), поддержка капсул/сфер/боксов/мешей.
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\Source\IsrionClothEditor\Public\IsrionClothGitUpdater.h` / `Private\IsrionClothGitUpdater.cpp` — проверка и скачивание обновлений с GitHub.
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\Source\IsrionClothEditor\Public\IsrionClothEditorMode.h` / `Private\IsrionClothEditorMode.cpp` — русские `ToolTip`, перенос параметров укрытия и каналов коллизии в `PlaceGeneratedClothInActiveLevel`.
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\Source\IsrionClothEditor\Public\IsrionClothEditorToolkit.h` / `Private\IsrionClothEditorToolkit.cpp` — чекбокс «Обволакивать персонажа (укрытие)», слайдер зазора, выпадающий список каналов коллизии, кнопка «Обновить плагин с GitHub».
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\Source\IsrionClothEditor\Private\IsrionClothInspectCommandlet.cpp` — тест `DrapeAndCustomChannelAPI`.
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\README.html` / `README.md` — полная документация плагина (включая раздел про Nanite).

### Как проверить
- Сборка: `Build.bat KingdomOfIsrionEditor Win64 Development "C:\UE\KingdomOfIsrion\KingdomOfIsrion.uproject" -waitmutex` — успешно (exit code `0`).
- Автотест: `UnrealEditor-Cmd.exe ... -run=IsrionClothInspect -Mesh="/Game/World/_GENERATED/Tripo_Temp/Shtori/velvet_curtains_98d76a77/StaticMeshes/velvet_curtains_98d76a77.velvet_curtains_98d76a77" -unattended -nop4 -nosplash -NullRHI` — `=== ISRION CLOTH INSPECT: ALL CHECKS PASS ===` (`DrapeAndCustomChannelAPI MaxDistScale=1.68 CustomChanResp=1`).

### Решения и допущения
- При обновлении с GitHub из запущенного редактора намеренно не перезаписываются `Binaries/` и `Intermediate/` (DLL заблокированы процессом `UnrealEditor.exe`); обновляются `Source/`, `.uplugin`, `README.*` и `.work-report/`, после чего редактор просит перезапуск/пересборку.
- В `D:\GitHub\IsrionCloth` добавлен `.gitignore`, исключающий `Binaries/`, `Intermediate/`, `Saved/` и временные файлы IDE.

### Открытые вопросы и риски
- Кнопка «Обновить плагин с GitHub» и интерактивное укрытие персонажа за шторой в живом PIE не тестировались вручную в GUI Unreal Editor (API проверено компиляцией и командлетом `IsrionClothInspect`).

### Ответ пользователю
> Плагин `IsrionCloth v1.1.0` собран, проверен командлетом `IsrionClothInspect` (все проверки PASS, включая `DrapeAndCustomChannelAPI`), снабжён русскими подсказками на всех полях, режимом укрытия за тканью (`bDrapeOverCharacters`), выбором кастомных каналов коллизии (`InteractionCollisionChannels` / `ClothCollisionObjectType`), кнопкой обновления прямо с GitHub (`FIsrionClothGitUpdater`), обновлёнными `README.html` и `README.md` (с разделом про Nanite), обновлённым `work-report`, и опубликован в `D:\GitHub\IsrionCloth` (`origin/main`).
