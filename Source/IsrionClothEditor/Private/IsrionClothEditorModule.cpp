// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#include "IsrionClothEditorModule.h"
#include "IsrionClothEditorMode.h"
#include "IsrionClothAssetFactory.h"
#include "IsrionClothDataTypes.h"
#include "ContentBrowserModule.h"
#include "ContentBrowserDelegates.h"
#include "EditorModeManager.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Editor.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "IStaticMeshEditor.h"
#include "StaticMeshEditorModule.h"
#include "ToolMenus.h"
#include "Toolkits/AssetEditorToolkit.h"
#include "Toolkits/AssetEditorToolkitMenuContext.h"
#include "Styling/AppStyle.h"

#define LOCTEXT_NAMESPACE "FIsrionClothEditorModule"

DEFINE_LOG_CATEGORY(LogIsrionClothEditor);

void FIsrionClothEditorModule::StartupModule()
{
	UE_LOG(LogTemp, Log, TEXT("[IsrionClothEditor] Editor Module Started"));
	RegisterContentBrowserExtensions();
	RegisterStaticMeshEditorToolbarExtension();
}

void FIsrionClothEditorModule::ShutdownModule()
{
	UnregisterStaticMeshEditorToolbarExtension();

	if (GEditor && GLevelEditorModeTools().IsModeActive(UIsrionClothEditorMode::ModeID))
	{
		GLevelEditorModeTools().DeactivateMode(UIsrionClothEditorMode::ModeID);
	}

	if (FModuleManager::Get().IsModuleLoaded("ContentBrowser"))
	{
		FContentBrowserModule& ContentBrowserModule = FModuleManager::GetModuleChecked<FContentBrowserModule>("ContentBrowser");
		ContentBrowserModule.GetAllAssetViewContextMenuExtenders().RemoveAll([this](const FContentBrowserMenuExtender_SelectedAssets& Delegate)
		{
			return Delegate.GetHandle() == ContentBrowserExtenderHandle;
		});
	}

	UE_LOG(LogTemp, Log, TEXT("[IsrionClothEditor] Editor Module Shutdown"));
}

void FIsrionClothEditorModule::RegisterStaticMeshEditorToolbarExtension()
{
	ToolMenusStartupCallbackHandle = UToolMenus::RegisterStartupCallback(
		FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FIsrionClothEditorModule::ExtendStaticMeshEditorToolbar)
	);

	if (UToolMenus::Get()->IsMenuRegistered("AssetEditor.StaticMeshEditor.ToolBar"))
	{
		ExtendStaticMeshEditorToolbar();
	}

	if (FModuleManager::Get().IsModuleLoaded("StaticMeshEditor"))
	{
		IStaticMeshEditorModule& StaticMeshEditorModule = FModuleManager::GetModuleChecked<IStaticMeshEditorModule>("StaticMeshEditor");
		IStaticMeshEditorModule::FStaticMeshEditorToolbarExtender ExtenderDelegate =
			IStaticMeshEditorModule::FStaticMeshEditorToolbarExtender::CreateLambda(
				[](const TSharedRef<FUICommandList> CommandList, TSharedRef<IStaticMeshEditor> StaticMeshEditor)
				{
					TSharedRef<FExtender> Extender = MakeShared<FExtender>();
					Extender->AddToolBarExtension(
						"Asset",
						EExtensionHook::After,
						CommandList,
						FToolBarExtensionDelegate::CreateLambda([WeakEditor = TWeakPtr<IStaticMeshEditor>(StaticMeshEditor)](FToolBarBuilder& ToolbarBuilder)
						{
							ToolbarBuilder.AddToolBarButton(
								FUIAction(
									FExecuteAction::CreateLambda([WeakEditor]()
									{
										TSharedPtr<IStaticMeshEditor> Editor = WeakEditor.Pin();
										if (!Editor.IsValid())
										{
											return;
										}
										FEditorModeTools& ModeTools = Editor->GetEditorModeManager();
										if (ModeTools.IsModeActive(UIsrionClothEditorMode::ModeID))
										{
											ModeTools.DeactivateMode(UIsrionClothEditorMode::ModeID);
										}
										else
										{
											ModeTools.ActivateMode(UIsrionClothEditorMode::ModeID);
											if (UIsrionClothEditorMode* Mode = Cast<UIsrionClothEditorMode>(ModeTools.GetActiveScriptableMode(UIsrionClothEditorMode::ModeID)))
											{
												UStaticMesh* TargetSM = Editor->GetStaticMesh();
												if (Mode->GetTargetMesh() != TargetSM)
												{
													Mode->SetTargetMesh(TargetSM);
												}
											}
										}
									}),
									FCanExecuteAction(),
									FIsActionChecked::CreateLambda([WeakEditor]()
									{
										TSharedPtr<IStaticMeshEditor> Editor = WeakEditor.Pin();
										return Editor.IsValid() && Editor->GetEditorModeManager().IsModeActive(UIsrionClothEditorMode::ModeID);
									})
								),
								NAME_None,
								LOCTEXT("ClothToolbarBtn", "Isrion Cloth"),
								LOCTEXT("ClothToolbarBtnTooltip", "Открыть режим Isrion Cloth (пресеты ткани, кисть весов, Live Preview)"),
								FSlateIcon(FAppStyle::GetAppStyleSetName(), "ClassIcon.ClothingAssetBase"),
								EUserInterfaceActionType::ToggleButton
							);
						})
					);
					return Extender;
				}
			);

		StaticMeshToolbarExtenderHandle = ExtenderDelegate.GetHandle();
		StaticMeshEditorModule.GetAllStaticMeshEditorToolbarExtenders().Add(ExtenderDelegate);
	}
}

