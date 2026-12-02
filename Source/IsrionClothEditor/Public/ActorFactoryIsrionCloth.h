// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ActorFactories/ActorFactory.h"
#include "ActorFactoryIsrionCloth.generated.h"

/**
 * Enables dragging a UIsrionClothProfileAsset (DA_*_ClothProfile) directly from the
 * Content Browser into the Level Viewport to spawn a ready-to-simulate AIsrionClothActor
 * with automatic Character collision, wind, and saved fabric settings.
 */
UCLASS()
class ISRIONCLOTHEDITOR_API UActorFactoryIsrionCloth : public UActorFactory
{
	GENERATED_BODY()

public:
	UActorFactoryIsrionCloth();

	virtual bool CanCreateActorFrom(const FAssetData& AssetData, FText& OutErrorMsg) override;
	virtual void PostSpawnActor(UObject* Asset, AActor* NewActor) override;
};
