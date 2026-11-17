#include "Arpiel/UI/Quickslot/APQuickslotSlotWidget.h"
#include "Arpiel/Item/APQuickslotComponent.h"
#include "Arpiel/Item/APItemDataAsset.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "InputCoreTypes.h"

void UAPQuickslotSlotWidget::SetQuickslot(UAPQuickslotComponent* InQuickslots, int32 InQuickslotIndex)
{
	if (Quickslots.IsValid()) Quickslots->OnQuickslotsChanged.RemoveAll(this);
	Quickslots = InQuickslots; QuickslotIndex = InQuickslotIndex;
	if (Quickslots.IsValid()) Quickslots->OnQuickslotsChanged.AddUObject(this, &ThisClass::Refresh);
	Refresh();
}
FReply UAPQuickslotSlotWidget::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton && Quickslots.IsValid() && Quickslots->GetItem(QuickslotIndex))
	{
		Quickslots->ClearSlot(QuickslotIndex);
		return FReply::Handled();
	}
	return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}
void UAPQuickslotSlotWidget::NativeDestruct() { if (Quickslots.IsValid()) Quickslots->OnQuickslotsChanged.RemoveAll(this); Quickslots.Reset(); Super::NativeDestruct(); }
void UAPQuickslotSlotWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime) { Super::NativeTick(MyGeometry, InDeltaTime); if (Quickslots.IsValid()) Refresh(); }
void UAPQuickslotSlotWidget::Refresh()
{
	if (KeyText) KeyText->SetText(FText::AsNumber(QuickslotIndex + 1));
	UAPItemDataAsset* Item = Quickslots.IsValid() ? Quickslots->GetItem(QuickslotIndex) : nullptr;
	const bool bHasItem = Item != nullptr;
	const int32 Quantity = bHasItem ? Quickslots->GetQuantity(QuickslotIndex) : 0;
	if (ItemIcon)
	{
		ItemIcon->SetBrushFromTexture(bHasItem ? Item->GetItemIcon() : nullptr);
		ItemIcon->SetVisibility(bHasItem ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
		ItemIcon->SetRenderOpacity(Quantity > 0 ? 1.0f : EmptyItemIconOpacity);
	}
	if (QuantityText) { QuantityText->SetText(bHasItem ? FText::AsNumber(Quantity) : FText::GetEmpty()); QuantityText->SetVisibility(bHasItem ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden); }
	const float Remaining = bHasItem ? Quickslots->GetCooldownRemaining(QuickslotIndex) : 0.0f;
	if (CooldownText) { CooldownText->SetText(Remaining > 0.0f ? FText::AsNumber(FMath::CeilToInt(Remaining)) : FText::GetEmpty()); CooldownText->SetVisibility(Remaining > 0.0f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden); }
	if (CooldownProgressBar) { const float Duration = Quickslots.IsValid() ? Quickslots->GetCooldownDuration() : 0.0f; CooldownProgressBar->SetPercent(Duration > 0.0f ? Remaining / Duration : 0.0f); CooldownProgressBar->SetVisibility(Remaining > 0.0f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden); }
}
