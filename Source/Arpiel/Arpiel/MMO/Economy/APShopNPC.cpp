#include "Arpiel/MMO/Economy/APShopNPC.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Core/APGameInstance.h"
#include "Arpiel/Core/APMMOSettings.h"
#include "Arpiel/Item/APInventoryComponent.h"
#include "Arpiel/Item/APItemDataAsset.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

AAPShopNPC::AAPShopNPC()
{
	InteractionPrompt = NSLOCTEXT("Shop", "ShopPrompt", "Shop");
}

UAPItemDataAsset* AAPShopNPC::GetEntryItem(int32 EntryIndex) const
{
	if (!Entries.IsValidIndex(EntryIndex)) return nullptr;
	const FAPShopEntry& Entry = Entries[EntryIndex];
	if (Entry.ItemRow.DataTable && !Entry.ItemRow.RowName.IsNone())
	{
		UAPGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance<UAPGameInstance>() : nullptr;
		return GameInstance ? GameInstance->ResolveItemDataTableRow(Entry.ItemRow) : nullptr;
	}
	return Entry.ItemAsset;
}

int32 AAPShopNPC::GetEntryPrice(int32 EntryIndex) const
{
	if (!Entries.IsValidIndex(EntryIndex)) return 0;
	if (Entries[EntryIndex].Price > 0) return Entries[EntryIndex].Price;
	const UAPItemDataAsset* Item = GetEntryItem(EntryIndex);
	const int32 SellPrice = Item ? Item->GetItemSellPrice() : 0;
	return FMath::Max(1, FMath::RoundToInt(SellPrice * GetDefault<UAPMMOSettings>()->DefaultBuyPriceMultiplier));
}

bool AAPShopNPC::IsInShopRange(const AAPPlayerState* Player) const
{
	const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	return Pawn && FVector::Dist2D(Pawn->GetActorLocation(), GetActorLocation()) <= GetDefault<UAPMMOSettings>()->ShopRange;
}

bool AAPShopNPC::Buy(AAPPlayerState* Buyer, int32 EntryIndex, int32 Count, FString& OutError) const
{
	UAPItemDataAsset* Item = GetEntryItem(EntryIndex);
	UAPInventoryComponent* Inventory = Buyer ? Buyer->GetInventory() : nullptr;
	Count = FMath::Clamp(Count, 1, 99);
	if (!Item || !Inventory) { OutError = TEXT("구매할 수 없는 상품입니다."); return false; }
	if (!IsInShopRange(Buyer)) { OutError = TEXT("상인과 너무 멀리 떨어져 있습니다."); return false; }
	const int64 TotalPrice = static_cast<int64>(GetEntryPrice(EntryIndex)) * Count;
	if (TotalPrice > Buyer->GetGold()) { OutError = TEXT("골드가 부족합니다."); return false; }
	TArray<UAPItemDataAsset*> Items;
	for (int32 Index = 0; Index < Count; ++Index) Items.Add(Item);
	if (!Inventory->CanAddItems(Items)) { OutError = TEXT("인벤토리 공간이 부족합니다."); return false; }
	Buyer->AddGold(-static_cast<int32>(TotalPrice));
	int32 Added = 0;
	if (Item->IsEquipment()) { for (UAPItemDataAsset* Single : Items) { FAPItemSlot Slot; Slot.Item = Single; Slot.Quantity = 1; Inventory->AddEquipmentItem(Slot); } }
	else Inventory->AddItem(Item, Count, Added);
	return true;
}

bool AAPShopNPC::Sell(AAPPlayerState* Seller, EAPItemCategory Category, int32 SlotIndex, int32 Count, FString& OutError) const
{
	UAPInventoryComponent* Inventory = Seller ? Seller->GetInventory() : nullptr;
	if (!bBuysItems || !Inventory) { OutError = TEXT("이 상인은 아이템을 사지 않습니다."); return false; }
	if (!IsInShopRange(Seller)) { OutError = TEXT("상인과 너무 멀리 떨어져 있습니다."); return false; }
	if (Category == EAPItemCategory::Quest) { OutError = TEXT("퀘스트 아이템은 팔 수 없습니다."); return false; }
	const FAPItemSlot Slot = Inventory->GetSlot(Category, SlotIndex);
	if (Slot.IsEmpty() || !Slot.Item) return false;
	Count = FMath::Clamp(Count, 1, Slot.Quantity);
	const int32 Price = Slot.Item->GetItemSellPrice();
	if (Price < 0 || static_cast<int64>(Price) * Count > static_cast<int64>(MAX_int32) - Seller->GetGold())
	{
		OutError = TEXT("골드 소지 한도를 초과합니다.");
		return false;
	}
	if (!Inventory->RemoveItemAt(Category, SlotIndex, Count)) return false;
	Seller->AddGold(Price * Count);
	return true;
}
