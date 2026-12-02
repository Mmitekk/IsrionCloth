// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "IsrionClothDataTypes.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "IsrionClothAnalyzer.generated.h"

// Summary of cloth mesh geometry, topology, and recommended pinning strategy.
USTRUCT(BlueprintType, meta = (ToolTip = "Сводка автоматического анализа геометрии исходного меша ткани."))
struct ISRIONCLOTH_API FIsrionClothMeshAnalysis
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Analysis", meta = (DisplayName = "Габариты (Bounds)", ToolTip = "Локальный ограничивающий параллелепипед меша."))
	FBox Bounds = FBox(ForceInit);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Analysis", meta = (DisplayName = "Размеры (см)", ToolTip = "Габариты меша по осям X, Y, Z в сантиметрах."))
	FVector Size = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Analysis", meta = (DisplayName = "Количество вершин", ToolTip = "Число вершин рабочей сетки анализа."))
	int32 VertexCount = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Analysis", meta = (DisplayName = "Количество треугольников", ToolTip = "Число треугольников рабочей сетки анализа."))
	int32 TriangleCount = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Analysis", meta = (DisplayName = "Граничных вершин", ToolTip = "Число вершин, лежащих на открытых краях меша."))
	int32 BoundaryVertexCount = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Analysis", meta = (DisplayName = "Преимущественно горизонтальный", ToolTip = "Истина, если меш лежит горизонтально (простыня, скатерть, покрывало)."))
	bool bIsMostlyHorizontal = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Analysis", meta = (DisplayName = "Тонкое полотно", ToolTip = "Истина, если минимальная толщина меша значительно меньше его ширины и высоты."))
	bool bIsThinSheet = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Analysis", meta = (DisplayName = "Рекомендуемое закрепление", ToolTip = "Схема автозакрепления, определённая анализатором по форме и пресету."))
	EIsrionClothPinMode RecommendedPinMode = EIsrionClothPinMode::TopEdge;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Analysis", meta = (DisplayName = "Уровень нагрузки", ToolTip = "Оценка плотности сетки: Optimal (< 8k тр.), Medium (8k..25k тр.), Heavy (> 25k тр.)."))
	FString PerformanceTier = TEXT("Optimal");
};

/**
 * Geometry analyzer, UV-seam welder, and smart auto-weight generator for cloth meshes.
 */
UCLASS()
class ISRIONCLOTH_API UIsrionClothAnalyzer : public UObject
{
	GENERATED_BODY()

public:
	static FIsrionClothMeshAnalysis AnalyzeMesh(
		const UE::Geometry::FDynamicMesh3& Mesh,
		EIsrionClothFabricPreset Preset);

	/** Groups coincident vertices (UV/hard-normal seams) so cloth weights never split at seams. */
	static void BuildSpatialSeamGroups(
		const UE::Geometry::FDynamicMesh3& Mesh,
		TArray<TArray<int32>>& OutGroups,
		TArray<int32>& OutVertToGroup,
		float WeldToleranceCm = 0.02f);

	/** Builds vertex adjacency across triangles AND coincident seam groups for smooth geodesic painting. */
	static void BuildVertexAdjacency(
		const UE::Geometry::FDynamicMesh3& Mesh,
		TArray<TArray<int32>>& OutAdj,
		const TArray<TArray<int32>>& SeamGroups);

	/** Automatically generates normalized [0..1] cloth weights based on preset, mesh shape, and pin mode. */
	static void ComputeAutoWeights(
		const UE::Geometry::FDynamicMesh3& Mesh,
		const FIsrionClothSettings& Settings,
		const FIsrionClothMeshAnalysis& Analysis,
		const TArray<TArray<int32>>& SeamGroups,
		TArray<float>& OutNormalizedWeights);

	/** Averages weights across seam-welded groups so coincident vertices always share identical MaxDistance. */
	static void WeldSeamWeights(
		const TArray<TArray<int32>>& SeamGroups,
		TArray<float>& InOutWeights);

	/** Laplacian smoothing over vertex adjacency with seam welding. */
	static void SmoothWeights(
		const TArray<TArray<int32>>& Adj,
		const TArray<TArray<int32>>& SeamGroups,
		TArray<float>& InOutWeights,
		int32 Iterations = 2,
		float Factor = 0.5f,
		bool bPreserveHardPins = true);

	/** Resolves EIsrionClothPinMode::AutoByPreset into a concrete pin mode for the given mesh & preset. */
	static EIsrionClothPinMode ResolveEffectivePinMode(
		EIsrionClothPinMode RequestedMode,
		EIsrionClothFabricPreset Preset,
		const FIsrionClothMeshAnalysis& Analysis);
};
