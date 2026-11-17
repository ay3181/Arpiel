#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "Arpiel/Gameplay/APProgression.h"
#include "Arpiel/Item/APItemTypes.h"
// Equipment rows live in their own headers; included here so existing includes keep working.
#include "Arpiel/Item/APEquipmentItemRow.h"
#include "Arpiel/Item/APEquipmentEnhancementRow.h"
#include "APItemTableRows.generated.h"

UENUM(BlueprintType)
enum class EAPConsumableEffectType : uint8
{
	Health UMETA(DisplayName = "Health"),
	Mana UMETA(DisplayName = "Mana")
};

/**
 * A stackable consumable definition. One table row represents one usable item.
 * Import Reference/ItemDataTables/DT_Consumable.csv with this row structure and link an item to its row with
 * UAPItemDataAsset::ConsumableRow. Items with the same EffectType share a quickslot cooldown unless the data asset
 * sets ConsumableCooldownGroup.
 */
USTRUCT(BlueprintType)
struct ARPIEL_API FAPConsumableItemRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Consumable")
	EAPConsumableEffectType EffectType = EAPConsumableEffectType::Health;

	/** Flat amount restored to the stat chosen by EffectType. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Consumable", meta = (ClampMin = "1"))
	float RecoveryAmount = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "0"))
	int32 SellPrice = 0;

	/** Soft reference, e.g. /Game/Arpiel/Blueprints/UI/Image/Icon/Consumable/HP_Onigiri.HP_Onigiri */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TSoftObjectPtr<UTexture2D> Icon;

	float GetHealthRestoreAmount() const { return EffectType == EAPConsumableEffectType::Health ? RecoveryAmount : 0.0f; }
	float GetManaRestoreAmount() const { return EffectType == EAPConsumableEffectType::Mana ? RecoveryAmount : 0.0f; }
	/** Default shared-cooldown group: every HP item shares one cooldown, every MP item another. */
	FName GetDefaultCooldownGroup() const { return EffectType == EAPConsumableEffectType::Health ? FName(TEXT("Health")) : FName(TEXT("Mana")); }
};
