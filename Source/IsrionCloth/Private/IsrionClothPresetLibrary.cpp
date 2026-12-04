// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#include "IsrionClothPresetLibrary.h"
#include "ChaosCloth/ChaosClothConfig.h"
#include "ClothConfig.h"

#define LOCTEXT_NAMESPACE "IsrionClothPresetLibrary"

FIsrionClothPhysicsParams UIsrionClothPresetLibrary::GetBasePresetParams(EIsrionClothFabricPreset Preset)
{
	FIsrionClothPhysicsParams P;

	switch (Preset)
	{
	case EIsrionClothFabricPreset::Tulle:
		// Very light sheer tulle / veil: catches even gentle breeze, soft billowing folds
		P.Density = 0.06f;
		P.EdgeStiffness = 0.96f;
		P.BendingStiffness = 0.10f;
		P.bUseBendingElements = true;
		P.BucklingRatio = 0.25f;
		P.BucklingStiffness = 0.04f;
		P.AreaStiffness = 0.55f;
		P.TetherStiffness = 0.85f;
		P.TetherScale = 1.03f;
		P.bUseGeodesicDistance = false;
		P.DampingCoefficient = 0.025f;
		P.LocalDampingCoefficient = 0.005f;
		P.Drag = 0.65f;
		P.Lift = 0.45f;
		P.GravityScale = 0.72f;
		P.CollisionThickness = 0.8f;
		P.FrictionCoefficient = 0.25f;
		P.SelfCollisionThickness = 0.35f;
		P.MaxDistanceCm = 85.0f;
		P.IterationCount = 2;
		P.MaxIterationCount = 8;
		P.SubdivisionCount = 1;
		P.DefaultPinMode = EIsrionClothPinMode::TopEdge;
		P.PinBandPercent = 0.06f;
		P.TransitionBandPercent = 0.14f;
		break;

	case EIsrionClothFabricPreset::LightCurtain:
		// Silk / light curtain: graceful drape, smooth reaction to wind
		P.Density = 0.16f;
		P.EdgeStiffness = 0.98f;
		P.BendingStiffness = 0.25f;
		P.bUseBendingElements = true;
		P.BucklingRatio = 0.30f;
		P.BucklingStiffness = 0.10f;
		P.AreaStiffness = 0.72f;
		P.TetherStiffness = 0.92f;
		P.TetherScale = 1.02f;
		P.bUseGeodesicDistance = false;
		P.DampingCoefficient = 0.045f;
		P.LocalDampingCoefficient = 0.01f;
		P.Drag = 0.38f;
		P.Lift = 0.24f;
		P.GravityScale = 0.92f;
		P.CollisionThickness = 1.0f;
		P.FrictionCoefficient = 0.30f;
		P.SelfCollisionThickness = 0.40f;
		P.MaxDistanceCm = 70.0f;
		P.IterationCount = 2;
		P.MaxIterationCount = 10;
		P.SubdivisionCount = 1;
		P.DefaultPinMode = EIsrionClothPinMode::TopEdge;
		P.PinBandPercent = 0.07f;
		P.TransitionBandPercent = 0.14f;
		break;

	case EIsrionClothFabricPreset::HeavyCurtain:
		// Velvet / blackout drapery: weighty, broad slow folds, resists light breeze
		P.Density = 0.55f;
		P.EdgeStiffness = 1.00f;
		P.BendingStiffness = 0.65f;
		P.bUseBendingElements = true;
		P.BucklingRatio = 0.45f;
		P.BucklingStiffness = 0.35f;
		P.AreaStiffness = 0.90f;
		P.TetherStiffness = 0.98f;
		P.TetherScale = 1.005f;
		P.bUseGeodesicDistance = false;
		P.DampingCoefficient = 0.12f;
		P.LocalDampingCoefficient = 0.03f;
		P.Drag = 0.14f;
		P.Lift = 0.08f;
		P.GravityScale = 1.15f;
		P.CollisionThickness = 1.2f;
		P.FrictionCoefficient = 0.38f;
		P.SelfCollisionThickness = 0.50f;
		P.MaxDistanceCm = 48.0f;
		P.IterationCount = 3;
		P.MaxIterationCount = 12;
		P.SubdivisionCount = 2;
		P.DefaultPinMode = EIsrionClothPinMode::TopEdge;
		P.PinBandPercent = 0.09f;
		P.TransitionBandPercent = 0.16f;
		break;

	case EIsrionClothFabricPreset::LightClothing:
		// Cotton / linen shirt, dress, light cape
		P.Density = 0.22f;
		P.EdgeStiffness = 0.99f;
		P.BendingStiffness = 0.35f;
		P.bUseBendingElements = true;
		P.BucklingRatio = 0.35f;
		P.BucklingStiffness = 0.16f;
		P.AreaStiffness = 0.80f;
		P.TetherStiffness = 0.95f;
		P.TetherScale = 1.015f;
		P.bUseGeodesicDistance = false;
		P.DampingCoefficient = 0.06f;
		P.LocalDampingCoefficient = 0.015f;
		P.Drag = 0.26f;
		P.Lift = 0.16f;
		P.GravityScale = 1.0f;
		P.CollisionThickness = 1.2f;
		P.FrictionCoefficient = 0.35f;
		P.SelfCollisionThickness = 0.45f;
		P.MaxDistanceCm = 42.0f;
		P.IterationCount = 2;
		P.MaxIterationCount = 10;
		P.SubdivisionCount = 2;
		P.DefaultPinMode = EIsrionClothPinMode::ClothingTop;
		P.PinBandPercent = 0.22f;
		P.TransitionBandPercent = 0.18f;
		break;

	case EIsrionClothFabricPreset::HeavyClothing:
		// Wool coat, denim, leather cape
		P.Density = 0.52f;
		P.EdgeStiffness = 1.00f;
		P.BendingStiffness = 0.72f;
		P.bUseBendingElements = true;
		P.BucklingRatio = 0.50f;
		P.BucklingStiffness = 0.45f;
		P.AreaStiffness = 0.92f;
		P.TetherStiffness = 0.98f;
		P.TetherScale = 1.005f;
		P.bUseGeodesicDistance = false;
		P.DampingCoefficient = 0.14f;
		P.LocalDampingCoefficient = 0.035f;
		P.Drag = 0.12f;
		P.Lift = 0.06f;
		P.GravityScale = 1.12f;
		P.CollisionThickness = 1.4f;
		P.FrictionCoefficient = 0.45f;
		P.SelfCollisionThickness = 0.55f;
		P.MaxDistanceCm = 28.0f;
		P.IterationCount = 3;
		P.MaxIterationCount = 12;
		P.SubdivisionCount = 2;
		P.DefaultPinMode = EIsrionClothPinMode::ClothingTop;
		P.PinBandPercent = 0.26f;
		P.TransitionBandPercent = 0.20f;
		break;

	case EIsrionClothFabricPreset::Bedsheet:
		// Bedsheet / tablecloth: rests flat on top surface, soft overhanging corners
		P.Density = 0.20f;
		P.EdgeStiffness = 0.98f;
		P.BendingStiffness = 0.30f;
		P.bUseBendingElements = true;
		P.BucklingRatio = 0.32f;
		P.BucklingStiffness = 0.14f;
		P.AreaStiffness = 0.78f;
		P.TetherStiffness = 0.90f;
		P.TetherScale = 1.02f;
		P.bUseGeodesicDistance = false;
		P.DampingCoefficient = 0.08f;
		P.LocalDampingCoefficient = 0.02f;
		P.Drag = 0.24f;
		P.Lift = 0.14f;
		P.GravityScale = 1.02f;
		P.CollisionThickness = 1.0f;
		P.FrictionCoefficient = 0.40f;
		P.SelfCollisionThickness = 0.45f;
		P.MaxDistanceCm = 35.0f;
		P.IterationCount = 2;
		P.MaxIterationCount = 10;
		P.SubdivisionCount = 1;
		P.DefaultPinMode = EIsrionClothPinMode::SurfaceCenter;
		P.PinBandPercent = 0.30f;
		P.TransitionBandPercent = 0.18f;
		break;

	case EIsrionClothFabricPreset::HeavyBlanket:
		// Thick quilt / blanket / heavy bedspread: high mass, stiff broad folds, calm settling
		P.Density = 0.78f;
		P.EdgeStiffness = 1.00f;
		P.BendingStiffness = 0.84f;
		P.bUseBendingElements = true;
		P.BucklingRatio = 0.55f;
		P.BucklingStiffness = 0.60f;
		P.AreaStiffness = 0.95f;
		P.TetherStiffness = 0.98f;
		P.TetherScale = 1.002f;
		P.bUseGeodesicDistance = false;
		P.DampingCoefficient = 0.22f;
		P.LocalDampingCoefficient = 0.05f;
		P.Drag = 0.08f;
		P.Lift = 0.04f;
		P.GravityScale = 1.25f;
		P.CollisionThickness = 1.6f;
		P.FrictionCoefficient = 0.55f;
		P.SelfCollisionThickness = 0.65f;
		P.MaxDistanceCm = 24.0f;
		P.IterationCount = 4;
		P.MaxIterationCount = 14;
		P.SubdivisionCount = 2;
		P.DefaultPinMode = EIsrionClothPinMode::SurfaceCenter;
		P.PinBandPercent = 0.35f;
		P.TransitionBandPercent = 0.20f;
		break;

	case EIsrionClothFabricPreset::BannerFlag:
		// Banner / flag: lively aerodynamic flutter from left edge or top pole
		P.Density = 0.18f;
		P.EdgeStiffness = 0.99f;
		P.BendingStiffness = 0.22f;
		P.bUseBendingElements = true;
		P.BucklingRatio = 0.28f;
		P.BucklingStiffness = 0.08f;
		P.AreaStiffness = 0.75f;
		P.TetherStiffness = 0.94f;
		P.TetherScale = 1.015f;
		P.bUseGeodesicDistance = false;
		P.DampingCoefficient = 0.03f;
		P.LocalDampingCoefficient = 0.008f;
		P.Drag = 0.52f;
		P.Lift = 0.35f;
		P.GravityScale = 0.88f;
		P.CollisionThickness = 1.0f;
		P.FrictionCoefficient = 0.30f;
		P.SelfCollisionThickness = 0.40f;
		P.MaxDistanceCm = 90.0f;
		P.IterationCount = 2;
		P.MaxIterationCount = 10;
		P.SubdivisionCount = 1;
		P.DefaultPinMode = EIsrionClothPinMode::LeftEdge;
		P.PinBandPercent = 0.07f;
		P.TransitionBandPercent = 0.10f;
		break;
	}

	return P;
}

