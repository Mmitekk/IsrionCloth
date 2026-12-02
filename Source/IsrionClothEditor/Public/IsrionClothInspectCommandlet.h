// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "IsrionClothInspectCommandlet.generated.h"

/**
 * Automated verification commandlet for IsrionCloth:
 * tests presets, weight scaling, mesh analyzer, Chaos Cloth asset binding, and runtime component ticking.
 * Usage: UnrealEditor-Cmd.exe KingdomOfIsrion.uproject -run=IsrionClothInspect -unattended -nop4 -nosplash -NullRHI
 */
UCLASS()
class UIsrionClothInspectCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UIsrionClothInspectCommandlet();
	virtual int32 Main(const FString& Params) override;
};
