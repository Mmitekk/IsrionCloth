// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#include "IsrionClothComponent.h"
#include "IsrionClothModule.h"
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
#include "PhysicsEngine/SkeletalBodySetup.h"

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
	else if (TrackedCharCollisionEntries.Num() > 0 || bDynamicNonSkeletalSourceRegistered)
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
	DrapeClearanceCm = FMath::Clamp(InClearanceCm, 1.0f, 20.0f);
	ClearTrackedCharacterCollisions();
	ApplyClothParameters();
}

void UIsrionClothComponent::SetInteractionCollisionChannels(const TArray<TEnumAsByte<ECollisionChannel>>& NewChannels)
{
	InteractionCollisionChannels = NewChannels;
	ClearTrackedCharacterCollisions();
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
	for (const FTrackedClothCollisionEntry& Entry : TrackedCharCollisionEntries)
	{
		if (USkeletalMeshComponent* Comp = Entry.SourceComp.Get())
		{
			if (UPhysicsAsset* PhysAsset = Entry.SourcePhysAsset.Get())
			{
				RemoveClothCollisionSource(Comp, PhysAsset);
			}
			else
			{
				RemoveClothCollisionSources(Comp);
			}
		}
	}
	TrackedCharCollisionEntries.Reset();
	CachedDrapePhysicsAssets.Reset();

	if (bDynamicNonSkeletalSourceRegistered)
	{
		if (DynamicNonSkeletalPhysAsset)
		{
			RemoveClothCollisionSource(this, DynamicNonSkeletalPhysAsset);
		}
		bDynamicNonSkeletalSourceRegistered = false;
	}
}

