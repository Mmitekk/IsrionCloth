// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "IsrionClothDataTypes.h"
#include "IsrionClothPresetLibrary.generated.h"

class UChaosClothConfig;
class UChaosClothSharedSimConfig;

/**
 * Physical preset catalog and parameter scaling math for IsrionCloth.
 */
UCLASS()
class ISRIONCLOTH_API UIsrionClothPresetLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Returns the unscaled baseline parameters for a fabric preset (corresponding to FabricWeight = 0.5, SimulationStrength = 1.0). */
	UFUNCTION(BlueprintPure, Category = "Isrion Cloth|Presets")
	static FIsrionClothPhysicsParams GetBasePresetParams(EIsrionClothFabricPreset Preset);

	/** Computes effective Chaos Cloth parameters scaled by FabricWeight [0..1] and SimulationStrength [0..1]. */
	UFUNCTION(BlueprintPure, Category = "Isrion Cloth|Presets")
	static FIsrionClothPhysicsParams ComputeEffectiveParams(
		EIsrionClothFabricPreset Preset,
		float FabricWeight = 0.5f,
		float SimulationStrength = 1.0f,
		float MaxDistanceOverrideCm = -1.0f,
		bool bEnableSelfCollisions = false);

	/** Applies computed parameters directly into UE's UChaosClothConfig and UChaosClothSharedSimConfig. */
	static void ApplyParamsToChaosConfig(
		const FIsrionClothPhysicsParams& Params,
		UChaosClothConfig* Config,
		UChaosClothSharedSimConfig* SharedConfig);

	/** Localized display name for fabric presets. */
	UFUNCTION(BlueprintPure, Category = "Isrion Cloth|Presets")
	static FText GetPresetDisplayName(EIsrionClothFabricPreset Preset);

	/** Short Russian description of the preset's physical feel. */
	UFUNCTION(BlueprintPure, Category = "Isrion Cloth|Presets")
	static FText GetPresetDescription(EIsrionClothFabricPreset Preset);

	/** Localized display name for auto-pinning modes. */
	UFUNCTION(BlueprintPure, Category = "Isrion Cloth|Presets")
	static FText GetPinModeDisplayName(EIsrionClothPinMode Mode);
};
