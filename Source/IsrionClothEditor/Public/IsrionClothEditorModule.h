// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

DECLARE_LOG_CATEGORY_EXTERN(LogIsrionClothEditor, Log, All);

class FIsrionClothEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	void RegisterContentBrowserExtensions();
	void RegisterStaticMeshEditorToolbarExtension();
	void UnregisterStaticMeshEditorToolbarExtension();
	void ExtendStaticMeshEditorToolbar();

private:
	FDelegateHandle ContentBrowserExtenderHandle;
	FDelegateHandle ToolMenusStartupCallbackHandle;
	FDelegateHandle StaticMeshToolbarExtenderHandle;
};
