// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#include "IsrionClothInspectCommandlet.h"
#include "IsrionClothEditorModule.h"
#include "IsrionClothDataTypes.h"
#include "IsrionClothPresetLibrary.h"
#include "IsrionClothAnalyzer.h"
#include "IsrionClothAssetFactory.h"
#include "IsrionClothComponent.h"
#include "IsrionClothActor.h"

#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Rendering/SkeletalMeshModel.h"
#include "Rendering/SkeletalMeshLODModel.h"
#include "Animation/Skeleton.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Components/CapsuleComponent.h"
#include "UDynamicMesh.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "DynamicMesh/DynamicMeshAttributeSet.h"
#include "GeometryScript/MeshAssetFunctions.h"
#include "GeometryScript/CreateNewAssetUtilityFunctions.h"
#include "ClothingAsset.h"
#include "ClothCollisionData.h"
#include "ClothCollisionSource.h"
#include "ClothingSimulationInstance.h"
#include "ChaosCloth/ChaosClothConfig.h"
#include "ChaosCloth/ChaosClothingSimulationInteractor.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformTime.h"

using namespace UE::Geometry;

UIsrionClothInspectCommandlet::UIsrionClothInspectCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
}

namespace
{
	void BuildProceduralCurtainMesh(FDynamicMesh3& OutMesh, int32 GridX, int32 GridZ, float WidthCm, float HeightCm)
	{
		OutMesh.Clear();
		OutMesh.EnableAttributes();
		OutMesh.Attributes()->EnablePrimaryColors();

		TArray<int32> GridVerts;
		GridVerts.SetNum(GridX * GridZ);

		for (int32 iz = 0; iz < GridZ; ++iz)
		{
			const float TZ = float(iz) / float(GridZ - 1);
			for (int32 ix = 0; ix < GridX; ++ix)
			{
				const float TX = float(ix) / float(GridX - 1);
				const double X = (TX - 0.5) * WidthCm;
				const double Y = FMath::Sin(TX * PI * 4.0) * 1.5; // slight curtain pleats
				const double Z = TZ * HeightCm;
				GridVerts[iz * GridX + ix] = OutMesh.AppendVertex(FVector3d(X, Y, Z));
			}
		}

		for (int32 iz = 0; iz < GridZ - 1; ++iz)
		{
			for (int32 ix = 0; ix < GridX - 1; ++ix)
			{
				const int32 V00 = GridVerts[iz * GridX + ix];
				const int32 V10 = GridVerts[iz * GridX + (ix + 1)];
				const int32 V01 = GridVerts[(iz + 1) * GridX + ix];
				const int32 V11 = GridVerts[(iz + 1) * GridX + (ix + 1)];
				OutMesh.AppendTriangle(V00, V10, V11);
				OutMesh.AppendTriangle(V00, V11, V01);
			}
		}
	}

	void BuildProceduralBlanketMesh(FDynamicMesh3& OutMesh, int32 GridX, int32 GridY, float WidthCm, float DepthCm)
	{
		OutMesh.Clear();
		TArray<int32> GridVerts;
		GridVerts.SetNum(GridX * GridY);

		for (int32 iy = 0; iy < GridY; ++iy)
		{
			const float TY = float(iy) / float(GridY - 1);
			for (int32 ix = 0; ix < GridX; ++ix)
			{
				const float TX = float(ix) / float(GridX - 1);
				const double X = (TX - 0.5) * WidthCm;
				const double Y = (TY - 0.5) * DepthCm;
				const double EdgeDrop = (FMath::Abs(TX - 0.5) > 0.35 || FMath::Abs(TY - 0.5) > 0.35) ? -12.0 : 0.0;
				GridVerts[iy * GridX + ix] = OutMesh.AppendVertex(FVector3d(X, Y, 80.0 + EdgeDrop));
			}
		}

		for (int32 iy = 0; iy < GridY - 1; ++iy)
		{
			for (int32 ix = 0; ix < GridX - 1; ++ix)
			{
				const int32 V00 = GridVerts[iy * GridX + ix];
				const int32 V10 = GridVerts[iy * GridX + (ix + 1)];
				const int32 V01 = GridVerts[(iy + 1) * GridX + ix];
				const int32 V11 = GridVerts[(iy + 1) * GridX + (ix + 1)];
				OutMesh.AppendTriangle(V00, V10, V11);
				OutMesh.AppendTriangle(V00, V11, V01);
			}
		}
	}
}

