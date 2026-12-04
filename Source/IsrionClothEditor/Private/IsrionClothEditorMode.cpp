// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#include "IsrionClothEditorMode.h"
#include "IsrionClothEditorToolkit.h"
#include "IsrionClothAssetFactory.h"
#include "IsrionClothPresetLibrary.h"
#include "IsrionClothEditorModule.h"
#include "IsrionClothActor.h"
#include "IsrionClothComponent.h"
#include "IsrionClothProfileAsset.h"

#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/Skeleton.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/DynamicMeshComponent.h"
#include "UDynamicMesh.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "DynamicMesh/DynamicMeshAttributeSet.h"
#include "DynamicMesh/MeshNormals.h"
#include "GeometryScript/MeshAssetFunctions.h"

#include "ChaosCloth/ChaosClothConfig.h"
#include "ChaosCloth/ChaosClothingSimulationInteractor.h"
#include "ClothingAsset.h"
#include "ClothingSimulationInstance.h"

#include "Editor.h"
#include "EditorViewportClient.h"
#include "EditorModeManager.h"
#include "LevelEditorViewport.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Toolkits/AssetEditorToolkit.h"
#include "IStaticMeshEditor.h"
#include "SceneManagement.h"
#include "PrimitiveDrawingUtils.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/Selection.h"
#include "Materials/Material.h"

#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Serialization/JsonReader.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

using namespace UE::Geometry;

const FEditorModeID UIsrionClothEditorMode::ModeID = TEXT("EM_IsrionCloth");

namespace
{
	bool RayTriangleDoubleSided(
		const FVector& RayOrigin,
		const FVector& RayDir,
		const FVector& V0,
		const FVector& V1,
		const FVector& V2,
		float& OutT)
	{
		const FVector E1 = V1 - V0;
		const FVector E2 = V2 - V0;
		const FVector P = FVector::CrossProduct(RayDir, E2);
		const double Det = FVector::DotProduct(E1, P);

		if (FMath::Abs(Det) < 1e-7)
		{
			return false;
		}

		const double InvDet = 1.0 / Det;
		const FVector T = RayOrigin - V0;
		const double U = FVector::DotProduct(T, P) * InvDet;
		if (U < -1e-4 || U > 1.0 + 1e-4)
		{
			return false;
		}

		const FVector Q = FVector::CrossProduct(T, E1);
		const double V = FVector::DotProduct(RayDir, Q) * InvDet;
		if (V < -1e-4 || U + V > 1.0 + 1e-4)
		{
			return false;
		}

		const double HitT = FVector::DotProduct(E2, Q) * InvDet;
		if (HitT > 1.0)
		{
			OutT = float(HitT);
			return true;
		}
		return false;
	}

	bool RayHitsAABB(const FVector& RayOrigin, const FVector& InvDir, const FBox& Box)
	{
		double TMin = 0.0;
		double TMax = 1e8;

		for (int32 Axis = 0; Axis < 3; ++Axis)
		{
			const double T1 = (Box.Min[Axis] - RayOrigin[Axis]) * InvDir[Axis];
			const double T2 = (Box.Max[Axis] - RayOrigin[Axis]) * InvDir[Axis];
			TMin = FMath::Max(TMin, FMath::Min(T1, T2));
			TMax = FMath::Min(TMax, FMath::Max(T1, T2));
			if (TMax < TMin)
			{
				return false;
			}
		}
		return true;
	}
}

UIsrionClothEditorMode::UIsrionClothEditorMode()
{
	Info = FEditorModeInfo(
		ModeID,
		NSLOCTEXT("IsrionCloth", "ClothModeName", "Isrion Cloth"),
		FSlateIcon(),
		true
	);
}

void UIsrionClothEditorMode::Enter()
{
	Super::Enter();

	bIsPainting = false;
	bBrushHitValid = false;
	bHasLastView = false;

	if (!TargetStaticMesh.IsValid() && GEditor)
	{
		if (UAssetEditorSubsystem* AssetEditorSubsystem = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>())
		{
			for (UObject* Asset : AssetEditorSubsystem->GetAllEditedAssets())
			{
				if (UStaticMesh* SM = Cast<UStaticMesh>(Asset))
				{
					if (IAssetEditorInstance* Instance = AssetEditorSubsystem->FindEditorForAsset(SM, false))
					{
						FAssetEditorToolkit* ToolkitInstance = static_cast<FAssetEditorToolkit*>(Instance);
						if (&ToolkitInstance->GetEditorModeManager() == GetModeManager())
						{
							TargetStaticMesh = SM;
							break;
						}
					}
				}
			}
		}
	}

	EditorStaticMeshComp = FindStaticMeshEditorComponent();

	if (TargetStaticMesh.IsValid())
	{
		SetTargetMesh(TargetStaticMesh.Get());
	}
}

void UIsrionClothEditorMode::Exit()
{
	SetLivePreview(false);
	DestroyHeatmapOverlay();

	if (EditorStaticMeshComp.IsValid())
	{
		EditorStaticMeshComp->SetVisibility(true, true);
	}

	bIsPainting = false;
	bBrushHitValid = false;
	bHasLastView = false;

	Super::Exit();
}

void UIsrionClothEditorMode::CreateToolkit()
{
	Toolkit = MakeShared<FIsrionClothEditorToolkit>();
}

void UIsrionClothEditorMode::ModeTick(float DeltaTime)
{
	Super::ModeTick(DeltaTime);

	if (bLivePreviewActive && PreviewClothComp)
	{
		const float ClampedDT = FMath::Clamp(DeltaTime, 1.0f / 120.0f, 1.0f / 20.0f);
		PreviewTimeAccum += ClampedDT;

		// Update dynamic gusting wind vector live via UChaosClothingInteractor
		if (UChaosClothingSimulationInteractor* SimInteractor = Cast<UChaosClothingSimulationInteractor>(PreviewClothComp->GetClothingSimulationInteractor()))
		{
			const FIsrionClothPhysicsParams Params = UIsrionClothPresetLibrary::ComputeEffectiveParams(
				Settings.FabricPreset,
				Settings.FabricWeight,
				Settings.SimulationStrength,
				Settings.MaxDistanceCm,
				Settings.bEnableSelfCollisions);

			const float YawRad = FMath::DegreesToRadians(PreviewWindYawDeg);
			FVector WindDir(FMath::Cos(YawRad), FMath::Sin(YawRad), 0.0f);
			float Speed = PreviewWindSpeed;
			if (bPreviewWindTurbulence && Speed > 1.0f)
			{
				const float Gust = 1.0f + 0.35f * FMath::Sin(PreviewTimeAccum * 2.3f) + 0.18f * FMath::Cos(PreviewTimeAccum * 4.7f);
				Speed *= FMath::Max(0.1f, Gust);
				const float YawJitter = 0.18f * FMath::Sin(PreviewTimeAccum * 1.4f);
				WindDir = FVector(FMath::Cos(YawRad + YawJitter), FMath::Sin(YawRad + YawJitter), 0.08f * FMath::Sin(PreviewTimeAccum * 1.9f)).GetSafeNormal();
			}
			const FVector WindVel = WindDir * Speed;

			if (PreviewSkeletalMesh)
			{
				for (const TObjectPtr<UClothingAssetBase>& AssetPtr : PreviewSkeletalMesh->GetMeshClothingAssets())
				{
					if (!AssetPtr) { continue; }
					if (UChaosClothingInteractor* ClothInteractor = Cast<UChaosClothingInteractor>(SimInteractor->GetClothingInteractor(AssetPtr->GetFName())))
					{
						ClothInteractor->SetWind(
							FVector2D(Params.Drag, Params.Drag),
							FVector2D(Params.Lift, Params.Lift),
							1.225e-6f,
							WindVel,
							FVector2D(Params.Drag, Params.Drag),
							FVector2D(Params.Lift, Params.Lift));
					}
				}
			}
		}

		// Step Chaos Cloth simulation synchronously and push live vertex data to the GPU render proxy
		PreviewClothComp->StepClothSimulationManual(ClampedDT);
		InvalidateAssociatedViewports();
	}
}

FEditorViewportClient* UIsrionClothEditorMode::FindModeViewportClient() const
{
	if (!GEditor)
	{
		return nullptr;
	}

	FEditorModeTools* MyManager = GetModeManager();
	for (FEditorViewportClient* VC : GEditor->GetAllViewportClients())
	{
		if (VC && VC->GetModeTools() == MyManager)
		{
			return VC;
		}
	}
	return nullptr;
}

