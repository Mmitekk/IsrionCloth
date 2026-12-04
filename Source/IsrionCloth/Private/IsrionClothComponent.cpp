// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#include "IsrionClothComponent.h"
#include "IsrionClothPresetLibrary.h"
#include "IsrionClothProfileAsset.h"
#include "ChaosCloth/ChaosClothConfig.h"
#include "ChaosCloth/ChaosClothingSimulationInteractor.h"
#include "ClothingAsset.h"
#include "ClothCollisionData.h"
#include "ClothingSimulationInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "GameFramework/Pawn.h"
#include "Components/CapsuleComponent.h"
#include "Components/SphereComponent.h"
#include "Components/BoxComponent.h"
#include "PhysicsEngine/PhysicsAsset.h"

UIsrionClothComponent::UIsrionClothComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;

	VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	bAllowClothActors = true;
	bDisableClothSimulation = false;
	bCollideWithEnvironment = true;
	bForceCollisionUpdate = true;
	bUpdateClothInEditor = true;
	ClothBlendWeight = 1.0f;
	ClothMaxDistanceScale = 1.0f;

	ApplyCollisionChannelSettings();
}

void UIsrionClothComponent::ApplyCollisionChannelSettings()
{
	SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SetCollisionObjectType(ClothCollisionObjectType.GetValue());
	SetCollisionResponseToAllChannels(ECR_Ignore);

	if (bCollideWithWorld)
	{
		SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Overlap);
		SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	}

	for (const TEnumAsByte<ECollisionChannel>& Channel : InteractionCollisionChannels)
	{
		SetCollisionResponseToChannel(Channel.GetValue(), ECR_Overlap);
	}
}

void UIsrionClothComponent::OnRegister()
{
	Super::OnRegister();
	ApplyClothParameters();
}

void UIsrionClothComponent::OnUnregister()
{
	ClearTrackedCharacterCollisions();
	Super::OnUnregister();
}

void UIsrionClothComponent::BeginPlay()
{
	Super::BeginPlay();
	ApplyClothParameters();
}

void UIsrionClothComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bInteractWithCharacters && !bDisableClothSimulation)
	{
		UpdateDynamicClothCollisions();
	}
	else if (bHadExternalCharColliders || TrackedCharCollisionComps.Num() > 0)
	{
		ClearTrackedCharacterCollisions();
	}

	if (bUseLocalWind && WindTurbulence > KINDA_SMALL_NUMBER && !bDisableClothSimulation)
	{
		WindTimeAccum += DeltaTime;
		const FIsrionClothPhysicsParams Params = UIsrionClothPresetLibrary::ComputeEffectiveParams(
			FabricPreset, FabricWeight, SimulationStrength, -1.0f, bEnableSelfCollisions);

		const float GustA = FMath::Sin(WindTimeAccum * WindTurbulenceFreq * 2.0f * PI);
		const float GustB = FMath::Cos(WindTimeAccum * WindTurbulenceFreq * 0.63f * 2.0f * PI);
		const float GustMult = FMath::Max(0.05f, 1.0f + WindTurbulence * (0.65f * GustA + 0.35f * GustB));

		const FVector SideDir(-LocalWindVelocity.Y, LocalWindVelocity.X, 0.0);
		const FVector GustWind = LocalWindVelocity * GustMult + SideDir * (0.18f * WindTurbulence * GustB);
		PushWindToInteractors(Params, GustWind);
	}
}

#if WITH_EDITOR
void UIsrionClothComponent::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropName = PropertyChangedEvent.GetPropertyName();
	if (PropName == GET_MEMBER_NAME_CHECKED(UIsrionClothComponent, ClothProfile) && ClothProfile)
	{
		LoadFromProfile(ClothProfile, true);
		return;
	}

	ApplyClothParameters();
}
#endif

