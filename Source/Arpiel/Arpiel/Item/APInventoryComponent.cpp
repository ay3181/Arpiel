#include "Arpiel/Item/APInventoryComponent.h"
#include "Arpiel/Item/APItemDataAsset.h"
#include "Arpiel/Gameplay/APProgression.h"
#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"

UAPInventoryComponent::UAPInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}
void UAPInventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UAPInventoryComponent, EquipmentSlots, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UAPInventoryComponent, ConsumableSlots, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UAPInventoryComponent, MaterialSlots, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UAPInventoryComponent, GrowthSlots, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UAPInventoryComponent, QuestSlots, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UAPInventoryComponent, MiscellaneousSlots, COND_OwnerOnly);
}
bool UAPInventoryComponent::HasOwnerAuthority() const
{
	const AActor* Owner = GetOwner();
	return Owner && Owner->HasAuthority();
}
void UAPInventoryComponent::NotifyInventoryChanged()
{
	if (HasOwnerAuthority())
	{
		for (TArray<FAPItemSlot>* Slots : {&EquipmentSlots, &ConsumableSlots, &MaterialSlots, &GrowthSlots, &QuestSlots, &MiscellaneousSlots})
			APItemSlots::SyncRefs(*Slots);
	}
	OnInventoryChanged.Broadcast();
}
void UAPInventoryComponent::OnRep_Slots()
{
	for (TArray<FAPItemSlot>* Slots : {&EquipmentSlots, &ConsumableSlots, &MaterialSlots, &GrowthSlots, &QuestSlots, &MiscellaneousSlots})
		APItemSlots::ResolveRefs(*Slots, this);
	OnInventoryChanged.Broadcast();
}
void UAPInventoryComponent::PostInitProperties()
{
	Super::PostInitProperties();
	// Runs after Blueprint defaults are applied, so a BP value for InitialSlotsPerTab is respected.
	const int32 Initial = FMath::Max(1, InitialSlotsPerTab);
	for (TArray<FAPItemSlot>* Slots : {&EquipmentSlots, &ConsumableSlots, &MaterialSlots, &GrowthSlots, &QuestSlots, &MiscellaneousSlots})
		if (Slots->Num() < Initial) Slots->SetNum(Initial);
}
int32 UAPInventoryComponent::GetSlotCapacity(EAPItemCategory Category) const { return GetSlotsInternal(Category).Num(); }
int32 UAPInventoryComponent::GetUsedSlotCount(EAPItemCategory Category) const
{
	int32 UsedSlots = 0;
	for (const FAPItemSlot& Slot : GetSlotsInternal(Category)) if (!Slot.IsEmpty()) ++UsedSlots;
	return UsedSlots;
}
FAPItemSlot UAPInventoryComponent::GetSlot(EAPItemCategory Category, int32 SlotIndex) const { const TArray<FAPItemSlot>& Slots = GetSlotsInternal(Category); return Slots.IsValidIndex(SlotIndex) ? Slots[SlotIndex] : FAPItemSlot(); }
void UAPInventoryComponent::GetAllSlots(TArray<FAPItemSlot>& OutEquipment, TArray<FAPItemSlot>& OutConsumable, TArray<FAPItemSlot>& OutMaterial, TArray<FAPItemSlot>& OutGrowth, TArray<FAPItemSlot>& OutQuest, TArray<FAPItemSlot>& OutMiscellaneous) const
{
	OutEquipment = EquipmentSlots; OutConsumable = ConsumableSlots; OutMaterial = MaterialSlots; OutGrowth = GrowthSlots; OutQuest = QuestSlots; OutMiscellaneous = MiscellaneousSlots;
}
void UAPInventoryComponent::RestoreAllSlots(const TArray<FAPItemSlot>& InEquipment, const TArray<FAPItemSlot>& InConsumable, const TArray<FAPItemSlot>& InMaterial, const TArray<FAPItemSlot>& InGrowth, const TArray<FAPItemSlot>& InQuest, const TArray<FAPItemSlot>& InMiscellaneous)
{
	EquipmentSlots = InEquipment; ConsumableSlots = InConsumable; MaterialSlots = InMaterial; GrowthSlots = InGrowth; QuestSlots = InQuest; MiscellaneousSlots = InMiscellaneous;
	// Snapshots carry live pointers, save files only ItemRefs: accept both, and never shrink below the initial size.
	const int32 Initial = FMath::Max(1, InitialSlotsPerTab);
	for (TArray<FAPItemSlot>* Slots : {&EquipmentSlots, &ConsumableSlots, &MaterialSlots, &GrowthSlots, &QuestSlots, &MiscellaneousSlots})
	{
		APItemSlots::Normalize(*Slots, this);
		if (Slots->Num() < Initial) Slots->SetNum(Initial);
	}
	NotifyInventoryChanged();
}
bool UAPInventoryComponent::ExpandTab(EAPItemCategory Category, int32 AdditionalSlots)
{
	if (AdditionalSlots <= 0 || !HasOwnerAuthority()) return false;
	GetMutableSlots(Category).AddDefaulted(AdditionalSlots); NotifyInventoryChanged(); return true;
}
bool UAPInventoryComponent::AddItem(UAPItemDataAsset* Item, int32 Quantity, int32& OutAddedQuantity)
{
	OutAddedQuantity = 0; if (!Item || Quantity <= 0 || !HasOwnerAuthority()) return false;
	TArray<FAPItemSlot>& Slots = GetMutableSlots(Item->Category); const int32 MaxStack = Item->GetMaxStackSize();
	for (FAPItemSlot& Slot : Slots) { if (Slot.Item != Item || Slot.Quantity >= MaxStack) continue; const int32 Added = FMath::Min(MaxStack - Slot.Quantity, Quantity - OutAddedQuantity); Slot.Quantity += Added; OutAddedQuantity += Added; if (OutAddedQuantity == Quantity) { NotifyInventoryChanged(); return true; } }
	for (FAPItemSlot& Slot : Slots) { if (!Slot.IsEmpty()) continue; const int32 Added = FMath::Min(MaxStack, Quantity - OutAddedQuantity); Slot.Item = Item; Slot.Quantity = Added; OutAddedQuantity += Added; if (OutAddedQuantity == Quantity) { NotifyInventoryChanged(); return true; } }
	if (OutAddedQuantity > 0) NotifyInventoryChanged(); return false;
}
bool UAPInventoryComponent::AddItems(const TArray<UAPItemDataAsset*>& Items)
{
	if (Items.IsEmpty() || !HasOwnerAuthority()) return false;

	// Work on copies first so chest rewards never leave the player with only a
	// subset of a roll because the inventory ran out of space midway through.
	TArray<FAPItemSlot> NewEquipment = EquipmentSlots, NewConsumable = ConsumableSlots, NewMaterial = MaterialSlots;
	TArray<FAPItemSlot> NewGrowth = GrowthSlots, NewQuest = QuestSlots, NewMiscellaneous = MiscellaneousSlots;
	auto GetSlots = [&NewEquipment, &NewConsumable, &NewMaterial, &NewGrowth, &NewQuest, &NewMiscellaneous](EAPItemCategory Category) -> TArray<FAPItemSlot>&
	{
		switch (Category) { case EAPItemCategory::Equipment: return NewEquipment; case EAPItemCategory::Consumable: return NewConsumable; case EAPItemCategory::Material: return NewMaterial; case EAPItemCategory::Growth: return NewGrowth; case EAPItemCategory::Quest: return NewQuest; default: return NewMiscellaneous; }
	};

	for (UAPItemDataAsset* Item : Items)
	{
		if (!Item) return false;
		TArray<FAPItemSlot>& Slots = GetSlots(Item->Category);
		const int32 MaxStack = Item->GetMaxStackSize();
		bool bAdded = false;
		for (FAPItemSlot& Slot : Slots)
		{
			if (Slot.Item == Item && Slot.Quantity < MaxStack) { ++Slot.Quantity; bAdded = true; break; }
		}
		if (!bAdded)
		{
			for (FAPItemSlot& Slot : Slots)
			{
				if (Slot.IsEmpty()) { Slot.Item = Item; Slot.Quantity = 1; bAdded = true; break; }
			}
		}
		if (!bAdded) return false;
	}

	EquipmentSlots = MoveTemp(NewEquipment); ConsumableSlots = MoveTemp(NewConsumable); MaterialSlots = MoveTemp(NewMaterial);
	GrowthSlots = MoveTemp(NewGrowth); QuestSlots = MoveTemp(NewQuest); MiscellaneousSlots = MoveTemp(NewMiscellaneous);
	NotifyInventoryChanged();
	return true;
}
bool UAPInventoryComponent::AddEquipmentItem(const FAPItemSlot& EquipmentItem)
{
	if (EquipmentItem.IsEmpty() || !EquipmentItem.Item || !EquipmentItem.Item->IsEquipment() || !HasOwnerAuthority()) return false;
	for (FAPItemSlot& Slot : EquipmentSlots)
	{
		if (!Slot.IsEmpty()) continue;
		Slot = EquipmentItem;
		Slot.Quantity = 1;
		Slot.EnhancementLevel = FMath::Clamp(Slot.EnhancementLevel, 0, 12);
		NotifyInventoryChanged();
		return true;
	}
	return false;
}
bool UAPInventoryComponent::RemoveItemAt(EAPItemCategory Category, int32 SlotIndex, int32 Quantity)
{
	if (!HasOwnerAuthority())
	{
		const FAPItemSlot Existing = GetSlot(Category, SlotIndex);
		if (Quantity <= 0 || Existing.IsEmpty() || Existing.Quantity < Quantity) return false;
		ServerRemoveItemAt(Category, SlotIndex, Quantity);
		return true;
	}
	TArray<FAPItemSlot>& Slots = GetMutableSlots(Category);
	if (Quantity <= 0 || !Slots.IsValidIndex(SlotIndex) || Slots[SlotIndex].IsEmpty() || Slots[SlotIndex].Quantity < Quantity) return false;
	Slots[SlotIndex].Quantity -= Quantity; if (Slots[SlotIndex].Quantity == 0) Slots[SlotIndex].Clear(); NotifyInventoryChanged(); return true;
}
bool UAPInventoryComponent::EnhanceEquipmentAt(int32 EquipmentSlotIndex)
{
	if (!EquipmentSlots.IsValidIndex(EquipmentSlotIndex)) return false;
	if (!HasOwnerAuthority()) { ServerEnhanceEquipmentAt(EquipmentSlotIndex); return true; }
	return EnhanceEquipment(EquipmentSlots[EquipmentSlotIndex]);
}
bool UAPInventoryComponent::EnhanceEquipment(FAPItemSlot& EquipmentItem)
{
	if (!HasOwnerAuthority()) return false;
	if (EquipmentItem.IsEmpty() || !EquipmentItem.Item || !EquipmentItem.Item->IsEquipment()
		|| !UAPProgressionLibrary::CanEnhanceEquipment(EquipmentItem.EnhancementLevel)) return false;
	const EAPEnhancementGemGrade RequiredGrade = UAPProgressionLibrary::GetRequiredGemGrade(EquipmentItem.EnhancementLevel);
	const int32 RequiredCount = UAPProgressionLibrary::GetRequiredGemCount(EquipmentItem.EnhancementLevel);
	if (GetEnhancementGemCount(RequiredGrade) < RequiredCount) return false;
	ConsumeEnhancementGems(RequiredGrade, RequiredCount);
	++EquipmentItem.EnhancementLevel;
	NotifyInventoryChanged();
	return true;
}
bool UAPInventoryComponent::TakeSingleItemFromSlot(int32 SlotIndex, FAPItemSlot& OutItem)
{
	OutItem.Clear();
	if (!HasOwnerAuthority()) return false;
	if (!EquipmentSlots.IsValidIndex(SlotIndex) || EquipmentSlots[SlotIndex].IsEmpty()) return false;
	OutItem = EquipmentSlots[SlotIndex];
	EquipmentSlots[SlotIndex].Clear();
	NotifyInventoryChanged();
	return true;
}
bool UAPInventoryComponent::SwapEquipmentSlot(int32 SlotIndex, FAPItemSlot& InOutItem)
{
	if (!EquipmentSlots.IsValidIndex(SlotIndex) || !HasOwnerAuthority()) return false;
	if (!InOutItem.IsEmpty() && (!InOutItem.Item || !InOutItem.Item->IsEquipment())) return false;
	FAPItemSlot Incoming = InOutItem;
	if (Incoming.IsEmpty()) Incoming.Clear();
	else { Incoming.Quantity = 1; Incoming.EnhancementLevel = FMath::Clamp(Incoming.EnhancementLevel, 0, 12); }
	InOutItem = EquipmentSlots[SlotIndex];
	EquipmentSlots[SlotIndex] = Incoming;
	NotifyInventoryChanged();
	return true;
}
int32 UAPInventoryComponent::GetEnhancementGemCount(EAPEnhancementGemGrade Grade) const
{
	int32 Count = 0;
	for (const FAPItemSlot& Slot : GrowthSlots)
		if (!Slot.IsEmpty() && Slot.Item && Slot.Item->bIsEnhancementGem && Slot.Item->EnhancementGemGrade == Grade) Count += Slot.Quantity;
	return Count;
}
void UAPInventoryComponent::ConsumeEnhancementGems(EAPEnhancementGemGrade Grade, int32 Quantity)
{
	for (FAPItemSlot& Slot : GrowthSlots)
	{
		if (Quantity <= 0) break;
		if (Slot.IsEmpty() || !Slot.Item || !Slot.Item->bIsEnhancementGem || Slot.Item->EnhancementGemGrade != Grade) continue;
		const int32 Consumed = FMath::Min(Quantity, Slot.Quantity);
		Slot.Quantity -= Consumed;
		Quantity -= Consumed;
		if (Slot.Quantity == 0) Slot.Clear();
	}
}
TArray<FAPItemSlot>& UAPInventoryComponent::GetMutableSlots(EAPItemCategory Category)
{
	switch (Category) { case EAPItemCategory::Equipment: return EquipmentSlots; case EAPItemCategory::Consumable: return ConsumableSlots; case EAPItemCategory::Material: return MaterialSlots; case EAPItemCategory::Growth: return GrowthSlots; case EAPItemCategory::Quest: return QuestSlots; default: return MiscellaneousSlots; }
}
const TArray<FAPItemSlot>& UAPInventoryComponent::GetSlotsInternal(EAPItemCategory Category) const
{
	switch (Category) { case EAPItemCategory::Equipment: return EquipmentSlots; case EAPItemCategory::Consumable: return ConsumableSlots; case EAPItemCategory::Material: return MaterialSlots; case EAPItemCategory::Growth: return GrowthSlots; case EAPItemCategory::Quest: return QuestSlots; default: return MiscellaneousSlots; }
}

