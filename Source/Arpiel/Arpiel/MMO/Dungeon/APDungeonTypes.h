// Dungeon definitions (DataTable rows), difficulty, daily entry counters, party-finder listings.
//
// Every instanced content (dungeons AND the training ground) is a row in the dungeon table
// (Project Settings > Arpiel MMO > Dungeon > Dungeon Table, row struct FAPDungeonRow). Row name = dungeon id.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Arpiel/Item/APItemTypes.h"
#include "APDungeonTypes.generated.h"

class UTexture2D;
class UAPDungeonRegionMapWidget;

UENUM(BlueprintType)
enum class EAPInstanceState : uint8
{
	Waiting      UMETA(DisplayName = "Waiting"),       // countdown before the start
	InProgress   UMETA(DisplayName = "In Progress"),
	Intermission UMETA(DisplayName = "Intermission"),  // between training rounds
	Cleared      UMETA(DisplayName = "Cleared"),       // result screen, then everyone returns
	Failed       UMETA(DisplayName = "Failed")
};

USTRUCT(BlueprintType)
struct ARPIEL_API FAPDungeonDifficulty
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon")
	FText Name;

	/** Every entrant needs this level. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon", meta = (ClampMin = "1"))
	int32 RequiredLevel = 1;

	/** Recommended level shown in the entry window ("적정 레벨"). 0 = RequiredLevel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon", meta = (ClampMin = "0"))
	int32 RecommendedLevel = 0;

	/** Recommended combat power shown in the entry window ("적정 전투력"). 0 = not shown. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon", meta = (ClampMin = "0"))
	int32 RecommendedCombatPower = 0;

	/** Added to every enemy's level in the dungeon. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon|Enemies")
	int32 EnemyLevelBonus = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon|Enemies", meta = (ClampMin = "0.01"))
	float EnemyHealthMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon|Enemies", meta = (ClampMin = "0.0"))
	float EnemyDamageMultiplier = 1.0f;

	/** Enemy EXP / gold multiplier. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon|Enemies", meta = (ClampMin = "0.0"))
	float RewardMultiplier = 1.0f;

	/** Seconds; 0 = the director's TimeLimit. Running out of time fails the dungeon. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon", meta = (ClampMin = "0.0"))
	float TimeLimit = 0.0f;

	/** Given to every participant on clear. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon|Clear Reward", meta = (ClampMin = "0"))
	int32 ClearExperience = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon|Clear Reward", meta = (ClampMin = "0"))
	int32 ClearGold = 0;

	/** Rolled separately for every participant (personal). Items that do not fit drop at their feet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon|Clear Reward")
	TArray<FAPLootEntry> ClearRewards;
};

USTRUCT(BlueprintType)
struct ARPIEL_API FAPDungeonRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon")
	TSoftObjectPtr<UTexture2D> Icon;

	/** Row of the dungeon region table. The entry window shows that region's map with every dungeon of the region. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon")
	FName RegionId;

	/**
	 * Dungeon level (a normal, non-World-Partition level with ONE director: AAPDungeonDirector or
	 * AAPTrainingDirector). Every party gets its own copy, loaded far away from the town.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon")
	TSoftObjectPtr<UWorld> Map;

	/** Entries per player per day (0 = unlimited). Resets at Project Settings > Arpiel MMO > Daily Reset Hour. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon", meta = (ClampMin = "0"))
	int32 DailyLimit = 0;

	/** Max entrants (0 = party size limit). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon", meta = (ClampMin = "0"))
	int32 MaxPlayers = 0;

	/** Empty = one "보통" difficulty with default values. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon")
	TArray<FAPDungeonDifficulty> Difficulties;

	int32 GetDifficultyCount() const { return FMath::Max(1, Difficulties.Num()); }
	FAPDungeonDifficulty GetDifficulty(int32 Index) const;
};

/** A region of the dungeon entry window (row name = region id, see FAPDungeonRow::RegionId). */
USTRUCT(BlueprintType)
struct ARPIEL_API FAPDungeonRegionRow : public FTableRowBase
{
	GENERATED_BODY()

