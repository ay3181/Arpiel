#include "Arpiel/Object/APTreasureChest.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Item/APInventoryComponent.h"
#include "Arpiel/Item/APItemDataAsset.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"

AAPTreasureChest::AAPTreasureChest()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	ChestMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ChestMesh"));
	ChestMesh->SetupAttachment(Root);
	ChestMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ChestMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	ChestMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

bool AAPTreasureChest::CanInteract(const APawn* Player) const
{
	return !bOpened && Player && !ItemPool.IsEmpty()
		&& FVector::DistSquared2D(GetActorLocation(), Player->GetActorLocation()) <= FMath::Square(InteractionRange);
}

bool AAPTreasureChest::Interact(APawn* Player)
{
	if (!CanInteract(Player) || !Player->HasAuthority()) return false;
	TArray<FDataTableRowHandle> GrantedRows;
	bool bAlreadyOpened = false;
	if (!InteractServer(Player->GetPlayerState<AAPPlayerState>(), GrantedRows, bAlreadyOpened)) return false;
	ApplyOpenedLocally(Player, GrantedRows);
	return true;
}

void AAPTreasureChest::ApplyOpenedLocally(APawn* Player, const TArray<FDataTableRowHandle>& GrantedItems)
{
	bOpened = true;
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	if (!GrantedItems.IsEmpty()) OnChestOpened(Player, GrantedItems);
}

bool AAPTreasureChest::InteractServer(AAPPlayerState* PlayerState, TArray<FDataTableRowHandle>& OutGrantedItems, bool& bOutAlreadyOpened)
{
	OutGrantedItems.Reset();
	bOutAlreadyOpened = false;
	APawn* Player = PlayerState ? PlayerState->GetPawn() : nullptr;
	if (!Player || ItemPool.IsEmpty()) return false;
	const FString Key = PlayerState->GetAccountId().IsEmpty() ? PlayerState->GetPlayerName() : PlayerState->GetAccountId();
	if (OpenedAccounts.Contains(Key)) { bOutAlreadyOpened = true; return false; }
	if (FVector::DistSquared2D(GetActorLocation(), Player->GetActorLocation()) > FMath::Square(InteractionRange + 100.0f)) return false;

	UAPInventoryComponent* Inventory = PlayerState->GetInventory();
	TArray<FDataTableRowHandle> GrantedRows;
	if (!Inventory || !RollRewards(GrantedRows)) return false;

	TArray<UAPItemDataAsset*> GrantedItems;
	for (const FDataTableRowHandle& ItemRow : GrantedRows)
	{
		UAPItemDataAsset* Item = PlayerState->ResolveItemDataTableRow(ItemRow);
		if (!Item) return false;
		GrantedItems.Add(Item);
	}
	if (!Inventory->AddItems(GrantedItems)) return false;

	OpenedAccounts.Add(Key);
	OutGrantedItems = GrantedRows;
	return true;
}

bool AAPTreasureChest::RollRewards(TArray<FDataTableRowHandle>& OutItems) const
{
	OutItems.Reset();
	TArray<FDataTableRowHandle> Candidates;
	for (const FDataTableRowHandle& Item : ItemPool) if (Item.DataTable && !Item.RowName.IsNone()) Candidates.Add(Item);
	if (Candidates.IsEmpty()) return false;

	const int32 Minimum = FMath::Min(FMath::Max(1, MinRewardCount), MaxRewardCount);
	const int32 Maximum = FMath::Max(Minimum, MaxRewardCount);
	const int32 Count = bAllowDuplicateItems ? FMath::RandRange(Minimum, Maximum) : FMath::Min(FMath::RandRange(Minimum, Maximum), Candidates.Num());
	if (Count <= 0) return false;

	for (int32 Index = 0; Index < Count; ++Index)
	{
		const int32 PickedIndex = FMath::RandRange(0, Candidates.Num() - 1);
		OutItems.Add(Candidates[PickedIndex]);
		if (!bAllowDuplicateItems) Candidates.RemoveAtSwap(PickedIndex);
	}
	return true;
}
