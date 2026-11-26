#include "Arpiel/Item/APQuickslotComponent.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "GameFramework/PlayerController.h"
#include "Arpiel/Item/APInventoryComponent.h"
#include "Arpiel/Item/APItemDataAsset.h"
#include "Net/UnrealNetwork.h"

UAPQuickslotComponent::UAPQuickslotComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
	AssignedItems.Init(nullptr, SlotCount);
	AssignedItemRefs.SetNum(SlotCount);
}
void UAPQuickslotComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UAPQuickslotComponent, AssignedItemRefs, COND_OwnerOnly);
}
bool UAPQuickslotComponent::HasOwnerAuthority() const { const AActor* Owner = GetOwner(); return Owner && Owner->HasAuthority(); }
void UAPQuickslotComponent::SyncAssignedRefs()
{
	AssignedItemRefs.SetNum(SlotCount);
	for (int32 Index = 0; Index < SlotCount; ++Index) AssignedItemRefs[Index] = FAPItemRef::FromItem(AssignedItems.IsValidIndex(Index) ? AssignedItems[Index].Get() : nullptr);
}
void UAPQuickslotComponent::OnRep_AssignedItemRefs()
{
	AssignedItems.Init(nullptr, SlotCount);
	for (int32 Index = 0; Index < FMath::Min(SlotCount, AssignedItemRefs.Num()); ++Index)
		if (AssignedItemRefs[Index].IsSet()) AssignedItems[Index] = AssignedItemRefs[Index].Resolve(this);
	OnQuickslotsChanged.Broadcast();
}
void UAPQuickslotComponent::RestoreAssignedItemRefs(const TArray<FAPItemRef>& InRefs)
{
	TArray<TObjectPtr<UAPItemDataAsset>> Items;
	for (const FAPItemRef& Ref : InRefs) Items.Add(Ref.IsSet() ? Ref.Resolve(this) : nullptr);
	RestoreAssignedItems(Items);
}
void UAPQuickslotComponent::ClientStartCooldown_Implementation(FName CooldownGroup, float Duration)
{
	if (const UWorld* World = GetWorld()) CooldownEndTimes.FindOrAdd(CooldownGroup) = World->GetTimeSeconds() + Duration;
	OnQuickslotsChanged.Broadcast();
}
void UAPQuickslotComponent::ServerAssignFirstEmptyFromInventory_Implementation(int32 Index) { AssignFirstEmptyFromInventory(Index); }
void UAPQuickslotComponent::ServerClearSlot_Implementation(int32 Index) { ClearSlot(Index); }
void UAPQuickslotComponent::ServerUseSlot_Implementation(int32 Index) { UseSlot(Index); }
void UAPQuickslotComponent::ServerUseConsumableAtInventorySlot_Implementation(int32 Index) { UseConsumableAtInventorySlot(Index); }

void UAPQuickslotComponent::BeginPlay()
{
	Super::BeginPlay();
	Inventory = GetOwner() ? GetOwner()->FindComponentByClass<UAPInventoryComponent>() : nullptr;
	if (Inventory) Inventory->OnInventoryChanged.AddUObject(this, &ThisClass::NotifyChanged);
}