void FIsrionClothEditorModule::UnregisterStaticMeshEditorToolbarExtension()
{
	if (ToolMenusStartupCallbackHandle.IsValid())
	{
		UToolMenus::UnRegisterStartupCallback(ToolMenusStartupCallbackHandle);
		ToolMenusStartupCallbackHandle.Reset();
	}

	if (FModuleManager::Get().IsModuleLoaded("StaticMeshEditor") && StaticMeshToolbarExtenderHandle.IsValid())
	{
		IStaticMeshEditorModule& StaticMeshEditorModule = FModuleManager::GetModuleChecked<IStaticMeshEditorModule>("StaticMeshEditor");
		StaticMeshEditorModule.GetAllStaticMeshEditorToolbarExtenders().RemoveAll([this](const IStaticMeshEditorModule::FStaticMeshEditorToolbarExtender& Delegate)
		{
			return Delegate.GetHandle() == StaticMeshToolbarExtenderHandle;
		});
		StaticMeshToolbarExtenderHandle.Reset();
	}
}

void FIsrionClothEditorModule::ExtendStaticMeshEditorToolbar()
{
	UToolMenu* ToolBar = UToolMenus::Get()->ExtendMenu("AssetEditor.StaticMeshEditor.ToolBar");
	if (!ToolBar)
	{
		return;
	}

	FToolMenuSection& Section = ToolBar->FindOrAddSection("IsrionClothSection", LOCTEXT("IsrionClothSection", "Isrion Cloth"));

	FToolUIAction ToolUIAction;
	ToolUIAction.ExecuteAction = FToolMenuExecuteAction::CreateLambda([](const FToolMenuContext& Context)
	{
		if (const UAssetEditorToolkitMenuContext* MenuContext = Context.FindContext<UAssetEditorToolkitMenuContext>())
		{
			if (TSharedPtr<FAssetEditorToolkit> Toolkit = MenuContext->Toolkit.Pin())
			{
				FEditorModeTools& ModeTools = Toolkit->GetEditorModeManager();
				if (ModeTools.IsModeActive(UIsrionClothEditorMode::ModeID))
				{
					ModeTools.DeactivateMode(UIsrionClothEditorMode::ModeID);
				}
				else
				{
					ModeTools.ActivateMode(UIsrionClothEditorMode::ModeID);
					if (UIsrionClothEditorMode* Mode = Cast<UIsrionClothEditorMode>(ModeTools.GetActiveScriptableMode(UIsrionClothEditorMode::ModeID)))
					{
						TArray<UObject*> EditingObjects = MenuContext->GetEditingObjects();
						if (EditingObjects.Num() > 0 && EditingObjects[0])
						{
							if (UStaticMesh* TargetSM = Cast<UStaticMesh>(EditingObjects[0]))
							{
								if (Mode->GetTargetMesh() != TargetSM)
								{
									Mode->SetTargetMesh(TargetSM);
								}
							}
						}
					}
				}
			}
		}
	});

	ToolUIAction.GetActionCheckState = FToolMenuGetActionCheckState::CreateLambda([](const FToolMenuContext& Context) -> ECheckBoxState
	{
		if (const UAssetEditorToolkitMenuContext* MenuContext = Context.FindContext<UAssetEditorToolkitMenuContext>())
		{
			if (TSharedPtr<FAssetEditorToolkit> Toolkit = MenuContext->Toolkit.Pin())
			{
				return Toolkit->GetEditorModeManager().IsModeActive(UIsrionClothEditorMode::ModeID)
					? ECheckBoxState::Checked
					: ECheckBoxState::Unchecked;
			}
		}
		return ECheckBoxState::Unchecked;
	});

	FToolMenuEntry Entry = FToolMenuEntry::InitToolBarButton(
		"IsrionClothModeToggle",
		FToolUIActionChoice(ToolUIAction),
		LOCTEXT("ClothToolbarBtn", "Isrion Cloth"),
		LOCTEXT("ClothToolbarBtnTooltip", "Переключить режим Isrion Cloth для настройки физики ткани, весов и Live Preview"),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "ClassIcon.ClothingAssetBase"),
		EUserInterfaceActionType::ToggleButton
	);

	Section.AddEntry(Entry);
}

