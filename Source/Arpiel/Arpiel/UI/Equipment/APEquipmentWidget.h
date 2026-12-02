#pragma once

#include "CoreMinimal.h"
#include "Arpiel/Item/APItemTypes.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APEquipmentWidget.generated.h"

class UAPEquipmentComponent;
class UAPEquipmentSlotWidget;

/**
 * Composite equipment window. It can be embedded in the future character-stat
 * screen and has no dependency on a particular inventory or character window.
 */
UCLASS(Abstract)
class ARPIEL_API UAPEquipmentWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	void SetEquipmentComponent(UAPEquipmentComponent* InEquipment);

	/** Shows another player's equipment (profile view). The widget stops following the owning player until reset with null. */
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	void SetExternalEquipment(UAPEquipmentComponent* InEquipment);

	UFUNCTION(BlueprintCallable, Category = "Equipment")
	void RefreshEquipment();

	/** Equips an item from the equipment inventory tab; replacements return to inventory. */
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	bool EquipFromInventory(int32 InventorySlotIndex, int32 AccessoryIndex = -1);

	/** Unequips a position into inventory. The player state's attributes are recalculated immediately. */
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	bool Unequip(EAPEquipmentSlot InEquipmentSlot, int32 AccessoryIndex = 0);

	UFUNCTION(BlueprintCallable, Category = "Equipment|Enhancement")
	bool EnhanceEquipped(EAPEquipmentSlot InEquipmentSlot, int32 AccessoryIndex = 0);

	/** Changes how many manually positioned accessory slots the component owns. */
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	bool SetAccessorySlotCount(int32 NewSlotCount);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void OnPushed_Implementation() override;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPEquipmentSlotWidget> WeaponSlot;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPEquipmentSlotWidget> HeadSlot;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPEquipmentSlotWidget> UpperBodySlot;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPEquipmentSlotWidget> LowerBodySlot;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPEquipmentSlotWidget> ShoesSlot;
	/** Place these WBP_EquipmentSlot children freely in the designer. Unused slots collapse automatically. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPEquipmentSlotWidget> AccessorySlot0;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPEquipmentSlotWidget> AccessorySlot1;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPEquipmentSlotWidget> AccessorySlot2;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPEquipmentSlotWidget> AccessorySlot3;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPEquipmentSlotWidget> AccessorySlot4;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPEquipmentSlotWidget> AccessorySlot5;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPEquipmentSlotWidget> AccessorySlot6;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPEquipmentSlotWidget> AccessorySlot7;

private:
	void BindOwningPlayerEquipment();
	void ConfigureFixedSlots();
	void ConfigureAccessorySlots();
	/** Shows only as many accessory slots as the component owns. Slot contents refresh themselves. */
	void UpdateAccessorySlotVisibility();
	void HandleEquipmentChanged();

	TWeakObjectPtr<UAPEquipmentComponent> Equipment;
	bool bShowsExternalEquipment = false;
};