UStaticMeshComponent* UIsrionClothEditorMode::FindStaticMeshEditorComponent() const
{
	if (!GEditor || !TargetStaticMesh.IsValid())
	{
		return nullptr;
	}

	if (UAssetEditorSubsystem* AssetEditorSubsystem = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>())
	{
		if (IAssetEditorInstance* Instance = AssetEditorSubsystem->FindEditorForAsset(TargetStaticMesh.Get(), false))
		{
			IStaticMeshEditor* StaticMeshEditor = static_cast<IStaticMeshEditor*>(Instance);
			return StaticMeshEditor->GetStaticMeshComponent();
		}
	}
	return nullptr;
}

void UIsrionClothEditorMode::InvalidateAssociatedViewports()
{
	if (FEditorViewportClient* VC = FindModeViewportClient())
	{
		VC->Invalidate();
	}
}

void UIsrionClothEditorMode::SetTargetMesh(UStaticMesh* InMesh)
{
	SetLivePreview(false);
	TargetStaticMesh = InMesh;
	EditorStaticMeshComp = FindStaticMeshEditorComponent();

	UndoStack.Reset();
	RedoStack.Reset();
	LastGeneratedSKM.Reset();
	LastGeneratedProfile.Reset();

	if (!InMesh)
	{
		DestroyHeatmapOverlay();
		CachedSourceDynMesh = nullptr;
		CachedVertPositions.Reset();
		CachedVertNormals.Reset();
		CachedTriangles.Reset();
		CachedTriChunks.Reset();
		VertexWeights.Reset();
		return;
	}

	RebuildMeshCaches(InMesh);

	// Set smart default brush radius proportional to mesh size
	const float MaxDim = float(MeshAnalysis.Size.GetMax());
	BrushRadiusCm = FMath::Clamp(MaxDim * 0.08f, 1.5f, 45.0f);

	// Update default MaxDistance from preset
	const FIsrionClothPhysicsParams BaseP = UIsrionClothPresetLibrary::GetBasePresetParams(Settings.FabricPreset);
	Settings.MaxDistanceCm = BaseP.MaxDistanceCm;
	Settings.PinBandPercent = BaseP.PinBandPercent;
	Settings.TransitionBandPercent = BaseP.TransitionBandPercent;

	// If saved markup exists for this mesh, load it automatically; otherwise compute smart auto-weights
	if (HasSavedMarkup())
	{
		FString DummyMsg;
		if (!LoadMarkupFromFile(DummyMsg))
		{
			RecomputeAutoWeights();
		}
	}
	else
	{
		RecomputeAutoWeights();
	}

	CreateOrUpdateHeatmapOverlay();
	SyncSourceMeshVisibility();
	InvalidateAssociatedViewports();

	if (TSharedPtr<FModeToolkit> TK = GetToolkit().Pin())
	{
		StaticCastSharedPtr<FIsrionClothEditorToolkit>(TK)->RefreshUI();
	}
}

void UIsrionClothEditorMode::RebuildMeshCaches(UStaticMesh* InMesh)
{
	CachedVertPositions.Reset();
	CachedVertNormals.Reset();
	CachedTriangles.Reset();
	CachedTriChunks.Reset();
	SeamGroups.Reset();
	VertToSeamGroup.Reset();
	VertexAdjacency.Reset();

	if (!InMesh)
	{
		CachedSourceDynMesh = nullptr;
		return;
	}

	CachedSourceDynMesh = NewObject<UDynamicMesh>(this, NAME_None, RF_Transient);
	FString CopyErr;
	if (!UIsrionClothAssetFactory::CopyStaticMeshLOD0(InMesh, CachedSourceDynMesh, 35000, CopyErr))
	{
		UE_LOG(LogIsrionClothEditor, Warning, TEXT("[IsrionCloth] RebuildMeshCaches failed: %s"), *CopyErr);
		CachedSourceDynMesh = nullptr;
		return;
	}

	CachedSourceDynMesh->EditMesh([&](FDynamicMesh3& Mesh)
	{
		FMeshNormals::QuickComputeVertexNormals(Mesh);
		MeshAnalysis = UIsrionClothAnalyzer::AnalyzeMesh(Mesh, Settings.FabricPreset);

		UIsrionClothAnalyzer::BuildSpatialSeamGroups(Mesh, SeamGroups, VertToSeamGroup);
		UIsrionClothAnalyzer::BuildVertexAdjacency(Mesh, VertexAdjacency, SeamGroups);

		const int32 MaxVID = Mesh.MaxVertexID();
		CachedVertPositions.SetNumZeroed(MaxVID);
		CachedVertNormals.Init(FVector::UpVector, MaxVID);

		for (int32 VID : Mesh.VertexIndicesItr())
		{
			CachedVertPositions[VID] = FVector(Mesh.GetVertex(VID));
			CachedVertNormals[VID] = FVector(Mesh.GetVertexNormal(VID)).GetSafeNormal();
		}

		CachedTriangles.Reserve(Mesh.TriangleCount());
		for (int32 TID : Mesh.TriangleIndicesItr())
		{
			const FIndex3i Tri = Mesh.GetTriangle(TID);
			CachedTriangles.Add(FIntVector(Tri.A, Tri.B, Tri.C));
		}
	}, EDynamicMeshChangeType::GeneralEdit, EDynamicMeshAttributeChangeFlags::Unknown, true);

	// Chunk triangles into AABB blocks (256 tris each) for ultra-fast real-time raycast
	const int32 ChunkSize = 256;
	for (int32 Start = 0; Start < CachedTriangles.Num(); Start += ChunkSize)
	{
		const int32 Count = FMath::Min(ChunkSize, CachedTriangles.Num() - Start);
		FIsrionClothTriChunk Chunk;
		Chunk.StartTri = Start;
		Chunk.TriCount = Count;
		for (int32 k = 0; k < Count; ++k)
		{
			const FIntVector& Tri = CachedTriangles[Start + k];
			Chunk.Bounds += CachedVertPositions[Tri.X];
			Chunk.Bounds += CachedVertPositions[Tri.Y];
			Chunk.Bounds += CachedVertPositions[Tri.Z];
		}
		Chunk.Bounds = Chunk.Bounds.ExpandBy(0.5f);
		CachedTriChunks.Add(Chunk);
	}
}

void UIsrionClothEditorMode::CreateOrUpdateHeatmapOverlay()
{
	DestroyHeatmapOverlay();

	if (!TargetStaticMesh.IsValid())
	{
		return;
	}

	if (!EditorStaticMeshComp.IsValid())
	{
		EditorStaticMeshComp = FindStaticMeshEditorComponent();
	}

	UWorld* PreviewWorld = EditorStaticMeshComp.IsValid() ? EditorStaticMeshComp->GetWorld() : nullptr;
	if (!PreviewWorld)
	{
		return;
	}

	if (!CachedSourceDynMesh)
	{
		RebuildMeshCaches(TargetStaticMesh.Get());
	}
	if (!CachedSourceDynMesh)
	{
		return;
	}

	HeatmapOverlayComp = NewObject<UDynamicMeshComponent>(GetTransientPackage(), NAME_None, RF_Transient);
	HeatmapOverlayComp->SetMobility(EComponentMobility::Movable);

	UDynamicMesh* DynMesh = HeatmapOverlayComp->GetDynamicMesh();
	CachedSourceDynMesh->ProcessMesh([DynMesh](const FDynamicMesh3& SrcMesh)
	{
		DynMesh->SetMesh(FDynamicMesh3(SrcMesh));
	});

	DynMesh->EditMesh([&](FDynamicMesh3& Mesh)
	{
		if (!Mesh.HasAttributes())
		{
			Mesh.EnableAttributes();
		}
		Mesh.Attributes()->EnablePrimaryColors();
		Mesh.EnableVertexColors(FVector3f::One());

		FDynamicMeshColorOverlay* ColorOverlay = Mesh.Attributes()->PrimaryColors();
		ColorOverlay->ClearElements();

		const int32 MaxVID = Mesh.MaxVertexID();
		VertToColorElem.Init(INDEX_NONE, MaxVID);
		for (int32 VID : Mesh.VertexIndicesItr())
		{
			VertToColorElem[VID] = ColorOverlay->AppendElement(FVector4f(1.0f, 1.0f, 1.0f, 1.0f));
		}

		for (int32 TID : Mesh.TriangleIndicesItr())
		{
			const FIndex3i Tri = Mesh.GetTriangle(TID);
			if (VertToColorElem.IsValidIndex(Tri.A) && VertToColorElem.IsValidIndex(Tri.B) && VertToColorElem.IsValidIndex(Tri.C))
			{
				ColorOverlay->SetTriangle(TID, FIndex3i(VertToColorElem[Tri.A], VertToColorElem[Tri.B], VertToColorElem[Tri.C]));
			}
		}
	});

	HeatmapOverlayComp->SetColorOverrideMode(EDynamicMeshComponentColorOverrideMode::VertexColors);
	if (GEngine && GEngine->VertexColorViewModeMaterial_ColorOnly)
	{
		HeatmapOverlayComp->SetOverrideRenderMaterial(GEngine->VertexColorViewModeMaterial_ColorOnly);
	}
	HeatmapOverlayComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HeatmapOverlayComp->SetCastShadow(false);

	if (EditorStaticMeshComp.IsValid())
	{
		HeatmapOverlayComp->SetWorldTransform(EditorStaticMeshComp->GetComponentTransform());
	}

	HeatmapOverlayComp->RegisterComponentWithWorld(PreviewWorld);
	RefreshHeatmapColors();
	SyncSourceMeshVisibility();
}

