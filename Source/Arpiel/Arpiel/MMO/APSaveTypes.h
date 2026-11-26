// Server-side persistence records (player characters and guilds).
// Saved with UGameplayStatics on the machine that runs the server. For a real deployment
// replace UAPPersistenceLibrary's SaveGame calls with a database/backend; the records stay the same.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Engine/DataTable.h"
#include "Arpiel/Item/APItemTypes.h"
#include "Arpiel/MMO/APDungeonTypes.h"
#include "Arpiel/MMO/APQuestTypes.h"
#include "APSaveTypes.generated.h"

UENUM(BlueprintType)
enum class EAPGuildRank : uint8
{
	None    UMETA(DisplayName = "None"),
	Member  UMETA(DisplayName = "Member"),
	Officer UMETA(DisplayName = "Officer"),
	Master  UMETA(DisplayName = "Master")
};

USTRUCT(BlueprintType)
struct ARPIEL_API FAPPlayerSaveData
{
	GENERATED_BODY()

	UPROPERTY() int32 Version = 1;
	UPROPERTY() FString AccountId;
	UPROPERTY() FString FamilyName;
	UPROPERTY() FString GivenName;
	UPROPERTY() FDataTableRowHandle CharacterRow;
	UPROPERTY() EAPCharacterClass CharacterClass = EAPCharacterClass::None;

	UPROPERTY() float Level = 1.0f;
	UPROPERTY() float Experience = 0.0f;
	UPROPERTY() float HealthRatio = 1.0f;
	UPROPERTY() float ManaRatio = 1.0f;
	UPROPERTY() int32 Gold = 0;
	UPROPERTY() int32 UnspentStatPoints = 0;
	UPROPERTY() int32 SkillPoints = 0;
	UPROPERTY() float UltimateGauge = 0.0f;

	UPROPERTY() TArray<FAPItemSlot> EquipmentInventory;
	UPROPERTY() TArray<FAPItemSlot> ConsumableInventory;
	UPROPERTY() TArray<FAPItemSlot> MaterialInventory;
	UPROPERTY() TArray<FAPItemSlot> GrowthInventory;
	UPROPERTY() TArray<FAPItemSlot> QuestInventory;
	UPROPERTY() TArray<FAPItemSlot> MiscellaneousInventory;
	UPROPERTY() FAPItemSlot Weapon;
	UPROPERTY() FAPItemSlot Head;
	UPROPERTY() FAPItemSlot UpperBody;
	UPROPERTY() FAPItemSlot LowerBody;
	UPROPERTY() FAPItemSlot Shoes;
	UPROPERTY() TArray<FAPItemSlot> Accessories;
	UPROPERTY() TArray<FAPItemRef> QuickslotItems;
	UPROPERTY() TArray<FName> SkillQuickslotSkills;
	UPROPERTY() FName UltimateSkill;

	UPROPERTY() TArray<FAPQuestProgress> ActiveQuests;
	UPROPERTY() TArray<FName> CompletedQuests;
	UPROPERTY() TArray<FString> Friends;

	/** Daily dungeon entries ("2026-11-26" style day key + entries used per dungeon that day). */
	UPROPERTY() FString DailyDayKey;
	UPROPERTY() TArray<FAPDailyEntryCount> DailyEntries;

	/** Last world and location, restored when the player logs back into the same map. */
	UPROPERTY() FString LastMapName;
	UPROPERTY() FVector LastLocation = FVector::ZeroVector;
	UPROPERTY() bool bHasLastLocation = false;
};

UCLASS()
class ARPIEL_API UAPPlayerSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY() FAPPlayerSaveData Data;
};

USTRUCT(BlueprintType)
struct ARPIEL_API FAPGuildMemberRecord
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Guild") FString AccountId;
	/** Last known character name, for offline members in the roster. */
	UPROPERTY(BlueprintReadOnly, Category = "Guild") FString DisplayName;
	UPROPERTY(BlueprintReadOnly, Category = "Guild") EAPGuildRank Rank = EAPGuildRank::Member;
};

USTRUCT(BlueprintType)
struct ARPIEL_API FAPGuildRecord
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Guild") FString GuildName;
	UPROPERTY(BlueprintReadOnly, Category = "Guild") FString Notice;
	UPROPERTY(BlueprintReadOnly, Category = "Guild") TArray<FAPGuildMemberRecord> Members;

	const FAPGuildMemberRecord* FindMember(const FString& AccountId) const { return Members.FindByPredicate([&AccountId](const FAPGuildMemberRecord& M) { return M.AccountId == AccountId; }); }
	FAPGuildMemberRecord* FindMember(const FString& AccountId) { return Members.FindByPredicate([&AccountId](const FAPGuildMemberRecord& M) { return M.AccountId == AccountId; }); }
};

UCLASS()
class ARPIEL_API UAPGuildSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY() TArray<FAPGuildRecord> Guilds;
};
