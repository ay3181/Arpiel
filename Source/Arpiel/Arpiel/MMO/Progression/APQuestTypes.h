// Quest data (DataTable rows) and runtime progress.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "APQuestTypes.generated.h"

UENUM(BlueprintType)
enum class EAPQuestObjectiveType : uint8
{
	/** Defeat enemies whose EnemyId (or an actor tag) equals TargetId. TargetId None = any enemy. */
	Kill    UMETA(DisplayName = "Kill"),
	/** Hold Count of the item set in ItemRow (checked against the inventory, items are taken on turn-in). */
	Collect UMETA(DisplayName = "Collect"),
	/** Talk to the NPC whose NpcId equals TargetId. */
	Talk    UMETA(DisplayName = "Talk"),
	/** Clear the dungeon whose ID (DT_Dungeons row name) equals TargetId Count times, on MinDifficulty or higher. TargetId None = any dungeon. */
	ClearDungeon UMETA(DisplayName = "Clear Dungeon")
};

/** Main-story quests show as "중요 부탁" and use story scripts (DT_StoryLines); sub quests use DT_QuestDialogue. */
UENUM(BlueprintType)
enum class EAPQuestType : uint8
{
	Sub  UMETA(DisplayName = "Sub"),
	Main UMETA(DisplayName = "Main")
};

USTRUCT(BlueprintType)
struct ARPIEL_API FAPQuestObjective
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	EAPQuestObjectiveType Type = EAPQuestObjectiveType::Kill;

	/** Kill: EnemyId (or actor tag) / Talk: NpcId / ClearDungeon: DungeonId. Not used by Collect (use ItemRow). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	FName TargetId;

	/** Collect objectives: the item row (consumable/equipment table) to count. Optional for Kill/Talk. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	FDataTableRowHandle ItemRow;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest", meta = (ClampMin = "1"))
	int32 Count = 1;

	/**
	 * ClearDungeon only: lowest difficulty that counts, as an index into the dungeon's Difficulties
	 * (0 = first, e.g. 보통 → any difficulty; 1 = second, e.g. 어려움 or higher). Dungeons with one difficulty use 0.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest", meta = (ClampMin = "0", EditCondition = "Type == EAPQuestObjectiveType::ClearDungeon", EditConditionHides))
	int32 MinDifficulty = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	FText Description;
};

USTRUCT(BlueprintType)
struct ARPIEL_API FAPQuestRewardItem
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	FDataTableRowHandle ItemRow;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest", meta = (ClampMin = "1"))
	int32 Count = 1;
};

/** One quest. Row name = quest id. Assign the table in Project Settings > Arpiel MMO > Quest Table. */
USTRUCT(BlueprintType)
struct ARPIEL_API FAPQuestRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest", meta = (MultiLine = "true"))
	FText Description;

	/** Main = "중요 부탁" + story script, Sub = "부탁" + DT_QuestDialogue lines. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	EAPQuestType QuestType = EAPQuestType::Sub;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest", meta = (ClampMin = "1"))
	int32 RequiredLevel = 1;

	/** Must be completed first. None = no prerequisite. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	FName PrerequisiteQuest;

	/** NPC (NpcId) that gives the quest. None = can be accepted anywhere (e.g. from the quest board / UI). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	FName GiverNpcId;

	/** NPC that accepts the turn-in. None = turn in anywhere. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	FName TurnInNpcId;

	/**
	 * Main quests only: SceneId in the player's story table (DT_StoryLines_*) played in WBP_StoryDialogue
	 * when "중요 부탁" is chosen, or when the previous main quest is reported to this quest's giver.
	 * Afterwards the DT_QuestDialogue Offer rows of this quest are shown with an Accept-only choice.
	 * Sub quests ignore this and use their DT_QuestDialogue Offer rows.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest|Dialogue")
	FName OfferStorySceneId;

	/**
	 * Main quests only: story SceneId played when reporting, used only when the next main quest
	 * is not given by the same NPC (otherwise the next quest's OfferStorySceneId is played instead).
	 * Blank = turn in without a script. Sub quests use their DT_QuestDialogue Report rows.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest|Dialogue")
	FName ReportStorySceneId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	TArray<FAPQuestObjective> Objectives;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest|Reward", meta = (ClampMin = "0"))
	int32 RewardExperience = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest|Reward", meta = (ClampMin = "0"))
	int32 RewardGold = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest|Reward")
	TArray<FAPQuestRewardItem> RewardItems;

	/** Can be accepted again after completion (daily-style). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	bool bRepeatable = false;
};

/** Runtime state of one active quest (replicated to the owner, saved on the server). */
USTRUCT(BlueprintType)
struct ARPIEL_API FAPQuestProgress
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Quest")
	FName QuestId;

	/** One entry per objective, same order as FAPQuestRow::Objectives. */
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Quest")
	TArray<int32> ObjectiveProgress;

	UPROPERTY(BlueprintReadOnly, Category = "Quest")
	bool bReadyToTurnIn = false;
};