void UIsrionClothEditorMode::DestroyHeatmapOverlay()
{
	if (HeatmapOverlayComp)
	{
		if (HeatmapOverlayComp->IsRegistered())
		{
			HeatmapOverlayComp->UnregisterComponent();
		}
		HeatmapOverlayComp->DestroyComponent();
		HeatmapOverlayComp = nullptr;
	}
	VertToColorElem.Reset();
}

void UIsrionClothEditorMode::SyncSourceMeshVisibility()
{
	const bool bShowHeatmapNow = (bShowWeightHeatmap && !bLivePreviewActive && HeatmapOverlayComp != nullptr);
	const bool bShowPreviewNow = (bLivePreviewActive && PreviewClothComp != nullptr);
	const bool bShowSourceMesh = (!bShowHeatmapNow && !bShowPreviewNow);

	if (HeatmapOverlayComp)
	{
		HeatmapOverlayComp->SetVisibility(bShowHeatmapNow, true);
	}
	if (EditorStaticMeshComp.IsValid())
	{
		EditorStaticMeshComp->SetVisibility(bShowSourceMesh, true);
	}
}

FLinearColor UIsrionClothEditorMode::WeightToHeatmapColor(float Weight) const
{
	const float W = FMath::Clamp(Weight, 0.0f, 1.0f);
	if (W <= 0.002f)
	{
		// Pinned vertex = unmistakable bright magenta (like UE Cloth Paint)
		return FLinearColor(0.88f, 0.08f, 0.82f, 1.0f);
	}

	if (bUseClassicGrayscaleMap)
	{
		const float G = FMath::Lerp(0.14f, 0.96f, W);
		return FLinearColor(G, G, G, 1.0f);
	}

	// Vivid cloth heatmap: Deep Blue -> Cyan -> Yellow -> Warm White
	if (W < 0.35f)
	{
		const float T = W / 0.35f;
		return FLinearColor::LerpUsingHSV(FLinearColor(0.08f, 0.24f, 0.92f), FLinearColor(0.06f, 0.82f, 0.94f), T);
	}
	if (W < 0.72f)
	{
		const float T = (W - 0.35f) / 0.37f;
		return FLinearColor::LerpUsingHSV(FLinearColor(0.06f, 0.82f, 0.94f), FLinearColor(0.98f, 0.86f, 0.16f), T);
	}
	{
		const float T = (W - 0.72f) / 0.28f;
		return FLinearColor::LerpUsingHSV(FLinearColor(0.98f, 0.86f, 0.16f), FLinearColor(0.98f, 0.98f, 0.96f), T);
	}
}

void UIsrionClothEditorMode::RefreshHeatmapColors()
{
	if (!HeatmapOverlayComp)
	{
		return;
	}

	UDynamicMesh* DynMesh = HeatmapOverlayComp->GetDynamicMesh();
	if (!DynMesh)
	{
		return;
	}

	const FVector KeyLightDir = FVector(0.45, 0.55, 0.70).GetSafeNormal();

	DynMesh->EditMesh([&](FDynamicMesh3& Mesh)
	{
		FDynamicMeshColorOverlay* ColorOverlay = Mesh.HasAttributes() ? Mesh.Attributes()->PrimaryColors() : nullptr;
		const bool bHasVertColors = Mesh.HasVertexColors();

		for (int32 VID : Mesh.VertexIndicesItr())
		{
			const float W = VertexWeights.IsValidIndex(VID) ? VertexWeights[VID] : 0.0f;
			FLinearColor Col = WeightToHeatmapColor(W);

			// Subtle hemisphere shading so cloth folds & silhouettes stay crisp under ColorOnly unlit material
			const FVector N = CachedVertNormals.IsValidIndex(VID) ? CachedVertNormals[VID] : FVector::UpVector;
			const float NL = FVector::DotProduct(N, KeyLightDir);
			const float Shade = FMath::Lerp(0.64f, 1.05f, 0.5f * (NL + 1.0f));
			Col.R = FMath::Clamp(Col.R * Shade, 0.0f, 1.0f);
			Col.G = FMath::Clamp(Col.G * Shade, 0.0f, 1.0f);
			Col.B = FMath::Clamp(Col.B * Shade, 0.0f, 1.0f);

			if (bHasVertColors)
			{
				Mesh.SetVertexColor(VID, FVector3f(Col.R, Col.G, Col.B));
			}
			if (ColorOverlay && VertToColorElem.IsValidIndex(VID) && VertToColorElem[VID] != INDEX_NONE)
			{
				ColorOverlay->SetElement(VertToColorElem[VID], FVector4f(Col.R, Col.G, Col.B, 1.0f));
			}
		}
	});

	HeatmapOverlayComp->FastNotifyColorsUpdated();
	InvalidateAssociatedViewports();
}

bool UIsrionClothEditorMode::RaycastCachedMesh(
	const FVector& RayOrigin,
	const FVector& RayDir,
	FVector& OutHitPos,
	FVector& OutHitNormal) const
{
	if (CachedTriChunks.Num() == 0)
	{
		return false;
	}

	const FTransform MeshTM = EditorStaticMeshComp.IsValid() ? EditorStaticMeshComp->GetComponentTransform() : FTransform::Identity;
	const FVector LocalOrigin = MeshTM.InverseTransformPosition(RayOrigin);
	const FVector LocalDir = MeshTM.InverseTransformVectorNoScale(RayDir).GetSafeNormal();

	const FVector InvDir(
		FMath::Abs(LocalDir.X) > 1e-8 ? 1.0 / LocalDir.X : 1e8,
		FMath::Abs(LocalDir.Y) > 1e-8 ? 1.0 / LocalDir.Y : 1e8,
		FMath::Abs(LocalDir.Z) > 1e-8 ? 1.0 / LocalDir.Z : 1e8);

	float BestT = BIG_NUMBER;
	int32 BestTriIdx = INDEX_NONE;

	for (const FIsrionClothTriChunk& Chunk : CachedTriChunks)
	{
		if (!RayHitsAABB(LocalOrigin, InvDir, Chunk.Bounds))
		{
			continue;
		}
		for (int32 i = 0; i < Chunk.TriCount; ++i)
		{
			const int32 TriIdx = Chunk.StartTri + i;
			const FIntVector& Tri = CachedTriangles[TriIdx];
			float HitT = 0.0f;
			if (RayTriangleDoubleSided(LocalOrigin, LocalDir, CachedVertPositions[Tri.X], CachedVertPositions[Tri.Y], CachedVertPositions[Tri.Z], HitT))
			{
				if (HitT < BestT)
				{
					BestT = HitT;
					BestTriIdx = TriIdx;
				}
			}
		}
	}

	if (BestTriIdx == INDEX_NONE)
	{
		return false;
	}

	const FVector LocalHit = LocalOrigin + LocalDir * BestT;
	const FIntVector& HitTri = CachedTriangles[BestTriIdx];
	FVector LocalNorm = FVector::CrossProduct(
		CachedVertPositions[HitTri.Y] - CachedVertPositions[HitTri.X],
		CachedVertPositions[HitTri.Z] - CachedVertPositions[HitTri.X]).GetSafeNormal();
	if (FVector::DotProduct(LocalNorm, -LocalDir) < 0.0)
	{
		LocalNorm = -LocalNorm;
	}

	OutHitPos = MeshTM.TransformPosition(LocalHit);
	OutHitNormal = MeshTM.TransformVectorNoScale(LocalNorm).GetSafeNormal();
	return true;
}

void UIsrionClothEditorMode::PushUndoSnapshot()
{
	if (VertexWeights.Num() == 0)
	{
		return;
	}
	UndoStack.Add(VertexWeights);
	if (UndoStack.Num() > 30)
	{
		UndoStack.RemoveAt(0);
	}
	RedoStack.Reset();
}

bool UIsrionClothEditorMode::UndoWeights()
{
	if (UndoStack.Num() == 0)
	{
		return false;
	}
	RedoStack.Add(VertexWeights);
	VertexWeights = UndoStack.Pop();
	RefreshHeatmapColors();
	return true;
}

bool UIsrionClothEditorMode::RedoWeights()
{
	if (RedoStack.Num() == 0)
	{
		return false;
	}
	UndoStack.Add(VertexWeights);
	VertexWeights = RedoStack.Pop();
	RefreshHeatmapColors();
	return true;
}