void UIsrionClothComponent::LoadFromProfile(UIsrionClothProfileAsset* InProfile, bool bApplyMesh)
{
	ClothProfile = InProfile;
	if (!InProfile)
	{
		return;
	}

	FabricPreset = InProfile->Settings.FabricPreset;
	FabricWeight = InProfile->Settings.FabricWeight;
	SimulationStrength = InProfile->Settings.SimulationStrength;
	bCollideWithWorld = InProfile->Settings.bCollideWithEnvironment;
	bEnableSelfCollisions = InProfile->Settings.bEnableSelfCollisions;
	ClothCollisionObjectType = InProfile->Settings.ClothCollisionObjectType;
	if (InProfile->Settings.InteractionCollisionChannels.Num() > 0)
	{
		InteractionCollisionChannels = InProfile->Settings.InteractionCollisionChannels;
	}
	bDrapeOverCharacters = InProfile->Settings.bDrapeOverCharacters;
	DrapeClearanceCm = InProfile->Settings.DrapeClearanceCm;
	DrapeMaxDistanceBoost = InProfile->Settings.DrapeMaxDistanceBoost;

	if (bApplyMesh)
	{
		if (USkeletalMesh* LoadedSKM = InProfile->GeneratedSkeletalMesh.LoadSynchronous())
		{
			SetSkeletalMesh(LoadedSKM);
		}
	}

	ApplyClothParameters();
}

void UIsrionClothComponent::SetFabricPreset(EIsrionClothFabricPreset NewPreset, bool bResetWeightToDefault)
{
	FabricPreset = NewPreset;
	if (bResetWeightToDefault)
	{
		FabricWeight = 0.5f;
	}
	ApplyClothParameters();
}

void UIsrionClothComponent::SetFabricWeight(float NewWeight)
{
	FabricWeight = FMath::Clamp(NewWeight, 0.0f, 1.0f);
	ApplyClothParameters();
}

void UIsrionClothComponent::SetSimulationStrength(float NewStrength)
{
	SimulationStrength = FMath::Clamp(NewStrength, 0.0f, 1.0f);
	ApplyClothParameters();
}

void UIsrionClothComponent::SetDrapeOverCharacters(bool bEnable, float InClearanceCm)
{
	bDrapeOverCharacters = bEnable;
	DrapeClearanceCm = FMath::Clamp(InClearanceCm, 1.0f, 25.0f);
	ApplyClothParameters();
}

void UIsrionClothComponent::SetInteractionCollisionChannels(const TArray<TEnumAsByte<ECollisionChannel>>& NewChannels)
{
	InteractionCollisionChannels = NewChannels;
	ApplyClothParameters();
}

void UIsrionClothComponent::ResetClothSimulation()
{
	ForceClothNextUpdateTeleportAndReset();

	if (UClothingSimulationInteractor* BaseSimInteractor = GetClothingSimulationInteractor())
	{
		if (USkeletalMesh* SKM = GetSkeletalMeshAsset())
		{
			for (const TObjectPtr<UClothingAssetBase>& AssetPtr : SKM->GetMeshClothingAssets())
			{
				if (AssetPtr)
				{
					if (UChaosClothingInteractor* ClothInteractor = Cast<UChaosClothingInteractor>(BaseSimInteractor->GetClothingInteractor(AssetPtr->GetFName())))
					{
						ClothInteractor->ResetAndTeleport(true, true);
					}
				}
			}
		}
	}
}

