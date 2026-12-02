#include "Arpiel/MMO/UI/Economy/APTradeWidget.h"

#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Components/TextBlock.h"
#include "Components/SpinBox.h"
#include "Components/PanelWidget.h"
#include "Components/UniformGridPanel.h"
#include "Arpiel/UI/Common/APInventoryUI.h"
#include "Arpiel/UI/Common/APItemIconWidget.h"
#include "GameFramework/PlayerController.h"

UAPTradeComponent* UAPTradeWidget::GetTradeComponent() const
{
	const APlayerController* PC = GetOwningPlayer();
	return PC ? PC->FindComponentByClass<UAPTradeComponent>() : nullptr;
}

void UAPTradeWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (LockButton) LockButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleLockClicked);
	if (ConfirmButton) ConfirmButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleConfirmClicked);
	if (CancelButton) CancelButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCancelClicked);
	if (SetGoldButton) SetGoldButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleSetGold);
	if (AddItemButton) AddItemButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleAddItem);
	if (RemoveItemButton) RemoveItemButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleRemoveItem);
	if (GoldInput) GoldInput->OnTextCommitted.AddUniqueDynamic(this, &ThisClass::HandleGoldCommitted);
	if (QuantityInput) { QuantityInput->SetMinValue(1); QuantityInput->SetMaxValue(9999); QuantityInput->SetValue(1); QuantityInput->SetDelta(1); }
	APInventoryUI::Fill(InventoryComboBox, GetOwningPlayerState<AAPPlayerState>(), InventorySlots);
	if (const UAPTradeComponent* Trade = GetTradeComponent()) RefreshTrade(Trade->GetTradeView());
}

void UAPTradeWidget::RefreshTrade(const FAPTradeView& View)
{
	CurrentView = View;
	if (ConfirmButton) ConfirmButton->SetIsEnabled(View.bActive && View.MyOffer.bLocked && View.PartnerOffer.bLocked && !View.MyOffer.bConfirmed);
	const bool bEditable = View.bActive && !View.MyOffer.bLocked;
	if (GoldInput) { GoldInput->SetText(FText::AsNumber(View.MyOffer.Gold, &FNumberFormattingOptions::DefaultNoGrouping())); GoldInput->SetIsEnabled(bEditable); }
	if (SetGoldButton) SetGoldButton->SetIsEnabled(bEditable);
	if (AddItemButton) AddItemButton->SetIsEnabled(bEditable);
	if (RemoveItemButton) RemoveItemButton->SetIsEnabled(bEditable && !View.MyOffer.Entries.IsEmpty());
	if (LockButton) LockButton->SetIsEnabled(View.bActive && !View.MyOffer.bConfirmed);
	if (PartnerNameText) PartnerNameText->SetText(FText::FromString(View.PartnerName));
	if (PartnerGoldText) PartnerGoldText->SetText(FText::AsNumber(View.PartnerOffer.Gold));
	const auto Status = [](const FAPTradeOffer& Offer) { return FText::FromString(Offer.bConfirmed ? TEXT("확인 완료") : Offer.bLocked ? TEXT("잠금") : TEXT("수정 중")); };
	if (MyStatusText) MyStatusText->SetText(Status(View.MyOffer));
	if (PartnerStatusText) PartnerStatusText->SetText(Status(View.PartnerOffer));
	FillOffer(MyItemPanel, View.MyOffer);
	FillOffer(PartnerItemPanel, View.PartnerOffer);
	if (MyOfferComboBox)
	{
		const int32 OldIndex = MyOfferComboBox->GetSelectedIndex();
		MyOfferComboBox->ClearOptions();
		for (int32 Index = 0; Index < View.MyOffer.Entries.Num(); ++Index)
		{
			const FAPItemSlot& OfferedItem = View.MyOffer.Entries[Index].Item;
			MyOfferComboBox->AddOption(FString::Printf(TEXT("%d. %s x%d"), Index + 1,
				OfferedItem.Item ? *OfferedItem.Item->GetItemDisplayName().ToString() : TEXT("-"), OfferedItem.Quantity));
		}
		if (!View.MyOffer.Entries.IsEmpty()) MyOfferComboBox->SetSelectedIndex(FMath::Clamp(OldIndex, 0, View.MyOffer.Entries.Num() - 1));
	}
	OnTradeRefreshed(View);
}

void UAPTradeWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	RefreshElapsed += InDeltaTime;
	if (RefreshElapsed < 0.5f) return;
	RefreshElapsed = 0;
	APInventoryUI::Fill(InventoryComboBox, GetOwningPlayerState<AAPPlayerState>(), InventorySlots);
}

void UAPTradeWidget::FillOffer(UPanelWidget* Panel, const FAPTradeOffer& Offer)
{
	if (!Panel) return;
	Panel->ClearChildren();
	if (!ItemWidgetClass) return;
	for (int32 Index = 0; Index < Offer.Entries.Num(); ++Index)
	{
		UAPItemIconWidget* Icon = CreateWidget<UAPItemIconWidget>(this, ItemWidgetClass);
		if (!Icon) continue;
		Icon->SetItemSlot(Offer.Entries[Index].Item);
		if (UUniformGridPanel* Grid = Cast<UUniformGridPanel>(Panel)) Grid->AddChildToUniformGrid(Icon, Index / FMath::Max(1, ItemColumns), Index % FMath::Max(1, ItemColumns));
		else Panel->AddChild(Icon);
	}
}

void UAPTradeWidget::HandleSetGold()
{
	if (!GoldInput) return;
	const FString Text = GoldInput->GetText().ToString().TrimStartAndEnd();
	int32 Gold = 0;
	bool bDigits = !Text.IsEmpty() && Text.Len() <= 10;
	for (TCHAR C : Text) bDigits &= C >= '0' && C <= '9';
	if (!bDigits || !LexTryParseString(Gold, *Text) || Gold < 0)
	{
		if (ErrorText) ErrorText->SetText(NSLOCTEXT("Trade", "InvalidGold", "골드는 0 이상의 정수로 입력해 주세요."));
		return;
	}
	if (ErrorText) ErrorText->SetText(FText::GetEmpty());
	SetGold(Gold);
}

void UAPTradeWidget::HandleGoldCommitted(const FText& Text, ETextCommit::Type Method)
{
	if (Method == ETextCommit::OnEnter) HandleSetGold();
}

void UAPTradeWidget::HandleAddItem()
{
	const int32 Index = InventoryComboBox ? InventoryComboBox->GetSelectedIndex() : INDEX_NONE;
	if (InventorySlots.IsValidIndex(Index)) AddItem(InventorySlots[Index].Key, InventorySlots[Index].Value,
		QuantityInput ? FMath::Clamp(FMath::FloorToInt(QuantityInput->GetValue()), 1, 9999) : 1);
}

void UAPTradeWidget::HandleRemoveItem()
{
	const int32 Index = MyOfferComboBox ? MyOfferComboBox->GetSelectedIndex() : INDEX_NONE;
	if (CurrentView.MyOffer.Entries.IsValidIndex(Index)) RemoveItem(Index);
}

void UAPTradeWidget::AddItem(EAPItemCategory Category, int32 SlotIndex, int32 Quantity) { if (UAPTradeComponent* Trade = GetTradeComponent()) Trade->AddItemToTrade(Category, SlotIndex, Quantity); }
void UAPTradeWidget::RemoveItem(int32 EntryIndex) { if (UAPTradeComponent* Trade = GetTradeComponent()) Trade->RemoveItemFromTrade(EntryIndex); }
void UAPTradeWidget::SetGold(int32 Gold) { if (UAPTradeComponent* Trade = GetTradeComponent()) Trade->SetTradeGold(Gold); }
void UAPTradeWidget::ToggleLock() { if (UAPTradeComponent* Trade = GetTradeComponent()) Trade->SetTradeLocked(!CurrentView.MyOffer.bLocked); }
void UAPTradeWidget::Confirm() { if (UAPTradeComponent* Trade = GetTradeComponent()) Trade->ConfirmTrade(); }
void UAPTradeWidget::Cancel() { if (UAPTradeComponent* Trade = GetTradeComponent()) Trade->CancelTrade(); }
