#include "Arpiel/UI/Equipment/APEquipmentSlotWidget.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Item/APEquipmentComponent.h"
#include "Arpiel/Item/APItemDataAsset.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"

void UAPEquipmentSlotWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (SlotButton) SlotButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleSlotClicked);
	if (UnequipButton) UnequipButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleUnequipClicked);
	if (!Equipment.IsValid())
	{
		if (AAPPlayerState* PlayerState = GetOwningPlayer() ? GetOwningPlayer()->GetPlayerState<AAPPlayerState>() : nullptr)
		{
			SetEquipmentComponent(PlayerState->GetEquipment());
		}
	}
	RefreshSlot();
}

void UAPEquipmentSlotWidget::NativeDestruct()
{
	if (Equipment.IsValid()) Equipment->OnEquipmentChanged.RemoveAll(this);
	Equipment.Reset();
	Super::NativeDestruct();
}

FReply UAPEquipmentSlotWidget::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		const FAPItemSlot ItemSlot = Equipment.IsValid() ? Equipment->GetEquippedItem(EquipmentSlot, AccessoryIndex) : FAPItemSlot();
		if (!ItemSlot.IsEmpty()) UnequipItem();
		// Always consume right-clicks (even on empty slots) so they never reach the game behind the window.
		return FReply::Handled();
	}
	return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}

void UAPEquipmentSlotWidget::SetEquipmentComponent(UAPEquipmentComponent* InEquipment)
{
	if (Equipment.Get() == InEquipment) return;
	if (Equipment.IsValid()) Equipment->OnEquipmentChanged.RemoveAll(this);
	Equipment = InEquipment;
	if (Equipment.IsValid()) Equipment->OnEquipmentChanged.AddUObject(this, &ThisClass::HandleEquipmentChanged);
	RefreshSlot();
}

void UAPEquipmentSlotWidget::SetSlot(EAPEquipmentSlot InSlot, int32 InAccessoryIndex)
{
	EquipmentSlot = InSlot;
	AccessoryIndex = FMath::Max(0, InAccessoryIndex);
	RefreshSlot();
}

void UAPEquipmentSlotWidget::RefreshSlot()
{
	const FAPItemSlot ItemSlot = Equipment.IsValid() ? Equipment->GetEquippedItem(EquipmentSlot, AccessoryIndex) : FAPItemSlot();
	const bool bHasItem = !ItemSlot.IsEmpty() && ItemSlot.Item;

	if (SlotButton)
	{
		SlotButton->SetBackgroundColor(bHasItem ? OccupiedSlotColor : EmptySlotColor);
		SlotButton->SetToolTipText(FText::GetEmpty());
	}
	if (UnequipButton) UnequipButton->SetIsEnabled(bHasItem);
	if (ItemIcon)
	{
		ItemIcon->SetBrushFromTexture(bHasItem ? ItemSlot.Item->GetItemIcon() : nullptr);
		ItemIcon->SetVisibility(bHasItem ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	}
	if (SlotLabel) SlotLabel->SetText(GetDefaultSlotLabel());
	if (ItemNameText) ItemNameText->SetText(bHasItem ? ItemSlot.Item->GetItemDisplayName() : FText::GetEmpty());
	if (EnhancementText)
	{
		EnhancementText->SetText(bHasItem ? FText::Format(NSLOCTEXT("Equipment", "Enhancement", "+{0}"), ItemSlot.EnhancementLevel) : FText::GetEmpty());
		EnhancementText->SetVisibility(bHasItem ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	}
}

bool UAPEquipmentSlotWidget::UnequipItem()
{
	return Equipment.IsValid() && Equipment->Unequip(EquipmentSlot, AccessoryIndex);
}

void UAPEquipmentSlotWidget::HandleSlotClicked()
{
	OnSlotSelected.Broadcast(EquipmentSlot, AccessoryIndex);
}

void UAPEquipmentSlotWidget::HandleUnequipClicked()
{
	UnequipItem();
}

void UAPEquipmentSlotWidget::HandleEquipmentChanged()
{
	RefreshSlot();
}

FText UAPEquipmentSlotWidget::GetDefaultSlotLabel() const
{
	switch (EquipmentSlot)
	{
	case EAPEquipmentSlot::Weapon: return NSLOCTEXT("Equipment", "Weapon", "무기");
	case EAPEquipmentSlot::Head: return NSLOCTEXT("Equipment", "Head", "머리");
	case EAPEquipmentSlot::UpperBody: return NSLOCTEXT("Equipment", "UpperBody", "상의");
	case EAPEquipmentSlot::LowerBody: return NSLOCTEXT("Equipment", "LowerBody", "하의");
	case EAPEquipmentSlot::Shoes: return NSLOCTEXT("Equipment", "Shoes", "신발");
	case EAPEquipmentSlot::Accessory: return FText::Format(NSLOCTEXT("Equipment", "Accessory", "장신구 {0}"), AccessoryIndex + 1);
	default: return FText::GetEmpty();
	}
}

