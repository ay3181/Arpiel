#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Arpiel/Item/APItemTypes.h"
#include "APQuickslotComponent.generated.h"

class UAPInventoryComponent;
class UAPItemDataAsset;

/**
 * Four consumable shortcuts. Each quickslot remembers the item itself (not an inventory slot index), so moving or
 * re-stacking items never changes what a quickslot points at. A quickslot never owns items: using it consumes one
 * from the inventory, and the displayed quantity is the total of that item across every consumable stack.
 * A registered item stays in its quickslot at quantity 0 until it is cleared (right-click).
 */
UCLASS(ClassGroup = (RPG), BlueprintType, meta = (BlueprintSpawnableComponent))
class ARPIEL_API UAPQuickslotComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UAPQuickslotComponent();
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	static constexpr int32 SlotCount = 4;
	DECLARE_MULTICAST_DELEGATE(FOnQuickslotsChanged);
	FOnQuickslotsChanged OnQuickslotsChanged;

	/** The registered item, even when none are left in the inventory. */
	UFUNCTION(BlueprintPure, Category = "Quickslot") UAPItemDataAsset* GetItem(int32 QuickslotIndex) const;
	/** Total count of the registered item across the consumable tab. */
	UFUNCTION(BlueprintPure, Category = "Quickslot") int32 GetQuantity(int32 QuickslotIndex) const;
	UFUNCTION(BlueprintPure, Category = "Quickslot") float GetCooldownRemaining(int32 QuickslotIndex) const;
	UFUNCTION(BlueprintPure, Category = "Quickslot") float GetCooldownDuration() const { return ConsumableCooldownDuration; }
	/** True when the item would have an effect now: the player is alive and the stat it restores is not full. */
	UFUNCTION(BlueprintPure, Category = "Quickslot") bool CanUseItem(const UAPItemDataAsset* Item) const;
	/** Registers the item in the given inventory slot into the first vacant quickslot. True when it is (already) registered. */
	UFUNCTION(BlueprintCallable, Category = "Quickslot") bool AssignFirstEmptyFromInventory(int32 ConsumableInventorySlotIndex);
	/** True when the item is registered in any quickslot. */
	UFUNCTION(BlueprintPure, Category = "Quickslot") bool IsItemAssigned(const UAPItemDataAsset* Item) const { return Item && AssignedItems.Contains(Item); }
	/** Removes the registration only; the items stay in the inventory. */
	UFUNCTION(BlueprintCallable, Category = "Quickslot") bool ClearSlot(int32 QuickslotIndex);
	/** Uses one of the registered item and starts the shared five-second cooldown. */
	UFUNCTION(BlueprintCallable, Category = "Quickslot") bool UseSlot(int32 QuickslotIndex);
	/** Uses a consumable stack directly. Used when right-clicking an inventory item while every quickslot is occupied. */
	UFUNCTION(BlueprintCallable, Category = "Quickslot") bool UseConsumableAtInventorySlot(int32 ConsumableInventorySlotIndex);
	/** Used by map-transition persistence. Cooldowns intentionally do not persist. */
	void GetAssignedItems(TArray<TObjectPtr<UAPItemDataAsset>>& OutItems) const { OutItems = AssignedItems; }
	void RestoreAssignedItems(const TArray<TObjectPtr<UAPItemDataAsset>>& InItems);
	/** Save-file friendly variants. */
	void GetAssignedItemRefs(TArray<FAPItemRef>& OutRefs) const { OutRefs = AssignedItemRefs; }
	void RestoreAssignedItemRefs(const TArray<FAPItemRef>& InRefs);

private:
	UPROPERTY() TObjectPtr<UAPInventoryComponent> Inventory;
	/** Resolved locally on every machine from AssignedItemRefs. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Quickslot", meta = (AllowPrivateAccess = "true")) TArray<TObjectPtr<UAPItemDataAsset>> AssignedItems;
	/** Replicated (owner only) identity of AssignedItems. */
	UPROPERTY(ReplicatedUsing = OnRep_AssignedItemRefs) TArray<FAPItemRef> AssignedItemRefs;
	/** Server: authoritative. Owning client: mirrored through ClientStartCooldown for the HUD. */
	TMap<FName, float> CooldownEndTimes;
	bool HasOwnerAuthority() const;
	void SyncAssignedRefs();
	UFUNCTION() void OnRep_AssignedItemRefs();
	UFUNCTION(Server, Reliable) void ServerAssignFirstEmptyFromInventory(int32 ConsumableInventorySlotIndex);
	UFUNCTION(Server, Reliable) void ServerClearSlot(int32 QuickslotIndex);
	UFUNCTION(Server, Reliable) void ServerUseSlot(int32 QuickslotIndex);
	UFUNCTION(Server, Reliable) void ServerUseConsumableAtInventorySlot(int32 ConsumableInventorySlotIndex);
	UFUNCTION(Client, Reliable) void ClientStartCooldown(FName CooldownGroup, float Duration);
	static constexpr float ConsumableCooldownDuration = 5.0f;
	FName GetCooldownGroup(const UAPItemDataAsset* Item) const;
	bool IsOnCooldown(const UAPItemDataAsset* Item) const;
	/** Inventory slot to consume from: the smallest stack of the item, so partial stacks empty first. */
	int32 FindStackToConsume(const UAPItemDataAsset* Item) const;
	void NotifyChanged();
	bool UseConsumable(UAPItemDataAsset* Item, int32 ConsumableInventorySlotIndex);
};