UAPItemDataAsset* UAPQuickslotComponent::GetItem(int32 QuickslotIndex) const { return AssignedItems.IsValidIndex(QuickslotIndex) ? AssignedItems[QuickslotIndex].Get() : nullptr; }
int32 UAPQuickslotComponent::GetQuantity(int32 QuickslotIndex) const
{
	const UAPItemDataAsset* Item = GetItem(QuickslotIndex);
	if (!Inventory || !Item) return 0;
	int32 Total = 0;
	for (int32 SlotIndex = 0; SlotIndex < Inventory->GetSlotCapacity(EAPItemCategory::Consumable); ++SlotIndex)
	{
		const FAPItemSlot ItemSlot = Inventory->GetSlot(EAPItemCategory::Consumable, SlotIndex);
		if (!ItemSlot.IsEmpty() && ItemSlot.Item == Item) Total += ItemSlot.Quantity;
	}
	return Total;
}
int32 UAPQuickslotComponent::FindStackToConsume(const UAPItemDataAsset* Item) const
{
	if (!Inventory || !Item) return INDEX_NONE;
	int32 BestIndex = INDEX_NONE; int32 BestQuantity = MAX_int32;
	for (int32 SlotIndex = 0; SlotIndex < Inventory->GetSlotCapacity(EAPItemCategory::Consumable); ++SlotIndex)
	{
		const FAPItemSlot ItemSlot = Inventory->GetSlot(EAPItemCategory::Consumable, SlotIndex);
		if (!ItemSlot.IsEmpty() && ItemSlot.Item == Item && ItemSlot.Quantity < BestQuantity) { BestIndex = SlotIndex; BestQuantity = ItemSlot.Quantity; }
	}
	return BestIndex;
}
FName UAPQuickslotComponent::GetCooldownGroup(const UAPItemDataAsset* Item) const
{
	if (!Item) return NAME_None;
	const FName Group = Item->GetConsumableCooldownGroup();
	return Group.IsNone() ? Item->GetFName() : Group;
}
bool UAPQuickslotComponent::IsOnCooldown(const UAPItemDataAsset* Item) const
{
	const UWorld* World = GetWorld();
	if (!World || !Item) return false;
	const float* EndTime = CooldownEndTimes.Find(GetCooldownGroup(Item));
	return EndTime && *EndTime > World->GetTimeSeconds();
}
float UAPQuickslotComponent::GetCooldownRemaining(int32 QuickslotIndex) const
{
	const UWorld* World = GetWorld(); const UAPItemDataAsset* Item = GetItem(QuickslotIndex);
	if (!World || !Item) return 0.0f;
	if (const float* EndTime = CooldownEndTimes.Find(GetCooldownGroup(Item))) return FMath::Max(0.0f, *EndTime - World->GetTimeSeconds());
	return 0.0f;
}
bool UAPQuickslotComponent::CanUseItem(const UAPItemDataAsset* Item) const
{
	const AAPPlayerState* PlayerState = Cast<AAPPlayerState>(GetOwner());
	if (!Item || Item->Category != EAPItemCategory::Consumable || !PlayerState || PlayerState->IsDead()) return false;
	const float HealthAmount = Item->GetHealthRestoreAmount();
	const float ManaAmount = Item->GetManaRestoreAmount();
	// Effect-only items (no restore values) are handled in Blueprint and are always usable while alive.
	if (HealthAmount <= 0.0f && ManaAmount <= 0.0f) return true;
	const bool bHealthMissing = HealthAmount > 0.0f && PlayerState->GetHealth() < PlayerState->GetMaxHealth();
	const bool bManaMissing = ManaAmount > 0.0f && PlayerState->GetMana() < PlayerState->GetMaxMana();
	return bHealthMissing || bManaMissing;
}
bool UAPQuickslotComponent::AssignFirstEmptyFromInventory(int32 ConsumableInventorySlotIndex)
{
	if (!Inventory) return false;
	const FAPItemSlot Candidate = Inventory->GetSlot(EAPItemCategory::Consumable, ConsumableInventorySlotIndex);
	if (Candidate.IsEmpty() || !Candidate.Item || Candidate.Item->Category != EAPItemCategory::Consumable) return false;
	// With a full bar this returns false. The inventory right-click uses already-registered items directly (see IsItemAssigned).
	const int32 EmptyIndex = AssignedItems.IndexOfByKey(nullptr);
	if (EmptyIndex == INDEX_NONE) return false;
	if (AssignedItems.Contains(Candidate.Item)) return true;
	if (!HasOwnerAuthority()) { ServerAssignFirstEmptyFromInventory(ConsumableInventorySlotIndex); return true; }
	AssignedItems[EmptyIndex] = Candidate.Item; NotifyChanged(); return true;
}
bool UAPQuickslotComponent::ClearSlot(int32 QuickslotIndex)
{
	if (!AssignedItems.IsValidIndex(QuickslotIndex) || !AssignedItems[QuickslotIndex]) return false;
	if (!HasOwnerAuthority()) { ServerClearSlot(QuickslotIndex); return true; }
	AssignedItems[QuickslotIndex] = nullptr; NotifyChanged(); return true;
}
bool UAPQuickslotComponent::UseSlot(int32 QuickslotIndex)
{
	UAPItemDataAsset* Item = GetItem(QuickslotIndex);
	if (!Item || IsOnCooldown(Item) || !CanUseItem(Item)) return false;
	const int32 StackIndex = FindStackToConsume(Item);
	if (StackIndex == INDEX_NONE) return false;
	if (!HasOwnerAuthority()) { ServerUseSlot(QuickslotIndex); return true; }
	const bool bUsed = UseConsumable(Item, StackIndex);
	NotifyChanged(); return bUsed;
}
bool UAPQuickslotComponent::UseConsumableAtInventorySlot(int32 ConsumableInventorySlotIndex)
{
	if (!Inventory) return false;
	const FAPItemSlot ItemSlot = Inventory->GetSlot(EAPItemCategory::Consumable, ConsumableInventorySlotIndex);
	UAPItemDataAsset* Item = !ItemSlot.IsEmpty() ? ItemSlot.Item : nullptr;
	if (!Item || IsOnCooldown(Item) || !CanUseItem(Item)) return false;
	if (!HasOwnerAuthority()) { ServerUseConsumableAtInventorySlot(ConsumableInventorySlotIndex); return true; }
	const bool bUsed = UseConsumable(Item, ConsumableInventorySlotIndex); NotifyChanged(); return bUsed;
}
bool UAPQuickslotComponent::UseConsumable(UAPItemDataAsset* Item, int32 ConsumableInventorySlotIndex)
{
	UWorld* World = GetWorld();
	AAPPlayerState* PlayerState = Cast<AAPPlayerState>(GetOwner());
	if (!Item || !Inventory || !World || !PlayerState || !HasOwnerAuthority()) return false;
	if (!Inventory->RemoveItemAt(EAPItemCategory::Consumable, ConsumableInventorySlotIndex)) return false;
	const float HealthAmount = Item->GetHealthRestoreAmount();
	const float ManaAmount = Item->GetManaRestoreAmount();
	if (HealthAmount > 0.0f) PlayerState->RestoreHealth(HealthAmount);
	if (ManaAmount > 0.0f) PlayerState->RestoreMana(ManaAmount);
	const FName Group = GetCooldownGroup(Item);
	CooldownEndTimes.FindOrAdd(Group) = World->GetTimeSeconds() + ConsumableCooldownDuration;
	// The owning client keeps its own clock for the HUD cooldown sweep (listen-server host already has it).
	if (const APlayerController* PC = PlayerState->GetPlayerController(); PC && !PC->IsLocalController()) ClientStartCooldown(Group, ConsumableCooldownDuration);
	return true;
}
void UAPQuickslotComponent::RestoreAssignedItems(const TArray<TObjectPtr<UAPItemDataAsset>>& InItems)
{
	AssignedItems.Init(nullptr, SlotCount);
	for (int32 Index = 0; Index < FMath::Min(SlotCount, InItems.Num()); ++Index) AssignedItems[Index] = InItems[Index];
	CooldownEndTimes.Empty(); NotifyChanged();
}
void UAPQuickslotComponent::NotifyChanged()
{
	if (HasOwnerAuthority()) SyncAssignedRefs();
	OnQuickslotsChanged.Broadcast();
}
