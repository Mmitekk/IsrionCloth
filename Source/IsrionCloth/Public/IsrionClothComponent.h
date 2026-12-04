// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/SkeletalMeshComponent.h"
#include "IsrionClothDataTypes.h"
#include "IsrionClothComponent.generated.h"

class UIsrionClothProfileAsset;

// Компонент симуляции ткани на базе Chaos Cloth с живыми ползунками,
// настраиваемыми каналами коллизии, режимом укрытия персонажа и локальным ветром.
UCLASS(ClassGroup = (Physics), meta = (BlueprintSpawnableComponent, DisplayName = "Isrion Cloth", ToolTip = "Компонент симуляции ткани (Chaos Cloth) с пресетами, ползунками веса/силы, кастомными каналами коллизии, режимом укрытия за шторой и ветром."))
class ISRIONCLOTH_API UIsrionClothComponent : public USkeletalMeshComponent
{
	GENERATED_BODY()

public:
	UIsrionClothComponent(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Cloth|Profile", meta = (DisplayName = "Профиль ткани (DataAsset)", ToolTip = "Ассет профиля (DA_*_ClothProfile). При назначении автоматически подставляет SkeletalMesh, пресет, вес, силу симуляции и настройки коллизии."))
	TObjectPtr<UIsrionClothProfileAsset> ClothProfile = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Cloth|Simulation", meta = (DisplayName = "Пресет ткани", ToolTip = "Физический тип ткани (тюль, лёгкая/плотная штора, одежда, простыня, одеяло, флаг). Меняется в реальном времени."))
	EIsrionClothFabricPreset FabricPreset = EIsrionClothFabricPreset::LightCurtain;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Cloth|Simulation", meta = (DisplayName = "Вес ткани", ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0", ToolTip = "Ползунок веса ткани (0.0 = сверхлёгкая воздушная, 0.5 = норма пресета, 1.0 = тяжёлая и плотная)."))
	float FabricWeight = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Cloth|Simulation", meta = (DisplayName = "Сила симуляции", ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0", ToolTip = "Степень свободы физики (0.0 = статичная поза без деформации, 1.0 = полная симуляция Chaos Cloth)."))
	float SimulationStrength = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Cloth|Collision", meta = (DisplayName = "Коллизия с миром", ToolTip = "Включает столкновение ткани со статичной и динамичной геометрией уровня (стены, пол, мебель)."))
	bool bCollideWithWorld = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Cloth|Collision", meta = (DisplayName = "Самопересечения (Self-Collision)", ToolTip = "Включает столкновение складок полотна друг с другом. Повышает нагрузку на процессор."))
	bool bEnableSelfCollisions = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Cloth|Collision", meta = (DisplayName = "Объектный канал ткани", ToolTip = "Канал коллизии самой ткани (Collision Object Type). Можно назначить любой стандартный или кастомный канал из Project Settings -> Collision."))
	TEnumAsByte<ECollisionChannel> ClothCollisionObjectType = ECC_WorldDynamic;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Cloth|Collision", meta = (DisplayName = "Каналы коллизии для симуляции", ToolTip = "Список объектных каналов (включая кастомные из Project Settings -> Collision), с которыми взаимодействует ткань. Объекты на этих каналах будут толкать и раздвигать полотно."))
	TArray<TEnumAsByte<ECollisionChannel>> InteractionCollisionChannels = { ECC_Pawn, ECC_PhysicsBody };

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Cloth|Collision", meta = (DisplayName = "Взаимодействовать с персонажами и объектами", ToolTip = "Автоматически обнаруживает ближайших персонажей и объекты на указанных каналах коллизии и передаёт их коллайдеры в симуляцию Chaos Cloth."))
	bool bInteractWithCharacters = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Cloth|Collision", meta = (DisplayName = "Запас зоны поиска (см)", ClampMin = "20.0", ClampMax = "600.0", EditCondition = "bInteractWithCharacters", ToolTip = "Дополнительный радиус вокруг габаритов ткани (в см), в пределах которого ищутся подходящие персонажи и объекты коллизии."))
	float CharacterInteractionPaddingCm = 160.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Cloth|Collision", meta = (DisplayName = "Множитель радиуса капсулы", ClampMin = "0.5", ClampMax = "2.5", EditCondition = "bInteractWithCharacters", ToolTip = "Коэффициент расширения капсулы персонажа (например, 1.15), чтобы ткань мягко огибала корпус без протыкания."))
	float CharacterCapsuleRadiusScale = 1.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Cloth|Collision", meta = (DisplayName = "Использовать PhysicsAsset персонажа", EditCondition = "bInteractWithCharacters", ToolTip = "Если включено (при выключенном режиме укрытия), подключает точные коллайдеры конечностей из PhysicsAsset персонажа вместо общей капсулы. В режиме укрытия автоматически используется единая гладкая капсула, чтобы ткань не цеплялась за зазоры между костями."))
	bool bUseCharacterPhysicsAsset = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Cloth|Hide & Drape", meta = (DisplayName = "Обволакивать персонажа (укрытие)", ToolTip = "Режим укрытия (прятки за шторой/покрывалом): строит единую гладкую защитную капсулу вокруг тела и головы персонажа (без карманов PhysicsAsset), снижает трение для плавного скольжения ткани, повышает подшаги и жёсткость тезеров против зацепов и резинового растяжения."))
	bool bDrapeOverCharacters = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Cloth|Hide & Drape", meta = (DisplayName = "Зазор укрытия (см)", ClampMin = "1.0", ClampMax = "20.0", UIMin = "1.0", UIMax = "12.0", EditCondition = "bDrapeOverCharacters", ToolTip = "Дополнительный отступ гладкой защитной капсулы от тела и головы персонажа (в см), предотвращающий проглядывание полигонов персонажа сквозь штору."))
	float DrapeClearanceCm = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Cloth|Hide & Drape", meta = (DisplayName = "Запас растяжения при укрытии", ClampMin = "1.0", ClampMax = "2.0", UIMin = "1.0", UIMax = "1.6", EditCondition = "bDrapeOverCharacters", ToolTip = "Умеренно увеличивает допустимый ход ткани (MaxDistanceScale) в режиме укрытия, чтобы полотно мягко огибало персонажа без вытягивания в длину."))
	float DrapeMaxDistanceBoost = 1.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Cloth|Wind", meta = (DisplayName = "Использовать локальный ветер", ToolTip = "Включает собственный вектор ветра с порывами конкретно для этой ткани (независимо от глобального WindDirectionalSource)."))
	bool bUseLocalWind = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Cloth|Wind", meta = (DisplayName = "Вектор локального ветра (см/с)", EditCondition = "bUseLocalWind", ToolTip = "Направление и скорость локального ветра в мировых координатах (см/с)."))
	FVector LocalWindVelocity = FVector(180.0, 0.0, 0.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Cloth|Wind", meta = (DisplayName = "Турбулентность (порывы)", ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0", EditCondition = "bUseLocalWind", ToolTip = "Сила живых порывов и колебаний направления ветра (0 = ровный поток, 1 = сильные порывы)."))
	float WindTurbulence = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Cloth|Wind", meta = (DisplayName = "Частота порывов (Гц)", ClampMin = "0.1", ClampMax = "5.0", UIMin = "0.1", UIMax = "5.0", EditCondition = "bUseLocalWind", ToolTip = "Частота смены порывов ветра в герцах."))
	float WindTurbulenceFreq = 1.2f;

	UFUNCTION(BlueprintCallable, Category = "Isrion Cloth", meta = (DisplayName = "Применить параметры ткани", ToolTip = "Передаёт текущий пресет, вес, силу симуляции, режим укрытия, каналы коллизии и ветер в активную симуляцию Chaos Cloth."))
	void ApplyClothParameters();

	UFUNCTION(BlueprintCallable, Category = "Isrion Cloth", meta = (DisplayName = "Загрузить из профиля", ToolTip = "Применяет настройки (и при bApplyMesh = true сам SkeletalMesh) из указанного DataAsset-профиля ткани."))
	void LoadFromProfile(UIsrionClothProfileAsset* InProfile, bool bApplyMesh = true);

	UFUNCTION(BlueprintCallable, Category = "Isrion Cloth", meta = (DisplayName = "Установить пресет ткани", ToolTip = "Меняет физический пресет ткани в реальном времени."))
	void SetFabricPreset(EIsrionClothFabricPreset NewPreset, bool bResetWeightToDefault = false);

	UFUNCTION(BlueprintCallable, Category = "Isrion Cloth", meta = (DisplayName = "Установить вес ткани", ToolTip = "Меняет вес/плотность ткани (0..1) в реальном времени."))
	void SetFabricWeight(float NewWeight);

	UFUNCTION(BlueprintCallable, Category = "Isrion Cloth", meta = (DisplayName = "Установить силу симуляции", ToolTip = "Меняет силу симуляции ткани (0..1) в реальном времени."))
	void SetSimulationStrength(float NewStrength);

	UFUNCTION(BlueprintCallable, Category = "Isrion Cloth", meta = (DisplayName = "Переключить режим укрытия", ToolTip = "Включает или выключает режим обволакивания персонажа (защита от протыкания ткани телом) в реальном времени."))
	void SetDrapeOverCharacters(bool bEnable, float InClearanceCm = 6.0f);

	UFUNCTION(BlueprintCallable, Category = "Isrion Cloth", meta = (DisplayName = "Задать каналы коллизии", ToolTip = "Обновляет список каналов коллизии (включая кастомные), с которыми взаимодействует ткань, и сразу применяет их."))
	void SetInteractionCollisionChannels(const TArray<TEnumAsByte<ECollisionChannel>>& NewChannels);

	UFUNCTION(BlueprintCallable, Category = "Isrion Cloth", meta = (DisplayName = "Сбросить симуляцию ткани", ToolTip = "Мгновенно возвращает ткань в исходную не деформированную позу."))
	void ResetClothSimulation();

	/** Включает синхронный ручной шаг и прямой проброс вершин в GPU-рендер (используется в Live Preview редактора Static Mesh). */
	UPROPERTY(Transient)
	bool bManualPreviewStepping = false;

	/** Выполняет один синхронный шаг Chaos Cloth без TickTaskManager (для превью-миров редактора). */
	void StepClothSimulationManual(float DeltaTime);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetUpdateClothSimulationData_AnyThread(TMap<int32, FClothSimulData>& OutClothSimulData, FMatrix& OutLocalToWorld, float& OutClothBlendWeight) const override;

