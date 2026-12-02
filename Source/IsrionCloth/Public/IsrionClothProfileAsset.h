// Copyright (c) 2026 Isrion Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "IsrionClothDataTypes.h"
#include "IsrionClothProfileAsset.generated.h"

class UStaticMesh;
class USkeletalMesh;

// Профиль ткани (DataAsset): хранит пресет, настройки коллизии/укрытия, карту весов
// и ссылку на сгенерированный SkeletalMesh. Можно перетаскивать прямо на сцену.
UCLASS(BlueprintType, meta = (DisplayName = "Профиль ткани (Isrion Cloth Profile)", ToolTip = "Паспорт ткани IsrionCloth: хранит ссылку на сгенерированный SkeletalMesh, пресет, ползунки, каналы коллизии и карту весов. Перетащите на сцену для мгновенного спавна AIsrionClothActor."))
class ISRIONCLOTH_API UIsrionClothProfileAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Isrion Cloth", meta = (DisplayName = "Исходный StaticMesh", ToolTip = "Ссылка на исходный статический меш, из которого была сгенерирована симулируемая ткань."))
	TSoftObjectPtr<UStaticMesh> SourceStaticMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Isrion Cloth", meta = (DisplayName = "Сгенерированный SkeletalMesh", ToolTip = "Скелетная сетка (SKM_*_Cloth) с привязанным нативным Chaos Cloth, автоматически назначаемая компоненту ткани."))
	TSoftObjectPtr<USkeletalMesh> GeneratedSkeletalMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Isrion Cloth", meta = (DisplayName = "Настройки симуляции и коллизии", ToolTip = "Полный набор параметров ткани: пресет, вес, сила симуляции, каналы коллизии, режим укрытия персонажа и бюджеты сетки."))
	FIsrionClothSettings Settings;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Isrion Cloth", meta = (DisplayName = "Нормализованные веса вершин (0..1)", ToolTip = "Сохранённая карта подвижности вершин (0.0 = закреплено, 1.0 = максимально свободно) в порядке вершин исходного меша."))
	TArray<float> NormalizedVertexWeights;
};
