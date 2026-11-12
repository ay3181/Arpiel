#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Arpiel/Item/APItemTypes.h"
#include "APInventoryComponent.generated.h"

class UAPItemDataAsset;

/** Five independent inventory tabs. Every tab begins with 20 available slots. */
UCLASS(ClassGroup = (RPG), BlueprintType, meta = (BlueprintSpawnableComponent))
class ARPIEL_API UAPInventoryComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UAPInventoryComponent();
	UFUNCTION(BlueprintPure, Category = "Inventory") int32 GetSlotCapacity(EAPItemCategory Category) const;
	UFUNCTION(BlueprintPure, Category = "Inventory") int32 GetUsedSlotCount(EAPItemCategory Category) const;
	UFUNCTION(BlueprintPure, Category = "Inventory") FAPItemSlot GetSlot(EAPItemCategory Category, int32 SlotIndex) const;
	UFUNCTION(BlueprintCallable, Category = "Inventory") bool ExpandTab(EAPItemCategory Category, int32 AdditionalSlots);
	/** Adds as many items as possible. OutAddedQuantity reports partial adds when the tab is full. */
	UFUNCTION(BlueprintCallable, Category = "Inventory") bool AddItem(UAPItemDataAsset* Item, int32 Quantity, int32& OutAddedQuantity);
	UFUNCTION(BlueprintCallable, Category = "Inventory") bool RemoveItemAt(EAPItemCategory Category, int32 SlotIndex, int32 Quantity = 1);
	/** Complete tab snapshot used by UAPGameInstance while changing maps. */
	void GetAllSlots(TArray<FAPItemSlot>& OutEquipment, TArray<FAPItemSlot>& OutConsumable, TArray<FAPItemSlot>& OutMaterial, TArray<FAPItemSlot>& OutQuest, TArray<FAPItemSlot>& OutMiscellaneous) const;
	/** Replaces every inventory tab from a previously captured runtime snapshot. */
	void RestoreAllSlots(const TArray<FAPItemSlot>& InEquipment, const TArray<FAPItemSlot>& InConsumable, const TArray<FAPItemSlot>& InMaterial, const TArray<FAPItemSlot>& InQuest, const TArray<FAPItemSlot>& InMiscellaneous);
	/** Used by equipment. The slot remains in the equipment tab but becomes empty. */
	bool TakeSingleItemFromSlot(int32 SlotIndex, UAPItemDataAsset*& OutItem);
	DECLARE_MULTICAST_DELEGATE(FOnInventoryChanged); FOnInventoryChanged OnInventoryChanged;
protected:
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Inventory") TArray<FAPItemSlot> EquipmentSlots;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Inventory") TArray<FAPItemSlot> ConsumableSlots;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Inventory") TArray<FAPItemSlot> MaterialSlots;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Inventory") TArray<FAPItemSlot> QuestSlots;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Inventory") TArray<FAPItemSlot> MiscellaneousSlots;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory", meta = (ClampMin = "1")) int32 InitialSlotsPerTab = 20;
private:
	TArray<FAPItemSlot>& GetMutableSlots(EAPItemCategory Category);
	const TArray<FAPItemSlot>& GetSlotsInternal(EAPItemCategory Category) const;
};
