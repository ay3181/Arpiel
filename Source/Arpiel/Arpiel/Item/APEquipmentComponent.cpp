#include "Arpiel/Item/APEquipmentComponent.h"
#include "Arpiel/Item/APInventoryComponent.h"
#include "Arpiel/Item/APItemDataAsset.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Net/UnrealNetwork.h"

UAPEquipmentComponent::UAPEquipmentComponent() { PrimaryComponentTick.bCanEverTick = false; SetIsReplicatedByDefault(true); }
void UAPEquipmentComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UAPEquipmentComponent, Weapon);
	DOREPLIFETIME(UAPEquipmentComponent, Head);
	DOREPLIFETIME(UAPEquipmentComponent, UpperBody);
	DOREPLIFETIME(UAPEquipmentComponent, LowerBody);
	DOREPLIFETIME(UAPEquipmentComponent, Shoes);
	DOREPLIFETIME(UAPEquipmentComponent, AccessorySlots);
}
bool UAPEquipmentComponent::HasOwnerAuthority() const { const AActor* Owner = GetOwner(); return Owner && Owner->HasAuthority(); }
void UAPEquipmentComponent::NotifyEquipmentChanged()
{
	if (HasOwnerAuthority())
	{
		Weapon.SyncRef(); Head.SyncRef(); UpperBody.SyncRef(); LowerBody.SyncRef(); Shoes.SyncRef();
		APItemSlots::SyncRefs(AccessorySlots);
	}
	OnEquipmentChanged.Broadcast();
}
void UAPEquipmentComponent::OnRep_Equipment()
{
	for (FAPItemSlot* Slot : {&Weapon, &Head, &UpperBody, &LowerBody, &Shoes}) if (!Slot->ResolveRef(this)) Slot->Clear();
	APItemSlots::ResolveRefs(AccessorySlots, this);
	OnEquipmentChanged.Broadcast();
}
void UAPEquipmentComponent::BeginPlay()
{
	Super::BeginPlay(); Inventory = GetOwner() ? GetOwner()->FindComponentByClass<UAPInventoryComponent>() : nullptr;
	// Only grow: a map-transition restore may already have run with expanded (and occupied) accessory slots.
	if (AccessorySlots.Num() < FMath::Max(1, InitialAccessorySlots)) AccessorySlots.SetNum(FMath::Max(1, InitialAccessorySlots));
}
bool UAPEquipmentComponent::SetAccessorySlotCount(int32 NewSlotCount)
{
	if (NewSlotCount < 1) return false;
	if (!HasOwnerAuthority()) { ServerSetAccessorySlotCount(NewSlotCount); return true; }
	if (NewSlotCount < AccessorySlots.Num()) for (int32 Index = NewSlotCount; Index < AccessorySlots.Num(); ++Index) if (!AccessorySlots[Index].IsEmpty()) return false;
	AccessorySlots.SetNum(NewSlotCount); NotifyEquipmentChanged(); return true;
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
	// Accept live snapshots and ItemRef-only save data alike.
	for (FAPItemSlot* Slot : {&Weapon, &Head, &UpperBody, &LowerBody, &Shoes}) APItemSlots::Normalize(*Slot, this);
	APItemSlots::Normalize(AccessorySlots, this);
	if (AccessorySlots.Num() < FMath::Max(1, InitialAccessorySlots)) AccessorySlots.SetNum(FMath::Max(1, InitialAccessorySlots));
	NotifyEquipmentChanged();
}
bool UAPEquipmentComponent::EquipFromInventory(int32 InventorySlotIndex, int32 AccessoryIndex)
{
	if (!Inventory) Inventory = GetOwner() ? GetOwner()->FindComponentByClass<UAPInventoryComponent>() : nullptr;
	const FAPItemSlot Candidate = Inventory ? Inventory->GetSlot(EAPItemCategory::Equipment, InventorySlotIndex) : FAPItemSlot();
	if (Candidate.IsEmpty() || !Candidate.Item || !CanEquipItem(Candidate.Item)) return false;
	if (!HasOwnerAuthority()) { ServerEquipFromInventory(InventorySlotIndex, AccessoryIndex); return true; }
	const EAPEquipmentSlot TargetSlot = Candidate.Item->GetEquipmentSlot();
	if (TargetSlot == EAPEquipmentSlot::Accessory && AccessoryIndex < 0)
	{
		const int32 EmptyIndex = AccessorySlots.IndexOfByPredicate([](const FAPItemSlot& Slot) { return Slot.IsEmpty(); });
		AccessoryIndex = EmptyIndex != INDEX_NONE ? EmptyIndex : 0;
	}
	FAPItemSlot* Destination = GetMutableEquippedItem(TargetSlot, FMath::Max(0, AccessoryIndex)); if (!Destination) return false;
	// Swap in place: the old item (or nothing) takes the new item's inventory slot, so a full tab never blocks a swap.
	FAPItemSlot Item = Destination->IsEmpty() ? FAPItemSlot() : *Destination;
	if (!Inventory->SwapEquipmentSlot(InventorySlotIndex, Item)) return false;
	*Destination = Item;
	NotifyEquipmentChanged();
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
	if (!HasOwnerAuthority())
	{
		if (Inventory->GetFreeSlotCount(EAPItemCategory::Equipment) <= 0) return false;
		ServerUnequip(Slot, AccessoryIndex);
		return true;
	}
	if (!Inventory->AddEquipmentItem(*Equipped)) return false;
	Equipped->Clear(); NotifyEquipmentChanged(); return true;
}
bool UAPEquipmentComponent::EnhanceEquipped(EAPEquipmentSlot Slot, int32 AccessoryIndex)
{
	if (!Inventory) Inventory = GetOwner() ? GetOwner()->FindComponentByClass<UAPInventoryComponent>() : nullptr;
	FAPItemSlot* Equipped = GetMutableEquippedItem(Slot, AccessoryIndex);
	if (!Inventory || !Equipped || Equipped->IsEmpty()) return false;
	if (!HasOwnerAuthority()) { ServerEnhanceEquipped(Slot, AccessoryIndex); return true; }
	if (!Inventory->EnhanceEquipment(*Equipped)) return false;
	NotifyEquipmentChanged();
	return true;
}
FAPItemSlot* UAPEquipmentComponent::GetMutableEquippedItem(EAPEquipmentSlot Slot, int32 AccessoryIndex)
{
	switch (Slot) { case EAPEquipmentSlot::Weapon: return &Weapon; case EAPEquipmentSlot::Head: return &Head; case EAPEquipmentSlot::UpperBody: return &UpperBody; case EAPEquipmentSlot::LowerBody: return &LowerBody; case EAPEquipmentSlot::Shoes: return &Shoes; case EAPEquipmentSlot::Accessory: return AccessorySlots.IsValidIndex(AccessoryIndex) ? &AccessorySlots[AccessoryIndex] : nullptr; default: return nullptr; }
}
const FAPItemSlot* UAPEquipmentComponent::GetEquippedItemPtr(EAPEquipmentSlot Slot, int32 AccessoryIndex) const { return const_cast<UAPEquipmentComponent*>(this)->GetMutableEquippedItem(Slot, AccessoryIndex); }
void UAPEquipmentComponent::ServerEquipFromInventory_Implementation(int32 InventorySlotIndex, int32 AccessoryIndex) { EquipFromInventory(InventorySlotIndex, AccessoryIndex); }
void UAPEquipmentComponent::ServerUnequip_Implementation(EAPEquipmentSlot Slot, int32 AccessoryIndex) { Unequip(Slot, AccessoryIndex); }
void UAPEquipmentComponent::ServerEnhanceEquipped_Implementation(EAPEquipmentSlot Slot, int32 AccessoryIndex) { EnhanceEquipped(Slot, AccessoryIndex); }
void UAPEquipmentComponent::ServerSetAccessorySlotCount_Implementation(int32 NewSlotCount) { SetAccessorySlotCount(NewSlotCount); }