void UIsrionClothEditorMode::ApplyBrushStroke(const FVector& HitPos, const FVector& HitNormal, EIsrionClothBrushTool ToolToApply)
{
	ApplySingleBrushStroke(HitPos, HitNormal, ToolToApply);

	if (bMirrorSymmetryX && CachedVertPositions.Num() > 0)
	{
		const FTransform MeshTM = EditorStaticMeshComp.IsValid() ? EditorStaticMeshComp->GetComponentTransform() : FTransform::Identity;
		FVector LocalHit = MeshTM.InverseTransformPosition(HitPos);
		FVector LocalNorm = MeshTM.InverseTransformVectorNoScale(HitNormal);
		const double CenterX = MeshAnalysis.Bounds.GetCenter().X;
		LocalHit.X = 2.0 * CenterX - LocalHit.X;
		LocalNorm.X = -LocalNorm.X;
		ApplySingleBrushStroke(MeshTM.TransformPosition(LocalHit), MeshTM.TransformVectorNoScale(LocalNorm).GetSafeNormal(), ToolToApply);
	}

	UIsrionClothAnalyzer::WeldSeamWeights(SeamGroups, VertexWeights);
	RefreshHeatmapColors();
}

void UIsrionClothEditorMode::ApplySingleBrushStroke(const FVector& HitPos, const FVector& HitNormal, EIsrionClothBrushTool ToolToApply)
{
	if (CachedVertPositions.Num() == 0 || VertexWeights.Num() != CachedVertPositions.Num())
	{
		return;
	}

	const FTransform MeshTM = EditorStaticMeshComp.IsValid() ? EditorStaticMeshComp->GetComponentTransform() : FTransform::Identity;
	const FVector LocalHit = MeshTM.InverseTransformPosition(HitPos);
	const float R = FMath::Max(0.25f, BrushRadiusCm);
	const float RSq = R * R;

	// Locate closest seed vertex
	int32 SeedVID = INDEX_NONE;
	float BestDistSq = FMath::Max(RSq * 2.25f, 4.0f);
	for (int32 VID = 0; VID < CachedVertPositions.Num(); ++VID)
	{
		const float D2 = float(FVector::DistSquared(CachedVertPositions[VID], LocalHit));
		if (D2 < BestDistSq)
		{
			BestDistSq = D2;
			SeedVID = VID;
		}
	}

	if (SeedVID == INDEX_NONE)
	{
		return;
	}

	TArray<int32> AffectedVerts;

	if (ToolToApply == EIsrionClothBrushTool::FillIsland && VertexAdjacency.Num() == CachedVertPositions.Num())
	{
		// Flood-fill entire connected topological island
		TSet<int32> Visited;
		TArray<int32> Queue;
		Queue.Add(SeedVID);
		Visited.Add(SeedVID);
		int32 Head = 0;
		while (Head < Queue.Num())
		{
			const int32 Cur = Queue[Head++];
			AffectedVerts.Add(Cur);
			for (int32 Nb : VertexAdjacency[Cur])
			{
				if (!Visited.Contains(Nb))
				{
					Visited.Add(Nb);
					Queue.Add(Nb);
				}
			}
		}

		for (int32 VID : AffectedVerts)
		{
			VertexWeights[VID] = FMath::Clamp(BrushPaintValue, 0.0f, 1.0f);
		}
		return;
	}

	if (bGeodesicSurfaceOnly && VertexAdjacency.Num() == CachedVertPositions.Num())
	{
		TSet<int32> Visited;
		TArray<int32> Queue;
		Queue.Reserve(256);
		Visited.Reserve(256);
		Queue.Add(SeedVID);
		Visited.Add(SeedVID);

		int32 Head = 0;
		while (Head < Queue.Num())
		{
			const int32 Cur = Queue[Head++];
			AffectedVerts.Add(Cur);
			for (int32 Nb : VertexAdjacency[Cur])
			{
				if (!Visited.Contains(Nb) && FVector::DistSquared(CachedVertPositions[Nb], LocalHit) <= RSq)
				{
					Visited.Add(Nb);
					Queue.Add(Nb);
				}
			}
		}
	}
	else
	{
		for (int32 VID = 0; VID < CachedVertPositions.Num(); ++VID)
		{
			if (FVector::DistSquared(CachedVertPositions[VID], LocalHit) <= RSq)
			{
				AffectedVerts.Add(VID);
			}
		}
	}

	const float TargetVal = (ToolToApply == EIsrionClothBrushTool::PinErase) ? 0.0f : FMath::Clamp(BrushPaintValue, 0.0f, 1.0f);
	const float Str = FMath::Clamp(BrushStrength, 0.01f, 1.0f);

	if (ToolToApply == EIsrionClothBrushTool::Smooth && VertexAdjacency.Num() == CachedVertPositions.Num())
	{
		TMap<int32, float> NewVals;
		NewVals.Reserve(AffectedVerts.Num());
		for (int32 VID : AffectedVerts)
		{
			const float Dist = float(FVector::Dist(CachedVertPositions[VID], LocalHit));
			const float T = FMath::Clamp(Dist / R, 0.0f, 1.0f);
			const float FalloffW = FMath::Lerp(1.0f, 1.0f - FMath::SmoothStep(0.0f, 1.0f, T), BrushFalloff);

			float Sum = 0.0f;
			int32 Cnt = 0;
			for (int32 Nb : VertexAdjacency[VID])
			{
				Sum += VertexWeights[Nb];
				++Cnt;
			}
			if (Cnt > 0)
			{
				const float Avg = Sum / float(Cnt);
				NewVals.Add(VID, FMath::Lerp(VertexWeights[VID], Avg, Str * FalloffW));
			}
		}
		for (const TPair<int32, float>& Pair : NewVals)
		{
			VertexWeights[Pair.Key] = FMath::Clamp(Pair.Value, 0.0f, 1.0f);
		}
	}
	else
	{
		for (int32 VID : AffectedVerts)
		{
			const float Dist = float(FVector::Dist(CachedVertPositions[VID], LocalHit));
			const float T = FMath::Clamp(Dist / R, 0.0f, 1.0f);
			const float FalloffW = FMath::Lerp(1.0f, 1.0f - FMath::SmoothStep(0.0f, 1.0f, T), BrushFalloff);
			const float Alpha = FMath::Clamp(Str * FalloffW, 0.0f, 1.0f);
			VertexWeights[VID] = FMath::Clamp(FMath::Lerp(VertexWeights[VID], TargetVal, Alpha), 0.0f, 1.0f);
		}
	}
}

bool UIsrionClothEditorMode::MouseMove(FEditorViewportClient* ViewportClient, FViewport* Viewport, int32 x, int32 y)
{
	if (!ViewportClient || !Viewport || bLivePreviewActive)
	{
		bBrushHitValid = false;
		return false;
	}

	FVector RayOrigin = FVector::ZeroVector;
	FVector RayDir = FVector::ForwardVector;
	if (bHasLastView && LastViewRect.Width() > 0 && LastViewRect.Height() > 0)
	{
		FSceneView::DeprojectScreenToWorld(
			FVector2D(float(x), float(y)),
			LastViewRect,
			LastViewMatrices.GetViewToWorld(),
			LastViewMatrices.GetClipToView(),
			RayOrigin,
			RayDir);
		RayDir.Normalize();
	}
	else
	{
		const FViewportCursorLocation Cursor = ViewportClient->GetCursorWorldLocationFromMousePos();
		RayOrigin = Cursor.GetOrigin();
		RayDir = Cursor.GetDirection();
	}

	bBrushHitValid = RaycastCachedMesh(RayOrigin, RayDir, BrushHitPoint, BrushHitNormal);
	ViewportClient->Invalidate();
	return false;
}

bool UIsrionClothEditorMode::CapturedMouseMove(FEditorViewportClient* InViewportClient, FViewport* InViewport, int32 InMouseX, int32 InMouseY)
{
	if (!InViewportClient || !InViewport)
	{
		return false;
	}

	if (!bIsPainting || bLivePreviewActive)
	{
		return false;
	}

	if (!InViewport->KeyState(EKeys::LeftMouseButton))
	{
		bIsPainting = false;
		return false;
	}

	FVector RayOrigin = FVector::ZeroVector;
	FVector RayDir = FVector::ForwardVector;
	if (bHasLastView && LastViewRect.Width() > 0 && LastViewRect.Height() > 0)
	{
		FSceneView::DeprojectScreenToWorld(
			FVector2D(float(InMouseX), float(InMouseY)),
			LastViewRect,
			LastViewMatrices.GetViewToWorld(),
			LastViewMatrices.GetClipToView(),
			RayOrigin,
			RayDir);
		RayDir.Normalize();
	}
	else
	{
		const FViewportCursorLocation Cursor = InViewportClient->GetCursorWorldLocationFromMousePos();
		RayOrigin = Cursor.GetOrigin();
		RayDir = Cursor.GetDirection();
	}

	bBrushHitValid = RaycastCachedMesh(RayOrigin, RayDir, BrushHitPoint, BrushHitNormal);
	if (bBrushHitValid)
	{
		const bool bShift = InViewport->KeyState(EKeys::LeftShift) || InViewport->KeyState(EKeys::RightShift);
		const bool bCtrl = InViewport->KeyState(EKeys::LeftControl) || InViewport->KeyState(EKeys::RightControl);
		const EIsrionClothBrushTool EffectiveTool = bShift
			? EIsrionClothBrushTool::Smooth
			: (bCtrl ? EIsrionClothBrushTool::PinErase : ActiveBrushTool);
		ApplyBrushStroke(BrushHitPoint, BrushHitNormal, EffectiveTool);
	}
	InViewportClient->Invalidate();
	return true;
}