void UIsrionClothComponent::ApplyClothParameters()
{
	ApplyCollisionChannelSettings();

	const FIsrionClothPhysicsParams Params = UIsrionClothPresetLibrary::ComputeEffectiveParams(
		FabricPreset, FabricWeight, SimulationStrength, -1.0f, bEnableSelfCollisions);

	const float DrapeDistMult = bDrapeOverCharacters ? FMath::Clamp(DrapeMaxDistanceBoost, 1.0f, 2.0f) : 1.0f;

	bCollideWithEnvironment = bCollideWithWorld;
	bForceCollisionUpdate = (bCollideWithWorld || bInteractWithCharacters);
	ClothBlendWeight = Params.ClothBlendWeight;
	ClothMaxDistanceScale = Params.MaxDistanceScale * DrapeDistMult;

	UChaosClothingSimulationInteractor* ChaosSimInteractor = Cast<UChaosClothingSimulationInteractor>(GetClothingSimulationInteractor());
	USkeletalMesh* SKM = GetSkeletalMeshAsset();
	if (!ChaosSimInteractor || !SKM)
	{
		return;
	}

	const int32 EffectiveIterations = bDrapeOverCharacters ? FMath::Max(Params.IterationCount, 3) : Params.IterationCount;
	const int32 EffectiveMaxIterations = bDrapeOverCharacters ? FMath::Max(Params.MaxIterationCount, 12) : Params.MaxIterationCount;
	const int32 EffectiveSubsteps = bDrapeOverCharacters ? FMath::Max(Params.SubdivisionCount, 2) : Params.SubdivisionCount;

	ChaosSimInteractor->SetNumIterations(EffectiveIterations);
	ChaosSimInteractor->SetMaxNumIterations(EffectiveMaxIterations);
	ChaosSimInteractor->SetNumSubsteps(EffectiveSubsteps);

	// In Hide & Drape mode:
	// - Clearance is applied ONCE on the smooth character hull capsule (never double-counted into CollisionThickness).
	// - Low friction (<= 0.22) lets cloth glide smoothly over shoulders/head and release cleanly when walking away.
	// - Tight LRA tethers prevent elastic 3-meter stretching; 2 substeps prevent tunneling without CCD vertex-trapping.
	const float EffectiveCollisionThickness = bDrapeOverCharacters
		? FMath::Clamp(Params.CollisionThickness + 0.6f, 1.2f, 2.5f)
		: Params.CollisionThickness;
	const float EffectiveFriction = bDrapeOverCharacters
		? FMath::Min(Params.FrictionCoefficient, 0.22f)
		: Params.FrictionCoefficient;
	const bool bUseCCD = false;
	const float EffectiveTetherStiffness = bDrapeOverCharacters ? FMath::Max(Params.TetherStiffness, 0.96f) : Params.TetherStiffness;
	const float EffectiveTetherScale = bDrapeOverCharacters ? 1.015f : Params.TetherScale;
	const float SafeSelfThickness = FMath::Clamp(Params.SelfCollisionThickness, 0.15f, 0.60f);

	for (const TObjectPtr<UClothingAssetBase>& AssetPtr : SKM->GetMeshClothingAssets())
	{
		if (!AssetPtr)
		{
			continue;
		}

		if (UChaosClothingInteractor* ClothInteractor = Cast<UChaosClothingInteractor>(ChaosSimInteractor->GetClothingInteractor(AssetPtr->GetFName())))
		{
			ClothInteractor->SetMaterial(
				FVector2D(Params.EdgeStiffness, Params.EdgeStiffness),
				FVector2D(Params.BendingStiffness, Params.BendingStiffness),
				FVector2D(Params.AreaStiffness, Params.AreaStiffness));

			ClothInteractor->SetMaterialBuckling(
				FVector2D(Params.BucklingRatio, Params.BucklingRatio),
				FVector2D(Params.BucklingStiffness, Params.BucklingStiffness));

			ClothInteractor->SetLongRangeAttachment(
				FVector2D(EffectiveTetherStiffness, EffectiveTetherStiffness),
				FVector2D(EffectiveTetherScale, EffectiveTetherScale));

			ClothInteractor->SetCollision(
				EffectiveCollisionThickness,
				EffectiveFriction,
				bUseCCD,
				SafeSelfThickness);

			ClothInteractor->SetDamping(Params.DampingCoefficient, Params.LocalDampingCoefficient);
			ClothInteractor->SetGravity(Params.GravityScale, false, FVector(0.0, 0.0, -980.665));
			ClothInteractor->SetAnimDrive(
				FVector2D(Params.AnimDriveStiffness, Params.AnimDriveStiffness),
				FVector2D(Params.AnimDriveDamping, Params.AnimDriveDamping));

			if (bUseLocalWind)
			{
				ClothInteractor->SetWind(
					FVector2D(Params.Drag, Params.Drag),
					FVector2D(Params.Lift, Params.Lift),
					1.225e-6f,
					LocalWindVelocity,
					FVector2D(Params.Drag, Params.Drag),
					FVector2D(Params.Lift, Params.Lift));
			}
			else
			{
				ClothInteractor->SetWind(
					FVector2D(Params.Drag, Params.Drag),
					FVector2D(Params.Lift, Params.Lift),
					1.225e-6f,
					FVector::ZeroVector,
					FVector2D(Params.Drag, Params.Drag),
					FVector2D(Params.Lift, Params.Lift));
			}
		}
	}
}