FIsrionClothPhysicsParams UIsrionClothPresetLibrary::ComputeEffectiveParams(
	EIsrionClothFabricPreset Preset,
	float FabricWeight,
	float SimulationStrength,
	float MaxDistanceOverrideCm,
	bool bEnableSelfCollisions)
{
	FIsrionClothPhysicsParams P = GetBasePresetParams(Preset);

	const float ClampedWeight = FMath::Clamp(FabricWeight, 0.0f, 1.0f);
	const float ClampedStrength = FMath::Clamp(SimulationStrength, 0.0f, 1.0f);

	// Exponential mass scaling: 0.0 -> 0.25x, 0.5 -> 1.0x, 1.0 -> 4.0x
	const float WeightFactor = FMath::Pow(4.0f, (ClampedWeight - 0.5f) * 2.0f);
	P.Density = FMath::Clamp(P.Density * WeightFactor, 0.02f, 2.0f);

	// Heavier fabric is stiffer against bending/buckling; lighter fabric bends more easily
	if (ClampedWeight < 0.5f)
	{
		const float Alpha = ClampedWeight * 2.0f; // 0..1
		P.BendingStiffness = FMath::Lerp(FMath::Max(0.03f, P.BendingStiffness * 0.40f), P.BendingStiffness, Alpha);
		P.BucklingStiffness = FMath::Lerp(FMath::Max(0.01f, P.BucklingStiffness * 0.35f), P.BucklingStiffness, Alpha);
	}
	else
	{
		const float Alpha = (ClampedWeight - 0.5f) * 2.0f; // 0..1
		P.BendingStiffness = FMath::Lerp(P.BendingStiffness, FMath::Min(0.97f, P.BendingStiffness + 0.30f), Alpha);
		P.BucklingStiffness = FMath::Lerp(P.BucklingStiffness, FMath::Min(0.92f, P.BucklingStiffness + 0.35f), Alpha);
	}

	// Gravity & Damping increase with weight; Aerodynamic Drag/Lift decrease with weight
	P.GravityScale = FMath::Clamp(P.GravityScale * FMath::Lerp(0.70f, 1.32f, ClampedWeight), 0.25f, 2.5f);
	const float AeroScale = FMath::Lerp(1.65f, 0.42f, ClampedWeight);
	P.Drag = FMath::Clamp(P.Drag * AeroScale, 0.02f, 1.5f);
	P.Lift = FMath::Clamp(P.Lift * AeroScale, 0.01f, 1.2f);
	P.DampingCoefficient = FMath::Clamp(P.DampingCoefficient * FMath::Lerp(0.60f, 1.90f, ClampedWeight), 0.005f, 0.65f);
	P.LocalDampingCoefficient = FMath::Clamp(P.LocalDampingCoefficient * FMath::Lerp(0.50f, 1.80f, ClampedWeight), 0.0f, 0.35f);

	// Simulation strength controls blend weight, travel distance scale, and soft shape-retention drive
	P.ClothBlendWeight = ClampedStrength;
	P.MaxDistanceScale = FMath::Lerp(0.12f, 1.15f, ClampedStrength);
	P.AnimDriveStiffness = FMath::Lerp(0.45f, 0.0f, FMath::Sqrt(ClampedStrength));
	P.AnimDriveDamping = (ClampedStrength < 0.99f) ? 0.20f : 0.0f;

	if (MaxDistanceOverrideCm > 0.5f)
	{
		P.MaxDistanceCm = MaxDistanceOverrideCm;
	}

	P.bUseSelfCollisions = bEnableSelfCollisions;

	return P;
}

