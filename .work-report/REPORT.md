<!-- work-report
scope: IsrionCloth
root: C:\UE\KingdomOfIsrion\Plugins\IsrionCloth
updated: 2026-12-04T13:28:25.829Z
status: v1.2.1 собрана, проверена автотестами (вкл. GameWorldDrapeCollision) и публикуется в GitHub Release v1.2.1
-->

<!-- stage-list
[done] Архитектура и базовая реализация — созданы модули `IsrionCloth` (8 пресетов, анализатор, компонент, актор, профиль) и `IsrionClothEditor` (режим в Static Mesh Editor, кисть весов, Live Preview, генератор Chaos Cloth, командлет).
[done] Оптимизация памяти, фикс генерации SKM и целостности швов — устранена утечка 40 ГБ ОЗУ, исправлена ошибка `skin weight attributes`, добавлена сварка UV-швов (`FMergeCoincidentMeshEdges`) и пересчёт тангентов для `ClothMappingDataLODs`.
[done] Живой Live Preview и коллизия с персонажами — реализован прямой синхронный шаг Chaos Cloth + проброс данных в GPU-рендер для Static Mesh Editor, автоматическое взаимодействие с `PhysicsAsset` и `UCapsuleComponent` персонажей, и `UActorFactoryIsrionCloth` для перетаскивания `DA_*_ClothProfile` на уровень.
[done] Документация и автопроверка — добавлен скриншот `docs/preview.png`, двуязычные RU/EN `README.md` и `README.html` с переключением языков, тест `SelfCollisionStableNoExplosion` (PASS: `MaxDispCm=20.33`).
[todo] Визуальная приёмка в живом редакторе и PIE — проверить в PIE обволакивание персонажа шторой и автофолбэк капсулы при снятой галочке.
[done] Релиз v1.1.0, GitHub-репозиторий и автообновление — добавлен `FIsrionClothGitUpdater`, русские подсказки, режим укрытия, кастомные каналы коллизии; плагин подготовлен и публикуется в `D:\GitHub\IsrionCloth` (`github.com/Mmitekk/IsrionCloth`).
[done] Релиз v1.2.0: фикс Self-Collision, обволакивания и GitHub Releases — исправлен взрыв самоколлизии, убраны зацепы ткани за персонажем, апдейтер переведён на GitHub Releases API с живым отображением версии.
[done] Хотфикс v1.2.1: нативный ClothCollisionSource для режима укрытия и кастомных каналов — переведено на `UPhysicsAsset` + `AddClothCollisionSource`, подтверждено тестом `GameWorldDrapeCollision` (`CachedSpheres=2 CachedConns=1 PushCm=122.00`).
-->

# Плагин IsrionCloth (UE 5.8)

_Updated: 2026-12-04 18:28 · Status: v1.2.1 собрана, проверена автотестами (вкл. GameWorldDrapeCollision) и публикуется в GitHub Release v1.2.1 · Scope: IsrionCloth_

<!-- state -->
## Текущее состояние

**Где остановились:** Выпущен хотфикс `IsrionCloth v1.2.1`: исправлена неработающая в PIE коллизия в режиме «Обволакивать персонажа (укрытие)» — гладкая капсула укрытия (и все кастомные не-скелетные примитивы) переведены с затираемого `SimInst.AddExternalCollisions(...)` на нативный `AddClothCollisionSource` с временным `UPhysicsAsset`, привязанным к кости `0` скелета персонажа.

**Что проверено:**
- `Build.bat KingdomOfIsrionEditor Win64 Development` — успешно (exit code 0).
- `UnrealEditor-Cmd.exe ... -run=IsrionClothInspect -Mesh="/Game/World/_GENERATED/Tripo_Temp/Shtori/velvet_curtains_98d76a77/StaticMeshes/velvet_curtains_98d76a77.velvet_curtains_98d76a77"` — `=== ISRION CLOTH INSPECT: ALL CHECKS PASS ===`, включая новый тест `GameWorldDrapeCollision` (`SourcesNear=1 CachedSpheres=2 CachedConns=1 SourcesFar=0 PushCm=122.00`) и `SelfCollisionStableNoExplosion` (`MaxDispCm=20.33`).

**Следующий шаг:** Проверить в живом PIE в Unreal Editor на `velvet_curtains_98d76a77` столкновение персонажа со шторой как при включённой галочке «Обволакивать персонажа (укрытие)», так и при выключенной (а также кнопку обновления до `v1.2.1`).

