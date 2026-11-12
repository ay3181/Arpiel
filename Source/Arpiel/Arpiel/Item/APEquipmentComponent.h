#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Arpiel/Item/APItemTypes.h"
#include "APEquipmentComponent.generated.h"

class UAPInventoryComponent;

/** Equipment state. Accessory capacity is configurable and can be increased at runtime. */
UCLASS(ClassGroup = (RPG), BlueprintType, meta = (BlueprintSpawnableComponent))
class ARPIEL_API UAPEquipmentComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UAPEquipmentComponent();
	virtual void BeginPlay() override;
	UFUNCTION(BlueprintPure, Category = "Equipment") int32 GetAccessorySlotCount() const { return AccessorySlots.Num(); }
	/** Increasing preserves equipped accessories; decreasing fails if it would discard one. */
	UFUNCTION(BlueprintCallable, Category = "Equipment") bool SetAccessorySlotCount(int32 NewSlotCount);
	UFUNCTION(BlueprintPure, Category = "Equipment") FAPItemSlot GetEquippedItem(EAPEquipmentSlot Slot, int32 AccessoryIndex = 0) const;
	/** Equips an item in an equipment-tab slot. Equip slots replace the old item back into inventory. */
	UFUNCTION(BlueprintCallable, Category = "Equipment") bool EquipFromInventory(int32 InventorySlotIndex, int32 AccessoryIndex = 0);
	UFUNCTION(BlueprintCallable, Category = "Equipment") bool Unequip(EAPEquipmentSlot Slot, int32 AccessoryIndex = 0);
	/** Complete equipment snapshot used by UAPGameInstance while changing maps. */
	void GetAllEquippedItems(FAPItemSlot& OutWeapon, FAPItemSlot& OutHead, FAPItemSlot& OutUpperBody, FAPItemSlot& OutLowerBody, FAPItemSlot& OutShoes, TArray<FAPItemSlot>& OutAccessories) const;
	/** Restores the exact equipped state without moving items through inventory. */
	void RestoreAllEquippedItems(const FAPItemSlot& InWeapon, const FAPItemSlot& InHead, const FAPItemSlot& InUpperBody, const FAPItemSlot& InLowerBody, const FAPItemSlot& InShoes, const TArray<FAPItemSlot>& InAccessories);
	DECLARE_MULTICAST_DELEGATE(FOnEquipmentChanged); FOnEquipmentChanged OnEquipmentChanged;
protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Equipment", meta = (ClampMin = "1")) int32 InitialAccessorySlots = 1;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Equipment") FAPItemSlot Weapon;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Equipment") FAPItemSlot Head;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Equipment") FAPItemSlot UpperBody;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Equipment") FAPItemSlot LowerBody;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Equipment") FAPItemSlot Shoes;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Equipment") TArray<FAPItemSlot> AccessorySlots;
private:
	UPROPERTY() TObjectPtr<UAPInventoryComponent> Inventory;
	FAPItemSlot* GetMutableEquippedItem(EAPEquipmentSlot Slot, int32 AccessoryIndex);
	const FAPItemSlot* GetEquippedItemPtr(EAPEquipmentSlot Slot, int32 AccessoryIndex) const;
};
