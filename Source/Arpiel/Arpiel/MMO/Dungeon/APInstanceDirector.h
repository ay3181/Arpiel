// Base of the actor that runs one dungeon copy. Place exactly one subclass in each dungeon level:
//   AAPDungeonDirector  - normal dungeon (clear when all enemies / the bosses are defeated, or from Blueprint)
//   AAPTrainingDirector - training ground (enemy waves in rounds)
// It receives the party from UAPInstanceSubsystem, applies the difficulty, tracks each player's statistics,
// hands out the personal result + clear rewards, and sends everyone home after ReturnDelay.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Arpiel/Core/APGameState.h"
#include "Arpiel/MMO/Dungeon/APDungeonTypes.h"
#include "APInstanceDirector.generated.h"

class AAPPlayerState;
class AController;
class AEnemyBase;
class UAPInstanceHUDWidget;

UCLASS(Abstract, Blueprintable)
class ARPIEL_API AAPInstanceDirector : public AActor
{
	GENERATED_BODY()

public:
	AAPInstanceDirector();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** The director of the instance the local player is in (nullptr in town). */
	UFUNCTION(BlueprintPure, Category = "Dungeon", meta = (WorldContext = "WorldContextObject"))
	static AAPInstanceDirector* GetInstanceDirector(const UObject* WorldContextObject);

	// ---- Settings ----
	/** Where players appear (TargetPoints in this level). Empty = around this actor. Don't use PlayerStart. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon")
	TArray<TObjectPtr<AActor>> EntryPoints;

	/** Countdown after everyone arrived. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon", meta = (ClampMin = "0.0"))
	float StartDelay = 3.0f;

	/** Seconds; 0 = none. A difficulty's TimeLimit overrides this. Running out of time fails the dungeon. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon", meta = (ClampMin = "0.0"))
	float TimeLimit = 0.0f;

	/** Result screen time before everyone is sent back (the result window's town button leaves earlier). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon", meta = (ClampMin = "1.0"))
	float ReturnDelay = 30.0f;

	/** Fail when every participant is down at the same moment. Off = normal respawn at the entry keeps the run going. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon")
	bool bFailWhenAllPlayersDown = false;

	/** In-dungeon HUD (child of UAPInstanceHUDWidget), created for the local player while inside. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon|UI")
	TSubclassOf<UAPInstanceHUDWidget> HUDWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon|UI")
	int32 HUDZOrder = 8;

	// ---- Queries (any machine) ----
	UFUNCTION(BlueprintPure, Category = "Dungeon") EAPInstanceState GetInstanceState() const { return State; }
	UFUNCTION(BlueprintPure, Category = "Dungeon") FName GetDungeonId() const { return DungeonId; }
	UFUNCTION(BlueprintPure, Category = "Dungeon") int32 GetDifficultyIndex() const { return DifficultyIndex; }
	UFUNCTION(BlueprintPure, Category = "Dungeon") FText GetDungeonName() const;
	UFUNCTION(BlueprintPure, Category = "Dungeon") FText GetDifficultyName() const;
	/** Countdown (waiting / intermission / result) or time limit left; -1 = no timer. */
	UFUNCTION(BlueprintPure, Category = "Dungeon") float GetTimeRemaining() const;
	/** Seconds since the run started (0 before). */
	UFUNCTION(BlueprintPure, Category = "Dungeon") float GetElapsedTime() const;
	UFUNCTION(BlueprintPure, Category = "Dungeon") TArray<AAPPlayerState*> GetParticipants() const;
	UFUNCTION(BlueprintPure, Category = "Dungeon") bool IsParticipant(const AAPPlayerState* Player) const;
	/** One-line objective for the HUD ("남은 적 12", "ROUND 2 / 3 · 남은 적 8"). */
	UFUNCTION(BlueprintPure, Category = "Dungeon") virtual FText GetObjectiveText() const;

	// ---- Blueprint control (server) ----
	/** Clear the dungeon now (e.g. from a Level Blueprint when the boss door opens). Replaces GameState FinishDungeon. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Dungeon") void CompleteDungeon();
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Dungeon") void FailDungeon();

	/** Every machine: state changed (announcements, doors, music). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dungeon") void OnInstanceStateChanged(EAPInstanceState NewState);
	/** Server: the party arrived (difficulty already applied). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dungeon") void OnPartyArrived();

	// ---- Server (UAPInstanceSubsystem) ----
	void BeginInstance(int32 InInstanceSerial, FName InDungeonId, int32 InDifficultyIndex, const TArray<AAPPlayerState*>& InParticipants);
	void RemoveParticipant(AAPPlayerState* Player);
	void EndInstance();
	FTransform GetEntryTransform(int32 Index) const;
	void RegisterEnemyDefeated(AEnemyBase* Enemy, AController* Killer);
	void RegisterPlayerHit(AAPPlayerState* Player, bool bIncapacitated);
	void RegisterEarned(AAPPlayerState* Player, int32 Gold, int32 Experience);
	void RegisterDestructibleDestroyed();

protected:
	/** Waiting -> InProgress. */
	virtual void OnRunStarted() {}
	/** Every tick while InProgress (after the base time-limit / wipe checks). */
	virtual void TickInProgress(float DeltaSeconds) {}
	/** Intermission timer finished. */
	virtual void OnIntermissionFinished() {}
	virtual void OnEnemyDefeatedInInstance(AEnemyBase* Enemy) {}
	/** Server: result decided (before the result screen); e.g. remove leftover enemies. */
	virtual void OnInstanceFinished(bool bCleared) {}
	/** Applies the selected difficulty once (enemies placed in the level and the ones spawned later). */
	void ApplyDifficultyTo(AEnemyBase* Enemy) const;
	void ApplyDifficultyToLevelEnemies();
	void SetState(EAPInstanceState NewState, float Duration);
	void FinishInstance(bool bCleared, const FString& Message);
	void NotifyParticipants(const FString& Text) const;
	bool IsRunning() const { return InstanceSerial != 0 && (State == EAPInstanceState::InProgress || State == EAPInstanceState::Intermission); }
	bool AreAllParticipantsDown() const;

	UPROPERTY(ReplicatedUsing = OnRep_State) EAPInstanceState State = EAPInstanceState::Waiting;
	/** Server world time when the current timer ends (<0 = none). */
	UPROPERTY(Replicated) float StateEndServerTime = -1.0f;
	UPROPERTY(Replicated) float RunStartServerTime = -1.0f;
	UPROPERTY(Replicated) FName DungeonId;
	UPROPERTY(Replicated) int32 DifficultyIndex = 0;
	UPROPERTY(ReplicatedUsing = OnRep_Participants) TArray<TObjectPtr<AAPPlayerState>> Participants;

	/** Server: 0 = idle. */
	int32 InstanceSerial = 0;
	FAPDungeonDifficulty Difficulty;

private:
	UFUNCTION() void OnRep_State();
	UFUNCTION() void OnRep_Participants();
	void UpdateLocalHUD();
	void GrantClearRewards(AAPPlayerState* Player, FAPDungeonResult& Result) const;

	/** Server: per-player statistics for the result screen. */
	TMap<TWeakObjectPtr<AAPPlayerState>, FAPDungeonResult> Results;
	int32 DefeatedMonsterCount = 0;
	int32 DestroyedObjectCount = 0;
	bool bResultsLocked = false;

	UPROPERTY(Transient) TObjectPtr<UAPInstanceHUDWidget> LocalHUD;
};
