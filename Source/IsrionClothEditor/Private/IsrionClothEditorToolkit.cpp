// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#include "IsrionClothEditorToolkit.h"
#include "IsrionClothEditorMode.h"
#include "IsrionClothPresetLibrary.h"
#include "IsrionClothGitUpdater.h"
#include "Engine/StaticMesh.h"
#include "Engine/CollisionProfile.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SExpandableArea.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "Styling/AppStyle.h"

#define LOCTEXT_NAMESPACE "FIsrionClothEditorToolkit"

FIsrionClothEditorToolkit::FIsrionClothEditorToolkit()
{
}

FIsrionClothEditorToolkit::~FIsrionClothEditorToolkit()
{
}

void FIsrionClothEditorToolkit::Init(const TSharedPtr<IToolkitHost>& InitToolkitHost, TWeakObjectPtr<UEdMode> InOwningMode)
{
	FModeToolkit::Init(InitToolkitHost, InOwningMode);
	BuildCollisionChannelOptions();
	ToolkitWidget = BuildToolkitWidget();
}

void FIsrionClothEditorToolkit::BuildCollisionChannelOptions()
{
	CollisionChannelOptions.Reset();
	const UEnum* ChanEnum = StaticEnum<ECollisionChannel>();
	if (!ChanEnum)
	{
		return;
	}

	const int32 NumEnums = ChanEnum->NumEnums() - 1; // exclude _MAX
	for (int32 i = 0; i < NumEnums; ++i)
	{
		if (ChanEnum->HasMetaData(TEXT("Hidden"), i))
		{
			continue;
		}
		const int64 Val = ChanEnum->GetValueByIndex(i);
		if (Val < 0 || Val >= int64(ECC_MAX))
		{
			continue;
		}
		const ECollisionChannel Chan = static_cast<ECollisionChannel>(Val);
		if (Chan == ECC_Visibility || Chan == ECC_Camera)
		{
			continue;
		}
		CollisionChannelOptions.Add(MakeShared<ECollisionChannel>(Chan));
	}
}

FText FIsrionClothEditorToolkit::GetCollisionChannelLabel(ECollisionChannel Channel) const
{
	if (const UEnum* ChanEnum = StaticEnum<ECollisionChannel>())
	{
		return ChanEnum->GetDisplayNameTextByValue(static_cast<int64>(Channel));
	}
	return FText::FromString(TEXT("Pawn"));
}

FName FIsrionClothEditorToolkit::GetToolkitFName() const
{
	return FName("IsrionClothEditorToolkit");
}

FText FIsrionClothEditorToolkit::GetBaseToolkitName() const
{
	return LOCTEXT("BaseToolkitName", "Isrion Cloth");
}

FText FIsrionClothEditorToolkit::GetToolkitToolTipText() const
{
	return LOCTEXT("ToolkitTooltip", "Настройка пресетов ткани, кисть весов и Live Chaos Cloth симуляция");
}

TSharedPtr<SWidget> FIsrionClothEditorToolkit::GetInlineContent() const
{
	return ToolkitWidget;
}

void FIsrionClothEditorToolkit::RefreshUI()
{
	// Slate bindings poll mode state dynamically; force invalidation if needed
}

UIsrionClothEditorMode* FIsrionClothEditorToolkit::GetClothMode() const
{
	return Cast<UIsrionClothEditorMode>(GetScriptableEditorMode().Get());
}

void FIsrionClothEditorToolkit::ShowToast(const FString& Message, bool bSuccess) const
{
	FNotificationInfo Info(FText::FromString(Message));
	Info.ExpireDuration = bSuccess ? 4.5f : 6.0f;
	if (bSuccess)
	{
		Info.Image = FAppStyle::GetBrush("Icons.SuccessWithColor");
	}
	TSharedPtr<SNotificationItem> Item = FSlateNotificationManager::Get().AddNotification(Info);
	if (Item.IsValid() && !bSuccess)
	{
		Item->SetCompletionState(SNotificationItem::CS_Fail);
	}
}

FText FIsrionClothEditorToolkit::GetMeshSummaryText() const
{
	const UIsrionClothEditorMode* Mode = GetClothMode();
	if (!Mode || !Mode->GetTargetMesh())
	{
		return LOCTEXT("NoMesh", "Меш не выбран");
	}

	return FText::FromString(FString::Printf(
		TEXT("%s  |  %d верш. / %d треуг.  (%s)"),
		*Mode->GetTargetMesh()->GetName(),
		Mode->MeshAnalysis.VertexCount,
		Mode->MeshAnalysis.TriangleCount,
		*Mode->MeshAnalysis.PerformanceTier));
}

FText FIsrionClothEditorToolkit::GetWeightSummaryText() const
{
	const UIsrionClothEditorMode* Mode = GetClothMode();
	if (!Mode)
	{
		return FText::GetEmpty();
	}

	int32 PinCnt = 0, DynCnt = 0;
	float AvgW = 0.0f;
	Mode->GetWeightStats(PinCnt, DynCnt, AvgW);

	return FText::FromString(FString::Printf(
		TEXT("Закреплено: %d  |  Симулируется: %d  |  Средний вес: %.0f%%"),
		PinCnt, DynCnt, AvgW * 100.0f));
}

FText FIsrionClothEditorToolkit::GetPresetSummaryText() const
{
	const UIsrionClothEditorMode* Mode = GetClothMode();
	if (!Mode)
	{
		return FText::GetEmpty();
	}
	return UIsrionClothPresetLibrary::GetPresetDescription(Mode->Settings.FabricPreset);
}

FText FIsrionClothEditorToolkit::GetDensityAndPhysicsText() const
{
	const UIsrionClothEditorMode* Mode = GetClothMode();
	if (!Mode)
	{
		return FText::GetEmpty();
	}
	const FIsrionClothPhysicsParams P = UIsrionClothPresetLibrary::ComputeEffectiveParams(
		Mode->Settings.FabricPreset,
		Mode->Settings.FabricWeight,
		Mode->Settings.SimulationStrength,
		Mode->Settings.MaxDistanceCm,
		Mode->Settings.bEnableSelfCollisions);

	return FText::FromString(FString::Printf(
		TEXT("Плотность: %.3f кг/м²  |  Жёсткость изгиба: %.2f  |  Демпф.: %.3f  |  Drag: %.2f"),
		P.Density, P.BendingStiffness, P.DampingCoefficient, P.Drag));
}