protected:
	virtual void OnRegister() override;
	virtual void OnUnregister() override;
	virtual void BeginPlay() override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

private:
	void ApplyCollisionChannelSettings();
	void PushWindToInteractors(const FIsrionClothPhysicsParams& Params, const FVector& WindVec);
	void UpdateDynamicClothCollisions();
	void ClearTrackedCharacterCollisions();
	class UPhysicsAsset* GetOrBuildSmoothCapsulePhysicsAsset(
		USkeletalMeshComponent* TargetSkelComp,
		class UCapsuleComponent* Capsule,
		float ExtraClearanceWorld,
		bool bDrapeMode);

	struct FTrackedClothCollisionEntry
	{
		TWeakObjectPtr<USkeletalMeshComponent> SourceComp;
		TWeakObjectPtr<class UPhysicsAsset> SourcePhysAsset;
	};

	TArray<FTrackedClothCollisionEntry> TrackedCharCollisionEntries;

	/** Cached transient single-capsule UPhysicsAssets for smooth Hide & Drape / non-PhysicsAsset pawns. */
	UPROPERTY(Transient)
	TMap<TWeakObjectPtr<USkeletalMeshComponent>, TObjectPtr<class UPhysicsAsset>> CachedDrapePhysicsAssets;

	/** Cached transient UPhysicsAsset attached to this component for non-skeletal custom-channel primitives. */
	UPROPERTY(Transient)
	TObjectPtr<class UPhysicsAsset> DynamicNonSkeletalPhysAsset = nullptr;

	bool bDynamicNonSkeletalSourceRegistered = false;
	bool bLastCachedDrapeMode = false;
	float LastCachedDrapeClearance = -1.0f;
	float LastCachedCapsuleScale = -1.0f;
	float WindTimeAccum = 0.0f;
};
