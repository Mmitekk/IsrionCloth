// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#include "IsrionClothAnalyzer.h"
#include "IsrionClothPresetLibrary.h"
#include "DynamicMesh/DynamicMesh3.h"

using namespace UE::Geometry;

namespace
{
	FIntVector SpatialCellKey(const FVector& Pos, float CellSize)
	{
		return FIntVector(
			FMath::FloorToInt(Pos.X / CellSize),
			FMath::FloorToInt(Pos.Y / CellSize),
			FMath::FloorToInt(Pos.Z / CellSize)
		);
	}

	float ComputeBandWeight(float DistFromPin, float PinBand, float TransitionBand)
	{
		if (DistFromPin <= PinBand)
		{
			return 0.0f;
		}
		if (TransitionBand <= KINDA_SMALL_NUMBER)
		{
			return 1.0f;
		}
		const float T = FMath::Clamp((DistFromPin - PinBand) / TransitionBand, 0.0f, 1.0f);
		return FMath::SmoothStep(0.0f, 1.0f, T);
	}
}

FIsrionClothMeshAnalysis UIsrionClothAnalyzer::AnalyzeMesh(const FDynamicMesh3& Mesh, EIsrionClothFabricPreset Preset)
{
	FIsrionClothMeshAnalysis Analysis;
	Analysis.VertexCount = Mesh.VertexCount();
	Analysis.TriangleCount = Mesh.TriangleCount();

	if (Analysis.VertexCount == 0 || Analysis.TriangleCount == 0)
	{
		return Analysis;
	}

	const FAxisAlignedBox3d DynBounds = Mesh.GetBounds();
	Analysis.Bounds = FBox(FVector(DynBounds.Min), FVector(DynBounds.Max));
	Analysis.Size = Analysis.Bounds.GetSize();

	int32 BoundaryCount = 0;
	for (int32 VID : Mesh.VertexIndicesItr())
	{
		if (Mesh.IsBoundaryVertex(VID))
		{
			++BoundaryCount;
		}
	}
	Analysis.BoundaryVertexCount = BoundaryCount;

	const float MinHoriz = FMath::Max(1.0f, FMath::Min(Analysis.Size.X, Analysis.Size.Y));
	const float MaxHoriz = FMath::Max(1.0f, FMath::Max(Analysis.Size.X, Analysis.Size.Y));
	Analysis.bIsMostlyHorizontal = (Analysis.Size.Z < MaxHoriz * 0.45f) && (MinHoriz > Analysis.Size.Z * 0.65f);
	Analysis.bIsThinSheet = (BoundaryCount > 0) || (FMath::Min3(Analysis.Size.X, Analysis.Size.Y, Analysis.Size.Z) < MaxHoriz * 0.25f);

	if (Analysis.TriangleCount <= 8000)
	{
		Analysis.PerformanceTier = TEXT("Optimal");
	}
	else if (Analysis.TriangleCount <= 25000)
	{
		Analysis.PerformanceTier = TEXT("Medium");
	}
	else
	{
		Analysis.PerformanceTier = TEXT("Heavy");
	}

	Analysis.RecommendedPinMode = ResolveEffectivePinMode(EIsrionClothPinMode::AutoByPreset, Preset, Analysis);
	return Analysis;
}