TSharedRef<SWidget> FIsrionClothEditorToolkit::MakePresetButton(EIsrionClothFabricPreset Preset)
{
	return SNew(SButton)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.ContentPadding(FMargin(4.0f, 5.0f))
		.ButtonColorAndOpacity_Lambda([this, Preset]()
		{
			const UIsrionClothEditorMode* Mode = GetClothMode();
			const bool bActive = Mode && Mode->Settings.FabricPreset == Preset;
			return bActive ? FSlateColor(FLinearColor(0.16f, 0.48f, 0.88f, 1.0f)) : FSlateColor(FLinearColor(0.22f, 0.23f, 0.26f, 1.0f));
		})
		.ToolTipText(UIsrionClothPresetLibrary::GetPresetDescription(Preset))
		.OnClicked_Lambda([this, Preset]()
		{
			if (UIsrionClothEditorMode* Mode = GetClothMode())
			{
				Mode->SelectFabricPreset(Preset);
			}
			return FReply::Handled();
		})
		[
			SNew(STextBlock)
			.Text(UIsrionClothPresetLibrary::GetPresetDisplayName(Preset))
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
			.ColorAndOpacity(FLinearColor::White)
		];
}

TSharedRef<SWidget> FIsrionClothEditorToolkit::MakePinModeButton(EIsrionClothPinMode PinMode)
{
	return SNew(SButton)
		.HAlign(HAlign_Center)
		.ContentPadding(FMargin(4.0f, 4.0f))
		.ButtonColorAndOpacity_Lambda([this, PinMode]()
		{
			const UIsrionClothEditorMode* Mode = GetClothMode();
			const bool bActive = Mode && Mode->Settings.PinMode == PinMode;
			return bActive ? FSlateColor(FLinearColor(0.58f, 0.24f, 0.72f, 1.0f)) : FSlateColor(FLinearColor(0.22f, 0.23f, 0.26f, 1.0f));
		})
		.OnClicked_Lambda([this, PinMode]()
		{
			if (UIsrionClothEditorMode* Mode = GetClothMode())
			{
				Mode->SetPinMode(PinMode, true);
			}
			return FReply::Handled();
		})
		[
			SNew(STextBlock)
			.Text(UIsrionClothPresetLibrary::GetPinModeDisplayName(PinMode))
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f))
			.ColorAndOpacity(FLinearColor::White)
		];
}

TSharedRef<SWidget> FIsrionClothEditorToolkit::MakeBrushToolButton(EIsrionClothBrushTool Tool, const FText& Label, const FText& Tooltip)
{
	return SNew(SButton)
		.HAlign(HAlign_Center)
		.ContentPadding(FMargin(4.0f, 5.0f))
		.ToolTipText(Tooltip)
		.ButtonColorAndOpacity_Lambda([this, Tool]()
		{
			const UIsrionClothEditorMode* Mode = GetClothMode();
			const bool bActive = Mode && Mode->ActiveBrushTool == Tool;
			return bActive ? FSlateColor(FLinearColor(0.14f, 0.62f, 0.42f, 1.0f)) : FSlateColor(FLinearColor(0.22f, 0.23f, 0.26f, 1.0f));
		})
		.OnClicked_Lambda([this, Tool]()
		{
			if (UIsrionClothEditorMode* Mode = GetClothMode())
			{
				Mode->ActiveBrushTool = Tool;
				Mode->InvalidateAssociatedViewports();
			}
			return FReply::Handled();
		})
		[
			SNew(STextBlock)
			.Text(Label)
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 8.5f))
			.ColorAndOpacity(FLinearColor::White)
		];
}

TSharedRef<SWidget> FIsrionClothEditorToolkit::MakeQuickWeightPill(float WeightVal, const FText& Label)
{
	return SNew(SButton)
		.HAlign(HAlign_Center)
		.ContentPadding(FMargin(6.0f, 2.0f))
		.ButtonColorAndOpacity_Lambda([this, WeightVal]()
		{
			const UIsrionClothEditorMode* Mode = GetClothMode();
			const bool bMatch = Mode && FMath::IsNearlyEqual(Mode->BrushPaintValue, WeightVal, 0.02f);
			return bMatch ? FSlateColor(FLinearColor(0.18f, 0.52f, 0.85f, 1.0f)) : FSlateColor(FLinearColor(0.20f, 0.21f, 0.24f, 1.0f));
		})
		.OnClicked_Lambda([this, WeightVal]()
		{
			if (UIsrionClothEditorMode* Mode = GetClothMode())
			{
				Mode->BrushPaintValue = WeightVal;
				Mode->ActiveBrushTool = (WeightVal <= 0.001f) ? EIsrionClothBrushTool::PinErase : EIsrionClothBrushTool::Paint;
			}
			return FReply::Handled();
		})
		[
			SNew(STextBlock)
			.Text(Label)
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f))
			.ColorAndOpacity(FLinearColor::White)
		];
}

FReply FIsrionClothEditorToolkit::OnToggleLivePreview()
{
	if (UIsrionClothEditorMode* Mode = GetClothMode())
	{
		Mode->SetLivePreview(!Mode->IsLivePreviewActive());
	}
	return FReply::Handled();
}

FReply FIsrionClothEditorToolkit::OnResetLivePreview()
{
	if (UIsrionClothEditorMode* Mode = GetClothMode())
	{
		Mode->ResetLivePreviewSimulation();
	}
	return FReply::Handled();
}

FReply FIsrionClothEditorToolkit::OnClickRecomputeAutoWeights()
{
	if (UIsrionClothEditorMode* Mode = GetClothMode())
	{
		Mode->RecomputeAutoWeights();
	}
	return FReply::Handled();
}

FReply FIsrionClothEditorToolkit::OnClickSmoothAll()
{
	if (UIsrionClothEditorMode* Mode = GetClothMode())
	{
		Mode->SmoothAllWeights();
	}
	return FReply::Handled();
}

FReply FIsrionClothEditorToolkit::OnClickInvertAll()
{
	if (UIsrionClothEditorMode* Mode = GetClothMode())
	{
		Mode->InvertAllWeights();
	}
	return FReply::Handled();
}

FReply FIsrionClothEditorToolkit::OnClickUndo()
{
	if (UIsrionClothEditorMode* Mode = GetClothMode())
	{
		Mode->UndoWeights();
	}
	return FReply::Handled();
}

