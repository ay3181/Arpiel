#include "Arpiel/MMO/UI/APTradeWidget.h"

#include "Components/Button.h"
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
}

void UAPTradeWidget::RefreshTrade(const FAPTradeView& View)
{
	CurrentView = View;
	if (ConfirmButton) ConfirmButton->SetIsEnabled(View.MyOffer.bLocked && View.PartnerOffer.bLocked && !View.MyOffer.bConfirmed);
	OnTradeRefreshed(View);
}

void UAPTradeWidget::AddItem(EAPItemCategory Category, int32 SlotIndex, int32 Quantity) { if (UAPTradeComponent* Trade = GetTradeComponent()) Trade->AddItemToTrade(Category, SlotIndex, Quantity); }
void UAPTradeWidget::RemoveItem(int32 EntryIndex) { if (UAPTradeComponent* Trade = GetTradeComponent()) Trade->RemoveItemFromTrade(EntryIndex); }
void UAPTradeWidget::SetGold(int32 Gold) { if (UAPTradeComponent* Trade = GetTradeComponent()) Trade->SetTradeGold(Gold); }
void UAPTradeWidget::ToggleLock() { if (UAPTradeComponent* Trade = GetTradeComponent()) Trade->SetTradeLocked(!CurrentView.MyOffer.bLocked); }
void UAPTradeWidget::Confirm() { if (UAPTradeComponent* Trade = GetTradeComponent()) Trade->ConfirmTrade(); }
void UAPTradeWidget::Cancel() { if (UAPTradeComponent* Trade = GetTradeComponent()) Trade->CancelTrade(); }
