// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Tools/LegacyEdModeWidgetHelpers.h"
#include "IsrionClothDataTypes.h"
#include "IsrionClothAnalyzer.h"
#include "SceneView.h"
#include "IsrionClothEditorMode.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class UDynamicMeshComponent;
class UDynamicMesh;
class USkeletalMesh;
class USkeletalMeshComponent;
class UIsrionClothComponent;
class USkeleton;
class UIsrionClothProfileAsset;

struct FIsrionClothTriChunk
{
	FBox Bounds = FBox(ForceInit);
	int32 StartTri = 0;
	int32 TriCount = 0;
};

/**
 * Interactive Static Mesh Editor mode for IsrionCloth:
 * - Automatic cloth analysis & weight generation per fabric preset
 * - Customizable 3D/Geodesic Weight Paint Brush with real-time vertex color heatmap
 * - Live Chaos Cloth simulation preview directly inside Static Mesh Editor
 * - One-click export to native Chaos Cloth SkeletalMesh + Place in Level
 */
UCLASS()
class ISRIONCLOTHEDITOR_API UIsrionClothEditorMode : public UBaseLegacyWidgetEdMode
{
	GENERATED_BODY()

public:
	const static FEditorModeID ModeID;

	UIsrionClothEditorMode();

	// UEdMode interface
	virtual void Enter() override;
	virtual void Exit() override;
	virtual void CreateToolkit() override;
	virtual void ModeTick(float DeltaTime) override;
	virtual bool UsesToolkits() const override { return true; }

	// Viewport rendering & interaction
	virtual void Render(const FSceneView* View, FViewport* Viewport, FPrimitiveDrawInterface* PDI) override;
	virtual void DrawHUD(FEditorViewportClient* ViewportClient, FViewport* Viewport, const FSceneView* View, FCanvas* Canvas) override;
	virtual bool MouseMove(FEditorViewportClient* ViewportClient, FViewport* Viewport, int32 x, int32 y) override;
	virtual bool CapturedMouseMove(FEditorViewportClient* InViewportClient, FViewport* InViewport, int32 InMouseX, int32 InMouseY) override;
	virtual bool InputKey(FEditorViewportClient* ViewportClient, FViewport* Viewport, FKey Key, EInputEvent Event) override;
	virtual bool ShouldDrawWidget() const override { return false; }
	virtual bool UsesTransformWidget() const override { return false; }
	virtual bool ShowModeWidgets() const override { return false; }
	virtual bool AllowsViewportDragTool() const override { return false; }
	virtual bool RequiresLegacyViewportInteractions() const override { return true; }

	// Target Mesh Setup
	void SetTargetMesh(UStaticMesh* InMesh);
	UStaticMesh* GetTargetMesh() const { return TargetStaticMesh.Get(); }

	// Preset & Physics API
	void SelectFabricPreset(EIsrionClothFabricPreset NewPreset);
	void SetFabricWeight(float NewWeight);
	void SetSimulationStrength(float NewStrength);
	void SetMaxDistanceCm(float NewMaxDist);
	void SetPinMode(EIsrionClothPinMode NewMode, bool bRecomputeWeights = true);
	void RecomputeAutoWeights();
	void SmoothAllWeights();
	void InvertAllWeights();
	void SetAllWeights(float Value);

	// Brush & Heatmap API
	void SetShowWeightHeatmap(bool bEnable);
	void SetUseClassicGrayscaleMap(bool bClassic);
	void RefreshHeatmapColors();

	bool UndoWeights();
	bool RedoWeights();
	bool CanUndo() const { return UndoStack.Num() > 0; }
	bool CanRedo() const { return RedoStack.Num() > 0; }

	// Live Chaos Cloth Preview API
	void SetLivePreview(bool bEnable);
	bool IsLivePreviewActive() const { return bLivePreviewActive; }
	void ResetLivePreviewSimulation();
	void PushLivePreviewPhysicsParams();

	// Generation & Level Placement
	bool GenerateClothAssets(FString& OutMessage);
	bool PlaceGeneratedClothInActiveLevel(FString& OutMessage);
	USkeletalMesh* GetLastGeneratedSkeletalMesh() const { return LastGeneratedSKM.Get(); }

	// JSON Markup Save / Load
	FString GetDefaultMarkupFilePath() const;
	bool HasSavedMarkup() const;
	bool SaveMarkupToFile(FString& OutMessage) const;
	bool LoadMarkupFromFile(FString& OutMessage);

	// Stats & Helpers
	void GetWeightStats(int32& OutPinnedCount, int32& OutDynamicCount, float& OutAvgWeight) const;
	void InvalidateAssociatedViewports();

public:
	UPROPERTY(EditAnywhere, Category = "Cloth Settings", meta = (DisplayName = "Настройки ткани", ToolTip = "Текущие параметры пресета, веса, коллизий, режима укрытия и бюджета полигонов."))
	FIsrionClothSettings Settings;

	UPROPERTY(VisibleAnywhere, Category = "Mesh Analysis", meta = (DisplayName = "Анализ геометрии", ToolTip = "Автоматически собранная статистика геометрии открытого StaticMesh."))
	FIsrionClothMeshAnalysis MeshAnalysis;

	// Brush Settings
	UPROPERTY(EditAnywhere, Category = "Brush", meta = (DisplayName = "Активный инструмент кисти", ToolTip = "Выбранный режим ручной кисти покраски весов (Paint, Smooth, Pin, Fill)."))
	EIsrionClothBrushTool ActiveBrushTool = EIsrionClothBrushTool::Paint;

