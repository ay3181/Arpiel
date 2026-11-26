#include "Arpiel/MMO/UI/APShopWidget.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Controller/APPlayerController.h"
#include "Arpiel/MMO/APShopNPC.h"
#include "Components/Button.h"

void UAPShopWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (CloseButton) CloseButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCloseClicked);
}

void UAPShopWidget::SetShop(AAPShopNPC* InShop)
{
	Shop = InShop;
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
	if (!Shop.IsValid() || (PlayerState && PlayerState->GetPawn() && !Shop->IsInShopRange(PlayerState))) CloseShop();
}