void UIsrionClothPresetLibrary::ApplyParamsToChaosConfig(
	const FIsrionClothPhysicsParams& Params,
	UChaosClothConfig* Config,
	UChaosClothSharedSimConfig* SharedConfig)
{
	if (Config)
	{
		Config->MassMode = EClothMassMode::Density;
		Config->Density = Params.Density;

		Config->EdgeStiffnessWeighted = { Params.EdgeStiffness, Params.EdgeStiffness };
		Config->BendingStiffnessWeighted = { Params.BendingStiffness, Params.BendingStiffness };
		Config->bUseBendingElements = Params.bUseBendingElements;
		Config->BucklingRatio = Params.BucklingRatio;
		Config->BucklingStiffnessWeighted = { Params.BucklingStiffness, Params.BucklingStiffness };
		Config->AreaStiffnessWeighted = { Params.AreaStiffness, Params.AreaStiffness };

		Config->TetherStiffness = { Params.TetherStiffness, Params.TetherStiffness };
		Config->TetherScale = { Params.TetherScale, Params.TetherScale };
		Config->bUseGeodesicDistance = Params.bUseGeodesicDistance;

		Config->CollisionThickness = Params.CollisionThickness;
		Config->FrictionCoefficient = Params.FrictionCoefficient;
		// Use culled self-collision spheres instead of raw triangle-point self-collision so
		// double-sided/thin meshes (like curtains) never explode from rest-pose penetration.
		Config->bUseSelfCollisions = false;
		Config->SelfCollisionThickness = FMath::Clamp(Params.SelfCollisionThickness, 0.20f, 0.75f);
		Config->SelfCollisionFriction = 0.05f;
		Config->bUseSelfCollisionSpheres = Params.bUseSelfCollisions;
		Config->SelfCollisionSphereRadius = FMath::Clamp(Params.SelfCollisionThickness, 0.20f, 0.65f);
		Config->SelfCollisionSphereStiffness = 0.35f;
		Config->SelfCollisionSphereRadiusCullMultiplier = 1.6f;

		Config->DampingCoefficient = Params.DampingCoefficient;
		Config->LocalDampingCoefficient = Params.LocalDampingCoefficient;
		Config->bUsePointBasedWindModel = false;
		Config->Drag = { Params.Drag, Params.Drag };
		Config->Lift = { Params.Lift, Params.Lift };

		Config->bUseGravityOverride = false;
		Config->GravityScale = Params.GravityScale;

		Config->AnimDriveStiffness = { Params.AnimDriveStiffness, Params.AnimDriveStiffness };
		Config->AnimDriveDamping = { Params.AnimDriveDamping, Params.AnimDriveDamping };
	}

	if (SharedConfig)
	{
		SharedConfig->IterationCount = Params.IterationCount;
		SharedConfig->MaxIterationCount = Params.MaxIterationCount;
		SharedConfig->SubdivisionCount = Params.SubdivisionCount;
		SharedConfig->bUseLocalSpaceSimulation = true;
	}
}

