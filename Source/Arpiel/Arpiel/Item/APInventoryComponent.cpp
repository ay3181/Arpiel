#include "Arpiel/Item/APInventoryComponent.h"
#include "Arpiel/Item/APItemDataAsset.h"

UAPInventoryComponent::UAPInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	EquipmentSlots.SetNum(InitialSlotsPerTab); ConsumableSlots.SetNum(InitialSlotsPerTab); MaterialSlots.SetNum(InitialSlotsPerTab); QuestSlots.SetNum(InitialSlotsPerTab); MiscellaneousSlots.SetNum(InitialSlotsPerTab);
}
int32 UAPInventoryComponent::GetSlotCapacity(EAPItemCategory Category) const { return GetSlotsInternal(Category).Num(); }
int32 UAPInventoryComponent::GetUsedSlotCount(EAPItemCategory Category) const
{
	int32 UsedSlots = 0;
	for (const FAPItemSlot& Slot : GetSlotsInternal(Category)) if (!Slot.IsEmpty()) ++UsedSlots;
	return UsedSlots;
}
FAPItemSlot UAPInventoryComponent::GetSlot(EAPItemCategory Category, int32 SlotIndex) const { const TArray<FAPItemSlot>& Slots = GetSlotsInternal(Category); return Slots.IsValidIndex(SlotIndex) ? Slots[SlotIndex] : FAPItemSlot(); }
void UAPInventoryComponent::GetAllSlots(TArray<FAPItemSlot>& OutEquipment, TArray<FAPItemSlot>& OutConsumable, TArray<FAPItemSlot>& OutMaterial, TArray<FAPItemSlot>& OutQuest, TArray<FAPItemSlot>& OutMiscellaneous) const
{
	OutEquipment = EquipmentSlots; OutConsumable = ConsumableSlots; OutMaterial = MaterialSlots; OutQuest = QuestSlots; OutMiscellaneous = MiscellaneousSlots;
}
void UAPInventoryComponent::RestoreAllSlots(const TArray<FAPItemSlot>& InEquipment, const TArray<FAPItemSlot>& InConsumable, const TArray<FAPItemSlot>& InMaterial, const TArray<FAPItemSlot>& InQuest, const TArray<FAPItemSlot>& InMiscellaneous)
{
	EquipmentSlots = InEquipment; ConsumableSlots = InConsumable; MaterialSlots = InMaterial; QuestSlots = InQuest; MiscellaneousSlots = InMiscellaneous;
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
bool UAPInventoryComponent::RemoveItemAt(EAPItemCategory Category, int32 SlotIndex, int32 Quantity)
{
	TArray<FAPItemSlot>& Slots = GetMutableSlots(Category);
	if (Quantity <= 0 || !Slots.IsValidIndex(SlotIndex) || Slots[SlotIndex].IsEmpty() || Slots[SlotIndex].Quantity < Quantity) return false;
	Slots[SlotIndex].Quantity -= Quantity; if (Slots[SlotIndex].Quantity == 0) Slots[SlotIndex].Clear(); OnInventoryChanged.Broadcast(); return true;
}
bool UAPInventoryComponent::TakeSingleItemFromSlot(int32 SlotIndex, UAPItemDataAsset*& OutItem)
{
	OutItem = nullptr; if (!EquipmentSlots.IsValidIndex(SlotIndex) || EquipmentSlots[SlotIndex].IsEmpty()) return false;
	OutItem = EquipmentSlots[SlotIndex].Item; return RemoveItemAt(EAPItemCategory::Equipment, SlotIndex);
}
TArray<FAPItemSlot>& UAPInventoryComponent::GetMutableSlots(EAPItemCategory Category)
{
	switch (Category) { case EAPItemCategory::Equipment: return EquipmentSlots; case EAPItemCategory::Consumable: return ConsumableSlots; case EAPItemCategory::Material: return MaterialSlots; case EAPItemCategory::Quest: return QuestSlots; default: return MiscellaneousSlots; }
}
const TArray<FAPItemSlot>& UAPInventoryComponent::GetSlotsInternal(EAPItemCategory Category) const
{
	switch (Category) { case EAPItemCategory::Equipment: return EquipmentSlots; case EAPItemCategory::Consumable: return ConsumableSlots; case EAPItemCategory::Material: return MaterialSlots; case EAPItemCategory::Quest: return QuestSlots; default: return MiscellaneousSlots; }
}