bool UIsrionClothEditorMode::InputKey(FEditorViewportClient* ViewportClient, FViewport* Viewport, FKey Key, EInputEvent Event)
{
	if (!ViewportClient || !Viewport)
	{
		return false;
	}

	const bool bAltDown = Viewport->KeyState(EKeys::LeftAlt) || Viewport->KeyState(EKeys::RightAlt);
	const bool bCtrlDown = Viewport->KeyState(EKeys::LeftControl) || Viewport->KeyState(EKeys::RightControl);
	const bool bShiftDown = Viewport->KeyState(EKeys::LeftShift) || Viewport->KeyState(EKeys::RightShift);

	// Undo / Redo hotkeys
	if (Event == IE_Pressed && bCtrlDown && !bAltDown)
	{
		if (Key == EKeys::Z)
		{
			if (bShiftDown ? RedoWeights() : UndoWeights())
			{
				return true;
			}
		}
		else if (Key == EKeys::Y)
		{
			if (RedoWeights())
			{
				return true;
			}
		}
	}

	// Brush radius hotkeys '[' and ']'
	if (Event == IE_Pressed && !bAltDown && !bLivePreviewActive)
	{
		if (Key == EKeys::LeftBracket)
		{
			BrushRadiusCm = FMath::Max(0.5f, BrushRadiusCm * 0.85f);
			ViewportClient->Invalidate();
			return true;
		}
		if (Key == EKeys::RightBracket)
		{
			BrushRadiusCm = FMath::Min(150.0f, BrushRadiusCm * 1.18f);
			ViewportClient->Invalidate();
			return true;
		}
	}

	// Paint with LMB (never intercept when Alt is held for camera orbit)
	if (!bAltDown && !bLivePreviewActive && Key == EKeys::LeftMouseButton)
	{
		if (Event == IE_Pressed)
		{
			const FViewportCursorLocation Cursor = ViewportClient->GetCursorWorldLocationFromMousePos();
			bBrushHitValid = RaycastCachedMesh(Cursor.GetOrigin(), Cursor.GetDirection(), BrushHitPoint, BrushHitNormal);
			if (bBrushHitValid)
			{
				PushUndoSnapshot();
				const EIsrionClothBrushTool EffectiveTool = bShiftDown
					? EIsrionClothBrushTool::Smooth
					: (bCtrlDown ? EIsrionClothBrushTool::PinErase : ActiveBrushTool);
				bIsPainting = (EffectiveTool != EIsrionClothBrushTool::FillIsland);
				ApplyBrushStroke(BrushHitPoint, BrushHitNormal, EffectiveTool);
				ViewportClient->Invalidate();
				return true;
			}
		}
		else if (Event == IE_Released && bIsPainting)
		{
			bIsPainting = false;
			ViewportClient->Invalidate();
			return true;
		}
	}

	return Super::InputKey(ViewportClient, Viewport, Key, Event);
}

void UIsrionClothEditorMode::Render(const FSceneView* View, FViewport* Viewport, FPrimitiveDrawInterface* PDI)
{
	Super::Render(View, Viewport, PDI);

	if (PDI->IsHitTesting())
	{
		return;
	}

	// Draw 1-pixel 3D brush ring on the mesh surface
	if (!bLivePreviewActive && bBrushHitValid)
	{
		const FMatrix CircleMatrix = FRotationMatrix::MakeFromZ(BrushHitNormal) * FTranslationMatrix(BrushHitPoint);
		const FVector AxisX = CircleMatrix.GetUnitAxis(EAxis::X);
		const FVector AxisY = CircleMatrix.GetUnitAxis(EAxis::Y);

		FLinearColor BrushCol(0.15f, 0.92f, 0.55f, 0.95f);
		if (ActiveBrushTool == EIsrionClothBrushTool::Smooth)
		{
			BrushCol = FLinearColor(0.20f, 0.85f, 1.0f, 0.95f);
		}
		else if (ActiveBrushTool == EIsrionClothBrushTool::PinErase)
		{
			BrushCol = FLinearColor(0.95f, 0.20f, 0.85f, 0.95f);
		}
		else if (ActiveBrushTool == EIsrionClothBrushTool::FillIsland)
		{
			BrushCol = FLinearColor(1.0f, 0.82f, 0.15f, 0.95f);
		}

		DrawCircle(PDI, BrushHitPoint + BrushHitNormal * 0.15f, AxisX, AxisY, BrushCol, BrushRadiusCm, 40, SDPG_Foreground, 0.0f);
		PDI->DrawLine(BrushHitPoint, BrushHitPoint + BrushHitNormal * FMath::Clamp(BrushRadiusCm * 0.45f, 1.5f, 12.0f), FLinearColor::White, SDPG_Foreground, 0.0f);
	}

	// Draw subtle Wind Direction arrow during Live Preview
	if (bLivePreviewActive && PreviewWindSpeed > 1.0f && TargetStaticMesh.IsValid())
	{
		const FVector Center = MeshAnalysis.Bounds.GetCenter();
		const float YawRad = FMath::DegreesToRadians(PreviewWindYawDeg);
		const FVector WindDir(FMath::Cos(YawRad), FMath::Sin(YawRad), 0.0f);
		const float OffsetDist = float(MeshAnalysis.Size.GetMax()) * 0.65f + 25.0f;
		const FVector ArrowStart = Center - WindDir * OffsetDist;
		const FVector ArrowEnd = ArrowStart + WindDir * FMath::Clamp(PreviewWindSpeed * 0.12f, 20.0f, 80.0f);
		const FLinearColor WindCol(0.25f, 0.85f, 1.0f, 0.95f);

		PDI->DrawLine(ArrowStart, ArrowEnd, WindCol, SDPG_Foreground, 2.0f);
		const FVector Side(-WindDir.Y, WindDir.X, 0.0f);
		PDI->DrawLine(ArrowEnd, ArrowEnd - WindDir * 10.0f + Side * 5.0f, WindCol, SDPG_Foreground, 2.0f);
		PDI->DrawLine(ArrowEnd, ArrowEnd - WindDir * 10.0f - Side * 5.0f, WindCol, SDPG_Foreground, 2.0f);
	}
}

