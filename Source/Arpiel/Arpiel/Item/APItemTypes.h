#pragma once

#include "CoreMinimal.h"
#include "APItemTypes.generated.h"

class UAPItemDataAsset;

UENUM(BlueprintType)
enum class EAPItemCategory : uint8 { Equipment, Consumable, Material, Quest, Miscellaneous };

UENUM(BlueprintType)
enum class EAPEquipmentSlot : uint8 { Weapon, Head, UpperBody, LowerBody, Shoes, Accessory };

/** One occupied inventory or equipment slot. An empty slot has a null Item. */
USTRUCT(BlueprintType)
struct ARPIEL_API FAPItemSlot
{
	GENERATED_BODY()
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Item") TObjectPtr<UAPItemDataAsset> Item = nullptr;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "0")) int32 Quantity = 0;
	bool IsEmpty() const { return Item == nullptr || Quantity <= 0; }
	void Clear() { Item = nullptr; Quantity = 0; }
};
