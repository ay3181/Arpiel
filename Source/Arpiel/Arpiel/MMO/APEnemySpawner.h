// Keeps a field populated: spawns enemies around itself and respawns them after they die.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "APEnemySpawner.generated.h"

class AEnemyBase;
class UBillboardComponent;

UCLASS(Blueprintable)
class ARPIEL_API AAPEnemySpawner : public AActor
{
	GENERATED_BODY()

public:
	AAPEnemySpawner();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Enemy Blueprints to pick from (random each spawn). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawner")
	TArray<TSubclassOf<AEnemyBase>> EnemyClasses;

	/** How many enemies this spawner keeps alive. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawner", meta = (ClampMin = "1"))
	int32 MaxAlive = 3;

	/** Random spawn radius around the spawner (navmesh-projected). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawner", meta = (ClampMin = "0.0"))
	float SpawnRadius = 600.0f;

	/** Seconds after a death before a replacement spawns. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawner", meta = (ClampMin = "0.0"))
	float RespawnDelay = 30.0f;

	/** 0 = keep each Blueprint's level. Otherwise every spawned enemy gets a level in [MinLevel, MaxLevel]. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawner", meta = (ClampMin = "0"))
	int32 MinLevel = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawner", meta = (ClampMin = "0"))
	int32 MaxLevel = 0;

	/** Spawn only while a player is within this distance (0 = always). Saves server CPU in empty areas. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawner", meta = (ClampMin = "0.0"))
	float ActivationRadius = 0.0f;

	UFUNCTION(BlueprintPure, Category = "Spawner") int32 GetAliveCount() const;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Spawner") TObjectPtr<USceneComponent> Root;

private:
	void TrySpawnMissing();
	bool IsActive() const;
	AEnemyBase* SpawnOne();
	UFUNCTION() void HandleEnemyDestroyed(AActor* DestroyedActor);

	TArray<TWeakObjectPtr<AEnemyBase>> Alive;
	int32 PendingRespawns = 0;
	FTimerHandle CheckTimer;
};
