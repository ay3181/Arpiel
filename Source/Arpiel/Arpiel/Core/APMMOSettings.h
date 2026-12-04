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

	/** Map opened for a character whose tutorial has not been completed. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Session")
	TSoftObjectPtr<UWorld> TutorialMap;

	/** Server autosaves every connected player this often (seconds). 0 disables autosave (logout/travel still save). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Session", meta = (ClampMin = "0.0"))
	float AutosaveInterval = 60.0f;

	/** Prefix of the server-side SaveGame slot. The account id is appended. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Session")
	FString PlayerSaveSlotPrefix = TEXT("APPlayer_");

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Session")
	FString GuildSaveSlotName = TEXT("APGuilds");

	/** Friend requests, block lists, unlocked bus stops and the last known profile of every character. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Session")
	FString SocialSaveSlotName = TEXT("APSocial");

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

	/** Party / guild / trade popups are declined automatically after this many seconds. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Party", meta = (ClampMin = "1.0"))
	float InviteTimeoutSeconds = 10.0f;

	// ---------------------------------------------------------------- Guild
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Guild", meta = (ClampMin = "2"))
	int32 MaxGuildMembers = 50;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Guild", meta = (ClampMin = "0"))
	int32 GuildCreationCost = 1000;

	/** Extra member slots per guild level above 1 (max members = MaxGuildMembers + (Level - 1) x this). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Guild", meta = (ClampMin = "0"))
	int32 GuildMembersPerLevel = 5;

	/** Contribution needed for the next guild level = this x current level. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Guild", meta = (ClampMin = "1"))
	int32 GuildExperiencePerLevel = 1000;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Guild", meta = (ClampMin = "1"))
	int32 MaxGuildLevel = 10;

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
	/** Personal drops disappear after this many seconds. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Loot", meta = (ClampMin = "1.0"))
	float LootLifetimeSeconds = 120.0f;

	/** Walking within this 2D distance of your own drop puts it into the bag. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Loot", meta = (ClampMin = "10.0"))
	float LootAutoPickupRadius = 110.0f;

	/** Drops land at random spots within this radius of the defeated enemy. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Loot", meta = (ClampMin = "0.0"))
	float LootScatterRadius = 160.0f;

	/** Players who damaged the enemy (or are in the killer's party) within this distance get their own drop roll. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Loot", meta = (ClampMin = "0.0"))
	float LootEligibleRadius = 3000.0f;

	/** Right-click pickup range (walk-over pickup uses LootAutoPickupRadius). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Loot", meta = (ClampMin = "0.0"))
	float LootPickupRange = 300.0f;

	/** Used by enemies whose LootDropClass is empty. Blueprint child of AAPLootDrop with a mesh / VFX (one item per drop). */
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

	// ---------------------------------------------------------------- Dungeons / training (instances)
	/** Every dungeon and the training ground (row struct FAPDungeonRow, row name = dungeon id). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Dungeon", meta = (RequiredAssetDataTags = "RowStructure=/Script/Arpiel.APDungeonRow"))
	TSoftObjectPtr<UDataTable> DungeonTable;

	/** Hour (server local time, 0-23) when daily entry counters reset. 0 = midnight. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Dungeon", meta = (ClampMin = "0", ClampMax = "23"))
	int32 DailyResetHour = 0;

	/** Region rows (FAPDungeonRegionRow): name, introduction and the region map WBP of the dungeon entry window. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Dungeon", meta = (RequiredAssetDataTags = "RowStructure=/Script/Arpiel.APDungeonRegionRow"))
	TSoftObjectPtr<UDataTable> DungeonRegionTable;

	/** Party entry: seconds the members have to accept the ready check. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Dungeon", meta = (ClampMin = "5.0"))
	float DungeonReadyCheckSeconds = 20.0f;

	/**
	 * Each party's dungeon copy is loaded into the server world on a grid starting at this point
	 * (columns along X, rows along Y). Pick an empty area far away from the town.
	 */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Dungeon|Instances")
	FVector InstanceOrigin = FVector(300000.0, 300000.0, 0.0);

	/** Distance between copies. Must be larger than your biggest dungeon. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Dungeon|Instances", meta = (ClampMin = "10000.0"))
	float InstanceSpacing = 200000.0f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Dungeon|Instances", meta = (ClampMin = "1"))
	int32 InstanceGridColumns = 4;

	/** Optional safety cap on copies loaded at once (server memory). 0 = no limit. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Dungeon|Instances", meta = (ClampMin = "0"))
	int32 MaxInstances = 0;

	/** Members whose client has not loaded the dungeon after this many seconds are left out (entry refunded). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Dungeon|Instances", meta = (ClampMin = "3.0"))
	float InstanceLoadTimeout = 30.0f;

	// ---------------------------------------------------------------- Shop
	/** Buy price = item SellPrice x this when a shop entry has no explicit price. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Shop", meta = (ClampMin = "1.0"))
	float DefaultBuyPriceMultiplier = 4.0f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Shop", meta = (ClampMin = "0.0"))
	float ShopRange = 400.0f;

	// ---------------------------------------------------------------- Town travel (bus)
	/** Bus stops (FAPTownStopRow, row name = stop id = AAPTownBus::StopId). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Town Travel", meta = (RequiredAssetDataTags = "RowStructure=/Script/Arpiel.APTownStopRow"))
	TSoftObjectPtr<UDataTable> TownStopTable;
};
