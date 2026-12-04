// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#include "IsrionClothAssetFactory.h"
#include "IsrionClothEditorModule.h"
#include "IsrionClothPresetLibrary.h"
#include "IsrionClothAnalyzer.h"
#include "IsrionClothProfileAsset.h"

#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/Skeleton.h"
#include "Rendering/SkeletalMeshModel.h"
#include "Rendering/SkeletalMeshLODModel.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "SkinnedAssetCompiler.h"
#include "Materials/MaterialInterface.h"
#include "ReferenceSkeleton.h"
#include "UDynamicMesh.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "DynamicMesh/DynamicMeshAttributeSet.h"
#include "DynamicMesh/DynamicVertexSkinWeightsAttribute.h"
#include "DynamicMesh/MeshNormals.h"
#include "DynamicMesh/Operations/MergeCoincidentMeshEdges.h"
#include "BoneWeights.h"

#include "GeometryScript/MeshAssetFunctions.h"
#include "GeometryScript/MeshBoneWeightFunctions.h"
#include "GeometryScript/CreateNewAssetUtilityFunctions.h"
#include "GeometryScript/MeshSimplifyFunctions.h"

#include "ClothingAsset.h"
#include "ClothLODData.h"
#include "ClothPhysicalMeshData.h"
#include "ClothVertBoneData.h"
#include "PointWeightMap.h"
#include "Utils/ClothingMeshUtils.h"
#include "ChaosCloth/ChaosClothConfig.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "UObject/UnrealType.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"

namespace
{
	struct FSourceSpatialLookup
	{
		TArray<FVector> Positions;
		TArray<float> Weights;
		TMap<FIntVector, TArray<int32>> Grid;
		float CellSize = 1.0f;

		void Build(const TArray<FVector>& InPositions, const TArray<float>& InWeights)
		{
			Positions = InPositions;
			Weights = InWeights;
			Grid.Reset();

			if (Positions.Num() == 0)
			{
				return;
			}

			FBox Bounds(ForceInit);
			for (const FVector& P : Positions)
			{
				Bounds += P;
			}
			const float MaxExtent = float(Bounds.GetSize().GetMax());
			CellSize = FMath::Clamp(MaxExtent * 0.025f, 0.25f, 15.0f);

			Grid.Reserve(Positions.Num());
			for (int32 i = 0; i < Positions.Num(); ++i)
			{
				const FIntVector Key(
					FMath::FloorToInt(Positions[i].X / CellSize),
					FMath::FloorToInt(Positions[i].Y / CellSize),
					FMath::FloorToInt(Positions[i].Z / CellSize));
				Grid.FindOrAdd(Key).Add(i);
			}
		}

		float SampleNormalizedWeight(const FVector& QueryPos) const
		{
			if (Positions.Num() == 0 || Weights.Num() != Positions.Num())
			{
				return 1.0f;
			}

			const FIntVector BaseKey(
				FMath::FloorToInt(QueryPos.X / CellSize),
				FMath::FloorToInt(QueryPos.Y / CellSize),
				FMath::FloorToInt(QueryPos.Z / CellSize));

			float BestDistSq = BIG_NUMBER;
			int32 BestIdx = INDEX_NONE;

			for (int32 dx = -1; dx <= 1; ++dx)
			{
				for (int32 dy = -1; dy <= 1; ++dy)
				{
					for (int32 dz = -1; dz <= 1; ++dz)
					{
						if (const TArray<int32>* Bucket = Grid.Find(BaseKey + FIntVector(dx, dy, dz)))
						{
							for (int32 Idx : *Bucket)
							{
								const float D2 = float(FVector::DistSquared(QueryPos, Positions[Idx]));
								if (D2 < BestDistSq)
								{
									BestDistSq = D2;
									BestIdx = Idx;
								}
							}
						}
					}
				}
			}

			if (BestIdx != INDEX_NONE)
			{
				return FMath::Clamp(Weights[BestIdx], 0.0f, 1.0f);
			}

			// Fallback linear scan if query point fell outside 1-cell neighborhood
			for (int32 i = 0; i < Positions.Num(); ++i)
			{
				const float D2 = float(FVector::DistSquared(QueryPos, Positions[i]));
				if (D2 < BestDistSq)
				{
					BestDistSq = D2;
					BestIdx = i;
				}
			}

			return (BestIdx != INDEX_NONE) ? FMath::Clamp(Weights[BestIdx], 0.0f, 1.0f) : 1.0f;
		}
	};

	UPackage* CreateOrLoadTargetPackage(const FString& PackageName, bool bOverwriteExisting)
	{
		if (bOverwriteExisting)
		{
			if (UPackage* Existing = FindPackage(nullptr, *PackageName))
			{
				return Existing;
			}
		}
		return CreatePackage(*PackageName);
	}
}

USkeleton* UIsrionClothAssetFactory::CreateSingleBoneClothSkeleton(UObject* Outer, FName SkeletonName)
{
	UObject* TargetOuter = Outer ? Outer : GetTransientPackage();
	const EObjectFlags Flags = (TargetOuter == GetTransientPackage()) ? RF_Transient : (RF_Public | RF_Standalone);

	const FName FinalName = (SkeletonName != NAME_None)
		? SkeletonName
		: MakeUniqueObjectName(TargetOuter, USkeleton::StaticClass(), TEXT("SK_ClothRoot"));

	USkeleton* Existing = FindObject<USkeleton>(TargetOuter, *FinalName.ToString());
	USkeleton* Skeleton = Existing ? Existing : NewObject<USkeleton>(TargetOuter, FinalName, Flags);
	if (!Skeleton)
	{
		return nullptr;
	}

	if (Skeleton->GetReferenceSkeleton().GetNum() == 0)
	{
		FReferenceSkeletonModifier Modifier(Skeleton);
		Modifier.Add(FMeshBoneInfo(FName(TEXT("root")), TEXT("root"), INDEX_NONE), FTransform::Identity);
	}

	return Skeleton;
}