bool UAPInventoryComponent::MoveItem(EAPItemCategory Category, int32 FromSlotIndex, int32 ToSlotIndex)
{
	TArray<FAPItemSlot>& Slots = GetMutableSlots(Category);
	if (FromSlotIndex == ToSlotIndex || !Slots.IsValidIndex(FromSlotIndex) || !Slots.IsValidIndex(ToSlotIndex) || Slots[FromSlotIndex].IsEmpty()) return false;
	if (!HasOwnerAuthority()) { ServerMoveItem(Category, FromSlotIndex, ToSlotIndex); return true; }

	FAPItemSlot& From = Slots[FromSlotIndex];
	FAPItemSlot& To = Slots[ToSlotIndex];
	if (!To.IsEmpty() && To.Item == From.Item && From.Item && From.Item->GetMaxStackSize() > 1)
	{
		// Merge into the destination stack; whatever does not fit stays in the source slot.
		const int32 Moved = FMath::Min(From.Quantity, From.Item->GetMaxStackSize() - To.Quantity);
		if (Moved <= 0) return false;
		To.Quantity += Moved;
		From.Quantity -= Moved;
		if (From.Quantity <= 0) From.Clear();
	}
	else
	{
		Swap(From, To);
	}
	NotifyInventoryChanged();
	return true;
}
int32 UAPInventoryComponent::CountItem(const UAPItemDataAsset* Item) const
{
	if (!Item) return 0;
	int32 Total = 0;
	for (const FAPItemSlot& Slot : GetSlotsInternal(Item->Category)) if (!Slot.IsEmpty() && Slot.Item == Item) Total += Slot.Quantity;
	return Total;
}
bool UAPInventoryComponent::RemoveItemByDefinition(UAPItemDataAsset* Item, int32 Quantity)
{
	if (!Item || Quantity <= 0 || !HasOwnerAuthority() || CountItem(Item) < Quantity) return false;
	TArray<FAPItemSlot>& Slots = GetMutableSlots(Item->Category);
	while (Quantity > 0)
	{
		int32 Best = INDEX_NONE;
		for (int32 Index = 0; Index < Slots.Num(); ++Index)
			if (!Slots[Index].IsEmpty() && Slots[Index].Item == Item && (Best == INDEX_NONE || Slots[Index].Quantity < Slots[Best].Quantity)) Best = Index;
		if (Best == INDEX_NONE) break;
		const int32 Taken = FMath::Min(Quantity, Slots[Best].Quantity);
		Slots[Best].Quantity -= Taken;
		Quantity -= Taken;
		if (Slots[Best].Quantity <= 0) Slots[Best].Clear();
	}
	NotifyInventoryChanged();
	return Quantity == 0;
}
bool UAPInventoryComponent::CanAddItems(const TArray<UAPItemDataAsset*>& Items) const
{
	TArray<FAPItemSlot> NewEquipment = EquipmentSlots, NewConsumable = ConsumableSlots, NewMaterial = MaterialSlots;
	TArray<FAPItemSlot> NewGrowth = GrowthSlots, NewQuest = QuestSlots, NewMiscellaneous = MiscellaneousSlots;
	auto GetSlots = [&](EAPItemCategory Category) -> TArray<FAPItemSlot>&
	{
		switch (Category) { case EAPItemCategory::Equipment: return NewEquipment; case EAPItemCategory::Consumable: return NewConsumable; case EAPItemCategory::Material: return NewMaterial; case EAPItemCategory::Growth: return NewGrowth; case EAPItemCategory::Quest: return NewQuest; default: return NewMiscellaneous; }
	};
	for (UAPItemDataAsset* Item : Items)
	{
		if (!Item) return false;
		TArray<FAPItemSlot>& Slots = GetSlots(Item->Category);
		bool bAdded = false;
		for (FAPItemSlot& Slot : Slots) if (Slot.Item == Item && Slot.Quantity > 0 && Slot.Quantity < Item->GetMaxStackSize()) { ++Slot.Quantity; bAdded = true; break; }
		if (!bAdded) for (FAPItemSlot& Slot : Slots) if (Slot.IsEmpty()) { Slot.Item = Item; Slot.Quantity = 1; bAdded = true; break; }
		if (!bAdded) return false;
	}
	return true;
}
int32 UAPInventoryComponent::GetFreeSlotCount(EAPItemCategory Category) const
{
	return GetSlotCapacity(Category) - GetUsedSlotCount(Category);
}
void UAPInventoryComponent::ServerRemoveItemAt_Implementation(EAPItemCategory Category, int32 SlotIndex, int32 Quantity) { RemoveItemAt(Category, SlotIndex, Quantity); }
void UAPInventoryComponent::ServerMoveItem_Implementation(EAPItemCategory Category, int32 FromSlotIndex, int32 ToSlotIndex) { MoveItem(Category, FromSlotIndex, ToSlotIndex); }
void UAPInventoryComponent::ServerEnhanceEquipmentAt_Implementation(int32 EquipmentSlotIndex) { EnhanceEquipmentAt(EquipmentSlotIndex); }