void UIsrionClothEditorMode::DrawHUD(FEditorViewportClient* ViewportClient, FViewport* Viewport, const FSceneView* View, FCanvas* Canvas)
{
	Super::DrawHUD(ViewportClient, Viewport, View, Canvas);

	if (View)
	{
		LastViewMatrices = View->ViewMatrices;
		LastViewRect = View->UnconstrainedViewRect;
		bHasLastView = true;
	}

	if (!Canvas || !GEngine)
	{
		return;
	}

	const UFont* Font = GEngine->GetSmallFont();
	if (!Font)
	{
		return;
	}

	const int32 H = Viewport ? Viewport->GetSizeXY().Y : 720;
	const float BaseX = 16.0f;
	const float BaseY = float(H) - 86.0f;

	if (bLivePreviewActive)
	{
		FCanvasTileItem Bg(FVector2D(BaseX - 6.0f, BaseY - 6.0f), FVector2D(360.0f, 64.0f), FLinearColor(0.03f, 0.05f, 0.09f, 0.78f));
		Bg.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Bg);

		FCanvasTextItem Title(
			FVector2D(BaseX, BaseY),
			FText::Format(NSLOCTEXT("IsrionCloth", "HudLive", "LIVE CHAOS CLOTH PREVIEW  |  {0}"),
				UIsrionClothPresetLibrary::GetPresetDisplayName(Settings.FabricPreset)),
			Font,
			FLinearColor(0.25f, 0.92f, 0.65f));
		Title.EnableShadow(FLinearColor::Black);
		Canvas->DrawItem(Title);

		FCanvasTextItem Sub(
			FVector2D(BaseX, BaseY + 20.0f),
			FText::FromString(FString::Printf(TEXT("Вес: %d%%  |  Сила: %d%%  |  Ветер: %.0f см/с (%.0f°)"),
				FMath::RoundToInt(Settings.FabricWeight * 100.0f),
				FMath::RoundToInt(Settings.SimulationStrength * 100.0f),
				PreviewWindSpeed, PreviewWindYawDeg)),
			Font,
			FLinearColor(0.88f, 0.92f, 0.98f));
		Sub.EnableShadow(FLinearColor::Black);
		Canvas->DrawItem(Sub);
		return;
	}

	if (bShowWeightHeatmap)
	{
		FCanvasTileItem Bg(FVector2D(BaseX - 6.0f, BaseY - 6.0f), FVector2D(375.0f, 68.0f), FLinearColor(0.04f, 0.04f, 0.06f, 0.78f));
		Bg.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Bg);

		// Draw miniature gradient legend bar
		const int32 Steps = 24;
		const float BarW = 180.0f;
		const float StepW = BarW / float(Steps);
		for (int32 s = 0; s < Steps; ++s)
		{
			const float WVal = float(s) / float(Steps - 1);
			FCanvasTileItem Seg(FVector2D(BaseX + s * StepW, BaseY + 2.0f), FVector2D(StepW + 0.5f, 12.0f), WeightToHeatmapColor(WVal));
			Canvas->DrawItem(Seg);
		}

		FCanvasTextItem LegendTxt(
			FVector2D(BaseX + BarW + 10.0f, BaseY + 1.0f),
			FText::FromString(FString::Printf(TEXT("0 (Закр.) -> %.0f см (Своб.)"), Settings.MaxDistanceCm)),
			Font,
			FLinearColor::White);
		LegendTxt.EnableShadow(FLinearColor::Black);
		Canvas->DrawItem(LegendTxt);

		FCanvasTextItem HintTxt(
			FVector2D(BaseX, BaseY + 22.0f),
			FText::FromString(FString::Printf(TEXT("ЛКМ: Рисовать  |  Shift: Сгладить  |  Ctrl: Закрепить  |  [/]: Радиус %.1f см"), BrushRadiusCm)),
			Font,
			FLinearColor(0.82f, 0.88f, 0.95f));
		HintTxt.EnableShadow(FLinearColor::Black);
		Canvas->DrawItem(HintTxt);

		int32 PinCnt = 0, DynCnt = 0;
		float AvgW = 0.0f;
		GetWeightStats(PinCnt, DynCnt, AvgW);
		FCanvasTextItem StatTxt(
			FVector2D(BaseX, BaseY + 40.0f),
			FText::FromString(FString::Printf(TEXT("Вершин: %d  |  Закреплено: %d  |  Симулируется: %d"),
				PinCnt + DynCnt, PinCnt, DynCnt)),
			Font,
			FLinearColor(0.68f, 0.78f, 0.88f));
		StatTxt.EnableShadow(FLinearColor::Black);
		Canvas->DrawItem(StatTxt);
	}
}

void UIsrionClothEditorMode::SelectFabricPreset(EIsrionClothFabricPreset NewPreset)
{
	Settings.FabricPreset = NewPreset;
	const FIsrionClothPhysicsParams BaseP = UIsrionClothPresetLibrary::GetBasePresetParams(NewPreset);
	Settings.MaxDistanceCm = BaseP.MaxDistanceCm;
	Settings.PinBandPercent = BaseP.PinBandPercent;
	Settings.TransitionBandPercent = BaseP.TransitionBandPercent;

	if (Settings.PinMode == EIsrionClothPinMode::AutoByPreset)
	{
		RecomputeAutoWeights();
	}

	if (bLivePreviewActive)
	{
		// Rebuild preview only if MaxDistance weight map changed; otherwise push live
		SetLivePreview(true);
	}
}

void UIsrionClothEditorMode::SetFabricWeight(float NewWeight)
{
	Settings.FabricWeight = FMath::Clamp(NewWeight, 0.0f, 1.0f);
	if (bLivePreviewActive)
	{
		PushLivePreviewPhysicsParams();
	}
}

void UIsrionClothEditorMode::SetSimulationStrength(float NewStrength)
{
	Settings.SimulationStrength = FMath::Clamp(NewStrength, 0.0f, 1.0f);
	if (bLivePreviewActive)
	{
		PushLivePreviewPhysicsParams();
	}
}

void UIsrionClothEditorMode::SetMaxDistanceCm(float NewMaxDist)
{
	Settings.MaxDistanceCm = FMath::Clamp(NewMaxDist, 1.0f, 500.0f);
	if (bLivePreviewActive)
	{
		PushLivePreviewPhysicsParams();
	}
}

void UIsrionClothEditorMode::SetPinMode(EIsrionClothPinMode NewMode, bool bRecomputeWeights)
{
	Settings.PinMode = NewMode;
	if (bRecomputeWeights)
	{
		RecomputeAutoWeights();
	}
}

void UIsrionClothEditorMode::RecomputeAutoWeights()
{
	if (!TargetStaticMesh.IsValid() || CachedVertPositions.Num() == 0)
	{
		return;
	}

	PushUndoSnapshot();

	if (!CachedSourceDynMesh)
	{
		RebuildMeshCaches(TargetStaticMesh.Get());
	}

	if (CachedSourceDynMesh)
	{
		CachedSourceDynMesh->ProcessMesh([&](const FDynamicMesh3& Mesh)
		{
			MeshAnalysis = UIsrionClothAnalyzer::AnalyzeMesh(Mesh, Settings.FabricPreset);
			UIsrionClothAnalyzer::ComputeAutoWeights(Mesh, Settings, MeshAnalysis, SeamGroups, VertexWeights);
		});
	}

	RefreshHeatmapColors();

	if (bLivePreviewActive)
	{
		SetLivePreview(true);
	}
}

void UIsrionClothEditorMode::SmoothAllWeights()
{
	if (VertexWeights.Num() == 0)
	{
		return;
	}
	PushUndoSnapshot();
	UIsrionClothAnalyzer::SmoothWeights(VertexAdjacency, SeamGroups, VertexWeights, 3, 0.55f, false);
	RefreshHeatmapColors();
}

void UIsrionClothEditorMode::InvertAllWeights()
{
	if (VertexWeights.Num() == 0)
	{
		return;
	}
	PushUndoSnapshot();
	for (float& W : VertexWeights)
	{
		W = FMath::Clamp(1.0f - W, 0.0f, 1.0f);
	}
	UIsrionClothAnalyzer::WeldSeamWeights(SeamGroups, VertexWeights);
	RefreshHeatmapColors();
}

void UIsrionClothEditorMode::SetAllWeights(float Value)
{
	if (VertexWeights.Num() == 0)
	{
		return;
	}
	PushUndoSnapshot();
	const float Clamped = FMath::Clamp(Value, 0.0f, 1.0f);
	for (float& W : VertexWeights)
	{
		W = Clamped;
	}
	RefreshHeatmapColors();
}

void UIsrionClothEditorMode::SetShowWeightHeatmap(bool bEnable)
{
	bShowWeightHeatmap = bEnable;
	if (bShowWeightHeatmap && !HeatmapOverlayComp && TargetStaticMesh.IsValid())
	{
		CreateOrUpdateHeatmapOverlay();
	}
	SyncSourceMeshVisibility();
	InvalidateAssociatedViewports();
}

void UIsrionClothEditorMode::SetUseClassicGrayscaleMap(bool bClassic)
{
	bUseClassicGrayscaleMap = bClassic;
	RefreshHeatmapColors();
}

