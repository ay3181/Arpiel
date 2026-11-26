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
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	/** Applies the (possibly Blueprint-overridden) InitialSlotsPerTab. Tabs only grow here, so expansions are kept. */
	virtual void PostInitProperties() override;
	UFUNCTION(BlueprintPure, Category = "Inventory") int32 GetSlotCapacity(EAPItemCategory Category) const;
	UFUNCTION(BlueprintPure, Category = "Inventory") int32 GetUsedSlotCount(EAPItemCategory Category) const;
	UFUNCTION(BlueprintPure, Category = "Inventory") FAPItemSlot GetSlot(EAPItemCategory Category, int32 SlotIndex) const;
	/** Server only (shops, rewards). Clients get the new capacity through replication. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Inventory") bool ExpandTab(EAPItemCategory Category, int32 AdditionalSlots);
	/** Server only. Adds as many items as possible. OutAddedQuantity reports partial adds when the tab is full. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Inventory") bool AddItem(UAPItemDataAsset* Item, int32 Quantity, int32& OutAddedQuantity);
	/** Adds one of each item atomically. Nothing is added when every selected item will not fit. */
	bool AddItems(const TArray<UAPItemDataAsset*>& Items);
	/** Adds one equipment instance without discarding its enhancement level. */
	bool AddEquipmentItem(const FAPItemSlot& EquipmentItem);
	/** Discards items. On a client this validates locally, sends the request to the server and returns true when it was sent. */
	UFUNCTION(BlueprintCallable, Category = "Inventory") bool RemoveItemAt(EAPItemCategory Category, int32 SlotIndex, int32 Quantity = 1);
	/** Moves/swaps/merges two slots of one tab (drag & drop). Same-item stacks are merged up to the stack size. */
	UFUNCTION(BlueprintCallable, Category = "Inventory") bool MoveItem(EAPItemCategory Category, int32 FromSlotIndex, int32 ToSlotIndex);
	/** Total quantity of Item across its tab (quest objectives, shop checks). */
	UFUNCTION(BlueprintPure, Category = "Inventory") int32 CountItem(const UAPItemDataAsset* Item) const;
	/** Server only. Removes Quantity of Item from any stacks (smallest stacks first). All-or-nothing. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Inventory") bool RemoveItemByDefinition(UAPItemDataAsset* Item, int32 Quantity);
	/** True when every item in Items (one each) would fit right now. Used by trade / loot before committing. */
	bool CanAddItems(const TArray<UAPItemDataAsset*>& Items) const;
	/** Number of empty slots in a tab. */
	UFUNCTION(BlueprintPure, Category = "Inventory") int32 GetFreeSlotCount(EAPItemCategory Category) const;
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
	// Replicated to the owning client only. Item pointers are rebuilt from FAPItemSlot::ItemRef in OnRep_Slots.
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_Slots, Category = "Inventory") TArray<FAPItemSlot> EquipmentSlots;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_Slots, Category = "Inventory") TArray<FAPItemSlot> ConsumableSlots;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_Slots, Category = "Inventory") TArray<FAPItemSlot> MaterialSlots;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_Slots, Category = "Inventory") TArray<FAPItemSlot> GrowthSlots;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_Slots, Category = "Inventory") TArray<FAPItemSlot> QuestSlots;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_Slots, Category = "Inventory") TArray<FAPItemSlot> MiscellaneousSlots;
	/** Four rows of seven usable slots by default; the rest of the 56-slot page is shown as locked. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory", meta = (ClampMin = "1")) int32 InitialSlotsPerTab = 28;
private:
	bool HasOwnerAuthority() const;
	/** Server: refresh replicated item references, then notify listeners. Clients: notify only. */
	void NotifyInventoryChanged();
	UFUNCTION() void OnRep_Slots();
	UFUNCTION(Server, Reliable) void ServerRemoveItemAt(EAPItemCategory Category, int32 SlotIndex, int32 Quantity);
	UFUNCTION(Server, Reliable) void ServerMoveItem(EAPItemCategory Category, int32 FromSlotIndex, int32 ToSlotIndex);
	UFUNCTION(Server, Reliable) void ServerEnhanceEquipmentAt(int32 EquipmentSlotIndex);
	TArray<FAPItemSlot>& GetMutableSlots(EAPItemCategory Category);
	const TArray<FAPItemSlot>& GetSlotsInternal(EAPItemCategory Category) const;
	int32 GetEnhancementGemCount(EAPEnhancementGemGrade Grade) const;
	void ConsumeEnhancementGems(EAPEnhancementGemGrade Grade, int32 Quantity);
};