FReply FIsrionClothEditorToolkit::OnClickRedo()
{
	if (UIsrionClothEditorMode* Mode = GetClothMode())
	{
		Mode->RedoWeights();
	}
	return FReply::Handled();
}

FReply FIsrionClothEditorToolkit::OnClickSaveMarkup()
{
	if (UIsrionClothEditorMode* Mode = GetClothMode())
	{
		FString Msg;
		const bool bOk = Mode->SaveMarkupToFile(Msg);
		ShowToast(Msg, bOk);
	}
	return FReply::Handled();
}

FReply FIsrionClothEditorToolkit::OnClickLoadMarkup()
{
	if (UIsrionClothEditorMode* Mode = GetClothMode())
	{
		FString Msg;
		const bool bOk = Mode->LoadMarkupFromFile(Msg);
		ShowToast(Msg, bOk);
	}
	return FReply::Handled();
}

FReply FIsrionClothEditorToolkit::OnClickGenerateCloth()
{
	if (UIsrionClothEditorMode* Mode = GetClothMode())
	{
		FString Msg;
		const bool bOk = Mode->GenerateClothAssets(Msg);
		ShowToast(Msg, bOk);
	}
	return FReply::Handled();
}

FReply FIsrionClothEditorToolkit::OnClickPlaceInLevel()
{
	if (UIsrionClothEditorMode* Mode = GetClothMode())
	{
		FString Msg;
		const bool bOk = Mode->PlaceGeneratedClothInActiveLevel(Msg);
		ShowToast(Msg, bOk);
	}
	return FReply::Handled();
}

FReply FIsrionClothEditorToolkit::OnClickUpdateFromGitHub()
{
	FString StatusMsg;
	const bool bOk = FIsrionClothGitUpdater::CheckAndInstallUpdateFromGitHub(StatusMsg);
	ShowToast(StatusMsg, bOk);
	return FReply::Handled();
}

