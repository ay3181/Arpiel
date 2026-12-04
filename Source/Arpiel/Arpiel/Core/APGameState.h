#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameState.h"
#include "Arpiel/Item/APItemTypes.h"
#include "APGameState.generated.h"

class AController;
class AEnemyBase;
class AAPDestructibleObject;
class FLifetimeProperty;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FAPOnEnemyDefeated, AEnemyBase*, Enemy, AController*, Killer);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAPOnDefeatedEnemyCountChanged, int32, NewCount);

UENUM(BlueprintType)
enum class EAPDungeonGrade : uint8
{
	S, A, B, C, F
};

USTRUCT(BlueprintType)
struct FAPDungeonResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Dungeon|Result") bool bFinished = false;
	UPROPERTY(BlueprintReadOnly, Category = "Dungeon|Result") bool bAbandoned = false;
	UPROPERTY(BlueprintReadOnly, Category = "Dungeon|Result") int32 ClearTimeSeconds = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Dungeon|Result") int32 DefeatedMonsterCount = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Dungeon|Result") int32 DestroyedObjectCount = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Dungeon|Result") int32 HitCount = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Dungeon|Result") int32 IncapacitationCount = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Dungeon|Result") int32 GoldEarned = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Dungeon|Result") int32 ExperienceEarned = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Dungeon|Result") EAPDungeonGrade Grade = EAPDungeonGrade::S;

	// ---- Instanced dungeons (personal result) ----
	UPROPERTY(BlueprintReadOnly, Category = "Dungeon|Result") FName DungeonId;
	UPROPERTY(BlueprintReadOnly, Category = "Dungeon|Result") FText DungeonName;
	UPROPERTY(BlueprintReadOnly, Category = "Dungeon|Result") FText DifficultyName;
	UPROPERTY(BlueprintReadOnly, Category = "Dungeon|Result") bool bCleared = false;
	/** Clear reward (not included in ExperienceEarned / GoldEarned). */
	UPROPERTY(BlueprintReadOnly, Category = "Dungeon|Result") int32 ClearExperience = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Dungeon|Result") int32 ClearGold = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Dungeon|Result") TArray<FAPItemSlot> RewardItems;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAPOnDungeonResultReady, FAPDungeonResult, Result);

/** State shared by every player in the current world. */
UCLASS()
class ARPIEL_API AAPGameState : public AGameState
{
	GENERATED_BODY()

public:
	/** Normally set once by AAPGameMode::InitGameState from the map's GameMode (town = false, dungeon/tutorial = true). */
	UFUNCTION(BlueprintCallable, Category = "World State")
	void SetInDungeon(bool bNewInDungeon);

	UFUNCTION(BlueprintPure, Category = "World State")
	bool IsInDungeon() const { return bIsInDungeon; }

	/**
	 * Called by AEnemyBase exactly once from its shared death path.  Dungeon and
	 * tutorial Level Blueprints can subscribe to OnEnemyDefeated instead of
	 * binding every placed enemy individually.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|Enemies")
	void RegisterEnemyDefeat(AEnemyBase* Enemy, AController* Killer);

	UFUNCTION(BlueprintPure, Category = "Dungeon|Enemies")
	int32 GetDefeatedEnemyCount() const { return DefeatedEnemyCount; }

	/** Call on the server when the stage is cleared or abandoned. Repeated calls keep the first result. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Dungeon|Result")
	void FinishDungeon(bool bAbandoned = false);

	UFUNCTION(BlueprintPure, Category = "Dungeon|Result")
	FAPDungeonResult GetDungeonResult() const { return DungeonResult; }

	/** S..C from clear time / incapacitations / kills (F when abandoned or failed). */
	static EAPDungeonGrade CalculateGrade(const FAPDungeonResult& Result);

	void RegisterDestructibleDestroyed(AAPDestructibleObject* Object);
	void RegisterPlayerHit();
	void RegisterPlayerIncapacitation();
	void RegisterGoldEarned(int32 Amount);
	void RegisterExperienceEarned(int32 Amount);

	UPROPERTY(BlueprintAssignable, Category = "Dungeon|Result")
	FAPOnDungeonResultReady OnDungeonResultReady;

	/** Fired on the authority when a dungeon enemy dies. */
	UPROPERTY(BlueprintAssignable, Category = "Dungeon|Enemies")
	FAPOnEnemyDefeated OnEnemyDefeated;

	/** Fired whenever the replicated dungeon kill count changes. Suitable for HUD updates. */
	UPROPERTY(BlueprintAssignable, Category = "Dungeon|Enemies")
	FAPOnDefeatedEnemyCountChanged OnDefeatedEnemyCountChanged;

	UFUNCTION(BlueprintImplementableEvent, Category = "World State")
	void OnDungeonStateChanged(bool bNowInDungeon);

	/** Read this from Animation Blueprints through the current APGameState. Defaults to town (false). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Replicated, Category = "World State")
	bool bIsInDungeon = false;

	/** Number of enemies defeated since this dungeon/tutorial map was loaded. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_DefeatedEnemyCount, Category = "Dungeon|Enemies")
	int32 DefeatedEnemyCount = 0;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void OnRep_DefeatedEnemyCount();
	UFUNCTION() void OnRep_DungeonResult();
	UPROPERTY(ReplicatedUsing = OnRep_DungeonResult) FAPDungeonResult DungeonResult;
	double StageStartTime = 0.0;
};
