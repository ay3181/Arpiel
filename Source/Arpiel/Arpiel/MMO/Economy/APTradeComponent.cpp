#include "Arpiel/MMO/Economy/APTradeComponent.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Core/APMMOSettings.h"
#include "Arpiel/Item/APInventoryComponent.h"
#include "Arpiel/Item/APItemDataAsset.h"
#include "Arpiel/MMO/Core/APMMOLibrary.h"
#include "Arpiel/MMO/Social/APSocialComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"

UAPTradeComponent::UAPTradeComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.5f;
	SetIsReplicatedByDefault(true);
}

void UAPTradeComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UAPTradeComponent, View, COND_OwnerOnly);
}

bool UAPTradeComponent::HasOwnerAuthority() const { const AActor* Owner = GetOwner(); return Owner && Owner->HasAuthority(); }
APlayerController* UAPTradeComponent::GetOwningController() const { return Cast<APlayerController>(GetOwner()); }
AAPPlayerState* UAPTradeComponent::GetOwningPlayerState() const { const APlayerController* PC = GetOwningController(); return PC ? PC->GetPlayerState<AAPPlayerState>() : nullptr; }

// ------------------------------------------------------------------ client entry points

void UAPTradeComponent::RequestTrade(const FString& TargetName) { ServerRequestTrade(TargetName); }
void UAPTradeComponent::AddItemToTrade(EAPItemCategory Category, int32 SlotIndex, int32 Quantity) { ServerAddItemToTrade(Category, SlotIndex, Quantity); }
void UAPTradeComponent::RemoveItemFromTrade(int32 EntryIndex) { ServerRemoveItemFromTrade(EntryIndex); }
void UAPTradeComponent::SetTradeGold(int32 Gold) { ServerSetTradeGold(Gold); }
void UAPTradeComponent::SetTradeLocked(bool bLocked) { ServerSetTradeLocked(bLocked); }
void UAPTradeComponent::ConfirmTrade() { ServerConfirmTrade(); }
void UAPTradeComponent::CancelTrade() { ServerCancelTrade(); }

void UAPTradeComponent::OnRep_View()
{
	for (FAPTradeOffer* TradeOffer : {&View.MyOffer, &View.PartnerOffer})
	{
		for (FAPTradeOfferEntry& Entry : TradeOffer->Entries) Entry.Item.ResolveRef(this);
	}
	OnTradeUpdated.Broadcast(View);
}

void UAPTradeComponent::ClientTradeFinished_Implementation(bool bCompleted)
{
	OnTradeFinished.Broadcast(bCompleted);
}

// ------------------------------------------------------------------ server

void UAPTradeComponent::ServerRequestTrade_Implementation(const FString& TargetName)
{
	AAPPlayerState* Self = GetOwningPlayerState();
	AAPPlayerState* Target = UAPMMOLibrary::FindPlayerByName(this, TargetName);
	if (!Self || !Target || Target == Self) { UAPMMOLibrary::Notify(Self, FString::Printf(TEXT("'%s' 님을 찾을 수 없습니다."), *TargetName)); return; }
	if (View.bActive) { UAPMMOLibrary::Notify(Self, TEXT("이미 거래 중입니다.")); return; }
	const APawn* MyPawn = Self->GetPawn();
	const APawn* TargetPawn = Target->GetPawn();
	if (!MyPawn || !TargetPawn || FVector::Dist(MyPawn->GetActorLocation(), TargetPawn->GetActorLocation()) > GetDefault<UAPMMOSettings>()->TradeRange)
	{
		UAPMMOLibrary::Notify(Self, TEXT("거래 상대가 너무 멀리 있습니다."));
		return;
	}
	APlayerController* TargetController = UAPMMOLibrary::GetController(Target);
	UAPSocialComponent* TargetSocial = TargetController ? TargetController->FindComponentByClass<UAPSocialComponent>() : nullptr;
	if (!TargetSocial || !TargetSocial->ReceiveInvite(EAPInviteType::Trade, Self, FString()))
	{
		UAPMMOLibrary::Notify(Self, TEXT("상대가 다른 요청에 응답 중입니다."));
		return;
	}
	UAPMMOLibrary::Notify(Self, FString::Printf(TEXT("%s 님에게 거래를 요청했습니다."), *Target->GetCharacterName()));
}

bool UAPTradeComponent::BeginTradeWith(UAPTradeComponent* Other, FString& OutError)
{
	if (!HasOwnerAuthority() || !Other || Other == this) return false;
	if (View.bActive || Other->View.bActive) { OutError = TEXT("이미 거래 중입니다."); return false; }
	const AAPPlayerState* Self = GetOwningPlayerState();
	const AAPPlayerState* OtherState = Other->GetOwningPlayerState();
	if (!Self || !OtherState || Self->IsDead() || OtherState->IsDead()) { OutError = TEXT("지금은 거래할 수 없습니다."); return false; }

	Partner = Other;
	Other->Partner = this;
	Offer = FAPTradeOffer();
	Other->Offer = FAPTradeOffer();
	View = FAPTradeView();
	Other->View = FAPTradeView();
	View.bActive = Other->View.bActive = true;
	View.PartnerName = OtherState->GetCharacterName();
	Other->View.PartnerName = Self->GetCharacterName();
	SyncViews();
	return true;
}

