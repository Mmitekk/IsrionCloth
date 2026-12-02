// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#include "IsrionClothActor.h"
#include "IsrionClothComponent.h"

AIsrionClothActor::AIsrionClothActor()
{
	PrimaryActorTick.bCanEverTick = false;

	ClothComponent = CreateDefaultSubobject<UIsrionClothComponent>(TEXT("ClothComponent"));
	RootComponent = ClothComponent;
}
