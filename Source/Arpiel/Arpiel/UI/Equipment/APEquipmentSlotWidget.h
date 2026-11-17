#pragma once

#include "CoreMinimal.h"
#include "Input/Reply.h"
#include "Arpiel/Item/APItemTypes.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APEquipmentSlotWidget.generated.h"

class UAPEquipmentComponent;
class UButton;
class UImage;
class UTextBlock;

DECLARE_MULTICAST_DELEGATE_TwoParams(FAPOnEquipmentSlotSelected, EAPEquipmentSlot /* Slot */, int32 /* AccessoryIndex */);

/**
 * One equipment position (weapon, armor part, or one accessory).
 *
 * WBP children may optionally provide SlotButton, UnequipButton, ItemIcon,
 * SlotLabel, ItemNameText, and EnhancementText.  The widget still works with
 * only SlotButton and ItemIcon, making it safe to reuse in compact layouts.
 */
UCLASS(Abstract)
class ARPIEL_API UAPEquipmentSlotWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	/** Connects this view to the authoritative equipment component. */
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	void SetEquipmentComponent(UAPEquipmentComponent* InEquipment);

	/** Assigns the equipment position represented by this widget. */
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	void SetSlot(EAPEquipmentSlot InSlot, int32 InAccessoryIndex = 0);

	UFUNCTION(BlueprintCallable, Category = "Equipment")
	void RefreshSlot();

	/** Moves this equipped item back to inventory. This also updates player attributes. */
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	bool UnequipItem();

	UFUNCTION(BlueprintPure, Category = "Equipment")
	EAPEquipmentSlot GetEquipmentSlot() const { return EquipmentSlot; }

	UFUNCTION(BlueprintPure, Category = "Equipment")
	int32 GetAccessoryIndex() const { return AccessoryIndex; }

	FAPOnEquipmentSlotSelected OnSlotSelected;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Style|Slot")
	FLinearColor EmptySlotColor = FLinearColor(0.19f, 0.21f, 0.28f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Style|Slot")
	FLinearColor OccupiedSlotColor = FLinearColor(0.50f, 0.56f, 0.70f, 1.0f);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	/** Captures right-click before the inner UButton consumes it. */
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> SlotButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> UnequipButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> ItemIcon;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> SlotLabel;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> ItemNameText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> EnhancementText;

	UFUNCTION() void HandleSlotClicked();
	UFUNCTION() void HandleUnequipClicked();

private:
	void HandleEquipmentChanged();
	FText GetDefaultSlotLabel() const;

	TWeakObjectPtr<UAPEquipmentComponent> Equipment;
	EAPEquipmentSlot EquipmentSlot = EAPEquipmentSlot::Weapon;
	int32 AccessoryIndex = 0;
};
