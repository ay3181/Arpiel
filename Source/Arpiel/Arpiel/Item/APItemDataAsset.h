#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Arpiel/Item/APItemTypes.h"
#include "APItemDataAsset.generated.h"

/** Static item definition. Create one data asset per item type. */
UCLASS(BlueprintType)
class ARPIEL_API UAPItemDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item") FText DisplayName;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item") EAPItemCategory Category = EAPItemCategory::Miscellaneous;
	/** Only used when Category is Equipment. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (EditCondition = "Category == EAPItemCategory::Equipment")) EAPEquipmentSlot EquipmentSlot = EAPEquipmentSlot::Weapon;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item") TObjectPtr<UTexture2D> Icon = nullptr;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "0")) int32 SellPrice = 0;
	UFUNCTION(BlueprintPure, Category = "Item") int32 GetMaxStackSize() const;
	UFUNCTION(BlueprintPure, Category = "Item") bool IsEquipment() const { return Category == EAPItemCategory::Equipment; }
};
