// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IsrionClothActor.generated.h"

class UIsrionClothComponent;

// Готовый актор ткани для размещения на уровне (шторы, тюль, покрывала, флаги).
UCLASS(Blueprintable, meta = (DisplayName = "Актор ткани (Isrion Cloth Actor)", ToolTip = "Готовый актор сцены с компонентом UIsrionClothComponent — поддерживает пресеты тканей, ветер, кастомные каналы коллизии и режим укрытия персонажа."))
class ISRIONCLOTH_API AIsrionClothActor : public AActor
{
	GENERATED_BODY()

public:
	AIsrionClothActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Isrion Cloth", meta = (DisplayName = "Компонент ткани", ToolTip = "Основной компонент симуляции Chaos Cloth со всеми настройками пресета, веса, ветра и коллизий."))
	TObjectPtr<UIsrionClothComponent> ClothComponent;
};