void UAPTradeComponent::SyncViews()
{
	UAPTradeComponent* Other = Partner.Get();
	if (!Other) return;
	View.MyOffer = Offer;
	View.PartnerOffer = Other->Offer;
	Other->View.MyOffer = Other->Offer;
	Other->View.PartnerOffer = Offer;
	// Listen-server host: OnRep does not run locally.
	for (UAPTradeComponent* Side : {this, Other})
	{
		if (const APlayerController* PC = Side->GetOwningController(); PC && PC->IsLocalController()) Side->OnTradeUpdated.Broadcast(Side->View);
	}
}

void UAPTradeComponent::ResetLocks()
{
	Offer.bLocked = Offer.bConfirmed = false;
	if (UAPTradeComponent* Other = Partner.Get()) Other->Offer.bLocked = Other->Offer.bConfirmed = false;
}

void UAPTradeComponent::EndSession(bool bCompleted, const FString& Reason)
{
	UAPTradeComponent* Other = Partner.Get();
	for (UAPTradeComponent* Side : {this, Other})
	{
		if (!Side) continue;
		Side->Partner.Reset();
		Side->Offer = FAPTradeOffer();
		Side->View = FAPTradeView();
		if (!Reason.IsEmpty()) UAPMMOLibrary::Notify(Side->GetOwningController(), Reason);
		if (const APlayerController* PC = Side->GetOwningController(); PC && PC->IsLocalController())
		{
			Side->OnTradeUpdated.Broadcast(Side->View);
			Side->OnTradeFinished.Broadcast(bCompleted);
		}
		else
		{
			Side->ClientTradeFinished(bCompleted);
		}
	}
}

void UAPTradeComponent::ServerAddItemToTrade_Implementation(EAPItemCategory Category, int32 SlotIndex, int32 Quantity)
{
	const AAPPlayerState* Self = GetOwningPlayerState();
	const UAPInventoryComponent* Inventory = Self ? Self->GetInventory() : nullptr;
	if (!Partner.IsValid() || !Inventory || Quantity <= 0) return;
	if (Offer.Entries.Num() >= GetDefault<UAPMMOSettings>()->MaxTradeSlots) return;
	if (Category == EAPItemCategory::Quest) { UAPMMOLibrary::Notify(Self, TEXT("퀘스트 아이템은 거래할 수 없습니다.")); return; }
	if (Offer.Entries.ContainsByPredicate([Category, SlotIndex](const FAPTradeOfferEntry& Entry) { return Entry.Category == Category && Entry.SlotIndex == SlotIndex; })) return;
	const FAPItemSlot Slot = Inventory->GetSlot(Category, SlotIndex);
	if (Slot.IsEmpty()) return;

	FAPTradeOfferEntry& Entry = Offer.Entries.AddDefaulted_GetRef();
	Entry.Category = Category;
	Entry.SlotIndex = SlotIndex;
	Entry.Item = Slot;
	Entry.Item.Quantity = FMath::Min(Quantity, Slot.Quantity);
	Entry.Item.SyncRef();
	ResetLocks();
	SyncViews();
}

void UAPTradeComponent::ServerRemoveItemFromTrade_Implementation(int32 EntryIndex)
{
	if (!Partner.IsValid() || !Offer.Entries.IsValidIndex(EntryIndex)) return;
	Offer.Entries.RemoveAt(EntryIndex);
	ResetLocks();
	SyncViews();
}

void UAPTradeComponent::ServerSetTradeGold_Implementation(int32 Gold)
{
	const AAPPlayerState* Self = GetOwningPlayerState();
	if (!Partner.IsValid() || !Self) return;
	Offer.Gold = FMath::Clamp(Gold, 0, Self->GetGold());
	ResetLocks();
	SyncViews();
}

void UAPTradeComponent::ServerSetTradeLocked_Implementation(bool bLocked)
{
	if (!Partner.IsValid()) return;
	Offer.bLocked = bLocked;
	Offer.bConfirmed = false;
	if (!bLocked) if (UAPTradeComponent* Other = Partner.Get()) Other->Offer.bConfirmed = false;
	SyncViews();
}

void UAPTradeComponent::ServerConfirmTrade_Implementation()
{
	UAPTradeComponent* Other = Partner.Get();
	if (!Other || !Offer.bLocked || !Other->Offer.bLocked) return;
	Offer.bConfirmed = true;
	SyncViews();
	if (!Other->Offer.bConfirmed) return;

	FString Error;
	if (ExecuteTrade(Error)) EndSession(true, TEXT("거래가 완료되었습니다."));
	else EndSession(false, Error.IsEmpty() ? TEXT("거래가 취소되었습니다.") : Error);
}

void UAPTradeComponent::ServerCancelTrade_Implementation()
{
	if (Partner.IsValid() || View.bActive) EndSession(false, TEXT("거래가 취소되었습니다."));
}

