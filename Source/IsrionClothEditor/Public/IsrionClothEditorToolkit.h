// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Toolkits/BaseToolkit.h"
#include "IsrionClothDataTypes.h"

class UIsrionClothEditorMode;
class SWidget;

/**
 * Slate toolkit panel for IsrionClothEditorMode inside Static Mesh Editor.
 */
class FIsrionClothEditorToolkit : public FModeToolkit
{
public:
	FIsrionClothEditorToolkit();
	virtual ~FIsrionClothEditorToolkit() override;

	virtual void Init(const TSharedPtr<IToolkitHost>& InitToolkitHost, TWeakObjectPtr<UEdMode> InOwningMode) override;

	virtual FName GetToolkitFName() const override;
	virtual FText GetBaseToolkitName() const override;
	virtual FText GetToolkitToolTipText() const override;
	virtual TSharedPtr<SWidget> GetInlineContent() const override;

	void RefreshUI();

private:
	TSharedRef<SWidget> BuildToolkitWidget();
	TSharedRef<SWidget> MakePresetButton(EIsrionClothFabricPreset Preset);
	TSharedRef<SWidget> MakePinModeButton(EIsrionClothPinMode Mode);
	TSharedRef<SWidget> MakeBrushToolButton(EIsrionClothBrushTool Tool, const FText& Label, const FText& Tooltip);
	TSharedRef<SWidget> MakeQuickWeightPill(float WeightVal, const FText& Label);

	UIsrionClothEditorMode* GetClothMode() const;

	// Live status helpers
	FText GetMeshSummaryText() const;
	FText GetWeightSummaryText() const;
	FText GetPresetSummaryText() const;
	FText GetDensityAndPhysicsText() const;

	// Callbacks
	FReply OnToggleLivePreview();
	FReply OnResetLivePreview();
	FReply OnClickRecomputeAutoWeights();
	FReply OnClickSmoothAll();
	FReply OnClickInvertAll();
	FReply OnClickUndo();
	FReply OnClickRedo();
	FReply OnClickSaveMarkup();
	FReply OnClickLoadMarkup();
	FReply OnClickGenerateCloth();
	FReply OnClickPlaceInLevel();
	FReply OnClickUpdateFromGitHub();

	void BuildCollisionChannelOptions();
	FText GetCollisionChannelLabel(ECollisionChannel Channel) const;

	void ShowToast(const FString& Message, bool bSuccess) const;

private:
	TSharedPtr<SWidget> ToolkitWidget;
	TArray<TSharedPtr<ECollisionChannel>> CollisionChannelOptions;
};
