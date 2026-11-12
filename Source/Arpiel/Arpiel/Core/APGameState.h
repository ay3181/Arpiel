#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameState.h"
#include "APGameState.generated.h"

class AController;
class AEnemyBase;
class FLifetimeProperty;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FAPOnEnemyDefeated, AEnemyBase*, Enemy, AController*, Killer);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAPOnDefeatedEnemyCountChanged, int32, NewCount);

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

	/** Fired on the authority when a dungeon enemy dies. */
	UPROPERTY(BlueprintAssignable, Category = "Dungeon|Enemies")
	FAPOnEnemyDefeated OnEnemyDefeated;

	/** Fired whenever the replicated dungeon kill count changes. Suitable for HUD updates. */
	UPROPERTY(BlueprintAssignable, Category = "Dungeon|Enemies")
	FAPOnDefeatedEnemyCountChanged OnDefeatedEnemyCountChanged;

	UFUNCTION(BlueprintImplementableEvent, Category = "World State")
	void OnDungeonStateChanged(bool bNowInDungeon);

	/** Read this from Animation Blueprints through the current APGameState. Defaults to town (false). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "World State")
	bool bIsInDungeon = false;

	/** Number of enemies defeated since this dungeon/tutorial map was loaded. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_DefeatedEnemyCount, Category = "Dungeon|Enemies")
	int32 DefeatedEnemyCount = 0;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION()
	void OnRep_DefeatedEnemyCount();
};