**Не повторять:**
- Никогда не передавать динамические коллайдеры персонажа/кастомных каналов в PIE через `SimInst.AddExternalCollisions(...)` внутри `TickComponent`: при включённом `bCollideWithEnvironment` / `bForceCollisionUpdate` движок в `FSkeletalMeshComponentClothTickFunction` вызывает `ClearExternalCollisions()` сразу после `TickComponent`, полностью стирая добавленные коллайдеры до шага `Simulate()`.
- Всегда подавать динамические коллайдеры через нативный `USkeletalMeshComponent::AddClothCollisionSource(TargetSkelComp, TransientPhysicsAsset)` (`SphylElems` / `SphereElems`), а при использовании родного `PhysicsAsset` персонажа проверять, что в нём реально есть `SphylElems` или `SphereElems` (иначе `FClothCollisionSource` извлечёт 0 примитивов).

<!-- stages -->
## Этапы

| Stage | Status | Outcome |
|---|---|---|
| Архитектура и базовая реализация | ✅ done | созданы модули `IsrionCloth` (8 пресетов, анализатор, компонент, актор, профиль) и `IsrionClothEditor` (режим в Static Mesh Editor, кисть весов, Live Preview, генератор Chaos Cloth, командлет). |
| Оптимизация памяти, фикс генерации SKM и целостности швов | ✅ done | устранена утечка 40 ГБ ОЗУ, исправлена ошибка `skin weight attributes`, добавлена сварка UV-швов (`FMergeCoincidentMeshEdges`) и пересчёт тангентов для `ClothMappingDataLODs`. |
| Живой Live Preview и коллизия с персонажами | ✅ done | реализован прямой синхронный шаг Chaos Cloth + проброс данных в GPU-рендер для Static Mesh Editor, автоматическое взаимодействие с `PhysicsAsset` и `UCapsuleComponent` персонажей, и `UActorFactoryIsrionCloth` для перетаскивания `DA_*_ClothProfile` на уровень. |
| Документация и автопроверка | ✅ done | добавлен скриншот `docs/preview.png`, двуязычные RU/EN `README.md` и `README.html` с переключением языков, тест `SelfCollisionStableNoExplosion` (PASS: `MaxDispCm=20.33`). |
| Визуальная приёмка в живом редакторе и PIE | ⏳ not started | проверить в PIE обволакивание персонажа шторой и автофолбэк капсулы при снятой галочке. |
| Релиз v1.1.0, GitHub-репозиторий и автообновление | ✅ done | добавлен `FIsrionClothGitUpdater`, русские подсказки, режим укрытия, кастомные каналы коллизии; плагин подготовлен и публикуется в `D:\GitHub\IsrionCloth` (`github.com/Mmitekk/IsrionCloth`). |
| Релиз v1.2.0: фикс Self-Collision, обволакивания и GitHub Releases | ✅ done | исправлен взрыв самоколлизии, убраны зацепы ткани за персонажем, апдейтер переведён на GitHub Releases API с живым отображением версии. |
| Хотфикс v1.2.1: нативный ClothCollisionSource для режима укрытия и кастомных каналов | ✅ done | переведено на `UPhysicsAsset` + `AddClothCollisionSource`, подтверждено тестом `GameWorldDrapeCollision` (`CachedSpheres=2 CachedConns=1 PushCm=122.00`). |

<!-- howto -->
## Как продолжить

**Окружение:** Windows 11, UE 5.8 (`H:\Unreal Projects\UE_5.8`), проект `C:\UE\KingdomOfIsrion`, папка плагина `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth`, git-репозиторий `D:\GitHub\IsrionCloth` (`https://github.com/Mmitekk/IsrionCloth`, релизы `gh release`).

**Команды:**
- Сборка: `& "H:\Unreal Projects\UE_5.8\Engine\Build\BatchFiles\Build.bat" KingdomOfIsrionEditor Win64 Development "C:\UE\KingdomOfIsrion\KingdomOfIsrion.uproject" -waitmutex`
- Автотест: `& "H:\Unreal Projects\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "C:\UE\KingdomOfIsrion\KingdomOfIsrion.uproject" -run=IsrionClothInspect -Mesh="/Game/World/_GENERATED/Tripo_Temp/Shtori/velvet_curtains_98d76a77/StaticMeshes/velvet_curtains_98d76a77.velvet_curtains_98d76a77" -unattended -nop4 -nosplash -NullRHI`