int32 UIsrionClothInspectCommandlet::Main(const FString& Params)
{
	const double StartSec = FPlatformTime::Seconds();
	UE_LOG(LogIsrionClothEditor, Display, TEXT("=== ISRION CLOTH INSPECT START ==="));
	int32 FailedChecks = 0;

	auto Check = [&](bool bCond, const TCHAR* Name, const FString& Detail = TEXT(""))
	{
		if (bCond)
		{
			UE_LOG(LogIsrionClothEditor, Display, TEXT("[PASS] %s %s"), Name, *Detail);
		}
		else
		{
			UE_LOG(LogIsrionClothEditor, Error, TEXT("[FAIL] %s %s"), Name, *Detail);
			++FailedChecks;
		}
	};

	// 1. Verify all 8 presets and Weight/SimulationStrength scaling
	for (int32 i = 0; i <= int32(EIsrionClothFabricPreset::BannerFlag); ++i)
	{
		const EIsrionClothFabricPreset Preset = static_cast<EIsrionClothFabricPreset>(i);
		const FIsrionClothPhysicsParams Light = UIsrionClothPresetLibrary::ComputeEffectiveParams(Preset, 0.0f, 1.0f);
		const FIsrionClothPhysicsParams Mid = UIsrionClothPresetLibrary::ComputeEffectiveParams(Preset, 0.5f, 1.0f);
		const FIsrionClothPhysicsParams Heavy = UIsrionClothPresetLibrary::ComputeEffectiveParams(Preset, 1.0f, 1.0f);
		const FIsrionClothPhysicsParams HalfSim = UIsrionClothPresetLibrary::ComputeEffectiveParams(Preset, 0.5f, 0.4f);

		const bool bMonotonic = (Light.Density < Mid.Density) && (Mid.Density < Heavy.Density)
			&& (Light.Drag > Heavy.Drag) && (Light.BendingStiffness <= Heavy.BendingStiffness)
			&& (HalfSim.ClothBlendWeight < Mid.ClothBlendWeight) && (HalfSim.MaxDistanceScale < Mid.MaxDistanceScale);

		Check(bMonotonic, TEXT("PresetScaling"),
			FString::Printf(TEXT("Preset=%s Dens=[%.3f, %.3f, %.3f]"),
				*UIsrionClothPresetLibrary::GetPresetDisplayName(Preset).ToString(),
				Light.Density, Mid.Density, Heavy.Density));
	}

	// 2. Verify Mesh Analyzer + Auto-Weighting on Curtain & Blanket
	UDynamicMesh* CurtainDyn = NewObject<UDynamicMesh>(GetTransientPackage(), NAME_None, RF_Transient);
	CurtainDyn->EditMesh([](FDynamicMesh3& Mesh)
	{
		BuildProceduralCurtainMesh(Mesh, 16, 20, 140.0f, 220.0f);
	});

	TArray<FVector> CurtainVerts;
	TArray<float> CurtainWeights;
	CurtainDyn->ProcessMesh([&](const FDynamicMesh3& Mesh)
	{
		TArray<TArray<int32>> SeamGroups;
		TArray<int32> VertToGroup;
		UIsrionClothAnalyzer::BuildSpatialSeamGroups(Mesh, SeamGroups, VertToGroup);
		const FIsrionClothMeshAnalysis Analysis = UIsrionClothAnalyzer::AnalyzeMesh(Mesh, EIsrionClothFabricPreset::Tulle);

		FIsrionClothSettings CurtainSettings;
		CurtainSettings.FabricPreset = EIsrionClothFabricPreset::Tulle;
		UIsrionClothAnalyzer::ComputeAutoWeights(Mesh, CurtainSettings, Analysis, SeamGroups, CurtainWeights);

		CurtainVerts.SetNum(Mesh.MaxVertexID());
		for (int32 VID : Mesh.VertexIndicesItr())
		{
			CurtainVerts[VID] = FVector(Mesh.GetVertex(VID));
		}

		int32 Pinned = 0, Free = 0;
		for (float W : CurtainWeights)
		{
			if (W <= 0.002f) { ++Pinned; }
			else if (W >= 0.5f) { ++Free; }
		}

		Check(!Analysis.bIsMostlyHorizontal && Analysis.RecommendedPinMode == EIsrionClothPinMode::TopEdge,
			TEXT("CurtainAnalysis"), FString::Printf(TEXT("Verts=%d Tris=%d"), Analysis.VertexCount, Analysis.TriangleCount));
		Check(Pinned > 0 && Free > 0, TEXT("CurtainAutoWeights"),
			FString::Printf(TEXT("Pinned=%d Free=%d"), Pinned, Free));
	});

	{
		UDynamicMesh* BlanketDyn = NewObject<UDynamicMesh>(GetTransientPackage(), NAME_None, RF_Transient);
		BlanketDyn->EditMesh([](FDynamicMesh3& Mesh)
		{
			BuildProceduralBlanketMesh(Mesh, 16, 16, 200.0f, 220.0f);
		});
		BlanketDyn->ProcessMesh([&](const FDynamicMesh3& Mesh)
		{
			TArray<TArray<int32>> SeamGroups;
			TArray<int32> VertToGroup;
			UIsrionClothAnalyzer::BuildSpatialSeamGroups(Mesh, SeamGroups, VertToGroup);
			const FIsrionClothMeshAnalysis Analysis = UIsrionClothAnalyzer::AnalyzeMesh(Mesh, EIsrionClothFabricPreset::HeavyBlanket);

			FIsrionClothSettings BlanketSettings;
			BlanketSettings.FabricPreset = EIsrionClothFabricPreset::HeavyBlanket;
			TArray<float> BlanketWeights;
			UIsrionClothAnalyzer::ComputeAutoWeights(Mesh, BlanketSettings, Analysis, SeamGroups, BlanketWeights);

			int32 Pinned = 0, Dynamic = 0;
			for (float W : BlanketWeights)
			{
				if (W <= 0.002f) { ++Pinned; }
				else { ++Dynamic; }
			}
			Check(Analysis.bIsMostlyHorizontal && Analysis.RecommendedPinMode == EIsrionClothPinMode::SurfaceCenter,
				TEXT("BlanketAnalysis"), TEXT("SurfaceCenter selected"));
			Check(Pinned > 0 && Dynamic > 0, TEXT("BlanketAutoWeights"),
				FString::Printf(TEXT("Pinned=%d Dynamic=%d"), Pinned, Dynamic));
		});
	}

	// 3. Build transient StaticMesh -> Transient Cloth SkeletalMesh & verify Chaos Cloth Asset
	UStaticMesh* TempSM = NewObject<UStaticMesh>(GetTransientPackage(), TEXT("SM_IsrionClothInspect"), RF_Transient);
	{
		FGeometryScriptCopyMeshToAssetOptions CopyToSM;
		CopyToSM.bEnableRecomputeNormals = true;
		CopyToSM.bEnableRecomputeTangents = true;
		FGeometryScriptMeshWriteLOD WriteLOD;
		WriteLOD.LODIndex = 0;
		EGeometryScriptOutcomePins OutPin = EGeometryScriptOutcomePins::Failure;
		UGeometryScriptLibrary_StaticMeshFunctions::CopyMeshToStaticMesh(CurtainDyn, TempSM, CopyToSM, WriteLOD, OutPin, true);
		Check(OutPin == EGeometryScriptOutcomePins::Success, TEXT("TempStaticMeshBuild"));
	}

	// Optional real project mesh test if -Mesh=... was provided
	FString CustomMeshPath;
	if (FParse::Value(*Params, TEXT("Mesh="), CustomMeshPath) && !CustomMeshPath.IsEmpty())
	{
		if (UStaticMesh* LoadedSM = LoadObject<UStaticMesh>(nullptr, *CustomMeshPath))
		{
			TempSM = LoadedSM;
			UDynamicMesh* LoadedDyn = NewObject<UDynamicMesh>(GetTransientPackage(), NAME_None, RF_Transient);
			FString CopyErr;
			if (UIsrionClothAssetFactory::CopyStaticMeshLOD0(TempSM, LoadedDyn, 35000, CopyErr))
			{
				LoadedDyn->ProcessMesh([&](const FDynamicMesh3& Mesh)
				{
					TArray<TArray<int32>> SeamGroups;
					TArray<int32> VertToGroup;
					UIsrionClothAnalyzer::BuildSpatialSeamGroups(Mesh, SeamGroups, VertToGroup);
					const FIsrionClothMeshAnalysis Analysis = UIsrionClothAnalyzer::AnalyzeMesh(Mesh, EIsrionClothFabricPreset::LightCurtain);
					FIsrionClothSettings S;
					UIsrionClothAnalyzer::ComputeAutoWeights(Mesh, S, Analysis, SeamGroups, CurtainWeights);
					CurtainVerts.SetNum(Mesh.MaxVertexID());
					for (int32 VID : Mesh.VertexIndicesItr())
					{
						CurtainVerts[VID] = FVector(Mesh.GetVertex(VID));
					}
				});
			}
		}
	}

	FIsrionClothSettings BuildSettings;
	BuildSettings.FabricPreset = EIsrionClothFabricPreset::Tulle;
	BuildSettings.FabricWeight = 0.25f;
	BuildSettings.SimulationStrength = 0.90f;
	BuildSettings.MaxDistanceCm = 75.0f;

	USkeleton* TransientSkel = nullptr;
	FString BuildMsg;
	USkeletalMesh* ClothSKM = UIsrionClothAssetFactory::BuildTransientPreviewSkeletalMesh(
		TempSM, CurtainVerts, CurtainWeights, BuildSettings, TransientSkel, BuildMsg);

	Check(ClothSKM != nullptr, TEXT("BuildTransientPreviewSKM"), BuildMsg);
	if (ClothSKM)
	{
		Check(ClothSKM->GetRefSkeleton().GetNum() == 1, TEXT("SingleBoneSkeleton"),
			FString::Printf(TEXT("Bones=%d"), ClothSKM->GetRefSkeleton().GetNum()));
		Check(ClothSKM->HasActiveClothingAssets() && ClothSKM->GetMeshClothingAssets().Num() > 0,
			TEXT("ChaosClothBound"), FString::Printf(TEXT("ClothAssets=%d"), ClothSKM->GetMeshClothingAssets().Num()));

		// Direct verification of Bug 2: PrepareClothDynamicMesh creates skin weights attribute & CreateNewSkeletalMeshAssetFromMesh succeeds
		if (TransientSkel)
		{
			UDynamicMesh* PrepDyn = NewObject<UDynamicMesh>(GetTransientPackage(), NAME_None, RF_Transient);
			FString PrepErr;
			const bool bPrepOk = UIsrionClothAssetFactory::PrepareClothDynamicMesh(TempSM, TransientSkel, PrepDyn, PrepErr, 15000);
			bool bHasSkinAttr = false;
			int32 PrepTris = 0;
			PrepDyn->ProcessMesh([&](const FDynamicMesh3& Mesh)
			{
				PrepTris = Mesh.TriangleCount();
				bHasSkinAttr = Mesh.HasAttributes() && Mesh.Attributes()->HasSkinWeightsAttribute(NAME_None);
			});
			Check(bPrepOk && bHasSkinAttr, TEXT("PrepareClothSkinWeights"),
				FString::Printf(TEXT("Ok=%d HasAttr=%d Tris=%d Err=%s"), bPrepOk ? 1 : 0, bHasSkinAttr ? 1 : 0, PrepTris, *PrepErr));

			FGeometryScriptCreateNewSkeletalMeshAssetOptions CreateSKMOpts;
			CreateSKMOpts.bEnableRecomputeNormals = false;
			CreateSKMOpts.bEnableRecomputeTangents = false;
			EGeometryScriptOutcomePins CreateOutcome = EGeometryScriptOutcomePins::Failure;
			const FString TestAssetPath = FString::Printf(TEXT("/Game/_IsrionClothInspectTmp/SKM_Test_%s"), *FGuid::NewGuid().ToString(EGuidFormats::Digits));
			USkeletalMesh* CreatedAssetSKM = UGeometryScriptLibrary_CreateNewAssetFunctions::CreateNewSkeletalMeshAssetFromMesh(
				PrepDyn, TransientSkel, TestAssetPath, CreateSKMOpts, CreateOutcome);
			Check(CreateOutcome == EGeometryScriptOutcomePins::Success && CreatedAssetSKM != nullptr,
				TEXT("CreateNewSkeletalMeshAssetFromMesh"), TestAssetPath);
			if (CreatedAssetSKM)
			{
				if (UPackage* Pkg = CreatedAssetSKM->GetOutermost())
				{
					Pkg->SetDirtyFlag(false);
				}
				CreatedAssetSKM->ReleaseResources();
				CreatedAssetSKM->MarkAsGarbage();
			}
		}

		UClothingAssetCommon* CommonAsset = Cast<UClothingAssetCommon>(ClothSKM->GetMeshClothingAssets()[0]);
		Check(CommonAsset != nullptr && CommonAsset->LodData.Num() > 0, TEXT("ClothingAssetCommonValid"));
		if (CommonAsset && CommonAsset->LodData.Num() > 0)
		{
			const UChaosClothConfig* Cfg = CommonAsset->GetClothConfig<UChaosClothConfig>();
			const FPointWeightMap* MaxDistMap = CommonAsset->LodData[0].PhysicalMeshData.FindWeightMap(EWeightMapTargetCommon::MaxDistance);
			int32 PhysPinned = 0, PhysDynamic = 0;
			if (MaxDistMap)
			{
				for (float V : MaxDistMap->Values)
				{
					if (V <= 0.01f) { ++PhysPinned; }
					else { ++PhysDynamic; }
				}
			}
			Check(Cfg != nullptr && Cfg->MassMode == EClothMassMode::Density && Cfg->Density < 0.06f,
				TEXT("ChaosClothConfigParams"), Cfg ? FString::Printf(TEXT("Density=%.4f"), Cfg->Density) : TEXT("null"));
			Check(MaxDistMap != nullptr && PhysPinned > 0 && PhysDynamic > 0,
				TEXT("MaxDistanceWeightMap"), FString::Printf(TEXT("Pinned=%d Dynamic=%d"), PhysPinned, PhysDynamic));

			const int32 PhysTris = CommonAsset->LodData[0].PhysicalMeshData.Indices.Num() / 3;
			const int32 PhysVerts = CommonAsset->LodData[0].PhysicalMeshData.Vertices.Num();
			Check(PhysTris > 0 && PhysTris <= BuildSettings.MaxSimTriangles,
				TEXT("SimMeshDecimated"), FString::Printf(TEXT("PhysTris=%d MaxSim=%d"), PhysTris, BuildSettings.MaxSimTriangles));
			Check(PhysVerts > 0 && PhysVerts < PhysTris,
				TEXT("SimMeshWeldedNoTears"), FString::Printf(TEXT("PhysVerts=%d PhysTris=%d"), PhysVerts, PhysTris));

			// Verify tangent barycentrics are populated on ClothMappingDataLODs (prevents normal-mapped shading artifacts)
			int32 ValidTangentMappings = 0;
			int32 TotalMappings = 0;
			if (FSkeletalMeshModel* Model = ClothSKM->GetImportedModel())
			{
				if (Model->LODModels.Num() > 0 && Model->LODModels[0].Sections.Num() > 0 && Model->LODModels[0].Sections[0].ClothMappingDataLODs.Num() > 0)
				{
					const TArray<FMeshToMeshVertData>& MapData = Model->LODModels[0].Sections[0].ClothMappingDataLODs[0];
					TotalMappings = MapData.Num();
					for (const FMeshToMeshVertData& D : MapData)
					{
						if (FVector3f(D.TangentBaryCoordsAndDist.X, D.TangentBaryCoordsAndDist.Y, D.TangentBaryCoordsAndDist.Z).SizeSquared() > 1e-4f)
						{
							++ValidTangentMappings;
						}
					}
				}
			}
			Check(TotalMappings > 0 && ValidTangentMappings > TotalMappings / 2,
				TEXT("ClothMappingTangentsValid"), FString::Printf(TEXT("Valid=%d/%d"), ValidTangentMappings, TotalMappings));
		}

		// 4. Test UIsrionClothComponent live simulation in an EditorPreview UWorld (exact StaticMesh Editor Live Preview path)
		UWorld* TestWorld = UWorld::CreateWorld(EWorldType::EditorPreview, false);
		Check(TestWorld != nullptr, TEXT("TempPreviewWorld"));
		if (TestWorld && CommonAsset && CommonAsset->LodData.Num() > 0)
		{
			UIsrionClothComponent* ClothComp = NewObject<UIsrionClothComponent>(GetTransientPackage(), NAME_None, RF_Transient);
			ClothComp->SetSkeletalMesh(ClothSKM);
			ClothComp->SetForcedLOD(1);
			ClothComp->bManualPreviewStepping = true;
			ClothComp->FabricPreset = EIsrionClothFabricPreset::Tulle;
			ClothComp->FabricWeight = 0.25f;
			ClothComp->SimulationStrength = 0.90f;
			ClothComp->bUseLocalWind = true;
			ClothComp->LocalWindVelocity = FVector(450.0, 120.0, 0.0);
			ClothComp->bWaitForParallelClothTask = true;
			ClothComp->SetUpdateClothInEditor(true);
			ClothComp->RegisterComponentWithWorld(TestWorld);
			ClothComp->RefreshBoneTransforms();
			ClothComp->RecreateClothingActors();
			ClothComp->UpdateClothTransform(ETeleportType::TeleportPhysics);
			ClothComp->ApplyClothParameters();

			int32 NumCloths = 0;
			int32 NumDynParticles = 0;
			for (const FClothingSimulationInstance& SimInst : ClothComp->GetClothingSimulationInstances())
			{
				if (const IClothingSimulationInterface* Sim = SimInst.GetClothingSimulation())
				{
					NumCloths += Sim->GetNumCloths();
					NumDynParticles += Sim->GetNumDynamicParticles();
				}
			}

			int32 LastCompSimPos = 0;
			float LastOutBlend = 0.0f;
			auto ReadSimPositionsFromRenderPath = [&](TArray<FVector3f>& OutPositions)
			{
				OutPositions.Reset();
				LastCompSimPos = 0;
				LastOutBlend = 0.0f;
				TMap<int32, FClothSimulData> SimDataMap;
				FMatrix OutL2W = FMatrix::Identity;
				ClothComp->GetUpdateClothSimulationData_AnyThread(SimDataMap, OutL2W, LastOutBlend);
				for (const TPair<int32, FClothSimulData>& Pair : SimDataMap)
				{
					if (Pair.Value.Positions.Num() > 0)
					{
						LastCompSimPos = Pair.Value.Positions.Num();
						OutPositions = Pair.Value.Positions;
						break;
					}
				}
			};

			// Step once to populate initial simulation positions
			ClothComp->StepClothSimulationManual(1.0f / 60.0f);

			TArray<FVector3f> InitialPos;
			ReadSimPositionsFromRenderPath(InitialPos);

			// Step 25 more frames under wind + gravity and verify GPU render path receives live displaced vertices
			for (int32 Frame = 0; Frame < 25; ++Frame)
			{
				ClothComp->StepClothSimulationManual(1.0f / 60.0f);
			}

			TArray<FVector3f> AfterWindPos;
			ReadSimPositionsFromRenderPath(AfterWindPos);

			double MaxDisplacementCm = 0.0;
			const int32 CompareCount = FMath::Min(InitialPos.Num(), AfterWindPos.Num());
			for (int32 i = 0; i < CompareCount; ++i)
			{
				MaxDisplacementCm = FMath::Max(MaxDisplacementCm, double(FVector3f::Dist(InitialPos[i], AfterWindPos[i])));
			}

			Check(ClothComp->GetClothingSimulationInteractor() != nullptr, TEXT("RuntimeInteractorActive"));
			Check(LastCompSimPos > 0 && LastOutBlend > 0.5f && MaxDisplacementCm > 1.0, TEXT("LivePreviewClothMoves"),
				FString::Printf(TEXT("Cloths=%d DynParticles=%d RenderSimPos=%d Blend=%.2f MaxDispCm=%.2f"),
					NumCloths, NumDynParticles, LastCompSimPos, LastOutBlend, MaxDisplacementCm));

			// Verify external character capsule collider pushes cloth without error
			FBox ClothLocalBox(ForceInit);
			for (const FVector3f& V : CommonAsset->LodData[0].PhysicalMeshData.Vertices)
			{
				ClothLocalBox += FVector(V);
			}
			const FVector CenterL = ClothLocalBox.GetCenter();
			FClothCollisionData TestCapsule;
			const int32 S0 = TestCapsule.Spheres.Add(FClothCollisionPrim_Sphere(35.0f, CenterL + FVector(0.0, 0.0, 40.0), INDEX_NONE));
			const int32 S1 = TestCapsule.Spheres.Add(FClothCollisionPrim_Sphere(35.0f, CenterL - FVector(0.0, 0.0, 40.0), INDEX_NONE));
			TestCapsule.SphereConnections.Add(FClothCollisionPrim_SphereConnection(S0, S1));
			for (FClothingSimulationInstance& SimInst : ClothComp->GetClothingSimulationInstances())
			{
				if (SimInst.GetClothingSimulation())
				{
					SimInst.ClearExternalCollisions();
					SimInst.AddExternalCollisions(TestCapsule);
				}
			}
			for (int32 Frame = 0; Frame < 10; ++Frame)
			{
				ClothComp->StepClothSimulationManual(1.0f / 60.0f);
			}
			TArray<FVector3f> PostColliderPos;
			ReadSimPositionsFromRenderPath(PostColliderPos);
			double PostColliderDisp = 0.0;
			const int32 ColCompareCount = FMath::Min(AfterWindPos.Num(), PostColliderPos.Num());
			for (int32 i = 0; i < ColCompareCount; ++i)
			{
				PostColliderDisp = FMath::Max(PostColliderDisp, double(FVector3f::Dist(AfterWindPos[i], PostColliderPos[i])));
			}
			Check(PostColliderDisp > 0.5, TEXT("ExternalCapsuleCollision"),
				FString::Printf(TEXT("PostColliderDeltaCm=%.2f"), PostColliderDisp));

			// Verify Hide & Drape mode + Custom collision channels API
			ClothComp->SetDrapeOverCharacters(true, 4.0f);
			TArray<TEnumAsByte<ECollisionChannel>> CustomChannels = { ECC_GameTraceChannel1, ECC_Pawn };
			ClothComp->SetInteractionCollisionChannels(CustomChannels);
			const bool bDrapeOk = ClothComp->bDrapeOverCharacters
				&& FMath::IsNearlyEqual(ClothComp->DrapeClearanceCm, 4.0f)
				&& ClothComp->ClothMaxDistanceScale > 1.05f
				&& ClothComp->GetCollisionResponseToChannel(ECC_GameTraceChannel1) == ECR_Overlap
				&& ClothComp->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Overlap;
			Check(bDrapeOk, TEXT("DrapeAndCustomChannelAPI"),
				FString::Printf(TEXT("MaxDistScale=%.2f CustomChanResp=%d"),
					ClothComp->ClothMaxDistanceScale, int32(ClothComp->GetCollisionResponseToChannel(ECC_GameTraceChannel1))));

			// Verify Self-Collision with culled spheres does NOT explode on double-sided curtains
			{
				FIsrionClothSettings SelfColSettings = BuildSettings;
				SelfColSettings.FabricPreset = EIsrionClothFabricPreset::HeavyCurtain;
				SelfColSettings.bEnableSelfCollisions = true;
				USkeleton* SelfSkel = nullptr;
				FString SelfMsg;
				USkeletalMesh* SelfSKM = UIsrionClothAssetFactory::BuildTransientPreviewSkeletalMesh(
					TempSM, CurtainVerts, CurtainWeights, SelfColSettings, SelfSkel, SelfMsg);
				bool bSelfConfigSafe = false;
				double SelfMaxDisp = 0.0;
				bool bSelfHasNaN = false;
				if (SelfSKM && SelfSKM->GetMeshClothingAssets().Num() > 0)
				{
					if (UClothingAssetCommon* SelfAsset = Cast<UClothingAssetCommon>(SelfSKM->GetMeshClothingAssets()[0]))
					{
						const UChaosClothConfig* SCfg = SelfAsset->GetClothConfig<UChaosClothConfig>();
						bSelfConfigSafe = SCfg && !SCfg->bUseSelfCollisions && SCfg->bUseSelfCollisionSpheres
							&& SCfg->SelfCollisionSphereRadius > 0.1f && SCfg->SelfCollisionSphereRadius <= 0.65f;
					}

					UIsrionClothComponent* SelfComp = NewObject<UIsrionClothComponent>(GetTransientPackage(), NAME_None, RF_Transient);
					SelfComp->SetSkeletalMesh(SelfSKM);
					SelfComp->SetForcedLOD(1);
					SelfComp->bManualPreviewStepping = true;
					SelfComp->FabricPreset = EIsrionClothFabricPreset::HeavyCurtain;
					SelfComp->bEnableSelfCollisions = true;
					SelfComp->bUseLocalWind = true;
					SelfComp->LocalWindVelocity = FVector(240.0, 0.0, 0.0);
					SelfComp->RegisterComponentWithWorld(TestWorld);
					SelfComp->RefreshBoneTransforms();
					SelfComp->RecreateClothingActors();
					SelfComp->UpdateClothTransform(ETeleportType::TeleportPhysics);
					SelfComp->ApplyClothParameters();

					SelfComp->StepClothSimulationManual(1.0f / 60.0f);
					TMap<int32, FClothSimulData> Map0;
					FMatrix L2W0 = FMatrix::Identity;
					float Blend0 = 0.0f;
					SelfComp->GetUpdateClothSimulationData_AnyThread(Map0, L2W0, Blend0);
					TArray<FVector3f> P0;
					for (const TPair<int32, FClothSimulData>& Pair : Map0) { if (Pair.Value.Positions.Num() > 0) { P0 = Pair.Value.Positions; break; } }

					for (int32 F = 0; F < 25; ++F)
					{
						SelfComp->StepClothSimulationManual(1.0f / 60.0f);
					}
					TMap<int32, FClothSimulData> Map1;
					FMatrix L2W1 = FMatrix::Identity;
					float Blend1 = 0.0f;
					SelfComp->GetUpdateClothSimulationData_AnyThread(Map1, L2W1, Blend1);
					TArray<FVector3f> P1;
					for (const TPair<int32, FClothSimulData>& Pair : Map1) { if (Pair.Value.Positions.Num() > 0) { P1 = Pair.Value.Positions; break; } }

					const int32 N = FMath::Min(P0.Num(), P1.Num());
					for (int32 i = 0; i < N; ++i)
					{
						if (P1[i].ContainsNaN()) { bSelfHasNaN = true; break; }
						SelfMaxDisp = FMath::Max(SelfMaxDisp, double(FVector3f::Dist(P0[i], P1[i])));
					}

					SelfComp->ReleaseAllClothingResources();
					SelfComp->UnregisterComponent();
					SelfComp->DestroyComponent();
				}
				Check(bSelfConfigSafe && !bSelfHasNaN && SelfMaxDisp < 120.0, TEXT("SelfCollisionStableNoExplosion"),
					FString::Printf(TEXT("SafeCfg=%d NaN=%d MaxDispCm=%.2f"), bSelfConfigSafe ? 1 : 0, bSelfHasNaN ? 1 : 0, SelfMaxDisp));
			}

			ClothComp->ReleaseAllClothingResources();
			ClothComp->UnregisterComponent();
			ClothComp->DestroyComponent();
			TestWorld->DestroyWorld(false);
		}

		// 5. Real PIE / Game World tick test for Hide & Drape collision (verifies ClothCollisionSource survives ClothTickFunction + bCollideWithEnvironment)
		if (CommonAsset && CommonAsset->LodData.Num() > 0)
		{
			UWorld* GameWorld = UWorld::CreateWorld(EWorldType::Game, false);
			if (GameWorld)
			{
				GameWorld->InitializeActorsForPlay(FURL());
				GameWorld->BeginPlay();

				FBox ClothBoxLocal(ForceInit);
				for (const FVector3f& V : CommonAsset->LodData[0].PhysicalMeshData.Vertices)
				{
					ClothBoxLocal += FVector(V);
				}
				const FVector ClothCenter = ClothBoxLocal.GetCenter();

				FActorSpawnParameters SP;
				SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				AIsrionClothActor* ClothActor = GameWorld->SpawnActor<AIsrionClothActor>(AIsrionClothActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SP);
				APawn* TestPawn = GameWorld->SpawnActor<APawn>(APawn::StaticClass(), ClothCenter + FVector(0.0, 90.0, 0.0), FRotator::ZeroRotator, SP);

				int32 SourcesWhenNear = 0;
				int32 SourcesWhenFar = -1;
				double DrapePushCm = 0.0;

				if (ClothActor && ClothActor->ClothComponent && TestPawn)
				{
					GameWorld->bShouldSimulatePhysics = true;

					UIsrionClothComponent* GC = ClothActor->ClothComponent;
					GC->SetSkeletalMesh(ClothSKM);
					GC->SetForcedLOD(1);
					GC->bManualPreviewStepping = true;
					GC->FabricPreset = EIsrionClothFabricPreset::LightCurtain;
					GC->FabricWeight = 0.35f;
					GC->SimulationStrength = 1.0f;
					GC->bCollideWithWorld = true;
					GC->bInteractWithCharacters = true;
					GC->bDrapeOverCharacters = true;
					GC->DrapeClearanceCm = 4.0f;
					GC->bUseLocalWind = false;
					GC->bWaitForParallelClothTask = true;
					GC->RecreateClothingActors();
					GC->ApplyClothParameters();

					// Give TestPawn a standard Character-like UCapsuleComponent + USkeletalMeshComponent
					UCapsuleComponent* PawnCap = NewObject<UCapsuleComponent>(TestPawn, TEXT("TestCapsule"));
					PawnCap->InitCapsuleSize(38.0f, 88.0f);
					PawnCap->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
					PawnCap->SetCollisionObjectType(ECC_Pawn);
					PawnCap->SetCollisionResponseToAllChannels(ECR_Overlap);
					TestPawn->SetRootComponent(PawnCap);
					PawnCap->RegisterComponentWithWorld(GameWorld);
					TestPawn->SetActorLocation(ClothCenter + FVector(0.0, 400.0, 0.0));

					USkeletalMeshComponent* PawnSkel = NewObject<USkeletalMeshComponent>(TestPawn, TEXT("TestPawnMesh"));
					PawnSkel->SetSkeletalMesh(ClothSKM);
					PawnSkel->SetupAttachment(PawnCap);
					PawnSkel->SetRelativeLocation(FVector(0.0, 0.0, -88.0));
					PawnSkel->SetRelativeRotation(FRotator(0.0, -90.0, 0.0));
					PawnSkel->SetCollisionObjectType(ECC_Pawn);
					PawnSkel->RegisterComponentWithWorld(GameWorld);
					PawnSkel->RefreshBoneTransforms();

					// Settle cloth with pawn far away (baseline rest positions under gravity only)
					for (int32 F = 0; F < 10; ++F)
					{
						GC->TickComponent(1.0f / 60.0f, LEVELTICK_All, nullptr);
						GC->StepClothSimulationManual(1.0f / 60.0f);
					}

					TMap<int32, FClothSimulData> BaseMap;
					FMatrix L2WBase = FMatrix::Identity;
					float BlendBase = 0.0f;
					GC->GetUpdateClothSimulationData_AnyThread(BaseMap, L2WBase, BlendBase);
					TArray<FVector3f> BasePos;
					for (const TPair<int32, FClothSimulData>& Pair : BaseMap) { if (Pair.Value.Positions.Num() > 0) { BasePos = Pair.Value.Positions; break; } }

					// Walk character perpendicular to the curtain plane (along X) straight through the left curtain panel (Y = -30)
					const FVector LeftPanelCenter(ClothCenter.X, ClothCenter.Y - 30.0, ClothCenter.Z);

					for (int32 F = 0; F < 25; ++F)
					{
						const float Alpha = float(F) / 24.0f;
						const FVector PawnLoc = FMath::Lerp(LeftPanelCenter + FVector(65.0, 0.0, 0.0), LeftPanelCenter + FVector(-15.0, 0.0, 0.0), Alpha);
						TestPawn->SetActorLocation(PawnLoc);
						PawnSkel->RefreshBoneTransforms();
						GC->TickComponent(1.0f / 60.0f, LEVELTICK_All, nullptr);
						GC->StepClothSimulationManual(1.0f / 60.0f);
					}
					SourcesWhenNear = GC->GetClothCollisionSources().Num();
					int32 CachedSpheres = 0;
					int32 CachedConns = 0;
					for (const FClothCollisionSource& Src : GC->GetClothCollisionSources())
					{
						CachedSpheres += Src.CachedSpheres.Num();
						CachedConns += Src.CachedSphereConnections.Num();
					}

					TMap<int32, FClothSimulData> PushMap;
					FMatrix L2WPush = FMatrix::Identity;
					float BlendPush = 0.0f;
					GC->GetUpdateClothSimulationData_AnyThread(PushMap, L2WPush, BlendPush);
					TArray<FVector3f> PushPos;
					for (const TPair<int32, FClothSimulData>& Pair : PushMap) { if (Pair.Value.Positions.Num() > 0) { PushPos = Pair.Value.Positions; break; } }

					UE_LOG(LogIsrionClothEditor, Display,
						TEXT("[IsrionCloth] GameWorldDiag: SourcesNear=%d CachedSpheres=%d CachedConns=%d BasePos=%d PushPos=%d"),
						SourcesWhenNear, CachedSpheres, CachedConns, BasePos.Num(), PushPos.Num());

					const int32 CmpN = FMath::Min(BasePos.Num(), PushPos.Num());
					for (int32 i = 0; i < CmpN; ++i)
					{
						DrapePushCm = FMath::Max(DrapePushCm, double(FVector3f::Dist(BasePos[i], PushPos[i])));
					}

					// Walk character far away and verify ClothCollisionSource unregisters cleanly
					TestPawn->SetActorLocation(ClothCenter + FVector(600.0, 0.0, 0.0));
					for (int32 F = 0; F < 5; ++F)
					{
						GC->TickComponent(1.0f / 60.0f, LEVELTICK_All, nullptr);
						GC->StepClothSimulationManual(1.0f / 60.0f);
					}
					SourcesWhenFar = GC->GetClothCollisionSources().Num();
					GC->ReleaseAllClothingResources();
				}

				Check(SourcesWhenNear > 0 && SourcesWhenFar == 0 && DrapePushCm > 15.0,
					TEXT("GameWorldDrapeCollision"),
					FString::Printf(TEXT("SourcesNear=%d SourcesFar=%d PushCm=%.2f"), SourcesWhenNear, SourcesWhenFar, DrapePushCm));

				GameWorld->DestroyWorld(false);
			}
		}
	}

	const double ElapsedSec = FPlatformTime::Seconds() - StartSec;
	const FPlatformMemoryStats MemStats = FPlatformMemory::GetStats();
	const double PeakPhysMB = double(MemStats.PeakUsedPhysical) / (1024.0 * 1024.0);
	Check(PeakPhysMB < 6000.0, TEXT("MemoryBudget"),
		FString::Printf(TEXT("PeakPhysMB=%.1f ElapsedSec=%.2f"), PeakPhysMB, ElapsedSec));

	if (FailedChecks == 0)
	{
		UE_LOG(LogIsrionClothEditor, Display, TEXT("=== ISRION CLOTH INSPECT: ALL CHECKS PASS ==="));
		return 0;
	}

	UE_LOG(LogIsrionClothEditor, Error, TEXT("=== ISRION CLOTH INSPECT: %d CHECKS FAILED ==="), FailedChecks);
	return 1;
}
