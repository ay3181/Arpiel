// Project-wide online/MMO tuning. Edit in Project Settings > Game > Arpiel MMO (saved to DefaultGame.ini).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "APMMOSettings.generated.h"

class UDataTable;
class UWorld;
class AAPLootDrop;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Arpiel MMO"))
class ARPIEL_API UAPMMOSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UAPMMOSettings();


	// ---------------------------------------------------------------- Session / persistence
	/** Map clients return to (dungeon result "Return to town", respawn fallback). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Session")
	TSoftObjectPtr<UWorld> TownMap;

	/** Server autosaves every connected player this often (seconds). 0 disables autosave (logout/travel still save). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Session", meta = (ClampMin = "0.0"))
	float AutosaveInterval = 60.0f;

	/** Prefix of the server-side SaveGame slot. The account id is appended. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Session")
	FString PlayerSaveSlotPrefix = TEXT("APPlayer_");

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Session")
	FString GuildSaveSlotName = TEXT("APGuilds");

	// ---------------------------------------------------------------- Death
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Death", meta = (ClampMin = "0.0"))
	float RespawnDelay = 5.0f;

	/** Health/mana fraction after respawning. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Death", meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float RespawnHealthPercent = 0.3f;

	/** Player Starts with this tag are preferred as respawn points (closest to the death location wins). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Death")
	FName RespawnPlayerStartTag = TEXT("Respawn");

	// ---------------------------------------------------------------- Chat
	/** Say channel hearing distance (cm). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Chat", meta = (ClampMin = "0.0"))
	float SayChatRadius = 3000.0f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Chat", meta = (ClampMin = "1"))
	int32 MaxChatMessageLength = 200;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Chat", meta = (ClampMin = "1"))
	int32 ChatHistorySize = 100;

	/** Max messages per ChatSpamWindowSeconds before the server drops messages. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Chat", meta = (ClampMin = "1"))
	int32 ChatSpamMessageLimit = 5;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Chat", meta = (ClampMin = "0.1"))
	float ChatSpamWindowSeconds = 3.0f;

	// ---------------------------------------------------------------- Party
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Party", meta = (ClampMin = "2"))
	int32 MaxPartySize = 4;

	/** Party members within this distance of a kill share its EXP/gold. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Party", meta = (ClampMin = "0.0"))
	float PartyShareRadius = 5000.0f;

	/** Extra EXP for each additional nearby member (0.1 = +10% per member), split evenly afterwards. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Party", meta = (ClampMin = "0.0"))
	float PartyExpBonusPerMember = 0.1f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Party", meta = (ClampMin = "1.0"))
	float InviteTimeoutSeconds = 30.0f;

	// ---------------------------------------------------------------- Guild
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Guild", meta = (ClampMin = "2"))
	int32 MaxGuildMembers = 50;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Guild", meta = (ClampMin = "0"))
	int32 GuildCreationCost = 1000;

	// ---------------------------------------------------------------- Friends
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Friends", meta = (ClampMin = "1"))
	int32 MaxFriends = 50;

	// ---------------------------------------------------------------- Trade
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Trade", meta = (ClampMin = "1"))
	int32 MaxTradeSlots = 8;

	/** Both traders must stay within this distance. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Trade", meta = (ClampMin = "0.0"))
	float TradeRange = 1000.0f;

	// ---------------------------------------------------------------- Loot
	/** Only the killer's party may pick a drop up during this time (then anyone). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Loot", meta = (ClampMin = "0.0"))
	float LootOwnershipSeconds = 30.0f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Loot", meta = (ClampMin = "1.0"))
	float LootLifetimeSeconds = 90.0f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Loot", meta = (ClampMin = "0.0"))
	float LootPickupRange = 300.0f;

	/** Used by enemies whose LootDropClass is empty. Should be a Blueprint child of AAPLootDrop with a mesh/VFX. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Loot")
	TSoftClassPtr<AAPLootDrop> DefaultLootDropClass;

	// ---------------------------------------------------------------- Quest
	/** DataTable using FAPQuestRow. Row name = quest id. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Quest", meta = (RequiredAssetDataTags = "RowStructure=/Script/Arpiel.APQuestRow"))
	TSoftObjectPtr<UDataTable> QuestTable;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Quest", meta = (ClampMin = "1"))
	int32 MaxActiveQuests = 20;

	/** Max distance to a quest NPC for accept / turn-in / talk objectives. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Quest", meta = (ClampMin = "0.0"))
	float QuestNpcRange = 400.0f;

	// ---------------------------------------------------------------- Shop
	/** Buy price = item SellPrice x this when a shop entry has no explicit price. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Shop", meta = (ClampMin = "1.0"))
	float DefaultBuyPriceMultiplier = 4.0f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Shop", meta = (ClampMin = "0.0"))
	float ShopRange = 400.0f;
};