EIsrionClothPinMode UIsrionClothAnalyzer::ResolveEffectivePinMode(
	EIsrionClothPinMode RequestedMode,
	EIsrionClothFabricPreset Preset,
	const FIsrionClothMeshAnalysis& Analysis)
{
	if (RequestedMode != EIsrionClothPinMode::AutoByPreset)
	{
		return RequestedMode;
	}

	const FIsrionClothPhysicsParams BaseParams = UIsrionClothPresetLibrary::GetBasePresetParams(Preset);

	switch (Preset)
	{
	case EIsrionClothFabricPreset::Bedsheet:
	case EIsrionClothFabricPreset::HeavyBlanket:
		return Analysis.bIsMostlyHorizontal ? EIsrionClothPinMode::SurfaceCenter : EIsrionClothPinMode::TopEdge;

	case EIsrionClothFabricPreset::BannerFlag:
	{
		const float MaxHoriz = FMath::Max(Analysis.Size.X, Analysis.Size.Y);
		if (MaxHoriz > Analysis.Size.Z * 1.45f)
		{
			return EIsrionClothPinMode::LeftEdge;
		}
		return EIsrionClothPinMode::TopEdge;
	}

	case EIsrionClothFabricPreset::LightClothing:
	case EIsrionClothFabricPreset::HeavyClothing:
		return EIsrionClothPinMode::ClothingTop;

	case EIsrionClothFabricPreset::Tulle:
	case EIsrionClothFabricPreset::LightCurtain:
	case EIsrionClothFabricPreset::HeavyCurtain:
	default:
		if (Analysis.bIsMostlyHorizontal && Analysis.BoundaryVertexCount > 0)
		{
			return EIsrionClothPinMode::OuterBorder;
		}
		return BaseParams.DefaultPinMode;
	}
}

void UIsrionClothAnalyzer::BuildSpatialSeamGroups(
	const FDynamicMesh3& Mesh,
	TArray<TArray<int32>>& OutGroups,
	TArray<int32>& OutVertToGroup,
	float WeldToleranceCm)
{
	OutGroups.Reset();
	const int32 MaxVID = Mesh.MaxVertexID();
	OutVertToGroup.Init(INDEX_NONE, MaxVID);

	if (MaxVID == 0)
	{
		return;
	}

	const float Tol = FMath::Max(0.001f, WeldToleranceCm);
	const float TolSq = Tol * Tol;
	const float CellSize = FMath::Max(0.05f, Tol * 4.0f);

	TMap<FIntVector, TArray<int32>> Grid;
	Grid.Reserve(Mesh.VertexCount());

	for (int32 VID : Mesh.VertexIndicesItr())
	{
		const FVector Pos = FVector(Mesh.GetVertex(VID));
		const FIntVector BaseCell = SpatialCellKey(Pos, CellSize);

		int32 MatchedGroup = INDEX_NONE;
		for (int32 dx = -1; dx <= 1 && MatchedGroup == INDEX_NONE; ++dx)
		{
			for (int32 dy = -1; dy <= 1 && MatchedGroup == INDEX_NONE; ++dy)
			{
				for (int32 dz = -1; dz <= 1 && MatchedGroup == INDEX_NONE; ++dz)
				{
					const FIntVector CheckCell = BaseCell + FIntVector(dx, dy, dz);
					if (const TArray<int32>* Candidates = Grid.Find(CheckCell))
					{
						for (int32 CandVID : *Candidates)
						{
							if (FVector::DistSquared(Pos, FVector(Mesh.GetVertex(CandVID))) <= TolSq)
							{
								MatchedGroup = OutVertToGroup[CandVID];
								break;
							}
						}
					}
				}
			}
		}

		if (MatchedGroup == INDEX_NONE)
		{
			MatchedGroup = OutGroups.AddDefaulted();
		}

		OutGroups[MatchedGroup].Add(VID);
		OutVertToGroup[VID] = MatchedGroup;
		Grid.FindOrAdd(BaseCell).Add(VID);
	}
}

