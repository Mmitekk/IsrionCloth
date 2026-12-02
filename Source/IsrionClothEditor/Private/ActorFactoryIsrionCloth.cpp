// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#include "ActorFactoryIsrionCloth.h"
#include "IsrionClothActor.h"
#include "IsrionClothComponent.h"
#include "IsrionClothProfileAsset.h"
#include "AssetRegistry/AssetData.h"

#define LOCTEXT_NAMESPACE "ActorFactoryIsrionCloth"

UActorFactoryIsrionCloth::UActorFactoryIsrionCloth()
{
	DisplayName = LOCTEXT("IsrionClothActorDisplayName", "Isrion Cloth Actor");
	NewActorClass = AIsrionClothActor::StaticClass();
}

bool UActorFactoryIsrionCloth::CanCreateActorFrom(const FAssetData& AssetData, FText& OutErrorMsg)
{
	if (AssetData.IsValid() && AssetData.IsInstanceOf(UIsrionClothProfileAsset::StaticClass()))
	{
		return true;
	}
	return false;
}

void UActorFactoryIsrionCloth::PostSpawnActor(UObject* Asset, AActor* NewActor)
{
	Super::PostSpawnActor(Asset, NewActor);

	UIsrionClothProfileAsset* Profile = Cast<UIsrionClothProfileAsset>(Asset);
	AIsrionClothActor* ClothActor = Cast<AIsrionClothActor>(NewActor);
	if (Profile && ClothActor && ClothActor->ClothComponent)
	{
		ClothActor->ClothComponent->LoadFromProfile(Profile, true);
		ClothActor->SetActorLabel(Profile->GetName().Replace(TEXT("DA_"), TEXT("")));
	}
}

#undef LOCTEXT_NAMESPACE