FText UIsrionClothPresetLibrary::GetPresetDisplayName(EIsrionClothFabricPreset Preset)
{
	switch (Preset)
	{
	case EIsrionClothFabricPreset::Tulle:         return LOCTEXT("PresetTulle", "Тюль / Вуаль");
	case EIsrionClothFabricPreset::LightCurtain:  return LOCTEXT("PresetLightCurtain", "Лёгкая штора");
	case EIsrionClothFabricPreset::HeavyCurtain:  return LOCTEXT("PresetHeavyCurtain", "Плотная штора");
	case EIsrionClothFabricPreset::LightClothing: return LOCTEXT("PresetLightClothing", "Лёгкая одежда");
	case EIsrionClothFabricPreset::HeavyClothing: return LOCTEXT("PresetHeavyClothing", "Плотная одежда");
	case EIsrionClothFabricPreset::Bedsheet:      return LOCTEXT("PresetBedsheet", "Простыня / Скатерть");
	case EIsrionClothFabricPreset::HeavyBlanket:  return LOCTEXT("PresetHeavyBlanket", "Покрывало / Одеяло");
	case EIsrionClothFabricPreset::BannerFlag:    return LOCTEXT("PresetBannerFlag", "Флаг / Знамя");
	}
	return LOCTEXT("PresetUnknown", "Ткань");
}