void UIsrionClothAnalyzer::BuildVertexAdjacency(
	const FDynamicMesh3& Mesh,
	TArray<TArray<int32>>& OutAdj,
	const TArray<TArray<int32>>& SeamGroups)
{
	const int32 MaxVID = Mesh.MaxVertexID();
	OutAdj.SetNum(MaxVID);
	for (TArray<int32>& Neighbors : OutAdj)
	{
		Neighbors.Reset();
	}

	for (int32 TID : Mesh.TriangleIndicesItr())
	{
		const FIndex3i Tri = Mesh.GetTriangle(TID);
		const int32 V[3] = { Tri.A, Tri.B, Tri.C };
		for (int32 i = 0; i < 3; ++i)
		{
			const int32 A = V[i];
			const int32 B = V[(i + 1) % 3];
			if (A >= 0 && A < MaxVID && B >= 0 && B < MaxVID)
			{
				OutAdj[A].AddUnique(B);
				OutAdj[B].AddUnique(A);
			}
		}
	}

	// Stitch adjacency across coincident UV seams so geodesic brushes never stop at UV seams
	for (const TArray<int32>& Group : SeamGroups)
	{
		if (Group.Num() <= 1)
		{
			continue;
		}
		TArray<int32> Merged;
		for (int32 VID : Group)
		{
			if (OutAdj.IsValidIndex(VID))
			{
				for (int32 N : OutAdj[VID])
				{
					Merged.AddUnique(N);
				}
				for (int32 OtherVID : Group)
				{
					if (OtherVID != VID)
					{
						Merged.AddUnique(OtherVID);
					}
				}
			}
		}
		for (int32 VID : Group)
		{
			if (OutAdj.IsValidIndex(VID))
			{
				for (int32 N : Merged)
				{
					if (N != VID)
					{
						OutAdj[VID].AddUnique(N);
					}
				}
			}
		}
	}
}