void UIsrionClothComponent::PushWindToInteractors(const FIsrionClothPhysicsParams& Params, const FVector& WindVec)
{
	UChaosClothingSimulationInteractor* ChaosSimInteractor = Cast<UChaosClothingSimulationInteractor>(GetClothingSimulationInteractor());
	USkeletalMesh* SKM = GetSkeletalMeshAsset();
	if (!ChaosSimInteractor || !SKM)
	{
		return;
	}

	for (const TObjectPtr<UClothingAssetBase>& AssetPtr : SKM->GetMeshClothingAssets())
	{
		if (!AssetPtr)
		{
			continue;
		}
		if (UChaosClothingInteractor* ClothInteractor = Cast<UChaosClothingInteractor>(ChaosSimInteractor->GetClothingInteractor(AssetPtr->GetFName())))
		{
			ClothInteractor->SetWind(
				FVector2D(Params.Drag, Params.Drag),
				FVector2D(Params.Lift, Params.Lift),
				1.225e-6f,
				WindVec,
				FVector2D(Params.Drag, Params.Drag),
				FVector2D(Params.Lift, Params.Lift));
		}
	}
}

void UIsrionClothComponent::ClearTrackedCharacterCollisions()
{
	for (const TWeakObjectPtr<USkeletalMeshComponent>& CompPtr : TrackedCharCollisionComps)
	{
		if (USkeletalMeshComponent* Comp = CompPtr.Get())
		{
			RemoveClothCollisionSources(Comp);
		}
	}
	TrackedCharCollisionComps.Reset();

	if (bHadExternalCharColliders)
	{
		CompleteParallelClothSimulation();
		for (FClothingSimulationInstance& SimInst : GetClothingSimulationInstances())
		{
			if (SimInst.GetClothingSimulation())
			{
				SimInst.ClearExternalCollisions();
			}
		}
		bHadExternalCharColliders = false;
	}
}