void UIsrionClothEditorMode::SetLivePreview(bool bEnable)
{
	if (bIsBuildingPreview)
	{
		return;
	}

	// Cleanup previous preview component cleanly
	if (PreviewClothComp)
	{
		PreviewClothComp->ReleaseAllClothingResources();
		if (PreviewClothComp->IsRegistered())
		{
			PreviewClothComp->UnregisterComponent();
		}
		PreviewClothComp->DestroyComponent();
		PreviewClothComp = nullptr;
	}
	if (PreviewSkeletalMesh)
	{
		PreviewSkeletalMesh->ReleaseResources();
		PreviewSkeletalMesh->MarkAsGarbage();
		PreviewSkeletalMesh = nullptr;
	}
	if (PreviewSkeleton)
	{
		PreviewSkeleton->MarkAsGarbage();
		PreviewSkeleton = nullptr;
	}

	if (!bEnable)
	{
		bLivePreviewActive = false;
		SyncSourceMeshVisibility();
		InvalidateAssociatedViewports();
		return;
	}

	if (!TargetStaticMesh.IsValid())
	{
		bLivePreviewActive = false;
		return;
	}

	if (!EditorStaticMeshComp.IsValid())
	{
		EditorStaticMeshComp = FindStaticMeshEditorComponent();
	}

	UWorld* PreviewWorld = EditorStaticMeshComp.IsValid() ? EditorStaticMeshComp->GetWorld() : nullptr;
	if (!PreviewWorld)
	{
		bLivePreviewActive = false;
		return;
	}

	bIsBuildingPreview = true;
	FString Msg;
	USkeleton* TempSkel = nullptr;
	USkeletalMesh* TempSKM = UIsrionClothAssetFactory::BuildTransientPreviewSkeletalMesh(
		TargetStaticMesh.Get(),
		CachedVertPositions,
		VertexWeights,
		Settings,
		TempSkel,
		Msg);
	bIsBuildingPreview = false;

	if (!TempSKM)
	{
		UE_LOG(LogIsrionClothEditor, Warning, TEXT("[IsrionCloth] Live Preview build failed: %s"), *Msg);
		bLivePreviewActive = false;
		SyncSourceMeshVisibility();
		return;
	}

	PreviewSkeleton = TempSkel;
	PreviewSkeletalMesh = TempSKM;

	PreviewClothComp = NewObject<UIsrionClothComponent>(GetTransientPackage(), NAME_None, RF_Transient);
	PreviewClothComp->SetMobility(EComponentMobility::Movable);
	PreviewClothComp->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	PreviewClothComp->bManualPreviewStepping = true;
	PreviewClothComp->bInteractWithCharacters = false;
	PreviewClothComp->SetSkeletalMesh(PreviewSkeletalMesh);
	PreviewClothComp->SetForcedLOD(1);
	PreviewClothComp->bAllowClothActors = true;
	PreviewClothComp->bDisableClothSimulation = false;
	PreviewClothComp->bCollideWithEnvironment = Settings.bCollideWithEnvironment;
	PreviewClothComp->bForceCollisionUpdate = true;
	PreviewClothComp->bWaitForParallelClothTask = true;
	PreviewClothComp->SetUpdateClothInEditor(true);

	if (EditorStaticMeshComp.IsValid())
	{
		PreviewClothComp->SetWorldTransform(EditorStaticMeshComp->GetComponentTransform());
	}

	PreviewClothComp->RegisterComponentWithWorld(PreviewWorld);
	PreviewClothComp->RefreshBoneTransforms();
	PreviewClothComp->RecreateClothingActors();
	PreviewClothComp->UpdateClothTransform(ETeleportType::TeleportPhysics);

	bLivePreviewActive = true;
	PreviewTimeAccum = 0.0f;
	PushLivePreviewPhysicsParams();

	// Ensure Static Mesh Editor viewport is in Realtime mode so ModeTick drives live cloth frames
	if (FEditorViewportClient* VC = FindModeViewportClient())
	{
		if (!VC->IsRealtime())
		{
			VC->SetRealtime(true);
		}
	}

	SyncSourceMeshVisibility();
	InvalidateAssociatedViewports();
}

void UIsrionClothEditorMode::ResetLivePreviewSimulation()
{
	if (!bLivePreviewActive || !PreviewClothComp)
	{
		return;
	}

	PreviewClothComp->ForceClothNextUpdateTeleportAndReset();
	if (UClothingSimulationInteractor* SimInteractor = PreviewClothComp->GetClothingSimulationInteractor())
	{
		if (PreviewSkeletalMesh)
		{
			for (const TObjectPtr<UClothingAssetBase>& AssetPtr : PreviewSkeletalMesh->GetMeshClothingAssets())
			{
				if (AssetPtr)
				{
					if (UChaosClothingInteractor* ClothInteractor = Cast<UChaosClothingInteractor>(SimInteractor->GetClothingInteractor(AssetPtr->GetFName())))
					{
						ClothInteractor->ResetAndTeleport(true, true);
					}
				}
			}
		}
	}
	InvalidateAssociatedViewports();
}

void UIsrionClothEditorMode::PushLivePreviewPhysicsParams()
{
	if (!bLivePreviewActive || !PreviewClothComp || !PreviewSkeletalMesh)
	{
		return;
	}

	const FIsrionClothPhysicsParams Params = UIsrionClothPresetLibrary::ComputeEffectiveParams(
		Settings.FabricPreset,
		Settings.FabricWeight,
		Settings.SimulationStrength,
		Settings.MaxDistanceCm,
		Settings.bEnableSelfCollisions);

	PreviewClothComp->bCollideWithEnvironment = Settings.bCollideWithEnvironment;
	PreviewClothComp->ClothBlendWeight = Params.ClothBlendWeight;
	PreviewClothComp->ClothMaxDistanceScale = Params.MaxDistanceScale;

	if (UChaosClothingSimulationInteractor* SimInteractor = Cast<UChaosClothingSimulationInteractor>(PreviewClothComp->GetClothingSimulationInteractor()))
	{
		SimInteractor->SetNumIterations(Params.IterationCount);
		SimInteractor->SetMaxNumIterations(Params.MaxIterationCount);
		SimInteractor->SetNumSubsteps(Params.SubdivisionCount);

		const float YawRad = FMath::DegreesToRadians(PreviewWindYawDeg);
		const FVector WindVel(FMath::Cos(YawRad) * PreviewWindSpeed, FMath::Sin(YawRad) * PreviewWindSpeed, 0.0f);

		for (const TObjectPtr<UClothingAssetBase>& AssetPtr : PreviewSkeletalMesh->GetMeshClothingAssets())
		{
			if (!AssetPtr) { continue; }
			if (UChaosClothingInteractor* ClothInteractor = Cast<UChaosClothingInteractor>(SimInteractor->GetClothingInteractor(AssetPtr->GetFName())))
			{
				ClothInteractor->SetMaterial(
					FVector2D(Params.EdgeStiffness, Params.EdgeStiffness),
					FVector2D(Params.BendingStiffness, Params.BendingStiffness),
					FVector2D(Params.AreaStiffness, Params.AreaStiffness));
				ClothInteractor->SetMaterialBuckling(
					FVector2D(Params.BucklingRatio, Params.BucklingRatio),
					FVector2D(Params.BucklingStiffness, Params.BucklingStiffness));
				ClothInteractor->SetLongRangeAttachment(
					FVector2D(Params.TetherStiffness, Params.TetherStiffness),
					FVector2D(Params.TetherScale, Params.TetherScale));
				ClothInteractor->SetCollision(
					Params.CollisionThickness,
					Params.FrictionCoefficient,
					false,
					FMath::Clamp(Params.SelfCollisionThickness, 0.15f, 0.60f));
				ClothInteractor->SetDamping(Params.DampingCoefficient, Params.LocalDampingCoefficient);
				ClothInteractor->SetGravity(Params.GravityScale, false, FVector(0.0, 0.0, -980.665));
				ClothInteractor->SetAnimDrive(
					FVector2D(Params.AnimDriveStiffness, Params.AnimDriveStiffness),
					FVector2D(Params.AnimDriveDamping, Params.AnimDriveDamping));
				ClothInteractor->SetWind(
					FVector2D(Params.Drag, Params.Drag),
					FVector2D(Params.Lift, Params.Lift),
					1.225e-6f,
					WindVel,
					FVector2D(Params.Drag, Params.Drag),
					FVector2D(Params.Lift, Params.Lift));
			}
		}
	}
}

bool UIsrionClothEditorMode::GenerateClothAssets(FString& OutMessage)
{
	if (!TargetStaticMesh.IsValid())
	{
		OutMessage = TEXT("Не выбран исходный StaticMesh.");
		return false;
	}

	USkeletalMesh* CreatedSKM = nullptr;
	UIsrionClothProfileAsset* CreatedProfile = nullptr;

	const bool bOk = UIsrionClothAssetFactory::ExecuteClothGenerationPipeline(
		TargetStaticMesh.Get(),
		Settings,
		&VertexWeights,
		OutMessage,
		&CreatedSKM,
		&CreatedProfile,
		&CachedVertPositions);

	if (bOk)
	{
		LastGeneratedSKM = CreatedSKM;
		LastGeneratedProfile = CreatedProfile;

		if (CreatedSKM && GEditor)
		{
			TArray<UObject*> SyncObjs;
			SyncObjs.Add(CreatedSKM);
			GEditor->SyncBrowserToObjects(SyncObjs);
		}
	}

	return bOk;
}