void UIsrionClothAnalyzer::ComputeAutoWeights(
	const FDynamicMesh3& Mesh,
	const FIsrionClothSettings& Settings,
	const FIsrionClothMeshAnalysis& Analysis,
	const TArray<TArray<int32>>& SeamGroups,
	TArray<float>& OutNormalizedWeights)
{
	const int32 MaxVID = Mesh.MaxVertexID();
	OutNormalizedWeights.Init(0.0f, MaxVID);
	if (MaxVID == 0 || Mesh.VertexCount() == 0)
	{
		return;
	}

	const EIsrionClothPinMode Mode = ResolveEffectivePinMode(Settings.PinMode, Settings.FabricPreset, Analysis);
	const float PinBand = FMath::Clamp(Settings.PinBandPercent, 0.01f, 0.70f);
	const float TransBand = FMath::Clamp(Settings.TransitionBandPercent, 0.0f, 0.60f);

	const FVector MinB = Analysis.Bounds.Min;
	const FVector MaxB = Analysis.Bounds.Max;
	const float SpanX = FMath::Max(1.0f, float(MaxB.X - MinB.X));
	const float SpanY = FMath::Max(1.0f, float(MaxB.Y - MinB.Y));
	const float SpanZ = FMath::Max(1.0f, float(MaxB.Z - MinB.Z));

	// Determine major horizontal axis for Left/Right edge pinning
	const bool bUseXAsHorizontal = (SpanX >= SpanY);

	// Precompute geodesic border distances if OuterBorder mode is selected
	TArray<float> BorderGeoDist;
	float MaxBorderDist = 1.0f;
	if (Mode == EIsrionClothPinMode::OuterBorder)
	{
		BorderGeoDist.Init(BIG_NUMBER, MaxVID);
		TArray<int32> Queue;
		Queue.Reserve(Mesh.VertexCount());

		for (int32 VID : Mesh.VertexIndicesItr())
		{
			if (Mesh.IsBoundaryVertex(VID))
			{
				BorderGeoDist[VID] = 0.0f;
				Queue.Add(VID);
			}
		}

		// Sync boundary seeds across seam groups so UV seams inside a closed mesh don't falsely count as borders,
		// and real boundary vertices propagate across seams.
		for (const TArray<int32>& Group : SeamGroups)
		{
			bool bAnyBoundary = false;
			for (int32 VID : Group)
			{
				if (BorderGeoDist[VID] == 0.0f)
				{
					bAnyBoundary = true;
					break;
				}
			}
			if (bAnyBoundary)
			{
				for (int32 VID : Group)
				{
					if (BorderGeoDist[VID] > 0.0f)
					{
						BorderGeoDist[VID] = 0.0f;
						Queue.Add(VID);
					}
				}
			}
		}

		if (Queue.Num() > 0)
		{
			TArray<TArray<int32>> Adj;
			BuildVertexAdjacency(Mesh, Adj, SeamGroups);

			int32 Head = 0;
			while (Head < Queue.Num())
			{
				const int32 Cur = Queue[Head++];
				const FVector CurPos = FVector(Mesh.GetVertex(Cur));
				for (int32 Nb : Adj[Cur])
				{
					const float EdgeLen = float(FVector::Dist(CurPos, FVector(Mesh.GetVertex(Nb))));
					const float CandDist = BorderGeoDist[Cur] + EdgeLen;
					if (CandDist + 1e-3f < BorderGeoDist[Nb])
					{
						BorderGeoDist[Nb] = CandDist;
						Queue.Add(Nb);
					}
				}
			}

			MaxBorderDist = 0.0f;
			for (int32 VID : Mesh.VertexIndicesItr())
			{
				if (BorderGeoDist[VID] < BIG_NUMBER * 0.5f)
				{
					MaxBorderDist = FMath::Max(MaxBorderDist, BorderGeoDist[VID]);
				}
			}
			MaxBorderDist = FMath::Max(1.0f, MaxBorderDist);
		}
		else
		{
			BorderGeoDist.Empty(); // Closed mesh fallback -> XY perimeter
		}
	}

	for (int32 VID : Mesh.VertexIndicesItr())
	{
		const FVector Pos = FVector(Mesh.GetVertex(VID));
		const float NormX = FMath::Clamp(float(Pos.X - MinB.X) / SpanX, 0.0f, 1.0f);
		const float NormY = FMath::Clamp(float(Pos.Y - MinB.Y) / SpanY, 0.0f, 1.0f);
		const float NormZ = FMath::Clamp(float(Pos.Z - MinB.Z) / SpanZ, 0.0f, 1.0f);
		const float HorizFrac = bUseXAsHorizontal ? NormX : NormY;

		float W = 1.0f;

		switch (Mode)
		{
		case EIsrionClothPinMode::AllFree:
			W = 1.0f;
			break;

		case EIsrionClothPinMode::AllPinned:
			W = 0.0f;
			break;

		case EIsrionClothPinMode::TopEdge:
			// Top (NormZ = 1.0) is pinned (0.0), bottom (NormZ = 0.0) is free (1.0)
			W = ComputeBandWeight(1.0f - NormZ, PinBand, TransBand);
			break;

		case EIsrionClothPinMode::BottomEdge:
			W = ComputeBandWeight(NormZ, PinBand, TransBand);
			break;

		case EIsrionClothPinMode::LeftEdge:
			W = ComputeBandWeight(HorizFrac, PinBand, TransBand);
			break;

		case EIsrionClothPinMode::RightEdge:
			W = ComputeBandWeight(1.0f - HorizFrac, PinBand, TransBand);
			break;

		case EIsrionClothPinMode::ClothingTop:
		{
			// Upper torso/shoulders/collar pinned; lower skirt/hem/cape free
			const float EffectivePin = FMath::Max(PinBand, 0.18f);
			const float EffectiveTrans = FMath::Max(TransBand, 0.16f);
			W = ComputeBandWeight(1.0f - NormZ, EffectivePin, EffectiveTrans);
			break;
		}

		case EIsrionClothPinMode::SurfaceCenter:
		{
			// Bedsheets / blankets / tablecloths: center & resting top plateau stay pinned;
			// outer overhanging edges and corners fall freely under gravity.
			const float CenterDistX = FMath::Abs(NormX - 0.5f) * 2.0f; // 0 at center, 1 at border
			const float CenterDistY = FMath::Abs(NormY - 0.5f) * 2.0f;
			const float RadialXY = FMath::Sqrt(0.5f * (CenterDistX * CenterDistX + CenterDistY * CenterDistY));
			const float BoxXY = FMath::Max(CenterDistX, CenterDistY);
			const float EdgeMetric = FMath::Lerp(RadialXY, BoxXY, 0.6f); // rounded-rectangle support

			const float SupportRadius = FMath::Clamp(1.0f - PinBand * 1.15f, 0.25f, 0.90f);
			float WeightXY = ComputeBandWeight(EdgeMetric, SupportRadius, FMath::Max(0.10f, TransBand));

			// If the mesh has vertical overhangs (like a tablecloth/bedspread skirt), release lower Z more freely
			if (SpanZ > 4.0f)
			{
				const float DropZ = 1.0f - NormZ;
				const float WeightZ = ComputeBandWeight(DropZ, 0.12f, 0.25f);
				WeightXY = FMath::Max(WeightXY, WeightZ);
			}
			W = WeightXY;
			break;
		}

		case EIsrionClothPinMode::OuterBorder:
		{
			if (BorderGeoDist.Num() == MaxVID)
			{
				const float NormDist = FMath::Clamp(BorderGeoDist[VID] / MaxBorderDist, 0.0f, 1.0f);
				W = ComputeBandWeight(NormDist, PinBand, FMath::Max(0.08f, TransBand));
			}
			else
			{
				const float DistToEdgeX = FMath::Min(NormX, 1.0f - NormX) * 2.0f;
				const float DistToEdgeY = FMath::Min(NormY, 1.0f - NormY) * 2.0f;
				const float EdgeDist = FMath::Min(DistToEdgeX, DistToEdgeY);
				W = ComputeBandWeight(EdgeDist, PinBand, FMath::Max(0.08f, TransBand));
			}
			break;
		}

		case EIsrionClothPinMode::AutoByPreset:
		default:
			W = ComputeBandWeight(1.0f - NormZ, PinBand, TransBand);
			break;
		}

		OutNormalizedWeights[VID] = FMath::Clamp(W, 0.0f, 1.0f);
	}

	WeldSeamWeights(SeamGroups, OutNormalizedWeights);
}