bool UAPTradeComponent::ValidateOffer(const FAPTradeOffer& InOffer, const AAPPlayerState* Owner) const
{
	const UAPInventoryComponent* Inventory = Owner ? Owner->GetInventory() : nullptr;
	if (!Inventory || Owner->GetGold() < InOffer.Gold) return false;
	for (const FAPTradeOfferEntry& Entry : InOffer.Entries)
	{
		const FAPItemSlot Current = Inventory->GetSlot(Entry.Category, Entry.SlotIndex);
		if (Current.IsEmpty() || Current.Item != Entry.Item.Item || Current.Quantity < Entry.Item.Quantity || Current.EnhancementLevel != Entry.Item.EnhancementLevel) return false;
	}
	return true;
}

bool UAPTradeComponent::ExecuteTrade(FString& OutError)
{
	UAPTradeComponent* Other = Partner.Get();
	AAPPlayerState* A = GetOwningPlayerState();
	AAPPlayerState* B = Other ? Other->GetOwningPlayerState() : nullptr;
	UAPInventoryComponent* InvA = A ? A->GetInventory() : nullptr;
	UAPInventoryComponent* InvB = B ? B->GetInventory() : nullptr;
	if (!InvA || !InvB) { OutError = TEXT("거래 상대를 찾을 수 없습니다."); return false; }
	const APawn* PawnA = A->GetPawn();
	const APawn* PawnB = B->GetPawn();
	if (!PawnA || !PawnB || FVector::Dist(PawnA->GetActorLocation(), PawnB->GetActorLocation()) > GetDefault<UAPMMOSettings>()->TradeRange * 1.5f)
	{
		OutError = TEXT("거래 상대가 너무 멀리 있습니다.");
		return false;
	}
	if (!ValidateOffer(Offer, A) || !ValidateOffer(Other->Offer, B)) { OutError = TEXT("거래 물품이 변경되어 거래가 취소되었습니다."); return false; }
	const int64 FinalGoldA = static_cast<int64>(A->GetGold()) - Offer.Gold + Other->Offer.Gold;
	const int64 FinalGoldB = static_cast<int64>(B->GetGold()) - Other->Offer.Gold + Offer.Gold;
	if (FinalGoldA > MAX_int32 || FinalGoldB > MAX_int32)
	{
		OutError = TEXT("골드 소지 한도를 초과합니다.");
		return false;
	}

	// Capacity check: everything one side receives must fit (both directions) before anything moves.
	auto ExpandDefinitions = [](const FAPTradeOffer& InOffer)
	{
		TArray<UAPItemDataAsset*> Items;
		for (const FAPTradeOfferEntry& Entry : InOffer.Entries) for (int32 Count = 0; Count < Entry.Item.Quantity; ++Count) Items.Add(Entry.Item.Item);
		return Items;
	};
	if (!InvB->CanAddItems(ExpandDefinitions(Offer)) || !InvA->CanAddItems(ExpandDefinitions(Other->Offer)))
	{
		OutError = TEXT("인벤토리 공간이 부족합니다.");
		return false;
	}

	auto MoveItems = [](const FAPTradeOffer& InOffer, UAPInventoryComponent* From, UAPInventoryComponent* To)
	{
		for (const FAPTradeOfferEntry& Entry : InOffer.Entries)
		{
			if (!From->RemoveItemAt(Entry.Category, Entry.SlotIndex, Entry.Item.Quantity)) continue;
			if (Entry.Item.Item && Entry.Item.Item->IsEquipment())
			{
				FAPItemSlot Single = Entry.Item;
				Single.Quantity = 1;
				To->AddEquipmentItem(Single); // keeps the enhancement level
			}
			else
			{
				int32 Added = 0;
				To->AddItem(Entry.Item.Item, Entry.Item.Quantity, Added);
			}
		}
	};
	MoveItems(Offer, InvA, InvB);
	MoveItems(Other->Offer, InvB, InvA);
	if (Offer.Gold > 0) { A->AddGold(-Offer.Gold); B->AddGold(Offer.Gold); }
	if (Other->Offer.Gold > 0) { B->AddGold(-Other->Offer.Gold); A->AddGold(Other->Offer.Gold); }
	return true;
}

void UAPTradeComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!HasOwnerAuthority() || !View.bActive) return;
	UAPTradeComponent* Other = Partner.Get();
	const AAPPlayerState* A = GetOwningPlayerState();
	const AAPPlayerState* B = Other ? Other->GetOwningPlayerState() : nullptr;
	const APawn* PawnA = A ? A->GetPawn() : nullptr;
	const APawn* PawnB = B ? B->GetPawn() : nullptr;
	if (!PawnA || !PawnB || A->IsDead() || B->IsDead()
		|| FVector::Dist(PawnA->GetActorLocation(), PawnB->GetActorLocation()) > GetDefault<UAPMMOSettings>()->TradeRange * 1.5f)
	{
		EndSession(false, TEXT("거래 상대와 멀어져 거래가 취소되었습니다."));
	}
}

void UAPTradeComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HasOwnerAuthority() && Partner.IsValid()) EndSession(false, TEXT("거래 상대가 접속을 종료했습니다."));
	Super::EndPlay(EndPlayReason);
}