FText UIsrionClothPresetLibrary::GetPresetDescription(EIsrionClothFabricPreset Preset)
{
	switch (Preset)
	{
	case EIsrionClothFabricPreset::Tulle:         return LOCTEXT("DescTulle", "Невесомая прозрачная ткань: сильно реагирует на ветер, мягкие волны.");
	case EIsrionClothFabricPreset::LightCurtain:  return LOCTEXT("DescLightCurtain", "Шёлк и лёгкие занавески: плавная драпировка, живой отклик на воздух.");
	case EIsrionClothFabricPreset::HeavyCurtain:  return LOCTEXT("DescHeavyCurtain", "Бархат и блэкаут-портьеры: высокая масса, крупные неторопливые складки.");
	case EIsrionClothFabricPreset::LightClothing: return LOCTEXT("DescLightClothing", "Хлопок, лен, платья и лёгкие плащи: баланс жёсткости и свободы.");
	case EIsrionClothFabricPreset::HeavyClothing: return LOCTEXT("DescHeavyClothing", "Шерсть, деним, кожа: держит силуэт, гасит мелкую дрожь.");
	case EIsrionClothFabricPreset::Bedsheet:      return LOCTEXT("DescBedsheet", "Тонкая ткань на поверхности: центр лежит, углы и края свободно свисают.");
	case EIsrionClothFabricPreset::HeavyBlanket:  return LOCTEXT("DescHeavyBlanket", "Тяжёлое одеяло/плед: упругий изгиб, минимальный отклик на сквозняк.");
	case EIsrionClothFabricPreset::BannerFlag:    return LOCTEXT("DescBannerFlag", "Флаг или гобелен: фиксация по краю, активное трепыхание на ветру.");
	}
	return FText::GetEmpty();
}

FText UIsrionClothPresetLibrary::GetPinModeDisplayName(EIsrionClothPinMode Mode)
{
	switch (Mode)
	{
	case EIsrionClothPinMode::AutoByPreset:  return LOCTEXT("PinAuto", "Авто по пресету");
	case EIsrionClothPinMode::TopEdge:       return LOCTEXT("PinTop", "Верхний край");
	case EIsrionClothPinMode::BottomEdge:    return LOCTEXT("PinBottom", "Нижний край");
	case EIsrionClothPinMode::LeftEdge:      return LOCTEXT("PinLeft", "Левый край");
	case EIsrionClothPinMode::RightEdge:     return LOCTEXT("PinRight", "Правый край");
	case EIsrionClothPinMode::SurfaceCenter: return LOCTEXT("PinCenter", "Центр / Опора");
	case EIsrionClothPinMode::ClothingTop:   return LOCTEXT("PinClothing", "Верх / Плечи");
	case EIsrionClothPinMode::OuterBorder:   return LOCTEXT("PinBorder", "Периметр");
	case EIsrionClothPinMode::AllFree:       return LOCTEXT("PinAllFree", "Всё свободно");
	case EIsrionClothPinMode::AllPinned:     return LOCTEXT("PinAllPinned", "Всё закреплено");
	}
	return LOCTEXT("PinAuto", "Авто по пресету");
}

#undef LOCTEXT_NAMESPACE
