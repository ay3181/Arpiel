#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "APLoadingScreenSubsystem.generated.h"

/**
 * Keeps the Async Loading Screen up after LoadMap() returns until the new world is actually
 * presentable (async packages, texture/mesh streaming, shader/asset compilation, PSO precompiles,
 * and any Blueprint-registered blockers), then stops it.
 *
 * Recommended plugin settings: "Wait For Manual Stop" on, "Allow Engine Tick" OFF. Engine ticking behind
 * the movie player renders two frames per frame and trips the ray tracing geometry manager's
 * once-per-frame assert. Without engine tick, the remaining work is finished with blocking calls right
 * at the new world's BeginPlay, still inside LoadMap, while the loading screen animates on its own
 * thread. This has to happen before PostLoadMapWithWorld: the movie player's handler for it runs first
 * and blocks in its wait loop until the screen is stopped. PSO precompiles are then polled
 * from FSlateApplication::OnPostTick, which fires inside the movie player's wait loop.
 * Does nothing in PIE (the engine disables the movie player inside the editor process).
 */
UCLASS(Config = Game)
class ARPIEL_API UAPLoadingScreenSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Keep the loading screen up until RemoveLoadingBlocker is called with the same name (e.g. while a BP async-loads assets). */
	UFUNCTION(BlueprintCallable, Category = "Loading Screen")
	void AddLoadingBlocker(FName BlockerName);

	UFUNCTION(BlueprintCallable, Category = "Loading Screen")
	void RemoveLoadingBlocker(FName BlockerName);

	UFUNCTION(BlueprintPure, Category = "Loading Screen")
	bool IsWaitingForWorld() const { return bWaitingForWorld; }

protected:
	/** All readiness checks must stay true for this long before the screen closes (streaming requests appear a few frames after load). */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Loading Screen")
	float StableTimeRequired = 0.5f;

	/** Upper bound for the blocking texture/mesh streaming pass when engine tick is off. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Loading Screen")
	float StreamingTimeLimit = 10.0f;

	/** Safety net: close the screen anyway after this many seconds past LoadMap. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Loading Screen")
	float MaxWaitTime = 30.0f;

private:
	void HandlePreLoadMap(const FString& MapName);
	void HandlePostWorldInit(UWorld* World, const UWorld::InitializationValues IVS);
	void HandleWorldBeginPlay();
	void HandleMoviePlaybackFinished();
	void TickReadiness(float DeltaTime);
	bool IsWorldReady(FString& OutReason) const;
	/** Blocking finish of loading/compiling/streaming, used when nothing ticks behind the screen. */
	void FinishPendingWorkBlocking();
	void StopWaiting();

	TSet<FName> LoadingBlockers;
	FDelegateHandle PostTickHandle;
	FDelegateHandle PreLoadMapHandle;
	FDelegateHandle PostWorldInitHandle;
	FDelegateHandle WorldBeginPlayHandle;
	TWeakObjectPtr<UWorld> LoadingWorld;
	FDelegateHandle MovieFinishedHandle;

	bool bLoadingScreenActive = false;
	bool bWaitingForWorld = false;
	/** Settings of the screen that is actually up (Startup for the first map, Default afterwards). */
	bool bEngineTicksBehindScreen = false;
	bool bBlockingPassDone = false;
	float ActiveMinDisplayTime = -1.0f;
	double LoadingScreenStartTime = 0.0;
	double PostLoadTime = 0.0;
	double StableSinceTime = 0.0;
};
