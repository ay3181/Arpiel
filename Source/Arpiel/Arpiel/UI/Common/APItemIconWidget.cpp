#include "Arpiel/UI/Common/APItemIconWidget.h"

#include "Arpiel/Item/APItemDataAsset.h"
#include "Arpiel/UI/Common/APUILibrary.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"

void UAPItemIconWidget::SetItemRow(const FDataTableRowHandle& InItemRow, int32 InCount)
{
	ItemIcon = UAPUILibrary::GetItemRowIcon(this, InItemRow);
	ItemName = UAPUILibrary::GetItemRowName(this, InItemRow);
	Apply(InCount);
}

void UAPItemIconWidget::SetItemSlot(const FAPItemSlot& InSlot)
{
	const UAPItemDataAsset* Item = InSlot.Item ? InSlot.Item.Get() : InSlot.ItemRef.Resolve(this);
	ItemIcon = Item ? Item->GetItemIcon() : nullptr;
	ItemName = Item ? Item->GetItemDisplayName() : FText::GetEmpty();
	if (Item && InSlot.EnhancementLevel > 0) ItemName = FText::FromString(FString::Printf(TEXT("+%d %s"), InSlot.EnhancementLevel, *ItemName.ToString()));
	Apply(InSlot.Quantity);
}

void UAPItemIconWidget::ClearItem()
{
	ItemIcon = nullptr;
	ItemName = FText::GetEmpty();
	Apply(0);
}

void UAPItemIconWidget::Apply(int32 Count)
{
	if (IconImage)
	{
		if (ItemIcon) IconImage->SetBrushFromTexture(ItemIcon);
		IconImage->SetVisibility(ItemIcon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	}
	if (CountText)
	{
		CountText->SetText(FText::AsNumber(Count));
		CountText->SetVisibility(Count > 1 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (NameText) NameText->SetText(ItemName);
	if (bNameTooltip) SetToolTipText(ItemName);
	OnItemChanged(ItemIcon, ItemName, Count);
}
