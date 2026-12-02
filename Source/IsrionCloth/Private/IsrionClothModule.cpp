// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#include "IsrionClothModule.h"

DEFINE_LOG_CATEGORY(LogIsrionCloth);

void FIsrionClothModule::StartupModule()
{
	UE_LOG(LogIsrionCloth, Log, TEXT("[IsrionCloth] Runtime Module Started"));
}

void FIsrionClothModule::ShutdownModule()
{
	UE_LOG(LogIsrionCloth, Log, TEXT("[IsrionCloth] Runtime Module Shutdown"));
}

IMPLEMENT_MODULE(FIsrionClothModule, IsrionCloth)