	UPROPERTY(EditAnywhere, Category = "Brush", meta = (DisplayName = "Радиус кисти (см)", ToolTip = "Радиус области воздействия кисти в сантиметрах."))
	float BrushRadiusCm = 12.0f;

	UPROPERTY(EditAnywhere, Category = "Brush", meta = (DisplayName = "Сила кисти", ToolTip = "Интенсивность нанесения веса за один мазок (0..1)."))
	float BrushStrength = 0.65f;

	UPROPERTY(EditAnywhere, Category = "Brush", meta = (DisplayName = "Мягкость края кисти", ToolTip = "Плавность спада силы кисти от центра к границе (0 = жёсткий край, 1 = мягкий)."))
	float BrushFalloff = 0.50f;

	UPROPERTY(EditAnywhere, Category = "Brush", meta = (DisplayName = "Целевой вес кисти", ToolTip = "Значение веса (0 = закреплено, 1 = максимально свободно), к которому стремится инструмент Paint."))
	float BrushPaintValue = 1.0f;

	UPROPERTY(EditAnywhere, Category = "Brush", meta = (DisplayName = "Только по поверхности", ToolTip = "Ограничивает кисть соседними вершинами по поверхности, чтобы не задевать обратную сторону складок."))
	bool bGeodesicSurfaceOnly = true;

	UPROPERTY(EditAnywhere, Category = "Brush", meta = (DisplayName = "Симметрия по X", ToolTip = "Зеркально дублирует мазки кисти относительно оси X."))
	bool bMirrorSymmetryX = false;

	UPROPERTY(EditAnywhere, Category = "Visualization", meta = (DisplayName = "Показывать карту весов", ToolTip = "Включает отображение цветовой теплокарты весов поверх меша в Static Mesh Editor."))
	bool bShowWeightHeatmap = true;

	UPROPERTY(EditAnywhere, Category = "Visualization", meta = (DisplayName = "Ч/Б режим карты", ToolTip = "Переключает теплокарту весов в классическую чёрно-белую схему (как в стандартном Cloth Paint)."))
	bool bUseClassicGrayscaleMap = false;

	// Live Preview Wind Settings
	UPROPERTY(EditAnywhere, Category = "Live Preview", meta = (DisplayName = "Скорость ветра превью (см/с)", ToolTip = "Сила виртуального ветра в окне Live Preview (см/с)."))
	float PreviewWindSpeed = 240.0f;

	UPROPERTY(EditAnywhere, Category = "Live Preview", meta = (DisplayName = "Направление ветра (°)", ToolTip = "Горизонтальный угол (Yaw) направления ветра в окне Live Preview."))
	float PreviewWindYawDeg = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Live Preview", meta = (DisplayName = "Турбулентность ветра", ToolTip = "Добавляет естественные порывы и колебания ветра в Live Preview."))
	bool bPreviewWindTurbulence = true;

protected:
	void RebuildMeshCaches(UStaticMesh* InMesh);
	void CreateOrUpdateHeatmapOverlay();
	void DestroyHeatmapOverlay();
	void SyncSourceMeshVisibility();

	bool RaycastCachedMesh(const FVector& RayOrigin, const FVector& RayDir, FVector& OutHitPos, FVector& OutHitNormal) const;
	void ApplyBrushStroke(const FVector& HitPos, const FVector& HitNormal, EIsrionClothBrushTool ToolToApply);
	void ApplySingleBrushStroke(const FVector& HitPos, const FVector& HitNormal, EIsrionClothBrushTool ToolToApply);
	void PushUndoSnapshot();

	FEditorViewportClient* FindModeViewportClient() const;
	UStaticMeshComponent* FindStaticMeshEditorComponent() const;
	FLinearColor WeightToHeatmapColor(float Weight) const;

protected:
	UPROPERTY(Transient)
	TWeakObjectPtr<UStaticMesh> TargetStaticMesh;

	UPROPERTY(Transient)
	TWeakObjectPtr<UStaticMeshComponent> EditorStaticMeshComp;

	UPROPERTY(Transient)
	TObjectPtr<UDynamicMeshComponent> HeatmapOverlayComp = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UDynamicMesh> CachedSourceDynMesh = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<USkeleton> PreviewSkeleton = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMesh> PreviewSkeletalMesh = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UIsrionClothComponent> PreviewClothComp = nullptr;

	UPROPERTY(Transient)
	TWeakObjectPtr<USkeletalMesh> LastGeneratedSKM;

	UPROPERTY(Transient)
	TWeakObjectPtr<UIsrionClothProfileAsset> LastGeneratedProfile;

	TArray<FVector> CachedVertPositions;
	TArray<FVector> CachedVertNormals;
	TArray<FIntVector> CachedTriangles;
	TArray<FIsrionClothTriChunk> CachedTriChunks;
	TArray<TArray<int32>> SeamGroups;
	TArray<int32> VertToSeamGroup;
	TArray<TArray<int32>> VertexAdjacency;
	TArray<int32> VertToColorElem;

	TArray<float> VertexWeights;
	TArray<TArray<float>> UndoStack;
	TArray<TArray<float>> RedoStack;

	FVector BrushHitPoint = FVector::ZeroVector;
	FVector BrushHitNormal = FVector::UpVector;
	bool bBrushHitValid = false;
	bool bIsPainting = false;

	bool bLivePreviewActive = false;
	bool bIsBuildingPreview = false;
	float PreviewTimeAccum = 0.0f;

	FViewMatrices LastViewMatrices;
	FIntRect LastViewRect = FIntRect(0, 0, 0, 0);
	bool bHasLastView = false;
};
