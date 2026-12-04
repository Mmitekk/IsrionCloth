// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "IsrionClothDataTypes.generated.h"

// Категории физических пресетов тканей для Chaos Cloth в UE 5.8.
UENUM(BlueprintType)
enum class EIsrionClothFabricPreset : uint8
{
	Tulle         UMETA(DisplayName = "Тюль / Вуаль",               ToolTip = "Невесомая прозрачная ткань: минимальная масса, сильный отклик на ветер, мягкие волны."),
	LightCurtain  UMETA(DisplayName = "Лёгкая штора / Шёлк",        ToolTip = "Шёлк и тонкие занавески: плавная драпировка и живой отклик на сквозняк и касание."),
	HeavyCurtain  UMETA(DisplayName = "Плотная штора / Портьера",   ToolTip = "Бархат и блэкаут-портьеры: высокая масса, крупные неторопливые складки."),
	LightClothing UMETA(DisplayName = "Лёгкая одежда / Хлопок",     ToolTip = "Хлопок, лён, платья и лёгкие плащи: баланс подвижности и удержания формы."),
	HeavyClothing UMETA(DisplayName = "Плотная одежда / Шерсть",    ToolTip = "Шерсть, деним, кожа: жёсткий изгиб, держит силуэт и гасит мелкую дрожь."),
	Bedsheet      UMETA(DisplayName = "Простыня / Скатерть",        ToolTip = "Ткань на горизонтальной поверхности: центр лежит на опоре, края свободно свисают."),
	HeavyBlanket  UMETA(DisplayName = "Плотное покрывало / Одеяло", ToolTip = "Тяжёлое одеяло или плед: максимальная плотность и упругость складок."),
	BannerFlag    UMETA(DisplayName = "Флаг / Знамя",               ToolTip = "Флаг или гобелен: фиксация по краю древка и активное трепыхание на ветру.")
};

// Стратегия автоматического закрепления вершин при генерации карты весов.
UENUM(BlueprintType)
enum class EIsrionClothPinMode : uint8
{
	AutoByPreset  UMETA(DisplayName = "Авто по пресету и форме",   ToolTip = "Автоматически подбирает схему закрепления по выбранному пресету и ориентации меша."),
	TopEdge       UMETA(DisplayName = "Верхний край (Карниз)",     ToolTip = "Закрепляет верхнюю полосу меша — оптимально для штор, тюли и гобеленов."),
	BottomEdge    UMETA(DisplayName = "Нижний край",               ToolTip = "Закрепляет нижний край меша — для стоячих полотен и декораций."),
	LeftEdge      UMETA(DisplayName = "Левый край (Древко)",       ToolTip = "Закрепляет левый край вдоль оси — оптимально для флагов и знамён."),
	RightEdge     UMETA(DisplayName = "Правый край",               ToolTip = "Закрепляет правый край меша."),
	SurfaceCenter UMETA(DisplayName = "Центр / Опора (Покрывало)", ToolTip = "Фиксирует центральную верхнюю плоскость, оставляя свисающие края свободными."),
	ClothingTop   UMETA(DisplayName = "Верх / Плечи (Одежда)",     ToolTip = "Фиксирует плечевую и верхнюю зону, освобождая подол и рукава."),
	OuterBorder   UMETA(DisplayName = "Периметр / Рамка",          ToolTip = "Закрепляет внешний контур меша (батут, тент, натянутый парус)."),
	AllFree       UMETA(DisplayName = "Всё свободно (1.0)",        ToolTip = "Назначает вес 1.0 всем вершинам — ткань полностью свободна."),
	AllPinned     UMETA(DisplayName = "Всё закреплено (0.0)",      ToolTip = "Назначает вес 0.0 всем вершинам — ткань полностью зафиксирована.")
};

// Инструмент кисти для ручной настройки карты весов ткани.
UENUM(BlueprintType)
enum class EIsrionClothBrushTool : uint8
{
	Paint      UMETA(DisplayName = "Кисть (Paint)",        ToolTip = "Плавно красит вершины к заданному целевому весу (0 = закреплено, 1 = свободно)."),
	Smooth     UMETA(DisplayName = "Сгладить (Smooth)",    ToolTip = "Смягчает резкие переходы между закреплёнными и подвижными участками."),
	PinErase   UMETA(DisplayName = "Закрепить (Pin 0)",    ToolTip = "Намертво закрепляет вершины под кистью (вес = 0.0)."),
	FillIsland UMETA(DisplayName = "Залить остров (Fill)", ToolTip = "Заливает весь связный элемент геометрии под курсором выбранным целевым весом.")
};