UPhysicsAsset* UIsrionClothComponent::GetOrBuildSmoothCapsulePhysicsAsset(
	USkeletalMeshComponent* TargetSkelComp,
	UCapsuleComponent* Capsule,
	float ExtraClearanceWorld,
	bool bDrapeMode)
{
	if (!IsValid(TargetSkelComp) || !IsValid(Capsule) || !TargetSkelComp->GetSkeletalMeshAsset() || TargetSkelComp->GetNumBones() <= 0)
	{
		return nullptr;
	}

	// Reuse cached transient UPhysicsAsset while drape/scale parameters are unchanged
	if (TObjectPtr<UPhysicsAsset>* Existing = CachedDrapePhysicsAssets.Find(TargetSkelComp))
	{
		if (IsValid(*Existing))
		{
			return *Existing;
		}
	}

	const FName RootBoneName = TargetSkelComp->GetBoneName(0);
	if (RootBoneName == NAME_None)
	{
		return nullptr;
	}

	UPhysicsAsset* PhysAsset = NewObject<UPhysicsAsset>(this, NAME_None, RF_Transient);
	USkeletalBodySetup* SkelBody = NewObject<USkeletalBodySetup>(PhysAsset, NAME_None, RF_Transient);
	SkelBody->BoneName = RootBoneName;
	SkelBody->CollisionReponse = EBodyCollisionResponse::BodyCollision_Enabled;

	// Compute the character capsule's exact transform relative to bone 0 of TargetSkelComp
	// (automatically accounts for ACharacter's -90 deg Mesh Yaw and -HalfHeight Z offset).
	const FTransform CapsuleWorldTx = Capsule->GetComponentTransform();
	const FTransform BoneWorldTx = TargetSkelComp->GetBoneTransform(0);
	const FTransform CapsuleInBoneSpace = CapsuleWorldTx.GetRelativeTransform(BoneWorldTx);
	const float BoneScale = FMath::Max(0.01f, float(BoneWorldTx.GetScale3D().GetAbsMin()));

	const float BaseRadius = Capsule->GetScaledCapsuleRadius();
	const float WorldRadius = BaseRadius * FMath::Clamp(CharacterCapsuleRadiusScale, 0.5f, 2.5f) + ExtraClearanceWorld;
	const float WorldHalfHeight = Capsule->GetScaledCapsuleHalfHeight() + (bDrapeMode ? 4.0f : 0.0f);
	const float WorldCylLength = FMath::Max(1.0f, 2.0f * (WorldHalfHeight - BaseRadius));

	FKSphylElem Sphyl;
	Sphyl.Center = CapsuleInBoneSpace.GetLocation();
	Sphyl.Rotation = CapsuleInBoneSpace.GetRotation().Rotator();
	Sphyl.Radius = WorldRadius / BoneScale;
	Sphyl.Length = WorldCylLength / BoneScale;
	SkelBody->AggGeom.SphylElems.Add(Sphyl);

	PhysAsset->SkeletalBodySetups.Add(SkelBody);
	PhysAsset->UpdateBodySetupIndexMap();

	CachedDrapePhysicsAssets.Add(TargetSkelComp, PhysAsset);
	return PhysAsset;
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
		if (TrackedCharCollisionEntries.Num() > 0 || bDynamicNonSkeletalSourceRegistered)
		{
			ClearTrackedCharacterCollisions();
		}
		return;
	}

	// Rebuild cached smooth capsule PhysicsAssets if user changed drape/radius settings live
	if (bLastCachedDrapeMode != bDrapeOverCharacters
		|| !FMath::IsNearlyEqual(LastCachedDrapeClearance, DrapeClearanceCm)
		|| !FMath::IsNearlyEqual(LastCachedCapsuleScale, CharacterCapsuleRadiusScale))
	{
		ClearTrackedCharacterCollisions();
		bLastCachedDrapeMode = bDrapeOverCharacters;
		LastCachedDrapeClearance = DrapeClearanceCm;
		LastCachedCapsuleScale = CharacterCapsuleRadiusScale;
	}

	const float Pad = FMath::Max(40.0f, CharacterInteractionPaddingCm);
	FBox ExpandedClothBox = Bounds.GetBox();
	if (!ExpandedClothBox.IsValid || ExpandedClothBox.GetExtent().GetMax() < 1.0)
	{
		ExpandedClothBox = FBox::BuildAABB(GetComponentLocation(), FVector(100.0));
	}
	ExpandedClothBox = ExpandedClothBox.ExpandBy(Pad);

	const float ExtraClearanceWorld = bDrapeOverCharacters ? FMath::Clamp(DrapeClearanceCm, 1.0f, 20.0f) : 0.0f;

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

	TArray<FTrackedClothCollisionEntry> DesiredSources;
	TSet<AActor*> HandledSkeletalActors;
	TSet<UPrimitiveComponent*> ProcessedPrimComps;

	// Non-skeletal custom-channel primitives (capsules, spheres, boxes, moving static meshes without a SkeletalMesh)
	// are fed via a transient UPhysicsAsset attached to THIS component's root bone (0) through AddClothCollisionSource,
	// because UE 5.8's ClothTickFunction wipes raw SimInst.AddExternalCollisions() when bCollideWithEnvironment is active!
	TArray<FKSphylElem> NonSkeletalCapsules;
	TArray<FKSphereElem> NonSkeletalSpheres;

	const FTransform OwnBone0WorldTx = (GetNumBones() > 0) ? GetBoneTransform(0) : GetComponentTransform();
	const float OwnBoneScale = FMath::Max(0.01f, float(OwnBone0WorldTx.GetScale3D().GetAbsMin()));

	auto AddDesiredSource = [&](USkeletalMeshComponent* Comp, UPhysicsAsset* Asset)
	{
		if (!IsValid(Comp) || !IsValid(Asset))
		{
			return;
		}
		for (const FTrackedClothCollisionEntry& E : DesiredSources)
		{
			if (E.SourceComp.Get() == Comp && E.SourcePhysAsset.Get() == Asset)
			{
				return;
			}
		}
		FTrackedClothCollisionEntry Entry;
		Entry.SourceComp = Comp;
		Entry.SourcePhysAsset = Asset;
		DesiredSources.Add(Entry);
	};

	// First pass: discover characters / skeletal actors on matching channels and bind ONE clean native ClothCollisionSource
	for (const FOverlapResult& Res : Overlaps)
	{
		UPrimitiveComponent* PrimComp = Res.GetComponent();
		if (!IsValid(PrimComp) || PrimComp == this)
		{
			continue;
		}

		AActor* HitActor = PrimComp->GetOwner();
		if (!IsValid(HitActor) || HandledSkeletalActors.Contains(HitActor))
		{
			continue;
		}

		USkeletalMeshComponent* ActorSkelMesh = Cast<USkeletalMeshComponent>(PrimComp);
		if (!ActorSkelMesh)
		{
			TInlineComponentArray<USkeletalMeshComponent*> SkelComps(HitActor);
			for (USkeletalMeshComponent* Cand : SkelComps)
			{
				if (IsValid(Cand) && Cand != this && Cand->GetSkeletalMeshAsset() != nullptr && Cand->GetNumBones() > 0)
				{
					ActorSkelMesh = Cand;
					break;
				}
			}
		}

		if (ActorSkelMesh && ActorSkelMesh != this && ActorSkelMesh->GetSkeletalMeshAsset() != nullptr && ActorSkelMesh->GetNumBones() > 0)
		{
			UCapsuleComponent* ActorCapsule = HitActor->FindComponentByClass<UCapsuleComponent>();

			if (bDrapeOverCharacters)
			{
				// Hide & Drape mode: ONE single smooth full-height capsule PhysicsAsset bound natively to ActorSkelMesh bone 0.
				// Never wiped by ClothTickFunction and has zero limb gaps/pockets that snag cloth!
				if (ActorCapsule)
				{
					if (UPhysicsAsset* DrapeAsset = GetOrBuildSmoothCapsulePhysicsAsset(ActorSkelMesh, ActorCapsule, ExtraClearanceWorld, true))
					{
						AddDesiredSource(ActorSkelMesh, DrapeAsset);
						HandledSkeletalActors.Add(HitActor);
					}
				}
				else if (UPhysicsAsset* NativeAsset = ActorSkelMesh->GetPhysicsAsset())
				{
					AddDesiredSource(ActorSkelMesh, NativeAsset);
					HandledSkeletalActors.Add(HitActor);
				}
			}
			else
			{
				// Normal mode: use the character's native PhysicsAsset limbs ONLY if it actually contains
				// Sphere or Sphyl (capsule) primitives (which FClothCollisionSource requires);
				// otherwise fall back to our smooth capsule PhysicsAsset bound natively to ActorSkelMesh.
				UPhysicsAsset* NativePhys = (bUseCharacterPhysicsAsset) ? ActorSkelMesh->GetPhysicsAsset() : nullptr;
				bool bNativeHasClothPrims = false;
				if (NativePhys)
				{
					for (const TObjectPtr<USkeletalBodySetup>& BS : NativePhys->SkeletalBodySetups)
					{
						if (BS && (BS->AggGeom.SphylElems.Num() > 0 || BS->AggGeom.SphereElems.Num() > 0))
						{
							bNativeHasClothPrims = true;
							break;
						}
					}
				}

				if (bNativeHasClothPrims)
				{
					AddDesiredSource(ActorSkelMesh, NativePhys);
					HandledSkeletalActors.Add(HitActor);
				}
				else if (ActorCapsule)
				{
					if (UPhysicsAsset* CapAsset = GetOrBuildSmoothCapsulePhysicsAsset(ActorSkelMesh, ActorCapsule, 0.0f, false))
					{
						AddDesiredSource(ActorSkelMesh, CapAsset);
						HandledSkeletalActors.Add(HitActor);
					}
				}
			}
		}
	}

	// Second pass: non-skeletal actors/primitives on custom collision channels (pawns without SkeletalMesh, moving props, etc.)
	for (const FOverlapResult& Res : Overlaps)
	{
		UPrimitiveComponent* PrimComp = Res.GetComponent();
		if (!IsValid(PrimComp) || PrimComp == this || ProcessedPrimComps.Contains(PrimComp))
		{
			continue;
		}
		ProcessedPrimComps.Add(PrimComp);

		AActor* HitActor = PrimComp->GetOwner();
		if (HitActor && HandledSkeletalActors.Contains(HitActor))
		{
			continue;
		}

		if (UCapsuleComponent* Capsule = Cast<UCapsuleComponent>(PrimComp))
		{
			const FTransform CapLocalTx = Capsule->GetComponentTransform().GetRelativeTransform(OwnBone0WorldTx);
			const float BaseRadius = Capsule->GetScaledCapsuleRadius();
			const float WorldRadius = BaseRadius * FMath::Clamp(CharacterCapsuleRadiusScale, 0.5f, 2.5f) + ExtraClearanceWorld;
			const float WorldHalfHeight = Capsule->GetScaledCapsuleHalfHeight() + (bDrapeOverCharacters ? 4.0f : 0.0f);
			const float WorldCylLen = FMath::Max(1.0f, 2.0f * (WorldHalfHeight - BaseRadius));

			FKSphylElem Sphyl;
			Sphyl.Center = CapLocalTx.GetLocation();
			Sphyl.Rotation = CapLocalTx.GetRotation().Rotator();
			Sphyl.Radius = WorldRadius / OwnBoneScale;
			Sphyl.Length = WorldCylLen / OwnBoneScale;
			NonSkeletalCapsules.Add(Sphyl);
		}
		else if (USphereComponent* Sphere = Cast<USphereComponent>(PrimComp))
		{
			const FVector CenterL = OwnBone0WorldTx.InverseTransformPosition(Sphere->GetComponentLocation());
			FKSphereElem Sph;
			Sph.Center = CenterL;
			Sph.Radius = (Sphere->GetScaledSphereRadius() + ExtraClearanceWorld) / OwnBoneScale;
			NonSkeletalSpheres.Add(Sph);
		}
		else if (UBoxComponent* Box = Cast<UBoxComponent>(PrimComp))
		{
			// Approximate custom-channel box with a smooth enclosing capsule along its longest axis
			const FVector Ext = Box->GetScaledBoxExtent();
			const FTransform BoxLocalTx = Box->GetComponentTransform().GetRelativeTransform(OwnBone0WorldTx);
			const float MinR = float(FMath::Min(Ext.X, FMath::Min(Ext.Y, Ext.Z))) + ExtraClearanceWorld;
			const float MaxE = float(Ext.GetMax());
			FKSphylElem Sphyl;
			Sphyl.Center = BoxLocalTx.GetLocation();
			Sphyl.Rotation = BoxLocalTx.GetRotation().Rotator();
			Sphyl.Radius = FMath::Max(2.0f, MinR) / OwnBoneScale;
			Sphyl.Length = FMath::Max(1.0f, 2.0f * FMath::Max(0.0f, MaxE - MinR)) / OwnBoneScale;
			NonSkeletalCapsules.Add(Sphyl);
		}
		else if (!Cast<USkeletalMeshComponent>(PrimComp))
		{
			const FBoxSphereBounds PrimBounds = PrimComp->Bounds;
			const float R = float(PrimBounds.SphereRadius) * 0.75f + ExtraClearanceWorld;
			if (R > 1.0f)
			{
				FKSphereElem Sph;
				Sph.Center = OwnBone0WorldTx.InverseTransformPosition(PrimBounds.Origin);
				Sph.Radius = R / OwnBoneScale;
				NonSkeletalSpheres.Add(Sph);
			}
		}
	}

	// Sync native ClothCollisionSources for SkeletalMesh actors (never wiped by ClothTickFunction!)
	for (int32 i = TrackedCharCollisionEntries.Num() - 1; i >= 0; --i)
	{
		const FTrackedClothCollisionEntry& Cur = TrackedCharCollisionEntries[i];
		USkeletalMeshComponent* Comp = Cur.SourceComp.Get();
		UPhysicsAsset* Asset = Cur.SourcePhysAsset.Get();

		bool bStillDesired = false;
		if (Comp && Asset)
		{
			for (const FTrackedClothCollisionEntry& D : DesiredSources)
			{
				if (D.SourceComp.Get() == Comp && D.SourcePhysAsset.Get() == Asset)
				{
					bStillDesired = true;
					break;
				}
			}
		}

		if (!bStillDesired)
		{
			if (Comp)
			{
				if (Asset) { RemoveClothCollisionSource(Comp, Asset); }
				else { RemoveClothCollisionSources(Comp); }
			}
			TrackedCharCollisionEntries.RemoveAtSwap(i);
		}
	}

	for (const FTrackedClothCollisionEntry& D : DesiredSources)
	{
		USkeletalMeshComponent* Comp = D.SourceComp.Get();
		UPhysicsAsset* Asset = D.SourcePhysAsset.Get();
		if (!Comp || !Asset) { continue; }

		bool bAlreadyTracked = false;
		for (const FTrackedClothCollisionEntry& Cur : TrackedCharCollisionEntries)
		{
			if (Cur.SourceComp.Get() == Comp && Cur.SourcePhysAsset.Get() == Asset)
			{
				bAlreadyTracked = true;
				break;
			}
		}

		if (!bAlreadyTracked)
		{
			AddClothCollisionSource(Comp, Asset);
			TrackedCharCollisionEntries.Add(D);
		}
	}

	// Sync dynamic non-skeletal custom-channel primitives via transient UPhysicsAsset on THIS component
	const bool bHasNonSkeletal = (NonSkeletalCapsules.Num() > 0 || NonSkeletalSpheres.Num() > 0) && GetNumBones() > 0;
	if (bHasNonSkeletal)
	{
		if (bDynamicNonSkeletalSourceRegistered && DynamicNonSkeletalPhysAsset)
		{
			RemoveClothCollisionSource(this, DynamicNonSkeletalPhysAsset);
			bDynamicNonSkeletalSourceRegistered = false;
		}

		if (!DynamicNonSkeletalPhysAsset)
		{
			DynamicNonSkeletalPhysAsset = NewObject<UPhysicsAsset>(this, NAME_None, RF_Transient);
			USkeletalBodySetup* NewBody = NewObject<USkeletalBodySetup>(DynamicNonSkeletalPhysAsset, NAME_None, RF_Transient);
			NewBody->BoneName = GetBoneName(0);
			NewBody->CollisionReponse = EBodyCollisionResponse::BodyCollision_Enabled;
			DynamicNonSkeletalPhysAsset->SkeletalBodySetups.Add(NewBody);
		}

		USkeletalBodySetup* DynBody = DynamicNonSkeletalPhysAsset->SkeletalBodySetups[0];
		DynBody->BoneName = GetBoneName(0);
		DynBody->AggGeom.SphylElems = MoveTemp(NonSkeletalCapsules);
		DynBody->AggGeom.SphereElems = MoveTemp(NonSkeletalSpheres);
		DynamicNonSkeletalPhysAsset->UpdateBodySetupIndexMap();

		AddClothCollisionSource(this, DynamicNonSkeletalPhysAsset);
		bDynamicNonSkeletalSourceRegistered = true;
	}
	else if (bDynamicNonSkeletalSourceRegistered)
	{
		if (DynamicNonSkeletalPhysAsset)
		{
			RemoveClothCollisionSource(this, DynamicNonSkeletalPhysAsset);
		}
		bDynamicNonSkeletalSourceRegistered = false;
	}

	if (TrackedCharCollisionEntries.Num() > 0 || bDynamicNonSkeletalSourceRegistered)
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
	if (GetClothCollisionSources().Num() > 0)
	{
		CopyClothCollisionSources();
	}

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
