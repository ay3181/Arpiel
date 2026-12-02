// Instanced dungeons (MORPG style) - also used by the training ground.
//
// A dungeon is a separate level asset (row of the dungeon table). When a party enters, the server loads a
// private copy of that level into the running world, far away from the town on a grid. Only that party's
// clients load the copy; on their screens the town is hidden while they are inside (and the copy is hidden
// while they are in town), so it plays exactly like moving to another map, while the server keeps a single
// process (cheap dedicated server, party/chat/guild keep working).
//
// Flow:
//   entry window (NPC / portal) -> RequestDungeon (party leader or solo)
//   -> party ready check -> CreateInstance: server loads the copy -> members' clients load it
//   -> members are teleported in -> the level's director (AAPDungeonDirector / AAPTrainingDirector) runs it
//   -> personal result + rewards -> everyone returns to where they entered -> copy unloaded.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "APInstanceSubsystem.generated.h"

class AActor;
class AAPInstanceDirector;
class AAPPlayerState;
class AController;
class AEnemyBase;
class APostProcessVolume;
class UAudioComponent;
class ULevel;
class ULevelStreamingDynamic;

USTRUCT()
struct FAPInstance
{
	GENERATED_BODY()

	int32 Serial = 0;
	int32 Slot = 0;
	FName DungeonId;
	int32 Difficulty = 0;
	FName PackageName;
	TSoftObjectPtr<UWorld> Map;
	FTransform Origin;

	UPROPERTY() TObjectPtr<ULevelStreamingDynamic> Streaming;

	TArray<TWeakObjectPtr<AAPPlayerState>> Members;
	TArray<TWeakObjectPtr<AAPPlayerState>> ReadyMembers;
	TWeakObjectPtr<AAPInstanceDirector> Director;
	double CreatedTime = 0.0;
	bool bClientsRequested = false;
	bool bStarted = false;
};

/** Party entry waiting for every member's "accept". */
struct FAPDungeonReadyCheck
{
	int32 CheckId = 0;
	FName DungeonId;
	int32 Difficulty = 0;
	TWeakObjectPtr<AAPPlayerState> Leader;
	TWeakObjectPtr<AActor> Source;
	TArray<TWeakObjectPtr<AAPPlayerState>> Entrants;
	TArray<TWeakObjectPtr<AAPPlayerState>> Accepted;
	double ExpireTime = 0.0;
};

UCLASS()
class ARPIEL_API UAPInstanceSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	static UAPInstanceSubsystem* Get(const UObject* WorldContextObject);

	// ---- Server: entry ----
	/**
	 * Entry window "enter". Solo, or the party leader for the whole party (members in this world).
	 * Source = the NPC / portal the window was opened from (range check). Parties get a ready check first.
	 */
	bool RequestDungeon(AAPPlayerState* Requester, FName DungeonId, int32 Difficulty, AActor* Source, FString& OutError);
	void RespondToReadyCheck(AAPPlayerState* Player, int32 CheckId, bool bAccept);
	/** In an instance, or waiting for one (ready check / loading). */
	bool IsBusy(const AAPPlayerState* Player) const;
	bool IsInInstance(const AAPPlayerState* Player) const;

	// ---- Server: running instances ----
	void HandleClientReady(AAPPlayerState* Player, FName PackageName);
	/** Sends Player back to where they entered (leave button / result "town" button). */
	void LeaveInstance(AAPPlayerState* Player);
	/** Disconnect: drops the member without teleporting (the save already uses the return location). */
	void HandleLogout(AAPPlayerState* Player);
	bool GetRespawnTransform(const AAPPlayerState* Player, FTransform& OutTransform) const;
	/** Returns every member and unloads the copy. */
	void CloseInstance(int32 Serial);
	AAPInstanceDirector* FindDirectorForLevel(const ULevel* Level) const;
	AAPInstanceDirector* FindDirectorForPlayer(const AAPPlayerState* Player) const;

	// ---- Server: result statistics (called from gameplay code; no-ops outside instances) ----
	static void NotifyEnemyDefeated(AEnemyBase* Enemy, AController* Killer);
	static void NotifyPlayerHit(AAPPlayerState* Player, bool bIncapacitated);
	static void NotifyEarned(AAPPlayerState* Player, int32 Gold, int32 Experience);
	static void NotifyDestructibleDestroyed(AActor* Object);

	// ---- Shared ----
	/** True for levels / actors that belong to a dungeon copy (never used for town spawns). */
	static bool IsInstanceLevel(const ULevel* Level);
	/** Loads (server and clients) a copy with a deterministic package name so replicated actors match. */
	static ULevelStreamingDynamic* LoadInstanceLevel(UWorld* World, const TSoftObjectPtr<UWorld>& Map, FName PackageName, const FTransform& Transform);
	static void UnloadInstanceLevel(ULevelStreamingDynamic* Streaming);

	// ---- Local screen (clients / listen host / standalone) ----
	/** Shows only the level the local player is in: the town, or their dungeon copy. */
	void RefreshLocalIsolation();

private:
	bool ValidateEntrants(const TArray<AAPPlayerState*>& Entrants, FName DungeonId, int32 Difficulty, FString& OutError) const;
	bool StartInstance(FName DungeonId, int32 Difficulty, const TArray<AAPPlayerState*>& Entrants, FString& OutError);
	bool CreateInstance(FName DungeonId, int32 Difficulty, const TArray<AAPPlayerState*>& Members, FString& OutError);
	void CancelReadyCheck(int32 CheckId, const FString& Message);
	void TickServer();
	void BeginInstance(FAPInstance& Instance);
	void RemoveMember(FAPInstance& Instance, AAPPlayerState* Player, bool bTeleportHome, const FString& Message);
	FAPInstance* FindInstanceOf(const AAPPlayerState* Player);
	const FAPInstance* FindInstanceOf(const AAPPlayerState* Player) const;
	static void TeleportPlayer(AAPPlayerState* Player, const FTransform& Transform);

	void HandleLevelAddedOrRemoved(ULevel* Level, UWorld* World);
	void RestoreLocalIsolation();

	UPROPERTY() TArray<FAPInstance> Instances;
	TArray<FAPDungeonReadyCheck> ReadyChecks;
	FTimerHandle TickHandle;
	int32 NextSerial = 1;
	int32 NextCheckId = 1;

	// Local screen isolation state.
	TArray<TWeakObjectPtr<AActor>> IsolatedActors;
	TArray<TWeakObjectPtr<APostProcessVolume>> IsolatedVolumes;
	TArray<TWeakObjectPtr<UAudioComponent>> IsolatedSounds;
	FDelegateHandle LevelAddedHandle;
	FDelegateHandle LevelRemovedHandle;
	bool bRefreshingIsolation = false;
};