// Итоговые физические параметры Chaos Cloth, рассчитанные из пресета и ползунков.
USTRUCT(BlueprintType, meta = (ToolTip = "Вычисленный набор физических параметров Chaos Cloth на основе пресета, веса ткани и силы симуляции."))
struct ISRIONCLOTH_API FIsrionClothPhysicsParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mass", meta = (DisplayName = "Плотность (кг/м²)", ToolTip = "Поверхностная плотность ткани (кг/м²). Чем выше значение, тем тяжелее ткань и тем слабее на неё действует ветер."))
	float Density = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material", meta = (DisplayName = "Жёсткость растяжения", ToolTip = "Сопротивление ткани растяжению вдоль рёбер (0..1). Значения ближе к 1 предотвращают резиновое вытягивание полотна."))
	float EdgeStiffness = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material", meta = (DisplayName = "Жёсткость изгиба", ToolTip = "Сопротивление ткани сгибанию (0..1). Низкие значения дают мелкие мягкие складки (тюль), высокие — крупные плотные (бархат, одеяло)."))
	float BendingStiffness = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material", meta = (DisplayName = "Использовать Bending Elements", ToolTip = "Включает продвинутую модель изгиба Chaos Cloth с поддержкой преломления складок (Buckling)."))
	bool bUseBendingElements = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material", meta = (DisplayName = "Порог залома (Buckling Ratio)", ToolTip = "Угол сжатия, после которого ткань образует мягкий залом вместо жёсткого сопротивления изгибу (0..1)."))
	float BucklingRatio = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material", meta = (DisplayName = "Жёсткость залома", ToolTip = "Жёсткость ткани после преодоления порога Buckling Ratio (0..1)."))
	float BucklingStiffness = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material", meta = (DisplayName = "Сохранение площади", ToolTip = "Сопротивление треугольников ткани изменению своей площади (0..1)."))
	float AreaStiffness = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Long Range", meta = (DisplayName = "Жёсткость тезеров (LRA)", ToolTip = "Сила дальних связей от закреплённых точек к подвижным (0..1). Предотвращает чрезмерное провисание штор и одежды."))
	float TetherStiffness = 0.90f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Long Range", meta = (DisplayName = "Запас длины тезеров", ToolTip = "Допустимый коэффициент удлинения дальних связей (1.0 = без растяжения, >1.0 = небольшой запас хода)."))
	float TetherScale = 1.02f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Long Range", meta = (DisplayName = "Геодезические тезеры", ToolTip = "Расчёт длин тезеров по поверхности сетки вместо прямой. Рекомендуется держать выключенным (false) на высокополигональных мешах для экономии памяти и CPU."))
	bool bUseGeodesicDistance = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Environment", meta = (DisplayName = "Общее затухание", ToolTip = "Глобальное демпфирование скорости движения ткани (0..1). Гасит лишние колебания и дрожь."))
	float DampingCoefficient = 0.04f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Environment", meta = (DisplayName = "Локальное затухание", ToolTip = "Внутреннее демпфирование колебаний относительно движения компонента."))
	float LocalDampingCoefficient = 0.01f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Environment", meta = (DisplayName = "Сопротивление воздуху (Drag)", ToolTip = "Коэффициент аэродинамического сопротивления — насколько сильно ветер толкает ткань вдоль потока."))
	float Drag = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Environment", meta = (DisplayName = "Подъёмная сила (Lift)", ToolTip = "Коэффициент аэродинамического подъёма — создаёт живые волны и парусность при косом ветре."))
	float Lift = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Environment", meta = (DisplayName = "Масштаб гравитации", ToolTip = "Множитель силы тяжести для ткани (1.0 = стандартная земная гравитация)."))
	float GravityScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation", meta = (DisplayName = "Сила удержания исходной позы", ToolTip = "Жёсткость AnimDrive (0..1), мягко подтягивающая ткань к исходной форме. Автоматически растёт при уменьшении «Силы симуляции»."))
	float AnimDriveStiffness = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation", meta = (DisplayName = "Демпфирование AnimDrive", ToolTip = "Затухание пружины возврата к исходной позе."))
	float AnimDriveDamping = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision", meta = (DisplayName = "Толщина коллизии (см)", ToolTip = "Зазор в сантиметрах, на котором ткань останавливается перед поверхностью коллайдеров и персонажа."))
	float CollisionThickness = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision", meta = (DisplayName = "Трение при столкновении", ToolTip = "Коэффициент трения ткани о стены и тело персонажа (0 = скользкий шёлк, 1 = цепкий бархат/шерсть)."))
	float FrictionCoefficient = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision", meta = (DisplayName = "Самопересечения (Self-Collision)", ToolTip = "Включает столкновение складок ткани друг с другом. Повышает нагрузку на CPU."))
	bool bUseSelfCollisions = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision", meta = (DisplayName = "Толщина Self-Collision (см)", ToolTip = "Минимальная дистанция между складками одной ткани при включённых самопересечениях."))
	float SelfCollisionThickness = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Simulation", meta = (DisplayName = "Макс. ход вершин (см)", ToolTip = "Максимальное смещение в сантиметрах для полностью свободных вершин (вес 1.0) относительно исходной позы."))
	float MaxDistanceCm = 65.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Simulation", meta = (DisplayName = "Вес смешивания (Blend)", ToolTip = "Доля физической симуляции в финальной позиции меша (0 = статика, 1 = 100% симуляция)."))
	float ClothBlendWeight = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Simulation", meta = (DisplayName = "Масштаб макс. хода", ToolTip = "Динамический множитель карты MaxDistance в реальном времени."))
	float MaxDistanceScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Solver", meta = (DisplayName = "Итерации солвера", ToolTip = "Количество итераций решения ограничений Chaos Cloth за подшаг. Больше = жёстче и точнее, но дороже по CPU."))
	int32 IterationCount = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Solver", meta = (DisplayName = "Макс. итераций солвера", ToolTip = "Верхний предел итераций Chaos Cloth при сложных столкновениях."))
	int32 MaxIterationCount = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Solver", meta = (DisplayName = "Подшаги (Substeps)", ToolTip = "Количество физических подшагов за кадр. Увеличивает стабильность при быстром движении персонажа и укрытии за тканью."))
	int32 SubdivisionCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Auto Pin", meta = (DisplayName = "Режим закрепления по умолчанию", ToolTip = "Схема автозакрепления, рекомендованная для данного пресета ткани."))
	EIsrionClothPinMode DefaultPinMode = EIsrionClothPinMode::TopEdge;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Auto Pin", meta = (DisplayName = "Ширина зоны закрепления", ToolTip = "Доля размера меша (0..1), закрепляемая жёстко при авторазметке."))
	float PinBandPercent = 0.08f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Auto Pin", meta = (DisplayName = "Ширина переходной зоны", ToolTip = "Доля размера меша (0..1) для плавного градиента от закреплённой зоны к полностью подвижной."))
	float TransitionBandPercent = 0.14f;
};

