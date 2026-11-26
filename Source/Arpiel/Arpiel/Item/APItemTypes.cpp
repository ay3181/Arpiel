#include "Arpiel/Item/APItemTypes.h"

#include "Arpiel/Core/APGameInstance.h"
#include "Arpiel/Item/APItemDataAsset.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

FAPItemRef FAPItemRef::FromItem(const UAPItemDataAsset* Item)
{
	FAPItemRef Ref;
	if (!Item)
	{
		return Ref;
	}

	// Runtime definitions are transient objects owned by the GameInstance (one per DataTable row).
	const bool bRuntimeDefinition = Item->HasAnyFlags(RF_Transient) || !Item->IsAsset();
	if (bRuntimeDefinition)
	{
		Ref.Row = Item->Category == EAPItemCategory::Consumable ? Item->ConsumableRow : Item->EquipmentRow;
	}
	else
	{
		Ref.Asset = const_cast<UAPItemDataAsset*>(Item);
	}
	return Ref;
}

UAPItemDataAsset* FAPItemRef::Resolve(const UObject* WorldContextObject) const
{
	if (!Asset.IsNull())
	{
		return Asset.LoadSynchronous();
	}
	if (!Row.DataTable || Row.RowName.IsNone())
	{
		return nullptr;
	}

	const UWorld* World = GEngine && WorldContextObject ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (UAPGameInstance* GameInstance = World ? World->GetGameInstance<UAPGameInstance>() : nullptr)
	{
		return GameInstance->ResolveItemDataTableRow(Row);
	}
	return nullptr;
}

void FAPItemSlot::SyncRef()
{
	if (IsEmpty()) Clear();
	else ItemRef = FAPItemRef::FromItem(Item.Get());
}

bool FAPItemSlot::ResolveRef(const UObject* WorldContextObject)
{
	if (Quantity <= 0 || !ItemRef.IsSet())
	{
		Item = nullptr;
		return !ItemRef.IsSet();
	}
	Item = ItemRef.Resolve(WorldContextObject);
	return Item != nullptr;
}

namespace APItemSlots
{
	void SyncRefs(TArray<FAPItemSlot>& Slots)
	{
		for (FAPItemSlot& Slot : Slots) Slot.SyncRef();
	}

	void ResolveRefs(TArray<FAPItemSlot>& Slots, const UObject* WorldContextObject)
	{
		for (FAPItemSlot& Slot : Slots)
		{
			if (!Slot.ResolveRef(WorldContextObject)) Slot.Clear();
		}
	}

	void Normalize(FAPItemSlot& Slot, const UObject* WorldContextObject)
	{
		if (Slot.Item && Slot.Quantity > 0) { Slot.SyncRef(); return; }
		if (!Slot.ResolveRef(WorldContextObject) || Slot.IsEmpty()) Slot.Clear();
	}

	void Normalize(TArray<FAPItemSlot>& Slots, const UObject* WorldContextObject)
	{
		for (FAPItemSlot& Slot : Slots) Normalize(Slot, WorldContextObject);
	}
}