TSharedRef<SWidget> FIsrionClothEditorToolkit::BuildToolkitWidget()
{
	auto MakeSectionTitle = [](const FText& Title) -> TSharedRef<SWidget>
	{
		return SNew(STextBlock)
			.Text(Title)
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
			.ColorAndOpacity(FLinearColor(0.86f, 0.91f, 0.98f));
	};

	return SNew(SScrollBox)
	+ SScrollBox::Slot()
	.Padding(6.0f)
	[
		SNew(SVerticalBox)

		// 1. Header & Mesh Telemetry
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.0f, 0.0f, 0.0f, 6.0f)
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
			.Padding(8.0f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(STextBlock)
					.Text(LOCTEXT("PluginHeader", "Isrion Cloth — Авто-симуляция тканей"))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 11))
					.ColorAndOpacity(FLinearColor::White)
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 3.0f, 0.0f, 0.0f)
				[
					SNew(STextBlock)
					.Text(this, &FIsrionClothEditorToolkit::GetMeshSummaryText)
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f))
					.ColorAndOpacity(FLinearColor(0.75f, 0.82f, 0.90f))
					.AutoWrapText(true)
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 2.0f, 0.0f, 0.0f)
				[
					SNew(STextBlock)
					.Text(this, &FIsrionClothEditorToolkit::GetWeightSummaryText)
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f))
					.ColorAndOpacity(FLinearColor(0.68f, 0.88f, 0.78f))
					.AutoWrapText(true)
				]
			]
		]

		// 2. Live Chaos Cloth Preview
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.0f, 0.0f, 0.0f, 6.0f)
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
			.Padding(8.0f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					.Padding(0.0f, 0.0f, 4.0f, 0.0f)
					[
						SNew(SButton)
						.HAlign(HAlign_Center)
						.ContentPadding(FMargin(6.0f, 6.0f))
						.ButtonColorAndOpacity_Lambda([this]()
						{
							const UIsrionClothEditorMode* Mode = GetClothMode();
							return (Mode && Mode->IsLivePreviewActive())
								? FSlateColor(FLinearColor(0.14f, 0.68f, 0.42f, 1.0f))
								: FSlateColor(FLinearColor(0.24f, 0.30f, 0.42f, 1.0f));
						})
						.OnClicked(this, &FIsrionClothEditorToolkit::OnToggleLivePreview)
						[
							SNew(STextBlock)
							.Text_Lambda([this]()
							{
								const UIsrionClothEditorMode* Mode = GetClothMode();
								return (Mode && Mode->IsLivePreviewActive())
									? LOCTEXT("StopPreview", "Остановить Live Preview")
									: LOCTEXT("StartPreview", "Live Preview (Симуляция)");
							})
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9.5f))
							.ColorAndOpacity(FLinearColor::White)
						]
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					[
						SNew(SButton)
						.HAlign(HAlign_Center)
						.ContentPadding(FMargin(8.0f, 6.0f))
						.IsEnabled_Lambda([this]()
						{
							const UIsrionClothEditorMode* Mode = GetClothMode();
							return Mode && Mode->IsLivePreviewActive();
						})
						.OnClicked(this, &FIsrionClothEditorToolkit::OnResetLivePreview)
						[
							SNew(STextBlock)
							.Text(LOCTEXT("ResetSim", "Сброс"))
							.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
						]
					]
				]

				// Wind controls for Live Preview
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 6.0f, 0.0f, 0.0f)
				[
					SNew(SVerticalBox)
					.Visibility_Lambda([this]()
					{
						const UIsrionClothEditorMode* Mode = GetClothMode();
						return (Mode && Mode->IsLivePreviewActive()) ? EVisibility::Visible : EVisibility::Collapsed;
					})
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(0.42f).VAlign(VAlign_Center)
						[
							SNew(STextBlock).Text(LOCTEXT("WindSpeed", "Тест. ветер (см/с)")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f))
						]
						+ SHorizontalBox::Slot().FillWidth(0.58f)
						[
							SNew(SSlider)
							.MinValue(0.0f).MaxValue(1000.0f)
							.Value_Lambda([this]() { const UIsrionClothEditorMode* M = GetClothMode(); return M ? M->PreviewWindSpeed : 240.0f; })
							.OnValueChanged_Lambda([this](float V) { if (UIsrionClothEditorMode* M = GetClothMode()) { M->PreviewWindSpeed = V; } })
						]
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(0.0f, 3.0f, 0.0f, 0.0f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(0.42f).VAlign(VAlign_Center)
						[
							SNew(STextBlock).Text(LOCTEXT("WindYaw", "Направление (°)")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f))
						]
						+ SHorizontalBox::Slot().FillWidth(0.58f)
						[
							SNew(SSlider)
							.MinValue(0.0f).MaxValue(360.0f)
							.Value_Lambda([this]() { const UIsrionClothEditorMode* M = GetClothMode(); return M ? M->PreviewWindYawDeg : 0.0f; })
							.OnValueChanged_Lambda([this](float V) { if (UIsrionClothEditorMode* M = GetClothMode()) { M->PreviewWindYawDeg = V; } })
						]
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(0.0f, 3.0f, 0.0f, 0.0f)
					[
						SNew(SCheckBox)
						.IsChecked_Lambda([this]() { const UIsrionClothEditorMode* M = GetClothMode(); return (M && M->bPreviewWindTurbulence) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
						.OnCheckStateChanged_Lambda([this](ECheckBoxState S) { if (UIsrionClothEditorMode* M = GetClothMode()) { M->bPreviewWindTurbulence = (S == ECheckBoxState::Checked); } })
						[
							SNew(STextBlock).Text(LOCTEXT("WindGusts", "Живые порывы ветра (турбулентность)")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f))
						]
					]

					// Simulation mesh decimation budget
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(0.0f, 5.0f, 0.0f, 0.0f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(0.50f).VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Text_Lambda([this]()
							{
								const UIsrionClothEditorMode* M = GetClothMode();
								const int32 MaxTris = M ? M->Settings.MaxSimTriangles : 3000;
								return FText::FromString(FString::Printf(TEXT("Симул. сетка (%d тр.)"), MaxTris));
							})
							.Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f))
						]
						+ SHorizontalBox::Slot().FillWidth(0.50f)
						[
							SNew(SSlider)
							.MinValue(500.0f).MaxValue(8000.0f).StepSize(100.0f)
							.Value_Lambda([this]() { const UIsrionClothEditorMode* M = GetClothMode(); return M ? float(M->Settings.MaxSimTriangles) : 3000.0f; })
							.OnValueChanged_Lambda([this](float V)
							{
								if (UIsrionClothEditorMode* M = GetClothMode())
								{
									M->Settings.MaxSimTriangles = FMath::Clamp(FMath::RoundToInt(V / 100.0f) * 100, 500, 8000);
								}
							})
							.OnMouseCaptureEnd_Lambda([this]()
							{
								if (UIsrionClothEditorMode* M = GetClothMode())
								{
									if (M->IsLivePreviewActive()) { M->SetLivePreview(true); }
								}
							})
						]
					]
				]
			]
		]

		// 3. Fabric Presets
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.0f, 0.0f, 0.0f, 6.0f)
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
			.Padding(8.0f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 5.0f)
				[
					MakeSectionTitle(LOCTEXT("PresetSection", "1. Пресет материала ткани"))
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SUniformGridPanel).SlotPadding(FMargin(2.0f))
					+ SUniformGridPanel::Slot(0, 0) [ MakePresetButton(EIsrionClothFabricPreset::Tulle) ]
					+ SUniformGridPanel::Slot(1, 0) [ MakePresetButton(EIsrionClothFabricPreset::LightCurtain) ]
					+ SUniformGridPanel::Slot(0, 1) [ MakePresetButton(EIsrionClothFabricPreset::HeavyCurtain) ]
					+ SUniformGridPanel::Slot(1, 1) [ MakePresetButton(EIsrionClothFabricPreset::LightClothing) ]
					+ SUniformGridPanel::Slot(0, 2) [ MakePresetButton(EIsrionClothFabricPreset::HeavyClothing) ]
					+ SUniformGridPanel::Slot(1, 2) [ MakePresetButton(EIsrionClothFabricPreset::Bedsheet) ]
					+ SUniformGridPanel::Slot(0, 3) [ MakePresetButton(EIsrionClothFabricPreset::HeavyBlanket) ]
					+ SUniformGridPanel::Slot(1, 3) [ MakePresetButton(EIsrionClothFabricPreset::BannerFlag) ]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 5.0f, 0.0f, 0.0f)
				[
					SNew(STextBlock)
					.Text(this, &FIsrionClothEditorToolkit::GetPresetSummaryText)
					.Font(FCoreStyle::GetDefaultFontStyle("Italic", 8.5f))
					.ColorAndOpacity(FLinearColor(0.72f, 0.78f, 0.86f))
					.AutoWrapText(true)
				]
			]
		]

		// 4. Fabric Weight & Simulation Strength Sliders
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.0f, 0.0f, 0.0f, 6.0f)
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
			.Padding(8.0f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
				[
					MakeSectionTitle(LOCTEXT("SlidersSection", "2. Вес ткани и сила симуляции"))
				]

				// Fabric Weight
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(0.45f).VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text_Lambda([this]()
						{
							const UIsrionClothEditorMode* M = GetClothMode();
							const int32 Pct = M ? FMath::RoundToInt(M->Settings.FabricWeight * 100.0f) : 50;
							return FText::FromString(FString::Printf(TEXT("Вес ткани (%d%%)"), Pct));
						})
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
					]
					+ SHorizontalBox::Slot().FillWidth(0.55f)
					[
						SNew(SSlider)
						.MinValue(0.0f).MaxValue(1.0f)
						.ToolTipText(LOCTEXT("FabricWeightTip", "0% = сверхлёгкая воздушная ткань; 50% = эталон пресета; 100% = тяжёлая плотная ткань."))
						.Value_Lambda([this]() { const UIsrionClothEditorMode* M = GetClothMode(); return M ? M->Settings.FabricWeight : 0.5f; })
						.OnValueChanged_Lambda([this](float V) { if (UIsrionClothEditorMode* M = GetClothMode()) { M->SetFabricWeight(V); } })
					]
				]

				// Simulation Strength
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(0.45f).VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text_Lambda([this]()
						{
							const UIsrionClothEditorMode* M = GetClothMode();
							const int32 Pct = M ? FMath::RoundToInt(M->Settings.SimulationStrength * 100.0f) : 100;
							return FText::FromString(FString::Printf(TEXT("Сила симуляции (%d%%)"), Pct));
						})
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
					]
					+ SHorizontalBox::Slot().FillWidth(0.55f)
					[
						SNew(SSlider)
						.MinValue(0.0f).MaxValue(1.0f)
						.ToolTipText(LOCTEXT("SimStrengthTip", "0% = статика без движения; 100% = полная свободная физика Chaos Cloth."))
						.Value_Lambda([this]() { const UIsrionClothEditorMode* M = GetClothMode(); return M ? M->Settings.SimulationStrength : 1.0f; })
						.OnValueChanged_Lambda([this](float V) { if (UIsrionClothEditorMode* M = GetClothMode()) { M->SetSimulationStrength(V); } })
					]
				]

				// Max Distance (cm)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(0.45f).VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text_Lambda([this]()
						{
							const UIsrionClothEditorMode* M = GetClothMode();
							const float Dist = M ? M->Settings.MaxDistanceCm : 65.0f;
							return FText::FromString(FString::Printf(TEXT("Макс. ход (%.0f см)"), Dist));
						})
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
					]
					+ SHorizontalBox::Slot().FillWidth(0.55f)
					[
						SNew(SSlider)
						.MinValue(5.0f).MaxValue(200.0f)
						.Value_Lambda([this]() { const UIsrionClothEditorMode* M = GetClothMode(); return M ? M->Settings.MaxDistanceCm : 65.0f; })
						.OnValueChanged_Lambda([this](float V) { if (UIsrionClothEditorMode* M = GetClothMode()) { M->SetMaxDistanceCm(V); } })
						.OnMouseCaptureEnd_Lambda([this]() { if (UIsrionClothEditorMode* M = GetClothMode()) { if (M->IsLivePreviewActive()) { M->SetLivePreview(true); } } })
					]
				]

				// Collision toggles
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f, 0.0f, 2.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(0.5f)
					[
						SNew(SCheckBox)
						.ToolTipText(LOCTEXT("CollideEnvTip", "Включает столкновение ткани со стенами, полом и статичными объектами уровня."))
						.IsChecked_Lambda([this]() { const UIsrionClothEditorMode* M = GetClothMode(); return (M && M->Settings.bCollideWithEnvironment) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
						.OnCheckStateChanged_Lambda([this](ECheckBoxState S) { if (UIsrionClothEditorMode* M = GetClothMode()) { M->Settings.bCollideWithEnvironment = (S == ECheckBoxState::Checked); M->PushLivePreviewPhysicsParams(); } })
						[
							SNew(STextBlock).Text(LOCTEXT("CollideEnv", "Коллизия с миром")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f))
						]
					]
					+ SHorizontalBox::Slot().FillWidth(0.5f)
					[
						SNew(SCheckBox)
						.ToolTipText(LOCTEXT("SelfColTip", "Включает столкновение складок ткани друг с другом (повышает нагрузку на CPU)."))
						.IsChecked_Lambda([this]() { const UIsrionClothEditorMode* M = GetClothMode(); return (M && M->Settings.bEnableSelfCollisions) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
						.OnCheckStateChanged_Lambda([this](ECheckBoxState S) { if (UIsrionClothEditorMode* M = GetClothMode()) { M->Settings.bEnableSelfCollisions = (S == ECheckBoxState::Checked); if (M->IsLivePreviewActive()) { M->SetLivePreview(true); } } })
						[
							SNew(STextBlock).Text(LOCTEXT("SelfCol", "Self-Collision")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f))
						]
					]
				]

				// Hide & Drape mode (conceal character behind cloth without clipping)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 3.0f, 0.0f, 2.0f)
				[
					SNew(SCheckBox)
					.ToolTipText(LOCTEXT("DrapeModeTip", "Режим укрытия (прятки за шторой): включает CCD от протыкания, повышает толщину коллизии, трение, итерации и запас растяжения, чтобы полотно плотно обволакивало персонажа и не пропускало его тело сквозь ткань."))
					.IsChecked_Lambda([this]() { const UIsrionClothEditorMode* M = GetClothMode(); return (M && M->Settings.bDrapeOverCharacters) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
					.OnCheckStateChanged_Lambda([this](ECheckBoxState S)
					{
						if (UIsrionClothEditorMode* M = GetClothMode())
						{
							M->Settings.bDrapeOverCharacters = (S == ECheckBoxState::Checked);
							M->PushLivePreviewPhysicsParams();
						}
					})
					[
						SNew(STextBlock).Text(LOCTEXT("DrapeModeLabel", "Обволакивать персонажа (укрытие)")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f))
					]
				]

				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f)
				[
					SNew(SHorizontalBox)
					.Visibility_Lambda([this]() { const UIsrionClothEditorMode* M = GetClothMode(); return (M && M->Settings.bDrapeOverCharacters) ? EVisibility::Visible : EVisibility::Collapsed; })
					+ SHorizontalBox::Slot().FillWidth(0.45f).VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text_Lambda([this]()
						{
							const UIsrionClothEditorMode* M = GetClothMode();
							return FText::FromString(FString::Printf(TEXT("Зазор укрытия (%.0f см)"), M ? M->Settings.DrapeClearanceCm : 4.0f));
						})
						.ToolTipText(LOCTEXT("DrapeClearanceTip", "Дополнительный защитный отступ гладкой оболочки от тела и головы персонажа в режиме укрытия (см)."))
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f))
					]
					+ SHorizontalBox::Slot().FillWidth(0.55f)
					[
						SNew(SSlider)
						.MinValue(1.0f).MaxValue(12.0f)
						.Value_Lambda([this]() { const UIsrionClothEditorMode* M = GetClothMode(); return M ? M->Settings.DrapeClearanceCm : 4.0f; })
						.OnValueChanged_Lambda([this](float V) { if (UIsrionClothEditorMode* M = GetClothMode()) { M->Settings.DrapeClearanceCm = V; } })
					]
				]

				// Custom simulation collision channel picker
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f, 0.0f, 2.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(0.45f).VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("SimColChannel", "Канал коллизии"))
						.ToolTipText(LOCTEXT("SimColChannelTip", "Основной объектный канал коллизии (включая кастомные из Project Settings -> Collision), объекты на котором будут взаимодействовать с тканью. Дополнительные каналы можно указать списком в DA_*_ClothProfile или компоненте UIsrionClothComponent."))
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f))
					]
					+ SHorizontalBox::Slot().FillWidth(0.55f)
					[
						SNew(SComboBox<TSharedPtr<ECollisionChannel>>)
						.OptionsSource(&CollisionChannelOptions)
						.ToolTipText(LOCTEXT("SimColChannelComboTip", "Выберите стандартный или кастомный канал коллизии для взаимодействия с тканью."))
						.OnGenerateWidget_Lambda([this](TSharedPtr<ECollisionChannel> Item)
						{
							return SNew(STextBlock)
								.Text(Item.IsValid() ? GetCollisionChannelLabel(*Item) : FText::GetEmpty())
								.Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f));
						})
						.OnSelectionChanged_Lambda([this](TSharedPtr<ECollisionChannel> NewSel, ESelectInfo::Type)
						{
							if (UIsrionClothEditorMode* M = GetClothMode(); M && NewSel.IsValid())
							{
								M->Settings.InteractionCollisionChannels.Reset();
								M->Settings.InteractionCollisionChannels.Add(*NewSel);
								if (*NewSel == ECC_Pawn)
								{
									M->Settings.InteractionCollisionChannels.AddUnique(ECC_PhysicsBody);
								}
							}
						})
						[
							SNew(STextBlock)
							.Text_Lambda([this]()
							{
								const UIsrionClothEditorMode* M = GetClothMode();
								const ECollisionChannel Cur = (M && M->Settings.InteractionCollisionChannels.Num() > 0)
									? M->Settings.InteractionCollisionChannels[0].GetValue()
									: ECC_Pawn;
								return GetCollisionChannelLabel(Cur);
							})
							.Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f))
						]
					]
				]

				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f, 0.0f, 0.0f)
				[
					SNew(STextBlock)
					.Text(this, &FIsrionClothEditorToolkit::GetDensityAndPhysicsText)
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 8))
					.ColorAndOpacity(FLinearColor(0.65f, 0.78f, 0.90f))
					.AutoWrapText(true)
				]
			]
		]

		// 5. Auto-Pinning Templates
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.0f, 0.0f, 0.0f, 6.0f)
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
			.Padding(8.0f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 5.0f)
				[
					MakeSectionTitle(LOCTEXT("AutoPinSection", "3. Авто-разметка закрепления"))
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SUniformGridPanel).SlotPadding(FMargin(2.0f))
					+ SUniformGridPanel::Slot(0, 0) [ MakePinModeButton(EIsrionClothPinMode::AutoByPreset) ]
					+ SUniformGridPanel::Slot(1, 0) [ MakePinModeButton(EIsrionClothPinMode::TopEdge) ]
					+ SUniformGridPanel::Slot(0, 1) [ MakePinModeButton(EIsrionClothPinMode::SurfaceCenter) ]
					+ SUniformGridPanel::Slot(1, 1) [ MakePinModeButton(EIsrionClothPinMode::ClothingTop) ]
					+ SUniformGridPanel::Slot(0, 2) [ MakePinModeButton(EIsrionClothPinMode::LeftEdge) ]
					+ SUniformGridPanel::Slot(1, 2) [ MakePinModeButton(EIsrionClothPinMode::RightEdge) ]
					+ SUniformGridPanel::Slot(0, 3) [ MakePinModeButton(EIsrionClothPinMode::OuterBorder) ]
					+ SUniformGridPanel::Slot(1, 3) [ MakePinModeButton(EIsrionClothPinMode::BottomEdge) ]
					+ SUniformGridPanel::Slot(0, 4) [ MakePinModeButton(EIsrionClothPinMode::AllFree) ]
					+ SUniformGridPanel::Slot(1, 4) [ MakePinModeButton(EIsrionClothPinMode::AllPinned) ]
				]

				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 5.0f, 0.0f, 0.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(0.45f).VAlign(VAlign_Center)
					[
						SNew(STextBlock).Text(LOCTEXT("PinBand", "Зона закрепления")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f))
					]
					+ SHorizontalBox::Slot().FillWidth(0.55f)
					[
						SNew(SSlider)
						.MinValue(0.01f).MaxValue(0.55f)
						.Value_Lambda([this]() { const UIsrionClothEditorMode* M = GetClothMode(); return M ? M->Settings.PinBandPercent : 0.08f; })
						.OnValueChanged_Lambda([this](float V) { if (UIsrionClothEditorMode* M = GetClothMode()) { M->Settings.PinBandPercent = V; } })
						.OnMouseCaptureEnd_Lambda([this]() { if (UIsrionClothEditorMode* M = GetClothMode()) { M->RecomputeAutoWeights(); } })
					]
				]

				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 3.0f, 0.0f, 0.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(0.45f).VAlign(VAlign_Center)
					[
						SNew(STextBlock).Text(LOCTEXT("TransBand", "Плавный переход")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f))
					]
					+ SHorizontalBox::Slot().FillWidth(0.55f)
					[
						SNew(SSlider)
						.MinValue(0.0f).MaxValue(0.50f)
						.Value_Lambda([this]() { const UIsrionClothEditorMode* M = GetClothMode(); return M ? M->Settings.TransitionBandPercent : 0.14f; })
						.OnValueChanged_Lambda([this](float V) { if (UIsrionClothEditorMode* M = GetClothMode()) { M->Settings.TransitionBandPercent = V; } })
						.OnMouseCaptureEnd_Lambda([this]() { if (UIsrionClothEditorMode* M = GetClothMode()) { M->RecomputeAutoWeights(); } })
					]
				]

				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 5.0f, 0.0f, 0.0f)
				[
					SNew(SButton)
					.HAlign(HAlign_Center)
					.ContentPadding(FMargin(4.0f, 4.0f))
					.OnClicked(this, &FIsrionClothEditorToolkit::OnClickRecomputeAutoWeights)
					[
						SNew(STextBlock).Text(LOCTEXT("RecomputeBtn", "Пересчитать авто-веса")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 8.5f))
					]
				]
			]
		]

		// 6. Weight Paint Brush
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.0f, 0.0f, 0.0f, 6.0f)
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
			.Padding(8.0f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 5.0f)
				[
					MakeSectionTitle(LOCTEXT("BrushSection", "4. Кисть ручной настройки весов"))
				]

				// Tool buttons
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 5.0f)
				[
					SNew(SUniformGridPanel).SlotPadding(FMargin(2.0f))
					+ SUniformGridPanel::Slot(0, 0) [ MakeBrushToolButton(EIsrionClothBrushTool::Paint, LOCTEXT("ToolPaint", "Кисть"), LOCTEXT("ToolPaintTip", "Рисовать вес (ЛКМ)")) ]
					+ SUniformGridPanel::Slot(1, 0) [ MakeBrushToolButton(EIsrionClothBrushTool::Smooth, LOCTEXT("ToolSmooth", "Сгладить"), LOCTEXT("ToolSmoothTip", "Сгладить переход (или Shift+ЛКМ)")) ]
					+ SUniformGridPanel::Slot(0, 1) [ MakeBrushToolButton(EIsrionClothBrushTool::PinErase, LOCTEXT("ToolPin", "Закрепить (0)"), LOCTEXT("ToolPinTip", "Жёстко закрепить область (или Ctrl+ЛКМ)")) ]
					+ SUniformGridPanel::Slot(1, 1) [ MakeBrushToolButton(EIsrionClothBrushTool::FillIsland, LOCTEXT("ToolFill", "Залить остров"), LOCTEXT("ToolFillTip", "Залить всю связанную часть меша значением кисти")) ]
				]

				// Quick Weight Value Pills
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f, 0.0f, 4.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 6.0f, 0.0f)
					[
						SNew(STextBlock).Text(LOCTEXT("QuickVal", "Вес:")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f))
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(1.0f) [ MakeQuickWeightPill(0.0f, LOCTEXT("W0", "0% (Pin)")) ]
					+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(1.0f) [ MakeQuickWeightPill(0.25f, LOCTEXT("W25", "25%")) ]
					+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(1.0f) [ MakeQuickWeightPill(0.50f, LOCTEXT("W50", "50%")) ]
					+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(1.0f) [ MakeQuickWeightPill(1.0f, LOCTEXT("W100", "100%")) ]
				]

				// Brush Radius
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(0.45f).VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text_Lambda([this]()
						{
							const UIsrionClothEditorMode* M = GetClothMode();
							return FText::FromString(FString::Printf(TEXT("Радиус (%.1f см)"), M ? M->BrushRadiusCm : 12.0f));
						})
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f))
					]
					+ SHorizontalBox::Slot().FillWidth(0.55f)
					[
						SNew(SSlider)
						.MinValue(0.5f).MaxValue(100.0f)
						.Value_Lambda([this]() { const UIsrionClothEditorMode* M = GetClothMode(); return M ? M->BrushRadiusCm : 12.0f; })
						.OnValueChanged_Lambda([this](float V) { if (UIsrionClothEditorMode* M = GetClothMode()) { M->BrushRadiusCm = V; M->InvalidateAssociatedViewports(); } })
					]
				]

				// Brush Strength
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(0.45f).VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text_Lambda([this]()
						{
							const UIsrionClothEditorMode* M = GetClothMode();
							return FText::FromString(FString::Printf(TEXT("Сила кисти (%d%%)"), M ? FMath::RoundToInt(M->BrushStrength * 100.0f) : 65));
						})
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f))
					]
					+ SHorizontalBox::Slot().FillWidth(0.55f)
					[
						SNew(SSlider)
						.MinValue(0.05f).MaxValue(1.0f)
						.Value_Lambda([this]() { const UIsrionClothEditorMode* M = GetClothMode(); return M ? M->BrushStrength : 0.65f; })
						.OnValueChanged_Lambda([this](float V) { if (UIsrionClothEditorMode* M = GetClothMode()) { M->BrushStrength = V; } })
					]
				]

				// Brush Falloff
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(0.45f).VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text_Lambda([this]()
						{
							const UIsrionClothEditorMode* M = GetClothMode();
							return FText::FromString(FString::Printf(TEXT("Мягкость края (%d%%)"), M ? FMath::RoundToInt(M->BrushFalloff * 100.0f) : 50));
						})
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f))
					]
					+ SHorizontalBox::Slot().FillWidth(0.55f)
					[
						SNew(SSlider)
						.MinValue(0.0f).MaxValue(1.0f)
						.Value_Lambda([this]() { const UIsrionClothEditorMode* M = GetClothMode(); return M ? M->BrushFalloff : 0.50f; })
						.OnValueChanged_Lambda([this](float V) { if (UIsrionClothEditorMode* M = GetClothMode()) { M->BrushFalloff = V; } })
					]
				]

				// Brush Target Weight
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(0.45f).VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text_Lambda([this]()
						{
							const UIsrionClothEditorMode* M = GetClothMode();
							return FText::FromString(FString::Printf(TEXT("Целевой вес (%d%%)"), M ? FMath::RoundToInt(M->BrushPaintValue * 100.0f) : 100));
						})
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f))
					]
					+ SHorizontalBox::Slot().FillWidth(0.55f)
					[
						SNew(SSlider)
						.MinValue(0.0f).MaxValue(1.0f)
						.Value_Lambda([this]() { const UIsrionClothEditorMode* M = GetClothMode(); return M ? M->BrushPaintValue : 1.0f; })
						.OnValueChanged_Lambda([this](float V) { if (UIsrionClothEditorMode* M = GetClothMode()) { M->BrushPaintValue = V; } })
					]
				]

				// Options checkboxes
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f, 0.0f, 2.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(0.5f)
					[
						SNew(SCheckBox)
						.IsChecked_Lambda([this]() { const UIsrionClothEditorMode* M = GetClothMode(); return (M && M->bGeodesicSurfaceOnly) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
						.OnCheckStateChanged_Lambda([this](ECheckBoxState S) { if (UIsrionClothEditorMode* M = GetClothMode()) { M->bGeodesicSurfaceOnly = (S == ECheckBoxState::Checked); } })
						[
							SNew(STextBlock).Text(LOCTEXT("GeoSurface", "Только поверхность")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f))
						]
					]
					+ SHorizontalBox::Slot().FillWidth(0.5f)
					[
						SNew(SCheckBox)
						.IsChecked_Lambda([this]() { const UIsrionClothEditorMode* M = GetClothMode(); return (M && M->bMirrorSymmetryX) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
						.OnCheckStateChanged_Lambda([this](ECheckBoxState S) { if (UIsrionClothEditorMode* M = GetClothMode()) { M->bMirrorSymmetryX = (S == ECheckBoxState::Checked); } })
						[
							SNew(STextBlock).Text(LOCTEXT("SymX", "Симметрия X")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f))
						]
					]
				]

				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f, 0.0f, 4.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(0.5f)
					[
						SNew(SCheckBox)
						.IsChecked_Lambda([this]() { const UIsrionClothEditorMode* M = GetClothMode(); return (M && M->bShowWeightHeatmap) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
						.OnCheckStateChanged_Lambda([this](ECheckBoxState S) { if (UIsrionClothEditorMode* M = GetClothMode()) { M->SetShowWeightHeatmap(S == ECheckBoxState::Checked); } })
						[
							SNew(STextBlock).Text(LOCTEXT("ShowHeatmap", "Карта весов")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f))
						]
					]
					+ SHorizontalBox::Slot().FillWidth(0.5f)
					[
						SNew(SCheckBox)
						.IsChecked_Lambda([this]() { const UIsrionClothEditorMode* M = GetClothMode(); return (M && M->bUseClassicGrayscaleMap) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
						.OnCheckStateChanged_Lambda([this](ECheckBoxState S) { if (UIsrionClothEditorMode* M = GetClothMode()) { M->SetUseClassicGrayscaleMap(S == ECheckBoxState::Checked); } })
						[
							SNew(STextBlock).Text(LOCTEXT("GrayscaleMap", "Ч/Б режим карты")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f))
						]
					]
				]

				// Action utility row
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(1.0f)
					[
						SNew(SButton).HAlign(HAlign_Center).ContentPadding(FMargin(3.0f, 3.0f))
						.IsEnabled_Lambda([this]() { const UIsrionClothEditorMode* M = GetClothMode(); return M && M->CanUndo(); })
						.OnClicked(this, &FIsrionClothEditorToolkit::OnClickUndo)
						[ SNew(STextBlock).Text(LOCTEXT("UndoBtn", "Undo")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f)) ]
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(1.0f)
					[
						SNew(SButton).HAlign(HAlign_Center).ContentPadding(FMargin(3.0f, 3.0f))
						.IsEnabled_Lambda([this]() { const UIsrionClothEditorMode* M = GetClothMode(); return M && M->CanRedo(); })
						.OnClicked(this, &FIsrionClothEditorToolkit::OnClickRedo)
						[ SNew(STextBlock).Text(LOCTEXT("RedoBtn", "Redo")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f)) ]
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(1.0f)
					[
						SNew(SButton).HAlign(HAlign_Center).ContentPadding(FMargin(3.0f, 3.0f))
						.OnClicked(this, &FIsrionClothEditorToolkit::OnClickSmoothAll)
						[ SNew(STextBlock).Text(LOCTEXT("SmoothAllBtn", "Сгладить")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f)) ]
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(1.0f)
					[
						SNew(SButton).HAlign(HAlign_Center).ContentPadding(FMargin(3.0f, 3.0f))
						.OnClicked(this, &FIsrionClothEditorToolkit::OnClickInvertAll)
						[ SNew(STextBlock).Text(LOCTEXT("InvertBtn", "Инверт")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f)) ]
					]
				]

				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f, 0.0f, 0.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(0.5f).Padding(1.0f)
					[
						SNew(SButton).HAlign(HAlign_Center).ContentPadding(FMargin(4.0f, 3.0f))
						.OnClicked(this, &FIsrionClothEditorToolkit::OnClickSaveMarkup)
						[ SNew(STextBlock).Text(LOCTEXT("SaveJson", "Сохранить JSON")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f)) ]
					]
					+ SHorizontalBox::Slot().FillWidth(0.5f).Padding(1.0f)
					[
						SNew(SButton).HAlign(HAlign_Center).ContentPadding(FMargin(4.0f, 3.0f))
						.IsEnabled_Lambda([this]() { const UIsrionClothEditorMode* M = GetClothMode(); return M && M->HasSavedMarkup(); })
						.OnClicked(this, &FIsrionClothEditorToolkit::OnClickLoadMarkup)
						[ SNew(STextBlock).Text(LOCTEXT("LoadJson", "Загрузить JSON")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f)) ]
					]
				]
			]
		]

		// 7. Export & Place in Level
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
			.Padding(8.0f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 4.0f)
				[
					SNew(SButton)
					.HAlign(HAlign_Center)
					.ContentPadding(FMargin(8.0f, 8.0f))
					.ButtonColorAndOpacity(FLinearColor(0.14f, 0.58f, 0.30f, 1.0f))
					.OnClicked(this, &FIsrionClothEditorToolkit::OnClickGenerateCloth)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("GenerateClothBtn", "Сгенерировать Cloth Asset (SKM + Chaos Cloth)"))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9.5f))
						.ColorAndOpacity(FLinearColor::White)
					]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SButton)
					.HAlign(HAlign_Center)
					.ContentPadding(FMargin(6.0f, 5.0f))
					.ToolTipText(LOCTEXT("PlaceLevelBtnTip", "Спавнит готовый AIsrionClothActor с текущими настройками пресета, канала коллизии и режима укрытия на активном уровне."))
					.OnClicked(this, &FIsrionClothEditorToolkit::OnClickPlaceInLevel)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("PlaceLevelBtn", "Поместить Cloth Actor на активную сцену"))
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 6.0f, 0.0f, 0.0f)
				[
					SNew(SButton)
					.HAlign(HAlign_Center)
					.ContentPadding(FMargin(6.0f, 4.0f))
					.ToolTipText(LOCTEXT("UpdateGitBtnTip", "Проверяет наличие нового релиза IsrionCloth в GitHub Releases (https://github.com/Mmitekk/IsrionCloth/releases) и скачивает обновление с простановкой версии в IsrionCloth.uplugin."))
					.OnClicked(this, &FIsrionClothEditorToolkit::OnClickUpdateFromGitHub)
					[
						SNew(STextBlock)
						.Text_Lambda([]()
						{
							const FString DiskVer = FIsrionClothGitUpdater::GetLocalPluginVersion();
							if (FIsrionClothGitUpdater::IsUpdatePendingRestart())
							{
								return FText::FromString(FString::Printf(TEXT("Обновлено до v%s (перезапустите UE Editor)"), *DiskVer));
							}
							return FText::FromString(FString::Printf(TEXT("Обновить плагин с GitHub (v%s)"), *DiskVer));
						})
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 8.5f))
						.ColorAndOpacity_Lambda([]()
						{
							return FIsrionClothGitUpdater::IsUpdatePendingRestart()
								? FLinearColor(0.45f, 0.95f, 0.55f)
								: FLinearColor(0.65f, 0.85f, 1.0f);
						})
					]
				]
			]
		]
	];
}

#undef LOCTEXT_NAMESPACE
