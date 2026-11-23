#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Arpiel/Gameplay/APProgression.h"
#include "Arpiel/Item/APItemTypes.h"
#include "APInventoryComponent.generated.h"

class UAPItemDataAsset;

/** Six independent inventory tabs. Every tab begins with InitialSlotsPerTab available slots (28 by default). */
UCLASS(ClassGroup = (RPG), BlueprintType, meta = (BlueprintSpawnableComponent))
class ARPIEL_API UAPInventoryComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UAPInventoryComponent();
	/** Applies the (possibly Blueprint-overridden) InitialSlotsPerTab. Tabs only grow here, so expansions are kept. */
	virtual void PostInitProperties() override;
	UFUNCTION(BlueprintPure, Category = "Inventory") int32 GetSlotCapacity(EAPItemCategory Category) const;
	UFUNCTION(BlueprintPure, Category = "Inventory") int32 GetUsedSlotCount(EAPItemCategory Category) const;
	UFUNCTION(BlueprintPure, Category = "Inventory") FAPItemSlot GetSlot(EAPItemCategory Category, int32 SlotIndex) const;
	UFUNCTION(BlueprintCallable, Category = "Inventory") bool ExpandTab(EAPItemCategory Category, int32 AdditionalSlots);
	/** Adds as many items as possible. OutAddedQuantity reports partial adds when the tab is full. */
	UFUNCTION(BlueprintCallable, Category = "Inventory") bool AddItem(UAPItemDataAsset* Item, int32 Quantity, int32& OutAddedQuantity);
	/** Adds one of each item atomically. Nothing is added when every selected item will not fit. */
	bool AddItems(const TArray<UAPItemDataAsset*>& Items);
	/** Adds one equipment instance without discarding its enhancement level. */
	bool AddEquipmentItem(const FAPItemSlot& EquipmentItem);
	UFUNCTION(BlueprintCallable, Category = "Inventory") bool RemoveItemAt(EAPItemCategory Category, int32 SlotIndex, int32 Quantity = 1);
	/** Guaranteed enhancement: consumes GetRequiredGemCount gems (DT_EquipmentEnhancement GemCount) of the resulting grade and advances the equipment by exactly one level. */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Enhancement") bool EnhanceEquipmentAt(int32 EquipmentSlotIndex);
	/** Complete tab snapshot used by UAPGameInstance while changing maps. */
	void GetAllSlots(TArray<FAPItemSlot>& OutEquipment, TArray<FAPItemSlot>& OutConsumable, TArray<FAPItemSlot>& OutMaterial, TArray<FAPItemSlot>& OutGrowth, TArray<FAPItemSlot>& OutQuest, TArray<FAPItemSlot>& OutMiscellaneous) const;
	/** Replaces every inventory tab from a previously captured runtime snapshot. */
	void RestoreAllSlots(const TArray<FAPItemSlot>& InEquipment, const TArray<FAPItemSlot>& InConsumable, const TArray<FAPItemSlot>& InMaterial, const TArray<FAPItemSlot>& InGrowth, const TArray<FAPItemSlot>& InQuest, const TArray<FAPItemSlot>& InMiscellaneous);
	/** Used by equipment. The slot remains in the equipment tab but becomes empty. */
	bool TakeSingleItemFromSlot(int32 SlotIndex, FAPItemSlot& OutItem);
	/** Swaps an equipment-tab slot with InOutItem (which may be empty). Lets equipping work even when the tab is full. */
	bool SwapEquipmentSlot(int32 SlotIndex, FAPItemSlot& InOutItem);
	/** C++ entry point used for both inventory and equipped items. The operation is atomic: gems are only consumed when enhancement succeeds. */
	bool EnhanceEquipment(FAPItemSlot& EquipmentItem);
	DECLARE_MULTICAST_DELEGATE(FOnInventoryChanged); FOnInventoryChanged OnInventoryChanged;
protected:
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Inventory") TArray<FAPItemSlot> EquipmentSlots;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Inventory") TArray<FAPItemSlot> ConsumableSlots;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Inventory") TArray<FAPItemSlot> MaterialSlots;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Inventory") TArray<FAPItemSlot> GrowthSlots;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Inventory") TArray<FAPItemSlot> QuestSlots;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Inventory") TArray<FAPItemSlot> MiscellaneousSlots;
	/** Four rows of seven usable slots by default; the rest of the 56-slot page is shown as locked. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory", meta = (ClampMin = "1")) int32 InitialSlotsPerTab = 28;
private:
	TArray<FAPItemSlot>& GetMutableSlots(EAPItemCategory Category);
	const TArray<FAPItemSlot>& GetSlotsInternal(EAPItemCategory Category) const;
	int32 GetEnhancementGemCount(EAPEnhancementGemGrade Grade) const;
	void ConsumeEnhancementGems(EAPEnhancementGemGrade Grade, int32 Quantity);
};