	/** "지역명" */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon Region")
	FText DisplayName;

	/** "지역 소개" */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon Region", meta = (MultiLine = true))
	FText Description;

	/** Map WBP of this region (child of UAPDungeonRegionMapWidget with UAPDungeonMapButtonWidget children). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon Region")
	TSoftClassPtr<UAPDungeonRegionMapWidget> MapWidgetClass;
};

/** Daily entries used per dungeon (owner-only replicated, saved). */
USTRUCT(BlueprintType)
struct ARPIEL_API FAPDailyEntryCount
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Dungeon") FName DungeonId;
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Dungeon") int32 Used = 0;
};

/** One line of the entry window's party check (computed on the client from replicated data). */
USTRUCT(BlueprintType)
struct ARPIEL_API FAPDungeonEntrantStatus
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Dungeon") FString Name;
	UPROPERTY(BlueprintReadOnly, Category = "Dungeon") int32 Level = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Dungeon") bool bIsLeader = false;
	UPROPERTY(BlueprintReadOnly, Category = "Dungeon") bool bIsSelf = false;
	/** False when something blocks this member (see Problem). Entry counts of other members are checked by the server. */
	UPROPERTY(BlueprintReadOnly, Category = "Dungeon") bool bReady = true;
	UPROPERTY(BlueprintReadOnly, Category = "Dungeon") FString Problem;
};

/** Party finder board entry. */
USTRUCT(BlueprintType)
struct ARPIEL_API FAPPartyListing
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Party Finder") int32 ListingId = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Party Finder") FString LeaderName;
	UPROPERTY(BlueprintReadOnly, Category = "Party Finder") int32 LeaderLevel = 0;
	/** None = any content. */
	UPROPERTY(BlueprintReadOnly, Category = "Party Finder") FName DungeonId;
	UPROPERTY(BlueprintReadOnly, Category = "Party Finder") int32 Difficulty = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Party Finder") FString Title;
	UPROPERTY(BlueprintReadOnly, Category = "Party Finder") int32 MinLevel = 1;
	UPROPERTY(BlueprintReadOnly, Category = "Party Finder") int32 MemberCount = 1;
	UPROPERTY(BlueprintReadOnly, Category = "Party Finder") int32 MaxMembers = 4;
	/** For the viewer: their own listing / they already applied. */
	UPROPERTY(BlueprintReadOnly, Category = "Party Finder") bool bIsMine = false;
	UPROPERTY(BlueprintReadOnly, Category = "Party Finder") bool bApplied = false;
};

USTRUCT(BlueprintType)
struct ARPIEL_API FAPPartyApplicant
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Party Finder") FString Name;
	UPROPERTY(BlueprintReadOnly, Category = "Party Finder") int32 Level = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Party Finder") EAPCharacterClass CharacterClass = EAPCharacterClass::None;
};

UCLASS()
class ARPIEL_API UAPDungeonLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Row of the dungeon table (Project Settings > Arpiel MMO > Dungeon Table). */
	UFUNCTION(BlueprintPure, Category = "Dungeon")
	static bool GetDungeonRow(FName DungeonId, FAPDungeonRow& OutRow);

	UFUNCTION(BlueprintPure, Category = "Dungeon")
	static TArray<FName> GetAllDungeonIds();

	UFUNCTION(BlueprintPure, Category = "Dungeon")
	static FAPDungeonDifficulty GetDungeonDifficulty(FName DungeonId, int32 DifficultyIndex);

	/** Row of the dungeon region table (Project Settings > Arpiel MMO > Dungeon Region Table). */
	UFUNCTION(BlueprintPure, Category = "Dungeon")
	static bool GetDungeonRegionRow(FName RegionId, FAPDungeonRegionRow& OutRow);

	/** Dungeons whose RegionId is RegionId, in table order. */
	UFUNCTION(BlueprintPure, Category = "Dungeon")
	static TArray<FName> GetDungeonsInRegion(FName RegionId);

	static const FAPDungeonRow* FindDungeonRow(FName DungeonId);
	static const FAPDungeonRegionRow* FindDungeonRegionRow(FName RegionId);
};
