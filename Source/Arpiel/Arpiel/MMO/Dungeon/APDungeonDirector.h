// Normal dungeon: place exactly one in each dungeon level (the level's enemies are placed as usual).
// Clear rule: every enemy defeated, the listed bosses defeated, or Manual (Blueprint calls CompleteDungeon).

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/MMO/Dungeon/APInstanceDirector.h"
#include "APDungeonDirector.generated.h"

class AEnemyBase;

UENUM(BlueprintType)
enum class EAPDungeonClearRule : uint8
{
	AllEnemies  UMETA(DisplayName = "All Enemies"),   // every enemy in this level (don't combine with respawning spawners)
	BossEnemies UMETA(DisplayName = "Boss Enemies"),  // the actors in BossEnemies
	Manual      UMETA(DisplayName = "Manual")         // Level Blueprint / trigger calls CompleteDungeon
};

UCLASS(Blueprintable)
class ARPIEL_API AAPDungeonDirector : public AAPInstanceDirector
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon|Clear")
	EAPDungeonClearRule ClearRule = EAPDungeonClearRule::AllEnemies;

	/** Boss actors placed in this level (ClearRule = Boss Enemies). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon|Clear")
	TArray<TObjectPtr<AEnemyBase>> BossEnemies;

	UFUNCTION(BlueprintPure, Category = "Dungeon") int32 GetRemainingEnemies() const { return RemainingEnemies; }
	UFUNCTION(BlueprintPure, Category = "Dungeon") int32 GetRemainingBosses() const { return RemainingBosses; }

	virtual FText GetObjectiveText() const override;

protected:
	virtual void TickInProgress(float DeltaSeconds) override;
	virtual void OnEnemyDefeatedInInstance(AEnemyBase* Enemy) override;

private:
	void RefreshCounts();

	UPROPERTY(Replicated) int32 RemainingEnemies = 0;
	UPROPERTY(Replicated) int32 RemainingBosses = 0;
	float ScanElapsed = 0.0f;
};
