#include "Arpiel/UI/Inventory/APInventorySlotWidget.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Controller/APPlayerController.h"
#include "Arpiel/Item/APEquipmentComponent.h"
#include "Arpiel/Item/APQuickslotComponent.h"
#include "Arpiel/Item/APItemDataAsset.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
void UAPInventorySlotWidget::NativeConstruct(){ Super::NativeConstruct(); SlotButton->OnClicked.AddUniqueDynamic(this,&ThisClass::HandleClicked); }
void UAPInventorySlotWidget::SetSlotData(EAPItemCategory InCategory,int32 InSlotIndex,const FAPItemSlot& InItemSlot,bool bInAvailable){ Category=InCategory; SlotIndex=InSlotIndex; ItemSlot=InItemSlot; bIsAvailable=bInAvailable; SlotButton->SetIsEnabled(true); SlotButton->SetBackgroundColor(bIsAvailable ? AvailableSlotColor : FLinearColor::Transparent); if(LockedSlotImage){ LockedSlotImage->SetBrushFromTexture(LockedSlotTexture); LockedSlotImage->SetVisibility(!bIsAvailable && LockedSlotTexture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden); } SlotButton->SetToolTipText(FText::GetEmpty()); const bool bHasItem=bIsAvailable&&!ItemSlot.IsEmpty()&&ItemSlot.Item; UTexture2D* const NewIcon=bHasItem ? ItemSlot.Item->GetItemIcon() : nullptr; if(ItemIcon->GetBrush().GetResourceObject()!=NewIcon) ItemIcon->SetBrushFromTexture(NewIcon); ItemIcon->SetVisibility(bHasItem?ESlateVisibility::HitTestInvisible:ESlateVisibility::Hidden); QuantityText->SetVisibility(bHasItem&&ItemSlot.Quantity>1?ESlateVisibility::HitTestInvisible:ESlateVisibility::Hidden); if(!bHasItem){ QuantityText->SetText(FText::GetEmpty()); return; } QuantityText->SetText(FText::AsNumber(ItemSlot.Quantity)); }
FReply UAPInventorySlotWidget::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry,const FPointerEvent& InMouseEvent)
{
	// Every right click over the inventory is consumed, including empty and locked slots,
	// so it can never fall through to the click-to-attack input beneath the UI.
	if (InMouseEvent.GetEffectingButton() != EKeys::RightMouseButton)
	{
		return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
	}

	if (bIsAvailable && !ItemSlot.IsEmpty())
	{
		if (AAPPlayerState* PlayerState = GetOwningPlayer() ? GetOwningPlayer()->GetPlayerState<AAPPlayerState>() : nullptr)
		{
			if (Category == EAPItemCategory::Equipment)
			{
				bool bEquipped = false;
				if (UAPEquipmentComponent* Equipment = PlayerState->GetEquipment()) bEquipped = Equipment->EquipFromInventory(SlotIndex);
				if (bEquipped)
				{
					if (AAPPlayerController* PlayerController = Cast<AAPPlayerController>(GetOwningPlayer())) PlayerController->OpenCharacterWindow();
				}
			}
			else if (Category == EAPItemCategory::Consumable)
			{
				if (UAPQuickslotComponent* Quickslots = PlayerState->GetQuickslots())
				{
					// Already registered -> use it. Otherwise register it, or use it when every quickslot is occupied.
					if (Quickslots->IsItemAssigned(ItemSlot.Item) || !Quickslots->AssignFirstEmptyFromInventory(SlotIndex)) Quickslots->UseConsumableAtInventorySlot(SlotIndex);
				}
			}
		}
	}

	return FReply::Handled();
}
void UAPInventorySlotWidget::HandleClicked(){ if(bIsAvailable&&!ItemSlot.IsEmpty()) OnSlotSelected.Broadcast(Category,SlotIndex); }