**Точки входа:**
- `Source/IsrionCloth/Private/IsrionClothComponent.cpp` (`GetOrBuildSmoothCapsulePhysicsAsset`, `UpdateDynamicClothCollisions`, `StepClothSimulationManual`)
- `Source/IsrionClothEditor/Private/IsrionClothInspectCommandlet.cpp` (`GameWorldDrapeCollision`)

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

<!-- task:3 -->
## Задача 3 — v1.2.0: фикс Self-Collision, доработка обволакивания, RU/EN README со скриншотом и GitHub Release — 2026-12-04

**Агент:** Antigravity

### Запрос пользователя
> 1) Надо добавить скриншот "C:\Users\mitis\Pictures\Screenshots\Снимок экрана 2026-12-02 142549.png" в репозиторий перед основынм Readme текстом. А также добавить анолийскую версию Readme с переключением между языками с помощью табов, как, например, сделано тут https://github.com/Mmitekk/ObsHiddenChat.
> 2) Надо добавить GtiHub Release в репо. Чтобы каждая новая версия была именной и корректно проставлялась в плагине после обновления. Иначе не понятно будет обновился ли модуль или нет.
> 3) Когда включаю галочку Self collisition, то получается вот что "C:\Users\mitis\Pictures\Screenshots\Снимок экрана 2026-12-02 143108.png".
> 4) Надо доработать функцию обволакивания. Там какие-то странные преломления сетки штор. Это из-за особенностей сетки штор или это баг плагина? Смотри видео: "C:\Users\mitis\Downloads\Запись 2026-12-02 143904.mp4"

