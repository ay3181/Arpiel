#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Arpiel/Item/APItemTypes.h"
#include "APEquipmentComponent.generated.h"

class UAPInventoryComponent;
class UAPItemDataAsset;

/** Equipment state. Accessory capacity is configurable and can be increased at runtime. */
UCLASS(ClassGroup = (RPG), BlueprintType, meta = (BlueprintSpawnableComponent))
class ARPIEL_API UAPEquipmentComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UAPEquipmentComponent();
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	UFUNCTION(BlueprintPure, Category = "Equipment") int32 GetAccessorySlotCount() const { return AccessorySlots.Num(); }
	/** Increasing preserves equipped accessories; decreasing fails if it would discard one. */
	UFUNCTION(BlueprintCallable, Category = "Equipment") bool SetAccessorySlotCount(int32 NewSlotCount);
	UFUNCTION(BlueprintPure, Category = "Equipment") FAPItemSlot GetEquippedItem(EAPEquipmentSlot Slot, int32 AccessoryIndex = 0) const;
	/** True when the owning player's class may wear the item (class-exclusive weapons). Use it to grey out items in the UI. */
	UFUNCTION(BlueprintPure, Category = "Equipment") bool CanEquipItem(const UAPItemDataAsset* Item) const;
	/**
	 * Equips an item in an equipment-tab slot; the replaced item goes into that same inventory slot (works with a full tab).
	 * AccessoryIndex -1 (default) = first empty accessory slot, or slot 0 when all are occupied. Fails for another class's weapon.
	 */
	UFUNCTION(BlueprintCallable, Category = "Equipment") bool EquipFromInventory(int32 InventorySlotIndex, int32 AccessoryIndex = -1);
	UFUNCTION(BlueprintCallable, Category = "Equipment") bool Unequip(EAPEquipmentSlot Slot, int32 AccessoryIndex = 0);
	/** Guaranteed enhancement for an equipped item. One gem of the grade matching the resulting range is consumed. */
	UFUNCTION(BlueprintCallable, Category = "Equipment|Enhancement") bool EnhanceEquipped(EAPEquipmentSlot Slot, int32 AccessoryIndex = 0);
	/** Complete equipment snapshot used by UAPGameInstance while changing maps. */
	void GetAllEquippedItems(FAPItemSlot& OutWeapon, FAPItemSlot& OutHead, FAPItemSlot& OutUpperBody, FAPItemSlot& OutLowerBody, FAPItemSlot& OutShoes, TArray<FAPItemSlot>& OutAccessories) const;
	/** Restores the exact equipped state without moving items through inventory. */
	void RestoreAllEquippedItems(const FAPItemSlot& InWeapon, const FAPItemSlot& InHead, const FAPItemSlot& InUpperBody, const FAPItemSlot& InLowerBody, const FAPItemSlot& InShoes, const TArray<FAPItemSlot>& InAccessories);
	DECLARE_MULTICAST_DELEGATE(FOnEquipmentChanged); FOnEquipmentChanged OnEquipmentChanged;
protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Equipment", meta = (ClampMin = "1")) int32 InitialAccessorySlots = 1;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_Equipment, Category = "Equipment") FAPItemSlot Weapon;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_Equipment, Category = "Equipment") FAPItemSlot Head;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_Equipment, Category = "Equipment") FAPItemSlot UpperBody;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_Equipment, Category = "Equipment") FAPItemSlot LowerBody;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_Equipment, Category = "Equipment") FAPItemSlot Shoes;
	/** Equipment replicates to everyone so other players can inspect gear / show weapon visuals. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_Equipment, Category = "Equipment") TArray<FAPItemSlot> AccessorySlots;
private:
	UPROPERTY() TObjectPtr<UAPInventoryComponent> Inventory;
	bool HasOwnerAuthority() const;
	/** Server: sync replicated item references, then broadcast. */
	void NotifyEquipmentChanged();
	UFUNCTION() void OnRep_Equipment();
	UFUNCTION(Server, Reliable) void ServerEquipFromInventory(int32 InventorySlotIndex, int32 AccessoryIndex);
	UFUNCTION(Server, Reliable) void ServerUnequip(EAPEquipmentSlot Slot, int32 AccessoryIndex);
	UFUNCTION(Server, Reliable) void ServerEnhanceEquipped(EAPEquipmentSlot Slot, int32 AccessoryIndex);
	UFUNCTION(Server, Reliable) void ServerSetAccessorySlotCount(int32 NewSlotCount);
	FAPItemSlot* GetMutableEquippedItem(EAPEquipmentSlot Slot, int32 AccessoryIndex);
	const FAPItemSlot* GetEquippedItemPtr(EAPEquipmentSlot Slot, int32 AccessoryIndex) const;
};
