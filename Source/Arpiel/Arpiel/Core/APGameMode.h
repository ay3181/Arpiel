// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameMode.h"
#include "APGameMode.generated.h"

class AAPPlayerState;
class APlayerController;

/** Login options parsed in InitNewPlayer and applied in PostLogin. */
struct FAPPendingLogin
{
	FString AccountId;
	FString FamilyName;
	FString GivenName;
	FName CharacterRowName;
};

/**
 * Base game mode. Town maps use the default (bIsDungeonMode = false);
 * dungeon/tutorial maps use a child Blueprint with bIsDungeonMode = true via World Settings > GameMode Override.
 *
 * Online flow (listen or dedicated server):
 *   client: open <ip>?Account=<id>?Family=<hex>?Given=<hex>?Char=<row>  (UAPGameInstance::JoinServer builds this)
 *   InitNewPlayer -> parses the options, PostLogin -> loads the server-side save (or creates the character),
 *   restores party/guild, spawns the pawn (at the saved location when it is the same map).
 *   Logout / travel / autosave -> saves the character.
 */
UCLASS()
class ARPIEL_API AAPGameMode : public AGameMode
{
	GENERATED_BODY()

public:
	AAPGameMode();

	virtual void InitGameState() override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
	virtual APawn* SpawnDefaultPawnAtTransform_Implementation(AController* NewPlayer, const FTransform& SpawnTransform) override;
	/** Uses the selected character row's CharacterBlueprint (e.g. BP_Chiyo). Falls back to DefaultPawnClass when the row has none. */
	virtual UClass* GetDefaultPawnClassForController_Implementation(AController* InController) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual FString InitNewPlayer(APlayerController* NewPlayerController, const FUniqueNetIdRepl& UniqueId, const FString& Options, const FString& Portal = TEXT("")) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;
	virtual void ProcessServerTravel(const FString& URL, bool bAbsolute = false) override;

	// ---- Death / respawn ----
	/** Server: called by APlayerCharacter when it dies. Schedules the respawn. */
	void NotifyPlayerDied(AController* DeadController);
	/** Server: revives the player at the closest respawn point now. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "MMO|Respawn")
	void RespawnPlayer(AController* Controller);
	/** Server: revives (if dead) and restarts the player at Transform now (training arena / leaving it while dead). */
	void RespawnPlayerAtTransform(AController* Controller, const FTransform& Transform);

	// ---- Zones ----
	/** Server: moves a player (or the whole group in single-server mode) to another map. */
	bool TravelPlayerToZone(AAPPlayerState* Player, const TSoftObjectPtr<UWorld>& TargetMap, const FString& TargetServerAddress, bool bRequirePartyLeader);
	/** Server: dungeon result "return to town" request. Travels when the host/leader asks or every player voted. */
	void RequestReturnToTown(APlayerController* Requester, FName TownLevelName);

	// ---- Persistence ----
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "MMO|Persistence")
	void SaveAllPlayers();

	/** Max simultaneous players accepted by PreLogin (0 = engine GameSession setting). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MMO")
	int32 MaxPlayersOverride = 0;

	virtual void PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;

protected:
	/** True for dungeon/tutorial maps. Pushed into AAPGameState before any actor BeginPlay. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "World State")
	bool bIsDungeonMode = false;

private:
	/** Host / party leader / alone on the server. */
	bool CanLeadGroupTravel(const APlayerController* Controller);
	FString BuildTravelOptions(const AAPPlayerState* Player) const;
	AActor* FindRespawnPoint(AController* Controller) const;
	void ApplyLocalProfile(AAPPlayerState* PlayerState, FAPPendingLogin& Login) const;

	TMap<TWeakObjectPtr<APlayerController>, FAPPendingLogin> PendingLogins;
	TMap<TWeakObjectPtr<AController>, FTimerHandle> RespawnTimers;
	TMap<TWeakObjectPtr<AController>, FVector> DeathLocations;
	TMap<TWeakObjectPtr<AController>, FVector> PendingLoginLocations;
	TSet<TWeakObjectPtr<APlayerController>> ReturnToTownVotes;
	FTimerHandle AutosaveTimer;
	bool bSavedForTravel = false;
};