void UIsrionClothComponent::UpdateDynamicClothCollisions()
{
	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld() || GetClothingSimulationInstances().Num() == 0)
	{
		return;
	}

	if (InteractionCollisionChannels.Num() == 0)
	{
		if (bHadExternalCharColliders || TrackedCharCollisionComps.Num() > 0)
		{
			ClearTrackedCharacterCollisions();
		}
		return;
	}

	const FBox ExpandedClothBox = Bounds.GetBox().ExpandBy(FMath::Max(20.0f, CharacterInteractionPaddingCm));
	const FTransform ClothWorldToLocal = GetComponentTransform().Inverse();
	const float CompScale = FMath::Max(0.01f, float(GetComponentScale().GetAbsMin()));
	const float ExtraClearanceWorld = bDrapeOverCharacters ? FMath::Clamp(DrapeClearanceCm, 1.0f, 25.0f) : 0.0f;

	FCollisionObjectQueryParams ObjQueryParams;
	for (const TEnumAsByte<ECollisionChannel>& Chan : InteractionCollisionChannels)
	{
		ObjQueryParams.AddObjectTypesToQuery(Chan.GetValue());
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(IsrionClothDynamicOverlap), false);
	if (AActor* OwnerActor = GetOwner())
	{
		QueryParams.AddIgnoredActor(OwnerActor);
	}

	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(
		Overlaps,
		ExpandedClothBox.GetCenter(),
		FQuat::Identity,
		ObjQueryParams,
		FCollisionShape::MakeBox(ExpandedClothBox.GetExtent()),
		QueryParams);

	TArray<TWeakObjectPtr<USkeletalMeshComponent>> DesiredCharMeshes;
	TSet<AActor*> ActorsWithPhysicsAsset;
	TSet<AActor*> ActorsWithCapsuleHull;
	TSet<UPrimitiveComponent*> ProcessedPrimComps;
	FClothCollisionData ExternalColliders;

	for (const FOverlapResult& Res : Overlaps)
	{
		UPrimitiveComponent* PrimComp = Res.GetComponent();
		if (!IsValid(PrimComp) || PrimComp == this || ProcessedPrimComps.Contains(PrimComp))
		{
			continue;
		}
		ProcessedPrimComps.Add(PrimComp);

		AActor* HitActor = PrimComp->GetOwner();

		// 1. Register SkeletalMesh PhysicsAsset ONLY when Hide & Drape is OFF.
		// In Hide & Drape mode, stacking bone-limb capsules AND an outer capsule creates concave pockets
		// that trap cloth vertices and make curtains snag/stretch behind the player.
		if (!bDrapeOverCharacters && bUseCharacterPhysicsAsset)
		{
			if (USkeletalMeshComponent* SkelComp = Cast<USkeletalMeshComponent>(PrimComp))
			{
				if (SkelComp->GetPhysicsAsset() != nullptr)
				{
					DesiredCharMeshes.AddUnique(SkelComp);
					if (HitActor) { ActorsWithPhysicsAsset.Add(HitActor); }
				}
			}
			else if (APawn* HitPawn = Cast<APawn>(HitActor))
			{
				if (!ActorsWithPhysicsAsset.Contains(HitPawn))
				{
					TInlineComponentArray<USkeletalMeshComponent*> PawnMeshes(HitPawn);
					for (USkeletalMeshComponent* PawnMesh : PawnMeshes)
					{
						if (IsValid(PawnMesh) && PawnMesh != this && PawnMesh->GetPhysicsAsset() != nullptr)
						{
							DesiredCharMeshes.AddUnique(PawnMesh);
							ActorsWithPhysicsAsset.Add(HitPawn);
						}
					}
				}
			}
		}

		// 2. Convert primitive shapes into ONE clean, non-overlapping local-space Chaos Cloth collider per actor
		if (UCapsuleComponent* Capsule = Cast<UCapsuleComponent>(PrimComp))
		{
			// Skip duplicate capsule if this actor is already using its PhysicsAsset in normal mode
			if (HitActor && (ActorsWithPhysicsAsset.Contains(HitActor) || ActorsWithCapsuleHull.Contains(HitActor)))
			{
				continue;
			}
			if (HitActor) { ActorsWithCapsuleHull.Add(HitActor); }

			const float BaseRadius = Capsule->GetScaledCapsuleRadius();
			const float WorldRadius = BaseRadius * FMath::Clamp(CharacterCapsuleRadiusScale, 0.5f, 2.5f) + ExtraClearanceWorld;
			const float WorldHalfHeight = Capsule->GetScaledCapsuleHalfHeight() + (bDrapeOverCharacters ? 4.0f : 0.0f);
			const float HalfCyl = FMath::Max(0.0f, WorldHalfHeight - BaseRadius);
			const FVector CenterW = Capsule->GetComponentLocation();
			const FVector UpW = Capsule->GetUpVector();

			const FVector TopL = ClothWorldToLocal.TransformPosition(CenterW + UpW * HalfCyl);
			const FVector BotL = ClothWorldToLocal.TransformPosition(CenterW - UpW * HalfCyl);
			const float LocalRadius = WorldRadius / CompScale;

			const int32 Idx0 = ExternalColliders.Spheres.Add(FClothCollisionPrim_Sphere(LocalRadius, TopL, INDEX_NONE));
			const int32 Idx1 = ExternalColliders.Spheres.Add(FClothCollisionPrim_Sphere(LocalRadius, BotL, INDEX_NONE));
			ExternalColliders.SphereConnections.Add(FClothCollisionPrim_SphereConnection(Idx0, Idx1));
		}
		else if (USphereComponent* Sphere = Cast<USphereComponent>(PrimComp))
		{
			if (HitActor && (ActorsWithPhysicsAsset.Contains(HitActor) || ActorsWithCapsuleHull.Contains(HitActor)))
			{
				continue;
			}
			const FVector CenterL = ClothWorldToLocal.TransformPosition(Sphere->GetComponentLocation());
			const float LocalRadius = (Sphere->GetScaledSphereRadius() + ExtraClearanceWorld) / CompScale;
			ExternalColliders.Spheres.Add(FClothCollisionPrim_Sphere(LocalRadius, CenterL, INDEX_NONE));
		}
		else if (UBoxComponent* Box = Cast<UBoxComponent>(PrimComp))
		{
			if (HitActor && (ActorsWithPhysicsAsset.Contains(HitActor) || ActorsWithCapsuleHull.Contains(HitActor)))
			{
				continue;
			}
			const FTransform PrimLocalTx = Box->GetComponentTransform() * ClothWorldToLocal;
			const FVector HalfExt = (Box->GetScaledBoxExtent() + FVector(ExtraClearanceWorld)) / CompScale;
			ExternalColliders.Boxes.Add(FClothCollisionPrim_Box(PrimLocalTx.GetLocation(), PrimLocalTx.GetRotation(), HalfExt, INDEX_NONE));
		}
		else if (!Cast<USkeletalMeshComponent>(PrimComp))
		{
			if (HitActor && (ActorsWithPhysicsAsset.Contains(HitActor) || ActorsWithCapsuleHull.Contains(HitActor)))
			{
				continue;
			}
			// Custom-channel StaticMesh or other primitive collider: approximate with a box
			const FBoxSphereBounds PrimBounds = PrimComp->Bounds;
			const FVector CenterL = ClothWorldToLocal.TransformPosition(PrimBounds.Origin);
			const FVector HalfExt = (PrimBounds.BoxExtent + FVector(ExtraClearanceWorld)) / CompScale;
			if (HalfExt.GetMin() > 0.1)
			{
				ExternalColliders.Boxes.Add(FClothCollisionPrim_Box(CenterL, FQuat::Identity, HalfExt, INDEX_NONE));
			}
		}
	}

	// Sync ClothCollisionSources for nearby Character PhysicsAssets
	for (int32 i = TrackedCharCollisionComps.Num() - 1; i >= 0; --i)
	{
		USkeletalMeshComponent* Tracked = TrackedCharCollisionComps[i].Get();
		if (!Tracked || !DesiredCharMeshes.Contains(Tracked))
		{
			if (Tracked)
			{
				RemoveClothCollisionSources(Tracked);
			}
			TrackedCharCollisionComps.RemoveAtSwap(i);
		}
	}

	for (const TWeakObjectPtr<USkeletalMeshComponent>& DesiredPtr : DesiredCharMeshes)
	{
		USkeletalMeshComponent* Desired = DesiredPtr.Get();
		if (Desired && !TrackedCharCollisionComps.Contains(Desired))
		{
			if (UPhysicsAsset* PhysAsset = Desired->GetPhysicsAsset())
			{
				AddClothCollisionSource(Desired, PhysAsset);
				TrackedCharCollisionComps.Add(Desired);
			}
		}
	}

	// Push fresh external colliders into each active Chaos Cloth simulation instance
	const bool bHasNewExt = (ExternalColliders.Spheres.Num() > 0 || ExternalColliders.Boxes.Num() > 0);
	if (bHasNewExt || bHadExternalCharColliders)
	{
		CompleteParallelClothSimulation();
		for (FClothingSimulationInstance& SimInst : GetClothingSimulationInstances())
		{
			if (SimInst.GetClothingSimulation())
			{
				SimInst.ClearExternalCollisions();
				if (bHasNewExt)
				{
					SimInst.AddExternalCollisions(ExternalColliders);
				}
			}
		}
		bHadExternalCharColliders = bHasNewExt;
	}

	if (bHasNewExt || TrackedCharCollisionComps.Num() > 0)
	{
		bForceCollisionUpdate = true;
	}
}

