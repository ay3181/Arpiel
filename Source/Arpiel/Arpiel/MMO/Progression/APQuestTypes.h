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
	/** Hold Count of the item row/asset named TargetId (checked against the inventory, items are taken on turn-in). */
	Collect UMETA(DisplayName = "Collect"),
	/** Talk to the NPC whose NpcId equals TargetId. */
	Talk    UMETA(DisplayName = "Talk")
};

USTRUCT(BlueprintType)
struct ARPIEL_API FAPQuestObjective
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	EAPQuestObjectiveType Type = EAPQuestObjectiveType::Kill;

	/** Enemy id / item row name / NPC id depending on Type. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	FName TargetId;

	/** Collect objectives: the item row (consumable/equipment table) to count. Optional for Kill/Talk. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	FDataTableRowHandle ItemRow;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest", meta = (ClampMin = "1"))
	int32 Count = 1;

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