bool UIsrionClothAssetFactory::CopyStaticMeshLOD0(
	UStaticMesh* SourceStaticMesh,
	UDynamicMesh* OutDynMesh,
	int32 MaxTriangles,
	FString& OutError)
{
	if (!SourceStaticMesh || !OutDynMesh)
	{
		OutError = TEXT("Некорректные входные данные для чтения StaticMesh.");
		return false;
	}

	FGeometryScriptCopyMeshFromAssetOptions CopyOpts;
	CopyOpts.bApplyBuildSettings = true;
	CopyOpts.bRequestTangents = true;
	CopyOpts.bIgnoreRemoveDegenerates = false;
	CopyOpts.bUseBuildScale = true;

	// When Nanite is OFF, read SourceModel LOD0 first so UV/normal seams stay topologically welded.
	// When Nanite is ON, prefer RenderData LOD0 (fallback mesh) so multi-million-tri HiRes Nanite data is avoided.
	FGeometryScriptMeshReadLOD ReadLOD;
	const bool bIsNanite = SourceStaticMesh->IsNaniteEnabled();
	ReadLOD.LODType = bIsNanite ? EGeometryScriptLODType::RenderData : EGeometryScriptLODType::SourceModel;
	ReadLOD.LODIndex = 0;

	EGeometryScriptOutcomePins Outcome = EGeometryScriptOutcomePins::Failure;
	UGeometryScriptLibrary_StaticMeshFunctions::CopyMeshFromStaticMesh(
		SourceStaticMesh, OutDynMesh, CopyOpts, ReadLOD, Outcome);

	if (Outcome != EGeometryScriptOutcomePins::Success)
	{
		ReadLOD.LODType = bIsNanite ? EGeometryScriptLODType::SourceModel : EGeometryScriptLODType::RenderData;
		ReadLOD.LODIndex = 0;
		UGeometryScriptLibrary_StaticMeshFunctions::CopyMeshFromStaticMesh(
			SourceStaticMesh, OutDynMesh, CopyOpts, ReadLOD, Outcome);
	}

	if (Outcome != EGeometryScriptOutcomePins::Success)
	{
		OutError = FString::Printf(TEXT("Не удалось прочитать геометрию из '%s'."), *SourceStaticMesh->GetName());
		return false;
	}

	// Weld coincident open boundary edges (e.g. split UV islands from RenderData or Tripo exports)
	// WITHOUT welding UV/normal overlay attributes, so textures remain intact while cloth stays watertight.
	int32 VertCount = 0;
	int32 TriCount = 0;
	int32 BoundaryBefore = 0;
	int32 BoundaryAfter = 0;
	OutDynMesh->EditMesh([&](UE::Geometry::FDynamicMesh3& Mesh)
	{
		UE::Geometry::FMergeCoincidentMeshEdges Merger(&Mesh);
		Merger.MergeVertexTolerance = 0.05;
		Merger.MergeSearchTolerance = 0.1;
		Merger.OnlyUniquePairs = false;
		Merger.bWeldAttrsOnMergedEdges = false;
		Merger.Apply();
		BoundaryBefore = Merger.InitialNumBoundaryEdges;
		BoundaryAfter = Merger.FinalNumBoundaryEdges;

		Mesh.CompactInPlace();
		VertCount = Mesh.VertexCount();
		TriCount = Mesh.TriangleCount();
	});

	UE_LOG(LogIsrionClothEditor, Display,
		TEXT("[IsrionCloth] Loaded '%s' (Nanite=%d, LODType=%d): Verts=%d Tris=%d BoundaryEdges=%d->%d"),
		*SourceStaticMesh->GetName(), bIsNanite ? 1 : 0, int32(ReadLOD.LODType), VertCount, TriCount, BoundaryBefore, BoundaryAfter);

	if (VertCount == 0 || TriCount == 0)
	{
		OutError = FString::Printf(TEXT("Меш '%s' пуст."), *SourceStaticMesh->GetName());
		return false;
	}

	if (MaxTriangles > 0 && TriCount > MaxTriangles)
	{
		FGeometryScriptSimplifyMeshOptions SimpOpts;
		SimpOpts.Method = EGeometryScriptRemoveMeshSimplificationType::AttributeAware;
		SimpOpts.bAllowSeamCollapse = true;
		SimpOpts.bAllowSeamSmoothing = true;
		SimpOpts.bAllowSeamSplits = false;
		UGeometryScriptLibrary_MeshSimplifyFunctions::ApplySimplifyToTriangleCount(
			OutDynMesh, MaxTriangles, SimpOpts);

		int32 NewVertCount = 0;
		int32 NewTriCount = 0;
		OutDynMesh->EditMesh([&](UE::Geometry::FDynamicMesh3& Mesh)
		{
			Mesh.CompactInPlace();
			NewVertCount = Mesh.VertexCount();
			NewTriCount = Mesh.TriangleCount();
		});
		UE_LOG(LogIsrionClothEditor, Display,
			TEXT("[IsrionCloth] Simplified LOD0 '%s': %d -> %d tris (Verts=%d, cap=%d)."),
			*SourceStaticMesh->GetName(), TriCount, NewTriCount, NewVertCount, MaxTriangles);
	}

	return true;
}

bool UIsrionClothAssetFactory::PrepareClothDynamicMesh(
	UStaticMesh* SourceStaticMesh,
	USkeleton* Skeleton,
	UDynamicMesh* OutDynMesh,
	FString& OutError,
	int32 MaxRenderTriangles)
{
	if (!SourceStaticMesh || !Skeleton || !OutDynMesh)
	{
		OutError = TEXT("Некорректные входные данные для подготовки меша ткани.");
		return false;
	}

	if (!CopyStaticMeshLOD0(SourceStaticMesh, OutDynMesh, MaxRenderTriangles, OutError))
	{
		return false;
	}

	FGeometryScriptCopyBonesFromMeshOptions BoneOpts;
	UGeometryScriptLibrary_MeshBoneWeightFunctions::CopyBonesFromSkeleton(Skeleton, OutDynMesh, BoneOpts);

	// Explicitly create and populate FDynamicMeshVertexSkinWeightsAttribute on NAME_None (Default profile)
	bool bHasSkinAttr = false;
	OutDynMesh->EditMesh([&](UE::Geometry::FDynamicMesh3& Mesh)
	{
		if (!Mesh.HasAttributes())
		{
			Mesh.EnableAttributes();
		}
		UE::Geometry::FDynamicMeshVertexSkinWeightsAttribute* SkinAttr = Mesh.Attributes()->GetSkinWeightsAttribute(NAME_None);
		if (!SkinAttr)
		{
			SkinAttr = new UE::Geometry::FDynamicMeshVertexSkinWeightsAttribute(&Mesh);
			Mesh.Attributes()->AttachSkinWeightsAttribute(NAME_None, SkinAttr);
		}
		UE::AnimationCore::FBoneWeights RootWeight;
		RootWeight.SetBoneWeight(0, 1.0f);
		for (int32 VID : Mesh.VertexIndicesItr())
		{
			SkinAttr->SetValue(VID, RootWeight);
		}
		bHasSkinAttr = Mesh.Attributes()->HasSkinWeightsAttribute(NAME_None);
	});

	if (!bHasSkinAttr)
	{
		OutError = TEXT("Не удалось создать атрибут весов скиннинга (SkinWeightsAttribute) на DynamicMesh.");
		return false;
	}

	return true;
}