void UIsrionClothComponent::StepClothSimulationManual(float DeltaTime)
{
	if (bDisableClothSimulation || !GetSkeletalMeshAsset())
	{
		return;
	}

	const float ClampedDT = FMath::Clamp(DeltaTime, 1.0f / 240.0f, 1.0f / 20.0f);
	RefreshBoneTransforms();

	for (FClothingSimulationInstance& SimInst : GetClothingSimulationInstances())
	{
		if (SimInst.GetClothingSimulation())
		{
			SimInst.SyncClothingInteractor();
			SimInst.FillContextAndPrepareTick(this, ClampedDT, /*bIsInitialization=*/ false);
			SimInst.Simulate();
		}
	}

	FinalizeBoneTransform();
	MarkRenderDynamicDataDirty();
}

void UIsrionClothComponent::GetUpdateClothSimulationData_AnyThread(
	TMap<int32, FClothSimulData>& OutClothSimulData,
	FMatrix& OutLocalToWorld,
	float& OutClothBlendWeight) const
{
	Super::GetUpdateClothSimulationData_AnyThread(OutClothSimulData, OutLocalToWorld, OutClothBlendWeight);

	if (bManualPreviewStepping && OutClothSimulData.Num() == 0 && !bDisableClothSimulation && !bClothingSimulationSuspended)
	{
		OutClothBlendWeight = ClothBlendWeight;
		OutLocalToWorld = GetComponentTransform().ToMatrixWithScale();

		for (const FClothingSimulationInstance& SimInst : GetClothingSimulationInstances())
		{
			if (SimInst.GetClothingSimulation())
			{
				SimInst.AppendSimulationData(OutClothSimulData, this, nullptr);
			}
		}
	}
}