bool UIsrionClothEditorMode::PlaceGeneratedClothInActiveLevel(FString& OutMessage)
{
	if (!LastGeneratedSKM.IsValid())
	{
		if (!GenerateClothAssets(OutMessage))
		{
			return false;
		}
	}

	if (!GEditor || !LastGeneratedSKM.IsValid())
	{
		OutMessage = TEXT("Не удалось получить сгенерированный SkeletalMesh.");
		return false;
	}

	UWorld* LevelWorld = GEditor->GetEditorWorldContext().World();
	if (!LevelWorld)
	{
		OutMessage = TEXT("Не найден активный мир редактора уровня.");
		return false;
	}

	FVector SpawnLoc = FVector::ZeroVector;
	if (GCurrentLevelEditingViewportClient)
	{
		SpawnLoc = GCurrentLevelEditingViewportClient->GetViewLocation()
			+ GCurrentLevelEditingViewportClient->GetViewRotation().Vector() * 250.0f;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AIsrionClothActor* Actor = LevelWorld->SpawnActor<AIsrionClothActor>(AIsrionClothActor::StaticClass(), SpawnLoc, FRotator::ZeroRotator, SpawnParams);
	if (!Actor || !Actor->ClothComponent)
	{
		OutMessage = TEXT("Не удалось заспавнить AIsrionClothActor на сцене.");
		return false;
	}

	Actor->SetActorLabel(FString::Printf(TEXT("%s_ClothActor"), *TargetStaticMesh->GetName()));
	Actor->ClothComponent->SetSkeletalMesh(LastGeneratedSKM.Get());
	Actor->ClothComponent->ClothProfile = LastGeneratedProfile.Get();
	Actor->ClothComponent->FabricPreset = Settings.FabricPreset;
	Actor->ClothComponent->FabricWeight = Settings.FabricWeight;
	Actor->ClothComponent->SimulationStrength = Settings.SimulationStrength;
	Actor->ClothComponent->bCollideWithWorld = Settings.bCollideWithEnvironment;
	Actor->ClothComponent->bEnableSelfCollisions = Settings.bEnableSelfCollisions;
	Actor->ClothComponent->ClothCollisionObjectType = Settings.ClothCollisionObjectType;
	if (Settings.InteractionCollisionChannels.Num() > 0)
	{
		Actor->ClothComponent->InteractionCollisionChannels = Settings.InteractionCollisionChannels;
	}
	Actor->ClothComponent->bDrapeOverCharacters = Settings.bDrapeOverCharacters;
	Actor->ClothComponent->DrapeClearanceCm = Settings.DrapeClearanceCm;
	Actor->ClothComponent->DrapeMaxDistanceBoost = Settings.DrapeMaxDistanceBoost;
	Actor->ClothComponent->ApplyClothParameters();

	GEditor->SelectNone(false, true);
	GEditor->SelectActor(Actor, true, true);

	OutMessage = FString::Printf(TEXT("Актор '%s' размещён на сцене."), *Actor->GetActorLabel());
	return true;
}

FString UIsrionClothEditorMode::GetDefaultMarkupFilePath() const
{
	const FString MeshName = TargetStaticMesh.IsValid() ? TargetStaticMesh->GetName() : TEXT("UnknownMesh");
	return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("IsrionClothMarkup"), MeshName + TEXT(".json"));
}

bool UIsrionClothEditorMode::HasSavedMarkup() const
{
	return TargetStaticMesh.IsValid() && IFileManager::Get().FileExists(*GetDefaultMarkupFilePath());
}

bool UIsrionClothEditorMode::SaveMarkupToFile(FString& OutMessage) const
{
	if (!TargetStaticMesh.IsValid())
	{
		OutMessage = TEXT("Нет активного меша.");
		return false;
	}

	TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetNumberField(TEXT("FabricPreset"), int32(Settings.FabricPreset));
	Root->SetNumberField(TEXT("FabricWeight"), Settings.FabricWeight);
	Root->SetNumberField(TEXT("SimulationStrength"), Settings.SimulationStrength);
	Root->SetNumberField(TEXT("MaxDistanceCm"), Settings.MaxDistanceCm);
	Root->SetNumberField(TEXT("PinMode"), int32(Settings.PinMode));
	Root->SetNumberField(TEXT("PinBandPercent"), Settings.PinBandPercent);
	Root->SetNumberField(TEXT("TransitionBandPercent"), Settings.TransitionBandPercent);
	Root->SetBoolField(TEXT("CollideWithEnvironment"), Settings.bCollideWithEnvironment);
	Root->SetBoolField(TEXT("EnableSelfCollisions"), Settings.bEnableSelfCollisions);

	TArray<TSharedPtr<FJsonValue>> WeightsArr;
	WeightsArr.Reserve(VertexWeights.Num());
	for (float W : VertexWeights)
	{
		WeightsArr.Add(MakeShared<FJsonValueNumber>(W));
	}
	Root->SetArrayField(TEXT("VertexWeights"), WeightsArr);

	FString OutJson;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutJson);
	if (!FJsonSerializer::Serialize(Root, Writer))
	{
		OutMessage = TEXT("Ошибка сериализации JSON.");
		return false;
	}

	const FString FilePath = GetDefaultMarkupFilePath();
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(FilePath), true);
	if (!FFileHelper::SaveStringToFile(OutJson, *FilePath))
	{
		OutMessage = FString::Printf(TEXT("Не удалось записать файл '%s'."), *FilePath);
		return false;
	}

	OutMessage = FString::Printf(TEXT("Разметка сохранена: %s"), *FPaths::GetCleanFilename(FilePath));
	return true;
}

bool UIsrionClothEditorMode::LoadMarkupFromFile(FString& OutMessage)
{
	const FString FilePath = GetDefaultMarkupFilePath();
	FString JsonStr;
	if (!FFileHelper::LoadFileToString(JsonStr, *FilePath))
	{
		OutMessage = TEXT("Сохранённая разметка не найдена.");
		return false;
	}

	TSharedPtr<FJsonObject> Root;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonStr);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		OutMessage = TEXT("Ошибка чтения JSON разметки.");
		return false;
	}

	int32 PresetInt = 0;
	if (Root->TryGetNumberField(TEXT("FabricPreset"), PresetInt))
	{
		Settings.FabricPreset = static_cast<EIsrionClothFabricPreset>(FMath::Clamp(PresetInt, 0, int32(EIsrionClothFabricPreset::BannerFlag)));
	}
	double Val = 0.0;
	if (Root->TryGetNumberField(TEXT("FabricWeight"), Val)) { Settings.FabricWeight = FMath::Clamp(float(Val), 0.0f, 1.0f); }
	if (Root->TryGetNumberField(TEXT("SimulationStrength"), Val)) { Settings.SimulationStrength = FMath::Clamp(float(Val), 0.0f, 1.0f); }
	if (Root->TryGetNumberField(TEXT("MaxDistanceCm"), Val)) { Settings.MaxDistanceCm = FMath::Clamp(float(Val), 1.0f, 500.0f); }
	int32 PinInt = 0;
	if (Root->TryGetNumberField(TEXT("PinMode"), PinInt))
	{
		Settings.PinMode = static_cast<EIsrionClothPinMode>(FMath::Clamp(PinInt, 0, int32(EIsrionClothPinMode::AllPinned)));
	}
	if (Root->TryGetNumberField(TEXT("PinBandPercent"), Val)) { Settings.PinBandPercent = FMath::Clamp(float(Val), 0.01f, 0.70f); }
	if (Root->TryGetNumberField(TEXT("TransitionBandPercent"), Val)) { Settings.TransitionBandPercent = FMath::Clamp(float(Val), 0.0f, 0.60f); }
	Root->TryGetBoolField(TEXT("CollideWithEnvironment"), Settings.bCollideWithEnvironment);
	Root->TryGetBoolField(TEXT("EnableSelfCollisions"), Settings.bEnableSelfCollisions);

	const TArray<TSharedPtr<FJsonValue>>* WeightsArr = nullptr;
	if (Root->TryGetArrayField(TEXT("VertexWeights"), WeightsArr) && WeightsArr && WeightsArr->Num() == CachedVertPositions.Num())
	{
		PushUndoSnapshot();
		VertexWeights.SetNum(WeightsArr->Num());
		for (int32 i = 0; i < WeightsArr->Num(); ++i)
		{
			VertexWeights[i] = FMath::Clamp(float((*WeightsArr)[i]->AsNumber()), 0.0f, 1.0f);
		}
		RefreshHeatmapColors();
		OutMessage = TEXT("Разметка весов загружена из JSON.");
		return true;
	}

	OutMessage = TEXT("Количество вершин в JSON не совпадает с мешем — применены только параметры пресета.");
	return false;
}

void UIsrionClothEditorMode::GetWeightStats(int32& OutPinnedCount, int32& OutDynamicCount, float& OutAvgWeight) const
{
	OutPinnedCount = 0;
	OutDynamicCount = 0;
	double Sum = 0.0;
	for (float W : VertexWeights)
	{
		if (W <= 0.002f)
		{
			++OutPinnedCount;
		}
		else
		{
			++OutDynamicCount;
			Sum += W;
		}
	}
	OutAvgWeight = (OutDynamicCount > 0) ? float(Sum / double(OutDynamicCount)) : 0.0f;
}