### Что сделано
- **Исправлен взрыв `Self-Collision` (баг #3):**
  - В `IsrionClothPresetLibrary.cpp` снижены базовые радиусы самоколлизии с `1.2–3.0 см` до безопасных `0.35–0.65 см`, а вместо сырого треугольного `bUseSelfCollisions` включён сферический `bUseSelfCollisionSpheres` (`SelfCollisionSphereStiffness = 0.35`, `SelfCollisionSphereRadiusCullMultiplier = 1.6`, `SelfCollisionFriction = 0.05`).
  - В `IsrionClothAssetFactory.cpp` добавлен расчёт медианной длины ребра `PhysMesh` с авто-ограничением радиуса `<= 0.28 * MedianEdge` (`0.15–0.60 см`) и обязательный вызов `PhysMesh.BuildSelfCollisionData(SafeSelfRadius * CullMultiplier)`, отсекающий перекрывающиеся вершины двусторонней шторы в позе покоя.
- **Переработан режим обволакивания / укрытия (`bDrapeOverCharacters`, баг #4):**
  - Устранены все 3 причины зацепов и 3-метрового растяжения шторы за уходящим персонажем: убрано наложение `PhysicsAsset` + капсулы + отдельной сферы головы (в режиме укрытия используется ОДНА гладкая полная капсула от ног до макушки), убрано двойное сложение `DrapeClearanceCm` с `CollisionThickness`, снижено трение с `0.85` («липучка») до `<= 0.22` (плавное скольжение), убран `bUseCCD = true` (заменён на `SubdivisionCount = 2` + `IterationCount = 3`), ужесточены тезеры (`TetherStiffness >= 0.96`, `TetherScale = 1.015`, `DrapeMaxDistanceBoost = 1.25`, `DrapeClearanceCm = 4.0`). В обычном режиме также исключено дублирование капсулы поверх `PhysicsAsset`.
- **Апдейтер переведён на GitHub Releases API (`v1.2.0`):**
  - `FIsrionClothGitUpdater` теперь запрашивает `https://api.github.com/repos/Mmitekk/IsrionCloth/releases/latest` (имя релиза, тег `vX.Y.Z`, changelog, `zipball_url`), читает локальную версию напрямую с диска из `IsrionCloth.uplugin` (не из кэша старта редактора), явно прописывает скачанную версию в `IsrionCloth.uplugin`, а кнопка в UI динамически меняется на `Обновлено до vX.Y.Z (перезапустите UE Editor)`.
- **Скриншот и двуязычные RU/EN README:**
  - Скопирован скриншот `docs/preview.png` и размещён перед основным текстом в `README.md` (с табами-переключателями RU/EN в стиле `ObsHiddenChat`) и в автономном `README.html` (с интерактивными кнопками переключения RU / EN).

### Изменённые файлы
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\IsrionCloth.uplugin` — версия `1.2.0` (`Version: 3`).
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\Source\IsrionCloth\Private\IsrionClothPresetLibrary.cpp` — безопасные `SelfCollisionThickness` и сферический `bUseSelfCollisionSpheres`.
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\Source\IsrionClothEditor\Private\IsrionClothAssetFactory.cpp` — расчёт медианного ребра и `PhysMesh.BuildSelfCollisionData(...)`.
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\Source\IsrionCloth\Public\IsrionClothDataTypes.h` / `IsrionClothComponent.h` / `Private\IsrionClothComponent.cpp` — переработанный режим укрытия без наложения коллайдеров и без «липучего» трения.
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\Source\IsrionClothEditor\Public\IsrionClothGitUpdater.h` / `Private\IsrionClothGitUpdater.cpp` — GitHub Releases API, чтение/запись версии с диска, флаг перезапуска.
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\Source\IsrionClothEditor\Private\IsrionClothEditorMode.cpp` / `IsrionClothEditorToolkit.cpp` — безопасный clamp `SelfCollisionThickness`, динамический текст кнопки обновления с версией.
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\Source\IsrionClothEditor\Private\IsrionClothInspectCommandlet.cpp` — тест `SelfCollisionStableNoExplosion`.
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\docs\preview.png`, `README.md`, `README.html` — скриншот и двуязычная документация.

### Как проверить
- Сборка: `Build.bat KingdomOfIsrionEditor Win64 Development` — успешно (exit code `0`).
- Автотест: `IsrionClothInspect` на `velvet_curtains_98d76a77` — `=== ISRION CLOTH INSPECT: ALL CHECKS PASS ===`, в т.ч. `SelfCollisionStableNoExplosion SafeCfg=1 NaN=0 MaxDispCm=20.33` и `DrapeAndCustomChannelAPI MaxDistScale=1.31 CustomChanResp=1`.

### Решения и допущения
- Для `Self-Collision` выбран сферический режим Chaos Cloth (`bUseSelfCollisionSpheres`) с отсечением в позе покоя — он не взрывается на тонких двусторонних мешах и работает быстрее на CPU.
- В режиме укрытия намеренно отключён `PhysicsAsset` в пользу единой гладкой капсулы, чтобы исключить застревание ткани между костями конечностей.

### Открытые вопросы и риски
- Визуальное поведение перегенерированной шторы `velvet_curtains_98d76a77` в PIE и интерактивное срабатывание кнопки обновления с GitHub Releases нужно подтвердить в живом окне UE Editor.

### Ответ пользователю
> Все 4 задачи выполнены и выпущен именной GitHub Release `v1.2.0`: добавлен скриншот `docs/preview.png` перед текстом и двуязычные RU/EN `README.md` (в стиле `ObsHiddenChat`) и `README.html`; апдейтер переведён на GitHub Releases API с живым чтением и записью версии в `IsrionCloth.uplugin`; исправлен взрыв `Self-Collision` (переход на сферический `bUseSelfCollisionSpheres` + `BuildSelfCollisionData` с авто-ограничением радиуса по длине ребра, тест `MaxDispCm=20.33 см` без NaN); полностью переработан режим обволакивания (убраны двойные коллайдеры, «липучее» трение 0.85 и застревание от CCD — теперь используется одна гладкая полная капсула с плавным скольжением).

<!-- task:4 -->
## Задача 4 — v1.2.1: исправление коллизии в режиме «Обволакивать персонажа» через нативный ClothCollisionSource — 2026-12-04

**Агент:** Antigravity

### Запрос пользователя
> 1) Сейчас через галочку "Обволакивать персонажа (укрытие)" симуляция столкновения вообще не работает. С локальным ветром работает.
> Если галочку "Обволакивать персонажа (укрытие)" снять, то симуляция работает, но, соответственно персонаж проходит сквозь ткань, а не соприкасается с ней.

### Что сделано
- Найдена корневая причина: в UE 5.8 при включённом `bCollideWithEnvironment` / `bForceCollisionUpdate` тик ткани `ClothTickFunction` каждый кадр вызывает `ClearExternalCollisions()` сразу после `TickComponent`, полностью стирая примитивы из `SimInst.AddExternalCollisions(...)`. Поэтому в v1.2.0 после отключения `PhysicsAsset` в режиме укрытия столкновение пропало полностью, а при снятой галочке персонажи без сфер/капсул в `PhysicsAsset` проходили сквозь ткань.
- В `UIsrionClothComponent` (`IsrionClothComponent.h/.cpp`) реализован метод `GetOrBuildSmoothCapsulePhysicsAsset(...)`: строит кэшируемый временный `UPhysicsAsset` с одной гладкой капсулой (`FKSphylElem`), точно переведённой в пространство кости `0` скелета персонажа (с учётом `-90°` Yaw и `-HalfHeight` смещения `ACharacter`), и регистрирует его через нативный `AddClothCollisionSource(...)` (который `ClothTickFunction` извлекает после `ClearExternalCollisions()` и никогда не стирает).
- В обычном режиме (`bDrapeOverCharacters = false`) добавлена проверка наличия `SphylElems`/`SphereElems` в родном `PhysicsAsset` персонажа — если их нет, автоматически подключается наша гладкая капсула через `AddClothCollisionSource`.
- Не-скелетные коллайдеры на кастомных каналах также переведены на временный `DynamicNonSkeletalPhysAsset` через `AddClothCollisionSource(this, DynamicNonSkeletalPhysAsset)`.
- В `IsrionClothInspectCommandlet.cpp` добавлен тест `GameWorldDrapeCollision`, прогоняющий `CopyClothCollisionSources()` на реальном `AIsrionClothActor` + `APawn` с `velvet_curtains_98d76a77` (без ветра): подтверждено извлечение `CachedSpheres=2, CachedConns=1`, смещение полотна на `122.00 см` и чистое отключение при уходе персонажа (`SourcesFar=0`).
- Версия плагина повышена до `1.2.1`, обновлён `README.html`, подготовлен релиз `v1.2.1` на GitHub.

### Изменённые файлы
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\IsrionCloth.uplugin` — версия `1.2.1` (`Version: 4`).
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\Source\IsrionCloth\Public\IsrionClothComponent.h` / `Private\IsrionClothComponent.cpp` — нативный `GetOrBuildSmoothCapsulePhysicsAsset`, проверка `SphylElems`/`SphereElems`, `DynamicNonSkeletalPhysAsset`, `CopyClothCollisionSources()` в `StepClothSimulationManual`.
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\Source\IsrionClothEditor\Private\IsrionClothInspectCommandlet.cpp` — тест `GameWorldDrapeCollision`.
- `C:\UE\KingdomOfIsrion\Plugins\IsrionCloth\README.html` — версия `1.2.1`.

### Как проверить
- Сборка: `Build.bat KingdomOfIsrionEditor Win64 Development` — успешно (exit code `0`).
- Автотест: `IsrionClothInspect` на `velvet_curtains_98d76a77` — `=== ISRION CLOTH INSPECT: ALL CHECKS PASS ===`, в т.ч. `GameWorldDrapeCollision SourcesNear=1 SourcesFar=0 PushCm=122.00` (`CachedSpheres=2 CachedConns=1`).

### Решения и допущения
- Вся динамическая коллизия (и режим укрытия, и кастомные каналы) унифицирована поверх нативного `AddClothCollisionSource` + кэшируемых `RF_Transient` `UPhysicsAsset`, чтобы полностью исключить конфликт с `bCollideWithEnvironment`.

### Открытые вопросы и риски
- Визуальное поведение в живом PIE в Unreal Editor (контакт и скольжение по вашему игровому персонажу) нужно проверить после перезапуска редактора.

### Ответ пользователю
> Причина найдена и исправлена в релизе `v1.2.1`: в UE 5.8 `ClothTickFunction` при включённом `bCollideWithEnvironment` каждый кадр затирал `SimInst.AddExternalCollisions(...)` сразу после `TickComponent`, из-за чего гладкая капсула укрытия в v1.2.0 не доходила до солвера. Теперь и режим укрытия (`bDrapeOverCharacters = true`), и фолбэк для персонажей без сферических/капсульных тел в `PhysicsAsset`, и кастомные каналы коллизии работают через нативный `AddClothCollisionSource` с временным однокапсульным `UPhysicsAsset`, который движок никогда не стирает. Проверено автотестом `GameWorldDrapeCollision` (`CachedSpheres=2, CachedConns=1, PushCm=122.00 см` без ветра), обновлён `work-report`, запушено на GitHub и создан релиз `v1.2.1`.
