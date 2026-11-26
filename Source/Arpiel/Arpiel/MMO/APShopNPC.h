// Merchant NPC. Buying/selling is validated on the server (AAPPlayerController::ServerBuyFromShop / ServerSellToShop).

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/Character/NPC/APNPCBase.h"
#include "Engine/DataTable.h"
#include "Arpiel/Item/APItemTypes.h"
#include "APShopNPC.generated.h"

class UAPItemDataAsset;
class UAPShopWidget;
class AAPPlayerState;

USTRUCT(BlueprintType)
struct ARPIEL_API FAPShopEntry
{
	GENERATED_BODY()

	/** Consumable/equipment DataTable row sold here (preferred). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FDataTableRowHandle ItemRow;

	/** Alternative: an authored item data asset (used when ItemRow is empty). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	TObjectPtr<UAPItemDataAsset> ItemAsset = nullptr;

	/** Price per item. 0 = item SellPrice x DefaultBuyPriceMultiplier (Project Settings > Arpiel MMO). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop", meta = (ClampMin = "0"))
	int32 Price = 0;
};

UCLASS(Blueprintable)
class ARPIEL_API AAPShopNPC : public APNPCBase
{
	GENERATED_BODY()

public:
	AAPShopNPC();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	TArray<FAPShopEntry> Entries;

	/** Shop window WBP (child of UAPShopWidget). Opened locally when a player talks to this NPC. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	TSubclassOf<UAPShopWidget> ShopWidgetClass;

	/** Players can sell inventory items here for their SellPrice. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	bool bBuysItems = true;

	/** Resolves an entry's item definition (row items through the GameInstance cache). */
	UFUNCTION(BlueprintPure, Category = "Shop") UAPItemDataAsset* GetEntryItem(int32 EntryIndex) const;
	UFUNCTION(BlueprintPure, Category = "Shop") int32 GetEntryPrice(int32 EntryIndex) const;
	UFUNCTION(BlueprintPure, Category = "Shop") int32 GetEntryCount() const { return Entries.Num(); }

	/** Server-side purchase. */
	bool Buy(AAPPlayerState* Buyer, int32 EntryIndex, int32 Count, FString& OutError) const;
	/** Server-side sale of an inventory slot. */
	bool Sell(AAPPlayerState* Seller, EAPItemCategory Category, int32 SlotIndex, int32 Count, FString& OutError) const;
	bool IsInShopRange(const AAPPlayerState* Player) const;
};
