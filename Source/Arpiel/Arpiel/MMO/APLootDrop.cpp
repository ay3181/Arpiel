#include "Arpiel/MMO/APLootDrop.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Core/APMMOSettings.h"
#include "Arpiel/Item/APInventoryComponent.h"
#include "Arpiel/Item/APItemDataAsset.h"
#include "Arpiel/MMO/APMMOLibrary.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

AAPLootDrop::AAPLootDrop()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(false);

	ClickVolume = CreateDefaultSubobject<USphereComponent>(TEXT("ClickVolume"));
	ClickVolume->InitSphereRadius(60.0f);
	ClickVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ClickVolume->SetCollisionResponseToAllChannels(ECR_Ignore);
	// Same channel as treasure chests, so the controller's right-click trace finds it.
	ClickVolume->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	SetRootComponent(ClickVolume);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(ClickVolume);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AAPLootDrop::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority()) SetLifeSpan(GetDefault<UAPMMOSettings>()->LootLifetimeSeconds);
	OnLootUpdated();
}

void AAPLootDrop::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AAPLootDrop, Items);
	DOREPLIFETIME(AAPLootDrop, Gold);
	DOREPLIFETIME(AAPLootDrop, OwnerName);
}

void AAPLootDrop::InitLoot(const TArray<FAPItemSlot>& InItems, int32 InGold, AAPPlayerState* InOwner)
{
	if (!HasAuthority()) return;
	Items = InItems;
	APItemSlots::SyncRefs(Items);
	Items.RemoveAll([](const FAPItemSlot& Slot) { return Slot.IsEmpty(); });
	Gold = FMath::Max(0, InGold);
	OwnerPlayer = InOwner;
	OwnerPartyId = InOwner ? InOwner->GetPartyId() : 0;
	OwnerName = InOwner ? InOwner->GetCharacterName() : FString();
	OwnershipEndTime = GetWorld()->GetTimeSeconds() + GetDefault<UAPMMOSettings>()->LootOwnershipSeconds;
	OnLootUpdated();
	if (Items.IsEmpty() && Gold <= 0) Destroy();
}

void AAPLootDrop::OnRep_Loot()
{
	APItemSlots::ResolveRefs(Items, this);
	OnLootUpdated();
}

bool AAPLootDrop::CanBePickedUpBy(const AAPPlayerState* Player) const
{
	if (!Player || Player->IsDead()) return false;
	if (!GetWorld() || GetWorld()->GetTimeSeconds() >= OwnershipEndTime || !OwnerPlayer.IsValid()) return true;
	return OwnerPlayer.Get() == Player || (OwnerPartyId != 0 && Player->GetPartyId() == OwnerPartyId);
}

bool AAPLootDrop::TryPickup(AAPPlayerState* Player)
{
	if (!HasAuthority() || !CanBePickedUpBy(Player)) return false;
	const APawn* Pawn = Player->GetPawn();
	if (!Pawn || FVector::Dist2D(Pawn->GetActorLocation(), GetActorLocation()) > GetDefault<UAPMMOSettings>()->LootPickupRange) return false;
	UAPInventoryComponent* Inventory = Player->GetInventory();
	if (!Inventory) return false;

	if (Gold > 0) { Player->AddGold(Gold); Gold = 0; }
	bool bInventoryFull = false;
	for (int32 Index = Items.Num() - 1; Index >= 0; --Index)
	{
		FAPItemSlot& Slot = Items[Index];
		if (!Slot.Item) { Items.RemoveAt(Index); continue; }
		if (Slot.Item->IsEquipment())
		{
			if (Inventory->AddEquipmentItem(Slot)) Items.RemoveAt(Index); else bInventoryFull = true;
			continue;
		}
		int32 Added = 0;
		Inventory->AddItem(Slot.Item, Slot.Quantity, Added);
		Slot.Quantity -= Added;
		if (Slot.Quantity <= 0) Items.RemoveAt(Index); else bInventoryFull = true;
	}
	if (bInventoryFull) UAPMMOLibrary::Notify(Player, TEXT("인벤토리가 가득 차서 일부 아이템을 줍지 못했습니다."));
	OnLootUpdated();
	if (Items.IsEmpty() && Gold <= 0)
	{
		Destroy();
		return true;
	}
	ForceNetUpdate();
	return false;
}
