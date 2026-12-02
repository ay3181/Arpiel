#pragma once

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Item/APInventoryComponent.h"
#include "Arpiel/Item/APItemDataAsset.h"
#include "Components/ComboBoxString.h"

/** Stable inventory coordinates behind a shop/trade picker (labels are never parsed). */
namespace APInventoryUI
{
	using FSlotKey = TPair<EAPItemCategory, int32>;
	inline void Fill(UComboBoxString* Combo, const AAPPlayerState* State, TArray<FSlotKey>& Keys)
	{
		if (!Combo) return;
		const int32 OldIndex = Combo->GetSelectedIndex();
		const FSlotKey OldKey = Keys.IsValidIndex(OldIndex) ? Keys[OldIndex] : FSlotKey(EAPItemCategory::Equipment, INDEX_NONE);
		TArray<FString> Labels;
		TArray<FSlotKey> NewKeys;
		const UAPInventoryComponent* Inventory = State ? State->GetInventory() : nullptr;
		if (Inventory) for (uint8 Category = 0; Category <= static_cast<uint8>(EAPItemCategory::Miscellaneous); ++Category)
		{
			const auto Kind = static_cast<EAPItemCategory>(Category);
			for (int32 Index = 0; Index < Inventory->GetSlotCapacity(Kind); ++Index)
			{
				const FAPItemSlot Slot = Inventory->GetSlot(Kind, Index);
				if (Slot.IsEmpty()) continue;
				NewKeys.Emplace(Kind, Index);
				Labels.Add(FString::Printf(TEXT("[%d:%d] %s (+%d) x%d"), Category + 1, Index + 1,
					*Slot.Item->GetItemDisplayName().ToString(), Slot.EnhancementLevel, Slot.Quantity));
			}
		}
		bool bSame = Labels.Num() == Combo->GetOptionCount();
		for (int32 Index = 0; bSame && Index < Labels.Num(); ++Index) bSame = Combo->GetOptionAtIndex(Index) == Labels[Index];
		if (bSame) return;
		Keys = MoveTemp(NewKeys);
		Combo->ClearOptions();
		for (const FString& Label : Labels) Combo->AddOption(Label);
		const int32 Restored = Keys.IndexOfByPredicate([&OldKey](const FSlotKey& Key) { return Key == OldKey; });
		if (!Keys.IsEmpty()) Combo->SetSelectedIndex(Restored == INDEX_NONE ? 0 : Restored);
	}
}
