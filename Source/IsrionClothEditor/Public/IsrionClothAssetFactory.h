// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "IsrionClothDataTypes.h"
#include "IsrionClothAssetFactory.generated.h"

class UStaticMesh;
class USkeletalMesh;
class USkeleton;
class UDynamicMesh;
class UIsrionClothProfileAsset;

/**
 * Converts StaticMesh + per-vertex cloth weights + fabric preset into a native UE 5.8
 * Chaos Cloth SkeletalMesh (plus optional transient preview SkeletalMesh for Static Mesh Editor).
 */
UCLASS()
class ISRIONCLOTHEDITOR_API UIsrionClothAssetFactory : public UObject
{
	GENERATED_BODY()

public:
	/** Creates a clean 1-bone USkeleton ("root") for cloth simulation. */
	static USkeleton* CreateSingleBoneClothSkeleton(UObject* Outer, FName SkeletonName);

	/** Copies StaticMesh LOD0 (RenderData first, avoiding HiRes Nanite stalls) with optional triangle budget cap. */
	static bool CopyStaticMeshLOD0(
		UStaticMesh* SourceStaticMesh,
		UDynamicMesh* OutDynMesh,
		int32 MaxTriangles,
		FString& OutError);

	/** Copies StaticMesh geometry to DynMesh, attaches SkinWeights attribute on NAME_None, and binds all vertices 100% to bone 0 ("root"). */
	static bool PrepareClothDynamicMesh(
		UStaticMesh* SourceStaticMesh,
		USkeleton* Skeleton,
		UDynamicMesh* OutDynMesh,
		FString& OutError,
		int32 MaxRenderTriangles = 0);

	/**
	 * Extracts each active section of SkeletalMesh into UClothingAssetCommon,
	 * maps NormalizedWeights -> MaxDistance weight maps, configures UChaosClothConfig
	 * from Settings, and binds the clothing assets to SkeletalMesh.
	 */
	static bool AttachChaosClothToSkeletalMesh(
		USkeletalMesh* SkeletalMesh,
		const TArray<FVector>& SourceVertPositions,
		const TArray<float>& NormalizedWeights,
		const FIsrionClothSettings& Settings,
		FString& OutMessage);

	/**
	 * Builds a completely transient SkeletalMesh + Chaos Cloth in GetTransientPackage()
	 * for real-time Live Preview inside Static Mesh Editor.
	 */
	static USkeletalMesh* BuildTransientPreviewSkeletalMesh(
		UStaticMesh* SourceStaticMesh,
		const TArray<FVector>& SourceVertPositions,
		const TArray<float>& NormalizedWeights,
		const FIsrionClothSettings& Settings,
		USkeleton*& OutTransientSkeleton,
		FString& OutMessage);

	/**
	 * Full persistent asset generation pipeline:
	 * creates SK_<Name>_Cloth, SKM_<Name>_Cloth, and optional DA_<Name>_ClothProfile
	 * in the same package folder (or /Cloth subfolder if desired).
	 * When OptionalNormalizedWeights is null, automatically analyzes the mesh and computes weights.
	 */
	static bool ExecuteClothGenerationPipeline(
		UStaticMesh* SourceStaticMesh,
		const FIsrionClothSettings& Settings,
		const TArray<float>* OptionalNormalizedWeights,
		FString& OutMessage,
		USkeletalMesh** OutCreatedSKM = nullptr,
		UIsrionClothProfileAsset** OutCreatedProfile = nullptr,
		const TArray<FVector>* OptionalSourcePositions = nullptr);
};
