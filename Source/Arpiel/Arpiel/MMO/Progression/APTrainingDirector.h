// Training ground: place exactly one in the training level (dungeon table row, e.g. "Training", DailyLimit 3).
// Runs N rounds of enemy waves (default 3), gives round rewards, then the personal result screen.

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/MMO/Dungeon/APInstanceDirector.h"
#include "APTrainingDirector.generated.h"

class AEnemyBase;

USTRUCT(BlueprintType)
struct ARPIEL_API FAPTrainingSpawnEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Training")
	TSubclassOf<AEnemyBase> EnemyClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Training", meta = (ClampMin = "1"))
	int32 Count = 10;

	/** 0 = the Blueprint's level (the difficulty's EnemyLevelBonus is added either way). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Training", meta = (ClampMin = "0"))
	int32 Level = 0;
};

USTRUCT(BlueprintType)
struct ARPIEL_API FAPTrainingRound
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Training")
	TArray<FAPTrainingSpawnEntry> Spawns;

	/** Seconds between spawns (enemies "pour out" one after another). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Training", meta = (ClampMin = "0.05"))
	float SpawnInterval = 0.4f;

	/** Never more than this many alive at once (performance / readability). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Training", meta = (ClampMin = "1"))
	int32 MaxAlive = 20;

	/** 0 = no time limit. Running out of time fails the training. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Training", meta = (ClampMin = "0.0"))
	float TimeLimit = 0.0f;

	/** Given to every participant when the round is cleared. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Training|Reward", meta = (ClampMin = "0"))
	int32 RewardExperience = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Training|Reward", meta = (ClampMin = "0"))
	int32 RewardGold = 0;
};

UCLASS(Blueprintable)
class ARPIEL_API AAPTrainingDirector : public AAPInstanceDirector
{
	GENERATED_BODY()

public:
	AAPTrainingDirector();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Default: 3 rounds. Fill Spawns of each round in the placed actor / Blueprint. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Training")
	TArray<FAPTrainingRound> Rounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Training", meta = (ClampMin = "0.0"))
	float IntermissionTime = 5.0f;

	/** Enemies appear at one of these (random). Empty = around this actor within SpawnRadius. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Training")
	TArray<TObjectPtr<AActor>> SpawnPoints;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Training", meta = (ClampMin = "0.0"))
	float SpawnRadius = 600.0f;

	/** More players = more enemies: Count x (1 + this x (players - 1)). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Training", meta = (ClampMin = "0.0"))
	float ExtraEnemiesPerPlayer = 0.5f;

	/** 1-based round number (0 before round 1). */
	UFUNCTION(BlueprintPure, Category = "Training") int32 GetCurrentRound() const { return CurrentRound; }
	UFUNCTION(BlueprintPure, Category = "Training") int32 GetTotalRounds() const { return Rounds.Num(); }
	/** Enemies still to defeat in this round (waiting to spawn + alive). */
	UFUNCTION(BlueprintPure, Category = "Training") int32 GetRemainingEnemies() const { return RemainingEnemies; }

	virtual FText GetObjectiveText() const override;

protected:
	virtual void OnRunStarted() override;
	virtual void TickInProgress(float DeltaSeconds) override;
	virtual void OnIntermissionFinished() override;
	virtual void OnInstanceFinished(bool bCleared) override { ClearEnemies(); }

private:
	void StartRound(int32 RoundIndex);
	void FinishRound();
	void SpawnOne();
	int32 CountAlive();
	void ClearEnemies();

	UPROPERTY(Replicated) int32 CurrentRound = 0;
	UPROPERTY(Replicated) int32 RemainingEnemies = 0;

	TArray<FAPTrainingSpawnEntry> SpawnQueue;
	TArray<TWeakObjectPtr<AEnemyBase>> AliveEnemies;
	float SpawnElapsed = 0.0f;
};
