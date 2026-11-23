#include "Arpiel/Item/APQuickslotComponent.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Item/APInventoryComponent.h"
#include "Arpiel/Item/APItemDataAsset.h"

UAPQuickslotComponent::UAPQuickslotComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	AssignedItems.Init(nullptr, SlotCount);
}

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
	AssignedItems[EmptyIndex] = Candidate.Item; NotifyChanged(); return true;
}
bool UAPQuickslotComponent::ClearSlot(int32 QuickslotIndex)
{
	if (!AssignedItems.IsValidIndex(QuickslotIndex) || !AssignedItems[QuickslotIndex]) return false;
	AssignedItems[QuickslotIndex] = nullptr; NotifyChanged(); return true;
}
bool UAPQuickslotComponent::UseSlot(int32 QuickslotIndex)
{
	UAPItemDataAsset* Item = GetItem(QuickslotIndex);
	if (!Item || IsOnCooldown(Item) || !CanUseItem(Item)) return false;
	const int32 StackIndex = FindStackToConsume(Item);
	if (StackIndex == INDEX_NONE) return false;
	const bool bUsed = UseConsumable(Item, StackIndex);
	NotifyChanged(); return bUsed;
}
bool UAPQuickslotComponent::UseConsumableAtInventorySlot(int32 ConsumableInventorySlotIndex)
{
	if (!Inventory) return false;
	const FAPItemSlot ItemSlot = Inventory->GetSlot(EAPItemCategory::Consumable, ConsumableInventorySlotIndex);
	UAPItemDataAsset* Item = !ItemSlot.IsEmpty() ? ItemSlot.Item : nullptr;
	if (!Item || IsOnCooldown(Item) || !CanUseItem(Item)) return false;
	const bool bUsed = UseConsumable(Item, ConsumableInventorySlotIndex); NotifyChanged(); return bUsed;
}
bool UAPQuickslotComponent::UseConsumable(UAPItemDataAsset* Item, int32 ConsumableInventorySlotIndex)
{
	UWorld* World = GetWorld();
	AAPPlayerState* PlayerState = Cast<AAPPlayerState>(GetOwner());
	if (!Item || !Inventory || !World || !PlayerState) return false;
	if (!Inventory->RemoveItemAt(EAPItemCategory::Consumable, ConsumableInventorySlotIndex)) return false;
	const float HealthAmount = Item->GetHealthRestoreAmount();
	const float ManaAmount = Item->GetManaRestoreAmount();
	if (HealthAmount > 0.0f) PlayerState->RestoreHealth(HealthAmount);
	if (ManaAmount > 0.0f) PlayerState->RestoreMana(ManaAmount);
	CooldownEndTimes.FindOrAdd(GetCooldownGroup(Item)) = World->GetTimeSeconds() + ConsumableCooldownDuration;
	return true;
}
void UAPQuickslotComponent::RestoreAssignedItems(const TArray<TObjectPtr<UAPItemDataAsset>>& InItems)
{
	AssignedItems.Init(nullptr, SlotCount);
	for (int32 Index = 0; Index < FMath::Min(SlotCount, InItems.Num()); ++Index) AssignedItems[Index] = InItems[Index];
	CooldownEndTimes.Empty(); NotifyChanged();
}
void UAPQuickslotComponent::NotifyChanged() { OnQuickslotsChanged.Broadcast(); }