bool UIsrionClothAssetFactory::AttachChaosClothToSkeletalMesh(
	USkeletalMesh* SkeletalMesh,
	const TArray<FVector>& SourceVertPositions,
	const TArray<float>& NormalizedWeights,
	const FIsrionClothSettings& Settings,
	FString& OutMessage)
{
	if (!SkeletalMesh)
	{
		OutMessage = TEXT("SkeletalMesh не задан.");
		return false;
	}

	FSkinnedAssetCompilingManager::Get().FinishCompilation({ SkeletalMesh });
	if (SkeletalMesh->HasMeshDescription(0))
	{
		SkeletalMesh->ClearMeshDescriptionAndBulkData(0);
	}

	FSkeletalMeshModel* ImportedModel = SkeletalMesh->GetImportedModel();
	if (!ImportedModel || ImportedModel->LODModels.Num() == 0)
	{
		OutMessage = TEXT("У SkeletalMesh отсутствует LOD0.");
		return false;
	}

	const FIsrionClothPhysicsParams Params = UIsrionClothPresetLibrary::ComputeEffectiveParams(
		Settings.FabricPreset,
		Settings.FabricWeight,
		Settings.SimulationStrength,
		Settings.MaxDistanceCm,
		Settings.bEnableSelfCollisions);

	FSourceSpatialLookup Lookup;
	Lookup.Build(SourceVertPositions, NormalizedWeights);

	FSkeletalMeshLODModel& LOD0 = ImportedModel->LODModels[0];
	const int32 NumSections = LOD0.Sections.Num();
	if (NumSections == 0)
	{
		OutMessage = TEXT("В LOD0 нет ни одной секции для привязки ткани.");
		return false;
	}

	// Unbind any existing clothing assets before rebuilding
	TArray<TObjectPtr<UClothingAssetBase>> ExistingAssets = SkeletalMesh->GetMeshClothingAssets();
	for (UClothingAssetBase* OldAsset : ExistingAssets)
	{
		if (OldAsset)
		{
			OldAsset->UnbindFromSkeletalMesh(SkeletalMesh, INDEX_NONE, INDEX_NONE);
		}
	}
	SkeletalMesh->SetMeshClothingAssets(TArray<UClothingAssetBase*>());
	SkeletalMesh->SetHasActiveClothingAssets(false);

	const FName RootBoneName = (SkeletalMesh->GetRefSkeleton().GetNum() > 0)
		? SkeletalMesh->GetRefSkeleton().GetBoneName(0)
		: FName(TEXT("root"));

	int32 BoundSections = 0;
	for (int32 SectionIdx = 0; SectionIdx < NumSections; ++SectionIdx)
	{
		const FSkelMeshSection& Section = LOD0.Sections[SectionIdx];
		if (Section.SoftVertices.Num() == 0 || Section.NumTriangles == 0)
		{
			continue;
		}

		bool bSectionHasDynamicVerts = false;
		for (const FSoftSkinVertex& V : Section.SoftVertices)
		{
			if (Lookup.SampleNormalizedWeight(FVector(V.Position)) > 0.002f)
			{
				bSectionHasDynamicVerts = true;
				break;
			}
		}

		if (!bSectionHasDynamicVerts)
		{
			continue;
		}

		// 1. Direct UClothingAssetCommon construction (works on both transient and persistent SkeletalMeshes)
		const FString AssetNameStr = FString::Printf(TEXT("%s_Cloth_Sec%d"), *SkeletalMesh->GetName(), SectionIdx);
		UClothingAssetCommon* ClothAsset = NewObject<UClothingAssetCommon>(
			SkeletalMesh,
			MakeUniqueObjectName(SkeletalMesh, UClothingAssetCommon::StaticClass(), FName(*AssetNameStr)),
			RF_Public | RF_Transactional);
		if (!ClothAsset)
		{
			UE_LOG(LogIsrionClothEditor, Warning, TEXT("[IsrionCloth] Failed to allocate UClothingAssetCommon for section %d."), SectionIdx);
			continue;
		}

		// 2. Ensure valid AssetGuid (used internally by skeletal mesh section binding)
		if (!ClothAsset->GetAssetGuid().IsValid())
		{
			if (FStructProperty* GuidProp = FindFProperty<FStructProperty>(UClothingAssetBase::StaticClass(), TEXT("AssetGuid")))
			{
				FGuid NewGuid = FGuid::NewGuid();
				GuidProp->CopyCompleteValue(GuidProp->ContainerPtrToValuePtr<void>(ClothAsset), &NewGuid);
			}
		}

		// 3. Bone mapping
		ClothAsset->UsedBoneNames.Reset();
		ClothAsset->UsedBoneNames.Add(RootBoneName);
		ClothAsset->RefreshBoneMapping(SkeletalMesh);
		ClothAsset->CalculateReferenceBoneIndex();

		// 4. Add LOD0 & build FClothPhysicalMeshData with spatial seam welding
		if (ClothAsset->LodData.Num() == 0)
		{
			ClothAsset->AddNewLod();
		}
		ClothAsset->LodMap.Reset();

		FClothLODDataCommon& ClothLod = ClothAsset->LodData[0];
		FClothPhysicalMeshData& PhysMesh = ClothLod.PhysicalMeshData;
		PhysMesh.Reset(0, 0);

		const int32 NumSoftVerts = Section.SoftVertices.Num();
		TArray<int32> SoftToPhys;
		SoftToPhys.Init(INDEX_NONE, NumSoftVerts);

		const float WeldTol = 0.05f;
		const float WeldTolSq = WeldTol * WeldTol;
		const float CellSize = 0.15f;
		TMap<FIntVector, TArray<int32>> WeldGrid;
		WeldGrid.Reserve(NumSoftVerts);
		TArray<FVector3f> NormAccum;

		for (int32 VIdx = 0; VIdx < NumSoftVerts; ++VIdx)
		{
			const FSoftSkinVertex& SV = Section.SoftVertices[VIdx];
			const FVector3f Pos = SV.Position;
			const FVector3f Norm(SV.TangentZ.X, SV.TangentZ.Y, SV.TangentZ.Z);
			const FIntVector BaseCell(
				FMath::FloorToInt(Pos.X / CellSize),
				FMath::FloorToInt(Pos.Y / CellSize),
				FMath::FloorToInt(Pos.Z / CellSize));

			int32 MatchedPhys = INDEX_NONE;
			for (int32 dx = -1; dx <= 1 && MatchedPhys == INDEX_NONE; ++dx)
			{
				for (int32 dy = -1; dy <= 1 && MatchedPhys == INDEX_NONE; ++dy)
				{
					for (int32 dz = -1; dz <= 1 && MatchedPhys == INDEX_NONE; ++dz)
					{
						if (const TArray<int32>* Bucket = WeldGrid.Find(BaseCell + FIntVector(dx, dy, dz)))
						{
							for (int32 CandPhys : *Bucket)
							{
								if (FVector3f::DistSquared(Pos, PhysMesh.Vertices[CandPhys]) <= WeldTolSq)
								{
									MatchedPhys = CandPhys;
									break;
								}
							}
						}
					}
				}
			}

			if (MatchedPhys == INDEX_NONE)
			{
				MatchedPhys = PhysMesh.Vertices.Add(Pos);
				NormAccum.Add(Norm.GetSafeNormal());
				WeldGrid.FindOrAdd(BaseCell).Add(MatchedPhys);
			}
			else
			{
				NormAccum[MatchedPhys] += Norm.GetSafeNormal();
			}

			SoftToPhys[VIdx] = MatchedPhys;
		}

		int32 NumPhysVerts = PhysMesh.Vertices.Num();
		PhysMesh.Normals.SetNum(NumPhysVerts);
		for (int32 i = 0; i < NumPhysVerts; ++i)
		{
			const FVector3f N = NormAccum[i].GetSafeNormal();
			PhysMesh.Normals[i] = N.IsNearlyZero() ? FVector3f::UpVector : N;
		}

		// Build triangle indices from LOD0.IndexBuffer
		const uint32 StartIndex = Section.BaseIndex;
		const uint32 EndIndex = StartIndex + Section.NumTriangles * 3;
		PhysMesh.Indices.Reserve(Section.NumTriangles * 3);
		for (uint32 IdxPos = StartIndex; IdxPos + 2 < EndIndex && IdxPos + 2 < uint32(LOD0.IndexBuffer.Num()); IdxPos += 3)
		{
			const int32 L0 = int32(LOD0.IndexBuffer[IdxPos]) - int32(Section.BaseVertexIndex);
			const int32 L1 = int32(LOD0.IndexBuffer[IdxPos + 1]) - int32(Section.BaseVertexIndex);
			const int32 L2 = int32(LOD0.IndexBuffer[IdxPos + 2]) - int32(Section.BaseVertexIndex);
			if (!SoftToPhys.IsValidIndex(L0) || !SoftToPhys.IsValidIndex(L1) || !SoftToPhys.IsValidIndex(L2))
			{
				continue;
			}
			const int32 P0 = SoftToPhys[L0];
			const int32 P1 = SoftToPhys[L1];
			const int32 P2 = SoftToPhys[L2];
			if (P0 == P1 || P1 == P2 || P2 == P0 || P0 < 0 || P1 < 0 || P2 < 0)
			{
				continue;
			}
			PhysMesh.Indices.Add(uint32(P0));
			PhysMesh.Indices.Add(uint32(P1));
			PhysMesh.Indices.Add(uint32(P2));
		}

		if (PhysMesh.Vertices.Num() == 0 || PhysMesh.Indices.Num() < 3)
		{
			UE_LOG(LogIsrionClothEditor, Warning, TEXT("[IsrionCloth] Section %d produced empty physical cloth mesh (%d verts, %d indices)."),
				SectionIdx, PhysMesh.Vertices.Num(), PhysMesh.Indices.Num());
			continue;
		}

		// 4b. Decimate Chaos Cloth simulation proxy if section exceeds MaxSimTriangles budget
		const int32 RawSimTris = PhysMesh.Indices.Num() / 3;
		const int32 SimBudget = FMath::Clamp(Settings.MaxSimTriangles, 500, 12000);
		if (RawSimTris > SimBudget)
		{
			UDynamicMesh* SimDyn = NewObject<UDynamicMesh>(GetTransientPackage(), NAME_None, RF_Transient);
			SimDyn->EditMesh([&](UE::Geometry::FDynamicMesh3& SimMesh)
			{
				SimMesh.Clear();
				TArray<int32> VertMap;
				VertMap.SetNum(PhysMesh.Vertices.Num());
				for (int32 i = 0; i < PhysMesh.Vertices.Num(); ++i)
				{
					VertMap[i] = SimMesh.AppendVertex(FVector3d(PhysMesh.Vertices[i]));
				}
				for (int32 t = 0; t + 2 < PhysMesh.Indices.Num(); t += 3)
				{
					const int32 A = VertMap[PhysMesh.Indices[t]];
					const int32 B = VertMap[PhysMesh.Indices[t + 1]];
					const int32 C = VertMap[PhysMesh.Indices[t + 2]];
					if (A != B && B != C && C != A)
					{
						SimMesh.AppendTriangle(A, B, C);
					}
				}

				// Merge any remaining boundary cracks before QEM decimation
				UE::Geometry::FMergeCoincidentMeshEdges SimMerger(&SimMesh);
				SimMerger.MergeVertexTolerance = 0.1;
				SimMerger.MergeSearchTolerance = 0.25;
				SimMerger.OnlyUniquePairs = false;
				SimMerger.bWeldAttrsOnMergedEdges = false;
				SimMerger.Apply();
			});

			FGeometryScriptSimplifyMeshOptions SimOpts;
			SimOpts.Method = EGeometryScriptRemoveMeshSimplificationType::StandardQEM;
			SimOpts.bAllowSeamCollapse = true;
			SimOpts.bAllowSeamSmoothing = true;
			SimOpts.bAllowSeamSplits = false;
			UGeometryScriptLibrary_MeshSimplifyFunctions::ApplySimplifyToTriangleCount(SimDyn, SimBudget, SimOpts);

			SimDyn->EditMesh([&](UE::Geometry::FDynamicMesh3& SimMesh)
			{
				// Remove any vertices no longer referenced by triangles so PhysMesh has zero orphans
				TArray<int32> UnusedVerts;
				for (int32 VID : SimMesh.VertexIndicesItr())
				{
					if (!SimMesh.IsReferencedVertex(VID))
					{
						UnusedVerts.Add(VID);
					}
				}
				for (int32 VID : UnusedVerts)
				{
					SimMesh.RemoveVertex(VID, false);
				}

				SimMesh.CompactInPlace();
				UE::Geometry::FMeshNormals::QuickComputeVertexNormals(SimMesh);

				const int32 NewVertCount = SimMesh.VertexCount();
				PhysMesh.Vertices.SetNum(NewVertCount);
				PhysMesh.Normals.SetNum(NewVertCount);
				for (int32 VID = 0; VID < NewVertCount; ++VID)
				{
					PhysMesh.Vertices[VID] = FVector3f(SimMesh.GetVertex(VID));
					const FVector3f N(SimMesh.GetVertexNormal(VID));
					PhysMesh.Normals[VID] = N.IsNearlyZero() ? FVector3f::UpVector : N.GetSafeNormal();
				}

				PhysMesh.Indices.Reset(SimMesh.TriangleCount() * 3);
				for (int32 TID = 0; TID < SimMesh.TriangleCount(); ++TID)
				{
					const UE::Geometry::FIndex3i Tri = SimMesh.GetTriangle(TID);
					PhysMesh.Indices.Add(uint32(Tri.A));
					PhysMesh.Indices.Add(uint32(Tri.B));
					PhysMesh.Indices.Add(uint32(Tri.C));
				}
			});
		}

		NumPhysVerts = PhysMesh.Vertices.Num();
		const int32 FinalSimTris = PhysMesh.Indices.Num() / 3;
		UE_LOG(LogIsrionClothEditor, Display,
			TEXT("[IsrionCloth] Section %d sim proxy: RenderTris=%d -> SimTris=%d (SimVerts=%d)"),
			SectionIdx, RawSimTris, FinalSimTris, NumPhysVerts);

		ClothLod.bUseMultipleInfluences = false;
		ClothLod.SkinningKernelRadius = 15.0f;

		// Bone skinning for PhysicalMeshData (100% bound to root bone 0)
		PhysMesh.BoneData.SetNum(NumPhysVerts);
		for (int32 i = 0; i < NumPhysVerts; ++i)
		{
			PhysMesh.BoneData[i] = FClothVertBoneData();
			PhysMesh.BoneData[i].NumInfluences = 1;
			PhysMesh.BoneData[i].BoneIndices[0] = 0;
			PhysMesh.BoneData[i].BoneWeights[0] = 1.0f;
		}
		PhysMesh.CalculateNumInfluences();

#if WITH_EDITORONLY_DATA
		PhysMesh.VertexColors.Init(FColor::White, NumPhysVerts);
#endif

		// 5. Configure Chaos Cloth parameters
		UChaosClothConfig* ChaosConfig = ClothAsset->GetClothConfig<UChaosClothConfig>();
		if (!ChaosConfig)
		{
			ChaosConfig = NewObject<UChaosClothConfig>(ClothAsset, UChaosClothConfig::StaticClass()->GetFName(), RF_Public | RF_Transactional);
			ClothAsset->ClothConfigs.Add(UChaosClothConfig::StaticClass()->GetFName(), ChaosConfig);
		}

		UChaosClothSharedSimConfig* SharedConfig = ClothAsset->GetClothConfig<UChaosClothSharedSimConfig>();
		if (!SharedConfig)
		{
			SharedConfig = NewObject<UChaosClothSharedSimConfig>(ClothAsset, UChaosClothSharedSimConfig::StaticClass()->GetFName(), RF_Public | RF_Transactional);
			ClothAsset->ClothConfigs.Add(UChaosClothSharedSimConfig::StaticClass()->GetFName(), SharedConfig);
		}

		UIsrionClothPresetLibrary::ApplyParamsToChaosConfig(Params, ChaosConfig, SharedConfig);

		// Compute median physical edge length so self-collision sphere radius never exceeds safe rest-pose clearance
		float SafeSelfRadius = ChaosConfig->SelfCollisionSphereRadius;
		if (PhysMesh.Indices.Num() >= 3)
		{
			TArray<float> EdgeLens;
			EdgeLens.Reserve(FMath::Min(PhysMesh.Indices.Num(), 3000));
			const int32 StepTris = FMath::Max(1, (PhysMesh.Indices.Num() / 3) / 1000);
			for (int32 t = 0; t + 2 < PhysMesh.Indices.Num(); t += 3 * StepTris)
			{
				const FVector3f& V0 = PhysMesh.Vertices[PhysMesh.Indices[t]];
				const FVector3f& V1 = PhysMesh.Vertices[PhysMesh.Indices[t + 1]];
				const FVector3f& V2 = PhysMesh.Vertices[PhysMesh.Indices[t + 2]];
				EdgeLens.Add(FVector3f::Dist(V0, V1));
				EdgeLens.Add(FVector3f::Dist(V1, V2));
				EdgeLens.Add(FVector3f::Dist(V2, V0));
			}
			if (EdgeLens.Num() > 0)
			{
				EdgeLens.Sort();
				const float MedianEdge = EdgeLens[EdgeLens.Num() / 2];
				SafeSelfRadius = FMath::Clamp(FMath::Min(ChaosConfig->SelfCollisionSphereRadius, MedianEdge * 0.28f), 0.15f, 0.60f);
				ChaosConfig->SelfCollisionSphereRadius = SafeSelfRadius;
				ChaosConfig->SelfCollisionThickness = SafeSelfRadius;
			}
		}

		// 6. Map normalized [0..1] weights -> MaxDistance (cm)
		FPointWeightMap* MaxDistMask = nullptr;
		for (FPointWeightMap& Mask : ClothLod.PointWeightMaps)
		{
			if (Mask.CurrentTarget == uint8(EWeightMapTargetCommon::MaxDistance))
			{
				MaxDistMask = &Mask;
				break;
			}
		}
		if (!MaxDistMask)
		{
			MaxDistMask = &ClothLod.PointWeightMaps.AddDefaulted_GetRef();
			MaxDistMask->Name = TEXT("MaxDistance");
			MaxDistMask->CurrentTarget = uint8(EWeightMapTargetCommon::MaxDistance);
		}
		MaxDistMask->bEnabled = true;
		MaxDistMask->Values.SetNum(NumPhysVerts);

		for (int32 i = 0; i < NumPhysVerts; ++i)
		{
			const float W = Lookup.SampleNormalizedWeight(FVector(PhysMesh.Vertices[i]));
			MaxDistMask->Values[i] = (W <= 0.002f) ? 0.0f : (W * Params.MaxDistanceCm);
		}

		ClothAsset->ApplyParameterMasks(/*bUpdateFixedVertData=*/ true, /*bInvalidateDerivedDataCache=*/ true);
		if (PhysMesh.InverseMasses.Num() != NumPhysVerts)
		{
			PhysMesh.CalculateInverseMasses();
		}
		PhysMesh.CalculateTethers(true, /*bUseGeodesicDistance=*/ false);
		if (ChaosConfig->bUseSelfCollisionSpheres)
		{
			PhysMesh.BuildSelfCollisionData(SafeSelfRadius * ChaosConfig->SelfCollisionSphereRadiusCullMultiplier);
		}
		ClothAsset->InvalidateAllCachedData();

		// 7. Register on SkeletalMesh and bind section
		if (LOD0.Sections[SectionIdx].OriginalDataSectionIndex == INDEX_NONE)
		{
			LOD0.Sections[SectionIdx].OriginalDataSectionIndex = SectionIdx;
		}
		SkeletalMesh->AddClothingAsset(ClothAsset);
		const bool bBound = ClothAsset->BindToSkeletalMesh(SkeletalMesh, 0, SectionIdx, 0);
		if (!bBound)
		{
			UE_LOG(LogIsrionClothEditor, Warning, TEXT("[IsrionCloth] BindToSkeletalMesh returned false for section %d (verts=%d, tris=%d)."),
				SectionIdx, NumPhysVerts, PhysMesh.Indices.Num() / 3);
			continue;
		}

		FSkeletalMeshLODModel& CurLOD0 = SkeletalMesh->GetImportedModel()->LODModels[0];
		FSkelMeshSection& CurSec = CurLOD0.Sections[SectionIdx];
		UE_LOG(LogIsrionClothEditor, Display,
			TEXT("[IsrionCloth] PreBuild Sec%d: SecHasCloth=%d MapNum=%d Map0=%d GuidValid=%d CorrespondIdx=%d OrigSecIdx=%d"),
			SectionIdx,
			CurSec.HasClothingData() ? 1 : 0,
			CurSec.ClothMappingDataLODs.Num(),
			CurSec.ClothMappingDataLODs.Num() > 0 ? CurSec.ClothMappingDataLODs[0].Num() : 0,
			CurSec.ClothingData.AssetGuid.IsValid() ? 1 : 0,
			CurSec.CorrespondClothAssetIndex,
			CurSec.OriginalDataSectionIndex);

		if (!CurSec.HasClothingData())
		{
			CurSec.CorrespondClothAssetIndex = int16(SkeletalMesh->GetClothingAssetIndex(ClothAsset));
			CurSec.ClothingData.AssetGuid = ClothAsset->GetAssetGuid();
			CurSec.ClothingData.AssetLodIndex = 0;

			TArray<FVector3f> RenderPositions;
			TArray<FVector3f> RenderNormals;
			TArray<FVector3f> RenderTangents;
			RenderPositions.Reserve(CurSec.SoftVertices.Num());
			RenderNormals.Reserve(CurSec.SoftVertices.Num());
			RenderTangents.Reserve(CurSec.SoftVertices.Num());
			for (const FSoftSkinVertex& SV : CurSec.SoftVertices)
			{
				RenderPositions.Add(SV.Position);
				const FVector3f N = FVector3f(SV.TangentZ.X, SV.TangentZ.Y, SV.TangentZ.Z).GetSafeNormal();
				RenderNormals.Add(N.IsNearlyZero() ? FVector3f::UpVector : N);
				const FVector3f T = FVector3f(SV.TangentX.X, SV.TangentX.Y, SV.TangentX.Z).GetSafeNormal();
				if (!T.IsNearlyZero())
				{
					RenderTangents.Add(T);
				}
				else
				{
					// Construct orthogonal fallback tangent if source vertex lacked TangentX
					const FVector3f Ref = (FMath::Abs(N.Z) < 0.9f) ? FVector3f::UpVector : FVector3f::ForwardVector;
					RenderTangents.Add(FVector3f::CrossProduct(Ref, N.IsNearlyZero() ? FVector3f::UpVector : N).GetSafeNormal());
				}
			}
			TArray<uint32> RenderIndices;
			const uint32 SecStartIdx = CurSec.BaseIndex;
			const uint32 SecEndIdx = SecStartIdx + CurSec.NumTriangles * 3;
			RenderIndices.Reserve(CurSec.NumTriangles * 3);
			for (uint32 k = SecStartIdx; k < SecEndIdx && k < uint32(CurLOD0.IndexBuffer.Num()); ++k)
			{
				RenderIndices.Add(CurLOD0.IndexBuffer[k] - CurSec.BaseVertexIndex);
			}

			ClothingMeshUtils::ClothMeshDesc TargetDesc(RenderPositions, RenderNormals, RenderTangents, RenderIndices);
			ClothingMeshUtils::ClothMeshDesc SourceDesc(PhysMesh.Vertices, PhysMesh.Indices);
			CurSec.ClothMappingDataLODs.SetNum(1);
			CurSec.ClothMappingDataLODs[0].Reset();
			ClothingMeshUtils::GenerateMeshToMeshVertData(
				CurSec.ClothMappingDataLODs[0],
				TargetDesc,
				SourceDesc,
				MaxDistMask,
				ClothLod.bSmoothTransition,
				ClothLod.bUseMultipleInfluences,
				ClothLod.SkinningKernelRadius);
		}

		FSkelMeshSourceSectionUserData& UserSecData =
			FSkelMeshSourceSectionUserData::GetSourceSectionUserData(CurLOD0.UserSectionsData, CurSec);
		UserSecData.CorrespondClothAssetIndex = CurSec.CorrespondClothAssetIndex;
		UserSecData.ClothingData = CurSec.ClothingData;
		++BoundSections;
	}

	if (BoundSections == 0)
	{
		OutMessage = TEXT("Ни одна секция меша не содержит подвижных вершин (вес > 0). Разрисуйте подвижную область ткани или смените пресет закрепления.");
		return false;
	}

	SkeletalMesh->InvalidateDeriveDataCacheGUID();
	SkeletalMesh->Build();
	FSkinnedAssetCompilingManager::Get().FinishCompilation({ SkeletalMesh });

	FSkeletalMeshLODModel& FinalLOD0 = SkeletalMesh->GetImportedModel()->LODModels[0];
	const bool bModelHasCloth = (FinalLOD0.Sections.Num() > 0) && FinalLOD0.Sections[0].HasClothingData();
	const FSkeletalMeshRenderData* RenderData = SkeletalMesh->GetResourceForRendering();
	const bool bRenderHasCloth = (RenderData && RenderData->LODRenderData.Num() > 0 && RenderData->LODRenderData[0].RenderSections.Num() > 0)
		&& RenderData->LODRenderData[0].RenderSections[0].HasClothingData();
	const bool bComputedActive = SkeletalMesh->ComputeActiveClothingAssets();
	if (bComputedActive)
	{
		SkeletalMesh->SetHasActiveClothingAssets(true);
	}
	UE_LOG(LogIsrionClothEditor, Display,
		TEXT("[IsrionCloth] PostBuild: BoundSections=%d ModelHasCloth=%d RenderHasCloth=%d ComputeActive=%d HasActive=%d"),
		BoundSections,
		bModelHasCloth ? 1 : 0,
		bRenderHasCloth ? 1 : 0,
		bComputedActive ? 1 : 0,
		SkeletalMesh->HasActiveClothingAssets() ? 1 : 0);

	if (!SkeletalMesh->GetResourceForRendering())
	{
		SkeletalMesh->InitResources();
	}

	OutMessage = FString::Printf(TEXT("Chaos Cloth привязан к %d секц."), BoundSections);
	return true;
}

