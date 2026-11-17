#include "Arpiel/Item/APEquipmentComponent.h"
#include "Arpiel/Item/APInventoryComponent.h"
#include "Arpiel/Item/APItemDataAsset.h"
#include "Arpiel/Character/Player/APPlayerState.h"

UAPEquipmentComponent::UAPEquipmentComponent() { PrimaryComponentTick.bCanEverTick = false; }
void UAPEquipmentComponent::BeginPlay()
{
	Super::BeginPlay(); Inventory = GetOwner() ? GetOwner()->FindComponentByClass<UAPInventoryComponent>() : nullptr;
	AccessorySlots.SetNum(FMath::Max(1, InitialAccessorySlots));
}
bool UAPEquipmentComponent::SetAccessorySlotCount(int32 NewSlotCount)
{
	if (NewSlotCount < 1) return false;
	if (NewSlotCount < AccessorySlots.Num()) for (int32 Index = NewSlotCount; Index < AccessorySlots.Num(); ++Index) if (!AccessorySlots[Index].IsEmpty()) return false;
	AccessorySlots.SetNum(NewSlotCount); OnEquipmentChanged.Broadcast(); return true;
}
FAPItemSlot UAPEquipmentComponent::GetEquippedItem(EAPEquipmentSlot Slot, int32 AccessoryIndex) const
{
	const FAPItemSlot* Item = GetEquippedItemPtr(Slot, AccessoryIndex); return Item ? *Item : FAPItemSlot();
}
void UAPEquipmentComponent::GetAllEquippedItems(FAPItemSlot& OutWeapon, FAPItemSlot& OutHead, FAPItemSlot& OutUpperBody, FAPItemSlot& OutLowerBody, FAPItemSlot& OutShoes, TArray<FAPItemSlot>& OutAccessories) const
{
	OutWeapon = Weapon; OutHead = Head; OutUpperBody = UpperBody; OutLowerBody = LowerBody; OutShoes = Shoes; OutAccessories = AccessorySlots;
}
void UAPEquipmentComponent::RestoreAllEquippedItems(const FAPItemSlot& InWeapon, const FAPItemSlot& InHead, const FAPItemSlot& InUpperBody, const FAPItemSlot& InLowerBody, const FAPItemSlot& InShoes, const TArray<FAPItemSlot>& InAccessories)
{
	Weapon = InWeapon; Head = InHead; UpperBody = InUpperBody; LowerBody = InLowerBody; Shoes = InShoes; AccessorySlots = InAccessories;
	if (AccessorySlots.IsEmpty()) AccessorySlots.SetNum(1);
	OnEquipmentChanged.Broadcast();
}
bool UAPEquipmentComponent::EquipFromInventory(int32 InventorySlotIndex, int32 AccessoryIndex)
{
	if (!Inventory) Inventory = GetOwner() ? GetOwner()->FindComponentByClass<UAPInventoryComponent>() : nullptr;
	const FAPItemSlot Candidate = Inventory ? Inventory->GetSlot(EAPItemCategory::Equipment, InventorySlotIndex) : FAPItemSlot();
	if (Candidate.IsEmpty() || !Candidate.Item || !CanEquipItem(Candidate.Item)) return false;
	FAPItemSlot* Destination = GetMutableEquippedItem(Candidate.Item->GetEquipmentSlot(), AccessoryIndex); if (!Destination) return false;
	if (!Destination->IsEmpty() && !Inventory->AddEquipmentItem(*Destination)) return false;
	FAPItemSlot TakenItem;
	if (!Inventory->TakeSingleItemFromSlot(InventorySlotIndex, TakenItem)) return false;
	*Destination = TakenItem;
	OnEquipmentChanged.Broadcast();
	return true;
}
bool UAPEquipmentComponent::CanEquipItem(const UAPItemDataAsset* Item) const
{
	if (!Item || !Item->IsEquipment()) return false;
	// The component lives on AAPPlayerState; other owners have no class restriction.
	const AAPPlayerState* PlayerState = Cast<AAPPlayerState>(GetOwner());
	return Item->CanBeEquippedBy(PlayerState ? PlayerState->GetCharacterClass() : EAPCharacterClass::None);
}
bool UAPEquipmentComponent::Unequip(EAPEquipmentSlot Slot, int32 AccessoryIndex)
{
	if (!Inventory) Inventory = GetOwner() ? GetOwner()->FindComponentByClass<UAPInventoryComponent>() : nullptr;
	FAPItemSlot* Equipped = GetMutableEquippedItem(Slot, AccessoryIndex);
	if (!Inventory || !Equipped || Equipped->IsEmpty()) return false;
	if (!Inventory->AddEquipmentItem(*Equipped)) return false;
	Equipped->Clear(); OnEquipmentChanged.Broadcast(); return true;
}
bool UAPEquipmentComponent::EnhanceEquipped(EAPEquipmentSlot Slot, int32 AccessoryIndex)
{
	if (!Inventory) Inventory = GetOwner() ? GetOwner()->FindComponentByClass<UAPInventoryComponent>() : nullptr;
	FAPItemSlot* Equipped = GetMutableEquippedItem(Slot, AccessoryIndex);
	if (!Inventory || !Equipped || Equipped->IsEmpty() || !Inventory->EnhanceEquipment(*Equipped)) return false;
	OnEquipmentChanged.Broadcast();
	return true;
}
FAPItemSlot* UAPEquipmentComponent::GetMutableEquippedItem(EAPEquipmentSlot Slot, int32 AccessoryIndex)
{
	switch (Slot) { case EAPEquipmentSlot::Weapon: return &Weapon; case EAPEquipmentSlot::Head: return &Head; case EAPEquipmentSlot::UpperBody: return &UpperBody; case EAPEquipmentSlot::LowerBody: return &LowerBody; case EAPEquipmentSlot::Shoes: return &Shoes; case EAPEquipmentSlot::Accessory: return AccessorySlots.IsValidIndex(AccessoryIndex) ? &AccessorySlots[AccessoryIndex] : nullptr; default: return nullptr; }
}
const FAPItemSlot* UAPEquipmentComponent::GetEquippedItemPtr(EAPEquipmentSlot Slot, int32 AccessoryIndex) const { return const_cast<UAPEquipmentComponent*>(this)->GetMutableEquippedItem(Slot, AccessoryIndex); }