// Пользовательские настройки ткани, сохраняемые в редакторе, JSON-разметке и профиле DA_*_ClothProfile.
USTRUCT(BlueprintType, meta = (ToolTip = "Основные настройки симуляции ткани: пресет, вес, сила, коллизии, режим укрытия персонажа и бюджет полигонов."))
struct ISRIONCLOTH_API FIsrionClothSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fabric", meta = (DisplayName = "Пресет ткани", ToolTip = "Базовый тип ткани (тюль, штора, одежда, покрывало, флаг), определяющий её физический характер."))
	EIsrionClothFabricPreset FabricPreset = EIsrionClothFabricPreset::LightCurtain;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fabric", meta = (DisplayName = "Вес ткани", ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0", ToolTip = "Ползунок массы и плотности ткани (0 = сверхлёгкая воздушная, 0.5 = норма пресета, 1.0 = тяжёлая плотная)."))
	float FabricWeight = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fabric", meta = (DisplayName = "Сила симуляции", ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0", ToolTip = "Интенсивность физики ткани (0 = статичный меш без движения, 1.0 = полная свобода Chaos Cloth)."))
	float SimulationStrength = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fabric", meta = (DisplayName = "Макс. ход (см)", ClampMin = "1.0", ClampMax = "500.0", UIMin = "5.0", UIMax = "200.0", ToolTip = "Максимальное расстояние в сантиметрах, на которое могут отклоняться полностью свободные вершины (вес 1.0)."))
	float MaxDistanceCm = 65.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Auto Pin", meta = (DisplayName = "Схема автозакрепления", ToolTip = "Алгоритм автоматического закрепления неподвижной части ткани (карниз, плечи, центр опоры, край флага)."))
	EIsrionClothPinMode PinMode = EIsrionClothPinMode::AutoByPreset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Auto Pin", meta = (DisplayName = "Зона закрепления", ClampMin = "0.01", ClampMax = "0.60", ToolTip = "Доля меша (0.01..0.60), которая будет полностью зафиксирована (вес = 0) при авторазметке."))
	float PinBandPercent = 0.08f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Auto Pin", meta = (DisplayName = "Переходная зона", ClampMin = "0.0", ClampMax = "0.50", ToolTip = "Ширина мягкого градиента (0..0.50) от закреплённого края к свободному полотну."))
	float TransitionBandPercent = 0.14f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision", meta = (DisplayName = "Коллизия с миром", ToolTip = "Включает столкновение ткани со стенами, мебелью и статичными объектами уровня."))
	bool bCollideWithEnvironment = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision", meta = (DisplayName = "Самопересечения (Self-Collision)", ToolTip = "Включает столкновение складок ткани между собой (повышает нагрузку на CPU)."))
	bool bEnableSelfCollisions = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision", meta = (DisplayName = "Объектный канал ткани", ToolTip = "Канал коллизии самой ткани (Collision Object Type). По умолчанию WorldDynamic — можно указать кастомный канал из Project Settings -> Collision."))
	TEnumAsByte<ECollisionChannel> ClothCollisionObjectType = ECC_WorldDynamic;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision", meta = (DisplayName = "Каналы взаимодействия", ToolTip = "Список каналов коллизии (включая кастомные из Project Settings), объекты на которых будут толкать и раздвигать ткань. По умолчанию Pawn и PhysicsBody."))
	TArray<TEnumAsByte<ECollisionChannel>> InteractionCollisionChannels = { ECC_Pawn, ECC_PhysicsBody };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision|Hide & Drape", meta = (DisplayName = "Обволакивать персонажа (укрытие)", ToolTip = "Режим укрытия (прятки за шторой/покрывалом): строит единую гладкую защитную капсулу вокруг тела и головы персонажа (без карманов PhysicsAsset), снижает трение для плавного скольжения, повышает подшаги и сохраняет жёсткие тезеры от растягивания, чтобы ткань мягко накрывала силуэт без зацепов."))
	bool bDrapeOverCharacters = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision|Hide & Drape", meta = (DisplayName = "Зазор укрытия (см)", ClampMin = "1.0", ClampMax = "20.0", UIMin = "1.0", UIMax = "12.0", EditCondition = "bDrapeOverCharacters", ToolTip = "Дополнительный защитный отступ гладкой оболочки вокруг тела и головы персонажа в режиме укрытия (см), чтобы сетка игрока не проглядывала сквозь ткань."))
	float DrapeClearanceCm = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision|Hide & Drape", meta = (DisplayName = "Запас растяжения при укрытии", ClampMin = "1.0", ClampMax = "2.0", UIMin = "1.0", UIMax = "1.6", EditCondition = "bDrapeOverCharacters", ToolTip = "Множитель допустимого отклонения ткани (MaxDistanceScale), позволяющий шторе мягко огибать персонажа без резинового растяжения."))
	float DrapeMaxDistanceBoost = 1.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Performance", meta = (DisplayName = "Бюджет симул. сетки (тр.)", ClampMin = "500", ClampMax = "12000", UIMin = "500", UIMax = "10000", ToolTip = "Максимальное число треугольников физической прокси-сетки Chaos Cloth. Оптимально 2000–4000 тр. для стабильных 60+ FPS без утечек памяти."))
	int32 MaxSimTriangles = 3000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Performance", meta = (DisplayName = "Лимит рендер-сетки LOD0 (тр.)", ClampMin = "0", ClampMax = "100000", UIMin = "0", UIMax = "60000", ToolTip = "Ограничение полигонов итогового SkeletalMesh (0 = без упрощения, >0 автоматически упрощает тяжёлые модели с сохранением UV и сваркой швов)."))
	int32 MaxRenderTriangles = 25000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Output", meta = (DisplayName = "Создавать профиль (DA_*_ClothProfile)", ToolTip = "Сохраняет рядом с SKM DataAsset-профиль с настройками ткани, который можно перетаскивать прямо на сцену."))
	bool bGenerateProfileAsset = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Output", meta = (DisplayName = "Перезаписывать существующие ассеты", ToolTip = "Если включено, повторная генерация обновляет существующие SKM/SK/DA без создания дубликатов."))
	bool bOverwriteExistingAssets = true;
};