USkeletalMesh* UIsrionClothAssetFactory::BuildTransientPreviewSkeletalMesh(
	UStaticMesh* SourceStaticMesh,
	const TArray<FVector>& SourceVertPositions,
	const TArray<float>& NormalizedWeights,
	const FIsrionClothSettings& Settings,
	USkeleton*& OutTransientSkeleton,
	FString& OutMessage)
{
	OutTransientSkeleton = nullptr;
	if (!SourceStaticMesh)
	{
		OutMessage = TEXT("SourceStaticMesh равен nullptr.");
		return nullptr;
	}

	// Create a /Temp/ transient package (not /Engine/Transient) so CopyMeshToSkeletalMesh accepts it
	const FString TempPkgName = FString::Printf(TEXT("/Temp/IsrionClothPreview_%s"), *FGuid::NewGuid().ToString(EGuidFormats::Digits));
	UPackage* PreviewPkg = CreatePackage(*TempPkgName);
	PreviewPkg->SetFlags(RF_Transient);

	OutTransientSkeleton = CreateSingleBoneClothSkeleton(PreviewPkg, FName(TEXT("SK_IsrionClothPreview")));
	if (!OutTransientSkeleton)
	{
		OutMessage = TEXT("Не удалось создать временный Skeleton.");
		return nullptr;
	}
	OutTransientSkeleton->SetFlags(RF_Transient);

	UDynamicMesh* DynMesh = NewObject<UDynamicMesh>(GetTransientPackage(), NAME_None, RF_Transient);
	const int32 PreviewRenderCap = FMath::Min(
		(Settings.MaxRenderTriangles > 0) ? Settings.MaxRenderTriangles : 15000,
		15000);
	if (!PrepareClothDynamicMesh(SourceStaticMesh, OutTransientSkeleton, DynMesh, OutMessage, PreviewRenderCap))
	{
		return nullptr;
	}

	// Copy material list from StaticMesh
	TArray<UMaterialInterface*> Mats;
	TArray<FName> MatNames;
	const TArray<FStaticMaterial>& StaticMats = SourceStaticMesh->GetStaticMaterials();
	for (int32 i = 0; i < StaticMats.Num(); ++i)
	{
		Mats.Add(StaticMats[i].MaterialInterface);
		MatNames.Add(StaticMats[i].MaterialSlotName != NAME_None ? StaticMats[i].MaterialSlotName : FName(*FString::Printf(TEXT("Mat_%d"), i)));
	}

	USkeletalMesh* PreviewSKM = NewObject<USkeletalMesh>(
		PreviewPkg,
		FName(TEXT("SKM_IsrionClothPreview")),
		RF_Transient | RF_Public);
	if (!PreviewSKM)
	{
		OutMessage = TEXT("Не удалось создать временный SkeletalMesh.");
		return nullptr;
	}

	PreviewSKM->SetSkeleton(OutTransientSkeleton);

	FGeometryScriptCopyMeshToAssetOptions CopyToOpts;
	CopyToOpts.bEnableRecomputeNormals = false;
	CopyToOpts.bEnableRecomputeTangents = true;
	CopyToOpts.BoneHierarchyMismatchHandling = EGeometryScriptBoneHierarchyMismatchHandling::CreateNewReferenceSkeleton;
	CopyToOpts.bReplaceMaterials = (Mats.Num() > 0);
	CopyToOpts.NewMaterialUsage = ECopyMeshToAssetUseNewMaterialsOptions::ReplaceAssetMaterials;
	CopyToOpts.NewMaterials = Mats;
	CopyToOpts.NewMaterialSlotNames = MatNames;

	FGeometryScriptMeshWriteLOD WriteLOD;
	WriteLOD.LODIndex = 0;
	EGeometryScriptOutcomePins Outcome = EGeometryScriptOutcomePins::Failure;
	UGeometryScriptLibrary_StaticMeshFunctions::CopyMeshToSkeletalMesh(
		DynMesh, PreviewSKM, CopyToOpts, WriteLOD, Outcome);

	if (Outcome != EGeometryScriptOutcomePins::Success)
	{
		OutMessage = TEXT("CopyMeshToSkeletalMesh не удался для Live Preview.");
		return nullptr;
	}

	if (!AttachChaosClothToSkeletalMesh(PreviewSKM, SourceVertPositions, NormalizedWeights, Settings, OutMessage))
	{
		return nullptr;
	}

	return PreviewSKM;
}

