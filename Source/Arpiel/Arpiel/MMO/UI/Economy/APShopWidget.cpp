#include "Arpiel/MMO/UI/Economy/APShopWidget.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Controller/APPlayerController.h"
#include "Arpiel/MMO/Economy/APShopNPC.h"
#include "Components/Button.h"
#include "Components/ComboBoxString.h"
#include "Components/SpinBox.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Arpiel/UI/Common/APUILibrary.h"
#include "Arpiel/UI/Common/APInventoryUI.h"

void UAPShopWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (CloseButton) CloseButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCloseClicked);
	if (BuyButton) BuyButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleBuy);
	if (SellButton) SellButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleSell);
	if (ItemComboBox) ItemComboBox->OnSelectionChanged.AddUniqueDynamic(this, &ThisClass::HandleItemSelected);
	if (QuantityInput) { QuantityInput->SetMinValue(1); QuantityInput->SetMaxValue(9999); QuantityInput->SetDelta(1); QuantityInput->SetValue(1); }
	RebuildItems();
}

void UAPShopWidget::SetShop(AAPShopNPC* InShop)
{
	Shop = InShop;
	RebuildItems();
	OnShopOpened(InShop);
}

void UAPShopWidget::Buy(int32 EntryIndex, int32 Count)
{
	if (AAPPlayerController* PC = Cast<AAPPlayerController>(GetOwningPlayer()); PC && Shop.IsValid()) PC->ServerBuyFromShop(Shop.Get(), EntryIndex, Count);
}

void UAPShopWidget::Sell(EAPItemCategory Category, int32 SlotIndex, int32 Count)
{
	if (AAPPlayerController* PC = Cast<AAPPlayerController>(GetOwningPlayer()); PC && Shop.IsValid()) PC->ServerSellToShop(Shop.Get(), Category, SlotIndex, Count);
}

void UAPShopWidget::CloseShop()
{
	if (Shop.IsValid()) Shop->EndInteraction(GetOwningPlayerPawn());
	RemoveFromParent();
}

void UAPShopWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	// Walking away closes the shop.
	const AAPPlayerState* PlayerState = GetOwningPlayerState<AAPPlayerState>();
	if (!Shop.IsValid() || (PlayerState && PlayerState->GetPawn() && !Shop->IsInShopRange(PlayerState))) { CloseShop(); return; }
	RefreshElapsed += InDeltaTime;
	if (RefreshElapsed >= 0.5f)
	{
		RefreshElapsed = 0;
		APInventoryUI::Fill(SellItemComboBox, PlayerState, SellSlots);
		if (GoldText) GoldText->SetText(FText::AsNumber(PlayerState ? PlayerState->GetGold() : 0));
	}
}

void UAPShopWidget::RebuildItems()
{
	SelectedEntry = Shop.IsValid() && Shop->GetEntryCount() > 0 ? 0 : INDEX_NONE;
	if (ItemComboBox)
	{
		ItemComboBox->ClearOptions();
		if (Shop.IsValid()) for (int32 Index = 0; Index < Shop->GetEntryCount(); ++Index)
		{
			const UAPItemDataAsset* Item = Shop->GetEntryItem(Index);
			ItemComboBox->AddOption(FString::Printf(TEXT("%d. %s (%d 골드)"), Index + 1,
				Item ? *Item->GetItemDisplayName().ToString() : TEXT("-"), Shop->GetEntryPrice(Index)));
		}
		if (SelectedEntry != INDEX_NONE) ItemComboBox->SetSelectedIndex(SelectedEntry);
	}
	APInventoryUI::Fill(SellItemComboBox, GetOwningPlayerState<AAPPlayerState>(), SellSlots);
	if (SellButton) SellButton->SetIsEnabled(Shop.IsValid() && Shop->bBuysItems);
	RefreshSelectedItem();
}

void UAPShopWidget::HandleItemSelected(FString Item, ESelectInfo::Type SelectionType)
{
	SelectedEntry = ItemComboBox ? ItemComboBox->GetSelectedIndex() : INDEX_NONE;
	RefreshSelectedItem();
}

void UAPShopWidget::RefreshSelectedItem()
{
	const UAPItemDataAsset* Item = Shop.IsValid() ? Shop->GetEntryItem(SelectedEntry) : nullptr;
	if (ItemNameText) ItemNameText->SetText(Item ? Item->GetItemDisplayName() : FText::GetEmpty());
	if (DescriptionText) DescriptionText->SetText(Item ? Item->GetItemDescription() : FText::GetEmpty());
	if (PriceText) PriceText->SetText(Item ? FText::AsNumber(Shop->GetEntryPrice(SelectedEntry)) : FText::GetEmpty());
	if (ItemImage) UAPUILibrary::SetImageTexture(ItemImage, Item ? Item->GetItemIcon() : nullptr);
	if (BuyButton) BuyButton->SetIsEnabled(Item != nullptr);
}

void UAPShopWidget::HandleBuy()
{
	if (SelectedEntry != INDEX_NONE) Buy(SelectedEntry, QuantityInput ? FMath::Clamp(FMath::FloorToInt(QuantityInput->GetValue()), 1, 9999) : 1);
}

void UAPShopWidget::HandleSell()
{
	const int32 Index = SellItemComboBox ? SellItemComboBox->GetSelectedIndex() : INDEX_NONE;
	if (SellSlots.IsValidIndex(Index)) Sell(SellSlots[Index].Key, SellSlots[Index].Value,
		QuantityInput ? FMath::Clamp(FMath::FloorToInt(QuantityInput->GetValue()), 1, 9999) : 1);
}
