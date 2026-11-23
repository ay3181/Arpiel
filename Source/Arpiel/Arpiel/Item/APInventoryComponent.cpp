#include "Arpiel/Item/APInventoryComponent.h"
#include "Arpiel/Item/APItemDataAsset.h"
#include "Arpiel/Gameplay/APProgression.h"

UAPInventoryComponent::UAPInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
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
	OnInventoryChanged.Broadcast();
}
bool UAPInventoryComponent::ExpandTab(EAPItemCategory Category, int32 AdditionalSlots)
{
	if (AdditionalSlots <= 0) return false;
	GetMutableSlots(Category).AddDefaulted(AdditionalSlots); OnInventoryChanged.Broadcast(); return true;
}
bool UAPInventoryComponent::AddItem(UAPItemDataAsset* Item, int32 Quantity, int32& OutAddedQuantity)
{
	OutAddedQuantity = 0; if (!Item || Quantity <= 0) return false;
	TArray<FAPItemSlot>& Slots = GetMutableSlots(Item->Category); const int32 MaxStack = Item->GetMaxStackSize();
	for (FAPItemSlot& Slot : Slots) { if (Slot.Item != Item || Slot.Quantity >= MaxStack) continue; const int32 Added = FMath::Min(MaxStack - Slot.Quantity, Quantity - OutAddedQuantity); Slot.Quantity += Added; OutAddedQuantity += Added; if (OutAddedQuantity == Quantity) { OnInventoryChanged.Broadcast(); return true; } }
	for (FAPItemSlot& Slot : Slots) { if (!Slot.IsEmpty()) continue; const int32 Added = FMath::Min(MaxStack, Quantity - OutAddedQuantity); Slot.Item = Item; Slot.Quantity = Added; OutAddedQuantity += Added; if (OutAddedQuantity == Quantity) { OnInventoryChanged.Broadcast(); return true; } }
	if (OutAddedQuantity > 0) OnInventoryChanged.Broadcast(); return false;
}
bool UAPInventoryComponent::AddItems(const TArray<UAPItemDataAsset*>& Items)
{
	if (Items.IsEmpty()) return false;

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
	OnInventoryChanged.Broadcast();
	return true;
}
bool UAPInventoryComponent::AddEquipmentItem(const FAPItemSlot& EquipmentItem)
{
	if (EquipmentItem.IsEmpty() || !EquipmentItem.Item || !EquipmentItem.Item->IsEquipment()) return false;
	for (FAPItemSlot& Slot : EquipmentSlots)
	{
		if (!Slot.IsEmpty()) continue;
		Slot = EquipmentItem;
		Slot.Quantity = 1;
		Slot.EnhancementLevel = FMath::Clamp(Slot.EnhancementLevel, 0, 12);
		OnInventoryChanged.Broadcast();
		return true;
	}
	return false;
}
bool UAPInventoryComponent::RemoveItemAt(EAPItemCategory Category, int32 SlotIndex, int32 Quantity)
{
	TArray<FAPItemSlot>& Slots = GetMutableSlots(Category);
	if (Quantity <= 0 || !Slots.IsValidIndex(SlotIndex) || Slots[SlotIndex].IsEmpty() || Slots[SlotIndex].Quantity < Quantity) return false;
	Slots[SlotIndex].Quantity -= Quantity; if (Slots[SlotIndex].Quantity == 0) Slots[SlotIndex].Clear(); OnInventoryChanged.Broadcast(); return true;
}
bool UAPInventoryComponent::EnhanceEquipmentAt(int32 EquipmentSlotIndex)
{
	if (!EquipmentSlots.IsValidIndex(EquipmentSlotIndex)) return false;
	return EnhanceEquipment(EquipmentSlots[EquipmentSlotIndex]);
}
bool UAPInventoryComponent::EnhanceEquipment(FAPItemSlot& EquipmentItem)
{
	if (EquipmentItem.IsEmpty() || !EquipmentItem.Item || !EquipmentItem.Item->IsEquipment()
		|| !UAPProgressionLibrary::CanEnhanceEquipment(EquipmentItem.EnhancementLevel)) return false;
	const EAPEnhancementGemGrade RequiredGrade = UAPProgressionLibrary::GetRequiredGemGrade(EquipmentItem.EnhancementLevel);
	const int32 RequiredCount = UAPProgressionLibrary::GetRequiredGemCount(EquipmentItem.EnhancementLevel);
	if (GetEnhancementGemCount(RequiredGrade) < RequiredCount) return false;
	ConsumeEnhancementGems(RequiredGrade, RequiredCount);
	++EquipmentItem.EnhancementLevel;
	OnInventoryChanged.Broadcast();
	return true;
}
bool UAPInventoryComponent::TakeSingleItemFromSlot(int32 SlotIndex, FAPItemSlot& OutItem)
{
	OutItem.Clear();
	if (!EquipmentSlots.IsValidIndex(SlotIndex) || EquipmentSlots[SlotIndex].IsEmpty()) return false;
	OutItem = EquipmentSlots[SlotIndex];
	EquipmentSlots[SlotIndex].Clear();
	OnInventoryChanged.Broadcast();
	return true;
}
bool UAPInventoryComponent::SwapEquipmentSlot(int32 SlotIndex, FAPItemSlot& InOutItem)
{
	if (!EquipmentSlots.IsValidIndex(SlotIndex)) return false;
	if (!InOutItem.IsEmpty() && (!InOutItem.Item || !InOutItem.Item->IsEquipment())) return false;
	FAPItemSlot Incoming = InOutItem;
	if (Incoming.IsEmpty()) Incoming.Clear();
	else { Incoming.Quantity = 1; Incoming.EnhancementLevel = FMath::Clamp(Incoming.EnhancementLevel, 0, 12); }
	InOutItem = EquipmentSlots[SlotIndex];
	EquipmentSlots[SlotIndex] = Incoming;
	OnInventoryChanged.Broadcast();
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