bool UIsrionClothAssetFactory::ExecuteClothGenerationPipeline(
	UStaticMesh* SourceStaticMesh,
	const FIsrionClothSettings& Settings,
	const TArray<float>* OptionalNormalizedWeights,
	FString& OutMessage,
	USkeletalMesh** OutCreatedSKM,
	UIsrionClothProfileAsset** OutCreatedProfile,
	const TArray<FVector>* OptionalSourcePositions)
{
	if (OutCreatedSKM) { *OutCreatedSKM = nullptr; }
	if (OutCreatedProfile) { *OutCreatedProfile = nullptr; }

	if (!SourceStaticMesh)
	{
		OutMessage = TEXT("Не выбран исходный StaticMesh.");
		return false;
	}

	const FString SourcePkgPath = FPackageName::GetLongPackagePath(SourceStaticMesh->GetPathName());
	const FString BaseName = SourceStaticMesh->GetName();

	auto ResolvePkgAndName = [&](const FString& DesiredName) -> TPair<FString, FString>
	{
		if (Settings.bOverwriteExistingAssets)
		{
			return TPair<FString, FString>(FPaths::Combine(SourcePkgPath, DesiredName), DesiredName);
		}
		FString UniquePath, UniqueName;
		FGeometryScriptUniqueAssetNameOptions UniqueOpts;
		UniqueOpts.UniqueIDDigits = 4;
		EGeometryScriptOutcomePins Pin;
		UGeometryScriptLibrary_CreateNewAssetFunctions::CreateUniqueNewAssetPathName(
			SourcePkgPath, DesiredName, UniquePath, UniqueName, UniqueOpts, Pin);
		return TPair<FString, FString>(UniquePath.IsEmpty() ? FPaths::Combine(SourcePkgPath, DesiredName) : UniquePath,
		                               UniqueName.IsEmpty() ? DesiredName : UniqueName);
	};

	const TPair<FString, FString> SkelTarget = ResolvePkgAndName(FString::Printf(TEXT("SK_%s_Cloth"), *BaseName));
	const TPair<FString, FString> SkmTarget = ResolvePkgAndName(FString::Printf(TEXT("SKM_%s_Cloth"), *BaseName));
	const TPair<FString, FString> ProfTarget = ResolvePkgAndName(FString::Printf(TEXT("DA_%s_ClothProfile"), *BaseName));

	// 1. Create Skeleton in memory (defer MarkPackageDirty/AssetCreated until SkeletalMesh succeeds so no empty SK is orphaned)
	UPackage* SkelPkg = CreateOrLoadTargetPackage(SkelTarget.Key, Settings.bOverwriteExistingAssets);
	USkeleton* ClothSkeleton = CreateSingleBoneClothSkeleton(SkelPkg, FName(*SkelTarget.Value));
	if (!ClothSkeleton)
	{
		OutMessage = TEXT("Не удалось создать USkeleton для ткани.");
		return false;
	}

	// 2. Prepare DynamicMesh (with explicit SkinWeightsAttribute on NAME_None) + weights
	UDynamicMesh* DynMesh = NewObject<UDynamicMesh>(GetTransientPackage(), NAME_None, RF_Transient);
	if (!PrepareClothDynamicMesh(SourceStaticMesh, ClothSkeleton, DynMesh, OutMessage, Settings.MaxRenderTriangles))
	{
		return false;
	}

	TArray<FVector> VertPositions;
	TArray<float> ResolvedWeights;
	DynMesh->ProcessMesh([&](const UE::Geometry::FDynamicMesh3& Mesh)
	{
		const int32 MaxVID = Mesh.MaxVertexID();
		VertPositions.SetNum(MaxVID);
		for (int32 VID : Mesh.VertexIndicesItr())
		{
			VertPositions[VID] = FVector(Mesh.GetVertex(VID));
		}

		if (OptionalNormalizedWeights && OptionalNormalizedWeights->Num() == MaxVID)
		{
			ResolvedWeights = *OptionalNormalizedWeights;
		}
		else if (OptionalNormalizedWeights && OptionalSourcePositions && OptionalNormalizedWeights->Num() == OptionalSourcePositions->Num() && OptionalSourcePositions->Num() > 0)
		{
			FSourceSpatialLookup PaintLookup;
			PaintLookup.Build(*OptionalSourcePositions, *OptionalNormalizedWeights);
			ResolvedWeights.SetNum(MaxVID);
			for (int32 VID : Mesh.VertexIndicesItr())
			{
				ResolvedWeights[VID] = PaintLookup.SampleNormalizedWeight(VertPositions[VID]);
			}
		}
		else
		{
			TArray<TArray<int32>> SeamGroups;
			TArray<int32> VertToGroup;
			UIsrionClothAnalyzer::BuildSpatialSeamGroups(Mesh, SeamGroups, VertToGroup);
			const FIsrionClothMeshAnalysis Analysis = UIsrionClothAnalyzer::AnalyzeMesh(Mesh, Settings.FabricPreset);
			UIsrionClothAnalyzer::ComputeAutoWeights(Mesh, Settings, Analysis, SeamGroups, ResolvedWeights);
		}
	});

	// Gather materials from StaticMesh
	TArray<UMaterialInterface*> Mats;
	TArray<FName> MatNames;
	const TArray<FStaticMaterial>& SourceMats = SourceStaticMesh->GetStaticMaterials();
	for (int32 i = 0; i < SourceMats.Num(); ++i)
	{
		Mats.Add(SourceMats[i].MaterialInterface);
		MatNames.Add(SourceMats[i].MaterialSlotName != NAME_None ? SourceMats[i].MaterialSlotName : FName(*FString::Printf(TEXT("Mat_%d"), i)));
	}

	// 3. Create or update SkeletalMesh asset (check DoesPackageExist first to avoid spurious LoadObject warnings)
	USkeletalMesh* ClothSKM = nullptr;
	if (Settings.bOverwriteExistingAssets && FPackageName::DoesPackageExist(SkmTarget.Key))
	{
		ClothSKM = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("%s.%s"), *SkmTarget.Key, *SkmTarget.Value));
	}

	if (!ClothSKM)
	{
		FGeometryScriptCreateNewSkeletalMeshAssetOptions CreateOpts;
		CreateOpts.bEnableRecomputeNormals = false;
		CreateOpts.bEnableRecomputeTangents = true;
		CreateOpts.bUseMeshBoneProportions = false;
		if (Mats.Num() > 0)
		{
			for (int32 i = 0; i < Mats.Num(); ++i)
			{
				CreateOpts.Materials.Add(MatNames[i], Mats[i]);
			}
		}

		EGeometryScriptOutcomePins Outcome = EGeometryScriptOutcomePins::Failure;
		ClothSKM = UGeometryScriptLibrary_CreateNewAssetFunctions::CreateNewSkeletalMeshAssetFromMesh(
			DynMesh, ClothSkeleton, SkmTarget.Key, CreateOpts, Outcome);
	}
	else
	{
		ClothSKM->SetSkeleton(ClothSkeleton);
		FGeometryScriptCopyMeshToAssetOptions CopyOpts;
		CopyOpts.bEnableRecomputeNormals = false;
		CopyOpts.bEnableRecomputeTangents = true;
		CopyOpts.BoneHierarchyMismatchHandling = EGeometryScriptBoneHierarchyMismatchHandling::CreateNewReferenceSkeleton;
		CopyOpts.bReplaceMaterials = (Mats.Num() > 0);
		CopyOpts.NewMaterialUsage = ECopyMeshToAssetUseNewMaterialsOptions::ReplaceAssetMaterials;
		CopyOpts.NewMaterials = Mats;
		CopyOpts.NewMaterialSlotNames = MatNames;
		FGeometryScriptMeshWriteLOD WriteLOD;
		WriteLOD.LODIndex = 0;
		EGeometryScriptOutcomePins Outcome = EGeometryScriptOutcomePins::Failure;
		UGeometryScriptLibrary_StaticMeshFunctions::CopyMeshToSkeletalMesh(DynMesh, ClothSKM, CopyOpts, WriteLOD, Outcome);
	}

	if (!ClothSKM)
	{
		OutMessage = FString::Printf(TEXT("Не удалось создать SkeletalMesh '%s'."), *SkmTarget.Key);
		return false;
	}

	// Copy UVChannelData and ensure materials match SourceStaticMesh
	{
		TArray<FSkeletalMaterial>& TargetMats = ClothSKM->GetMaterials();
		TargetMats.SetNum(SourceMats.Num());
		for (int32 i = 0; i < SourceMats.Num(); ++i)
		{
			TargetMats[i] = FSkeletalMaterial(
				SourceMats[i].MaterialInterface,
				SourceMats[i].MaterialSlotName);
			TargetMats[i].UVChannelData = SourceMats[i].UVChannelData;
		}
	}

	// Sync Skeleton bone tree & preview mesh with the generated SkeletalMesh
	ClothSkeleton->MergeAllBonesToBoneTree(ClothSKM);
	ClothSkeleton->SetPreviewMesh(ClothSKM);

	// 4. Attach Chaos Cloth
	FString ClothMsg;
	if (!AttachChaosClothToSkeletalMesh(ClothSKM, VertPositions, ResolvedWeights, Settings, ClothMsg))
	{
		OutMessage = ClothMsg;
		return false;
	}

	ClothSkeleton->MarkPackageDirty();
	FAssetRegistryModule::AssetCreated(ClothSkeleton);

	ClothSKM->MarkPackageDirty();
	FAssetRegistryModule::AssetCreated(ClothSKM);

	if (OutCreatedSKM)
	{
		*OutCreatedSKM = ClothSKM;
	}

	// 5. Optional Profile DataAsset
	if (Settings.bGenerateProfileAsset)
	{
		UPackage* ProfPkg = CreateOrLoadTargetPackage(ProfTarget.Key, Settings.bOverwriteExistingAssets);
		UIsrionClothProfileAsset* ExistingProf = FindObject<UIsrionClothProfileAsset>(ProfPkg, *ProfTarget.Value);
		UIsrionClothProfileAsset* Profile = ExistingProf
			? ExistingProf
			: NewObject<UIsrionClothProfileAsset>(ProfPkg, FName(*ProfTarget.Value), RF_Public | RF_Standalone);

		if (Profile)
		{
			Profile->SourceStaticMesh = SourceStaticMesh;
			Profile->GeneratedSkeletalMesh = ClothSKM;
			Profile->Settings = Settings;
			Profile->NormalizedVertexWeights = ResolvedWeights;
			Profile->MarkPackageDirty();
			FAssetRegistryModule::AssetCreated(Profile);
			if (OutCreatedProfile)
			{
				*OutCreatedProfile = Profile;
			}
		}
	}

	OutMessage = FString::Printf(
		TEXT("Готово: создан %s (%s, пресет: %s)."),
		*ClothSKM->GetName(),
		*ClothMsg,
		*UIsrionClothPresetLibrary::GetPresetDisplayName(Settings.FabricPreset).ToString());
	return true;
}