void FIsrionClothEditorModule::RegisterContentBrowserExtensions()
{
	if (!FModuleManager::Get().IsModuleLoaded("ContentBrowser"))
	{
		return;
	}

	FContentBrowserModule& ContentBrowserModule = FModuleManager::LoadModuleChecked<FContentBrowserModule>("ContentBrowser");
	TArray<FContentBrowserMenuExtender_SelectedAssets>& CBMenuExtenders = ContentBrowserModule.GetAllAssetViewContextMenuExtenders();

	FContentBrowserMenuExtender_SelectedAssets MenuExtenderDelegate = FContentBrowserMenuExtender_SelectedAssets::CreateLambda([](const TArray<FAssetData>& SelectedAssets)
	{
		TSharedRef<FExtender> Extender = MakeShared<FExtender>();

		TArray<UStaticMesh*> SelectedMeshes;
		for (const FAssetData& AssetData : SelectedAssets)
		{
			if (AssetData.AssetClassPath == UStaticMesh::StaticClass()->GetClassPathName())
			{
				if (UStaticMesh* Mesh = Cast<UStaticMesh>(AssetData.GetAsset()))
				{
					SelectedMeshes.Add(Mesh);
				}
			}
		}

		if (SelectedMeshes.Num() > 0)
		{
			Extender->AddMenuExtension(
				"CommonAssetActions",
				EExtensionHook::After,
				nullptr,
				FMenuExtensionDelegate::CreateLambda([SelectedMeshes](FMenuBuilder& MenuBuilder)
				{
					MenuBuilder.BeginSection("IsrionCloth", LOCTEXT("IsrionClothSection", "Isrion Cloth"));
					{
						MenuBuilder.AddMenuEntry(
							LOCTEXT("EditClothLabel", "Isrion Cloth — Редактировать ткань"),
							LOCTEXT("EditClothTooltip", "Открыть меш в Static Mesh Editor в режиме Isrion Cloth для настройки пресета, весов кистью и Live Preview"),
							FSlateIcon(FAppStyle::GetAppStyleSetName(), "ClassIcon.ClothingAssetBase"),
							FUIAction(FExecuteAction::CreateLambda([SelectedMeshes]()
							{
								if (SelectedMeshes.Num() == 0 || !SelectedMeshes[0] || !GEditor)
								{
									return;
								}
								UStaticMesh* TargetMesh = SelectedMeshes[0];
								if (UAssetEditorSubsystem* AssetEditorSubsystem = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>())
								{
									AssetEditorSubsystem->OpenEditorForAsset(TargetMesh);
									if (IAssetEditorInstance* AssetEditor = AssetEditorSubsystem->FindEditorForAsset(TargetMesh, false))
									{
										FAssetEditorToolkit* Toolkit = static_cast<FAssetEditorToolkit*>(AssetEditor);
										FEditorModeTools& ModeTools = Toolkit->GetEditorModeManager();
										if (!ModeTools.IsModeActive(UIsrionClothEditorMode::ModeID))
										{
											ModeTools.ActivateMode(UIsrionClothEditorMode::ModeID);
										}
										if (UIsrionClothEditorMode* Mode = Cast<UIsrionClothEditorMode>(ModeTools.GetActiveScriptableMode(UIsrionClothEditorMode::ModeID)))
										{
											if (Mode->GetTargetMesh() != TargetMesh)
											{
												Mode->SetTargetMesh(TargetMesh);
											}
										}
									}
								}
							}))
						);

						MenuBuilder.AddMenuEntry(
							LOCTEXT("QuickClothLabel", "Isrion Cloth — Быстрая авто-ткань (1-Click)"),
							LOCTEXT("QuickClothTooltip", "Автоматически проанализировать сетку, рассчитать веса по имени/форме и создать SKM + Chaos Cloth"),
							FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.PlusCircle"),
							FUIAction(FExecuteAction::CreateLambda([SelectedMeshes]()
							{
								if (SelectedMeshes.Num() == 0 || !SelectedMeshes[0])
								{
									return;
								}
								UStaticMesh* TargetMesh = SelectedMeshes[0];

								FIsrionClothSettings Settings;
								const FString Name = TargetMesh->GetName();
								if (Name.Contains(TEXT("tulle"), ESearchCase::IgnoreCase) || Name.Contains(TEXT("veil"), ESearchCase::IgnoreCase))
								{
									Settings.FabricPreset = EIsrionClothFabricPreset::Tulle;
								}
								else if (Name.Contains(TEXT("blanket"), ESearchCase::IgnoreCase) || Name.Contains(TEXT("quilt"), ESearchCase::IgnoreCase))
								{
									Settings.FabricPreset = EIsrionClothFabricPreset::HeavyBlanket;
								}
								else if (Name.Contains(TEXT("sheet"), ESearchCase::IgnoreCase) || Name.Contains(TEXT("tablecloth"), ESearchCase::IgnoreCase))
								{
									Settings.FabricPreset = EIsrionClothFabricPreset::Bedsheet;
								}
								else if (Name.Contains(TEXT("flag"), ESearchCase::IgnoreCase) || Name.Contains(TEXT("banner"), ESearchCase::IgnoreCase))
								{
									Settings.FabricPreset = EIsrionClothFabricPreset::BannerFlag;
								}
								else if (Name.Contains(TEXT("coat"), ESearchCase::IgnoreCase) || Name.Contains(TEXT("cape"), ESearchCase::IgnoreCase) || Name.Contains(TEXT("dress"), ESearchCase::IgnoreCase))
								{
									Settings.FabricPreset = EIsrionClothFabricPreset::LightClothing;
								}

								FString Msg;
								USkeletalMesh* CreatedSKM = nullptr;
								const bool bOk = UIsrionClothAssetFactory::ExecuteClothGenerationPipeline(
									TargetMesh, Settings, nullptr, Msg, &CreatedSKM);

								FNotificationInfo FinishInfo(FText::FromString(Msg));
								FinishInfo.ExpireDuration = 5.5f;
								if (bOk)
								{
									FinishInfo.Image = FAppStyle::GetBrush("Icons.SuccessWithColor");
									FSlateNotificationManager::Get().AddNotification(FinishInfo);
									if (CreatedSKM && GEditor)
									{
										TArray<UObject*> SyncObjs = { CreatedSKM };
										GEditor->SyncBrowserToObjects(SyncObjs);
									}
								}
								else
								{
									TSharedPtr<SNotificationItem> Item = FSlateNotificationManager::Get().AddNotification(FinishInfo);
									if (Item.IsValid())
									{
										Item->SetCompletionState(SNotificationItem::CS_Fail);
									}
								}
							}))
						);
					}
					MenuBuilder.EndSection();
				})
			);
		}

		return Extender;
	});

	ContentBrowserExtenderHandle = MenuExtenderDelegate.GetHandle();
	CBMenuExtenders.Add(MenuExtenderDelegate);
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FIsrionClothEditorModule, IsrionClothEditor)