void UIsrionClothAnalyzer::WeldSeamWeights(
	const TArray<TArray<int32>>& SeamGroups,
	TArray<float>& InOutWeights)
{
	for (const TArray<int32>& Group : SeamGroups)
	{
		if (Group.Num() <= 1)
		{
			continue;
		}

		float Sum = 0.0f;
		int32 Count = 0;
		for (int32 VID : Group)
		{
			if (InOutWeights.IsValidIndex(VID))
			{
				Sum += InOutWeights[VID];
				++Count;
			}
		}

		if (Count > 0)
		{
			const float Avg = FMath::Clamp(Sum / float(Count), 0.0f, 1.0f);
			for (int32 VID : Group)
			{
				if (InOutWeights.IsValidIndex(VID))
				{
					InOutWeights[VID] = Avg;
				}
			}
		}
	}
}

void UIsrionClothAnalyzer::SmoothWeights(
	const TArray<TArray<int32>>& Adj,
	const TArray<TArray<int32>>& SeamGroups,
	TArray<float>& InOutWeights,
	int32 Iterations,
	float Factor,
	bool bPreserveHardPins)
{
	const int32 NumVerts = InOutWeights.Num();
	if (NumVerts == 0 || Adj.Num() != NumVerts)
	{
		return;
	}

	const float Alpha = FMath::Clamp(Factor, 0.05f, 1.0f);
	TArray<float> Scratch = InOutWeights;

	for (int32 Iter = 0; Iter < Iterations; ++Iter)
	{
		for (int32 VID = 0; VID < NumVerts; ++VID)
		{
			if (bPreserveHardPins && InOutWeights[VID] <= 0.0005f)
			{
				Scratch[VID] = 0.0f;
				continue;
			}

			const TArray<int32>& Neighbors = Adj[VID];
			if (Neighbors.Num() == 0)
			{
				Scratch[VID] = InOutWeights[VID];
				continue;
			}

			float Sum = 0.0f;
			int32 Count = 0;
			for (int32 Nb : Neighbors)
			{
				if (InOutWeights.IsValidIndex(Nb))
				{
					Sum += InOutWeights[Nb];
					++Count;
				}
			}

			if (Count > 0)
			{
				const float Avg = Sum / float(Count);
				Scratch[VID] = FMath::Clamp(FMath::Lerp(InOutWeights[VID], Avg, Alpha), 0.0f, 1.0f);
			}
		}

		InOutWeights = Scratch;
		WeldSeamWeights(SeamGroups, InOutWeights);
	}
}
