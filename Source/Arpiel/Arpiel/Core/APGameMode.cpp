// Fill out your copyright notice in the Description page of Project Settings.


#include "APGameMode.h"

#include "Arpiel/Character/Player/PlayerCharacter.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Controller/APPlayerController.h"
#include "Arpiel/Core/APGameInstance.h"
#include "Arpiel/Core/APGameState.h"
#include "Arpiel/Core/APMMOSettings.h"
#include "Arpiel/MMO/Social/APChatComponent.h"
#include "Arpiel/MMO/Social/APGuildSubsystem.h"
#include "Arpiel/MMO/Core/APMMOLibrary.h"
#include "Arpiel/MMO/Party/APPartySubsystem.h"
#include "Arpiel/MMO/Persistence/APPersistenceLibrary.h"
#include "Arpiel/MMO/Dungeon/APInstanceSubsystem.h"
#include "Arpiel/MMO/Party/APPartyFinderSubsystem.h"
#include "Arpiel/MMO/Social/APSocialDirectorySubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameSession.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AAPGameMode::AAPGameMode()
{
	DefaultPawnClass = APlayerCharacter::StaticClass();
	PlayerControllerClass = AAPPlayerController::StaticClass();
	PlayerStateClass = AAPPlayerState::StaticClass();
	GameStateClass = AAPGameState::StaticClass();
}

AActor* AAPGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	// Use the same authored start even when another player already occupies it.
	// The map designer controls the allowed spawn location.
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		if (UAPInstanceSubsystem::IsInstanceLevel(It->GetLevel())) continue; // never spawn into a training arena copy
		return *It;
	}
	return Super::ChoosePlayerStart_Implementation(Player);
}

UClass* AAPGameMode::GetDefaultPawnClassForController_Implementation(AController* InController)
{
	// PostLogin sets the profile (character row) before Super::PostLogin spawns the pawn,
	// and respawn / dungeon entry also come through here.
	if (const AAPPlayerState* PlayerState = InController ? InController->GetPlayerState<AAPPlayerState>() : nullptr)
	{
		FPlayerCharacterDataRow CharacterData;
		if (PlayerState->GetCharacterData(CharacterData) && !CharacterData.CharacterBlueprint.IsNull())
		{
			if (UClass* CharacterClass = CharacterData.CharacterBlueprint.LoadSynchronous())
			{
				return CharacterClass;
			}
			UE_LOG(LogTemp, Warning, TEXT("CharacterBlueprint '%s' could not be loaded; using DefaultPawnClass."), *CharacterData.CharacterBlueprint.ToString());
		}
	}
	return Super::GetDefaultPawnClassForController_Implementation(InController);
}

APawn* AAPGameMode::SpawnDefaultPawnAtTransform_Implementation(AController* NewPlayer, const FTransform& SpawnTransform)
{
	UClass* PawnClass = NewPlayer ? GetDefaultPawnClassForController(NewPlayer) : nullptr;
	if (!PawnClass || !GetWorld()) return nullptr;
	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = NewPlayer;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	FTransform ActualTransform = SpawnTransform;
	FVector SavedLocation;
	if (PendingLoginLocations.RemoveAndCopyValue(TWeakObjectPtr<AController>(NewPlayer), SavedLocation))
		ActualTransform.SetLocation(SavedLocation);
	return GetWorld()->SpawnActor<APawn>(PawnClass, ActualTransform, SpawnParams);
}

void AAPGameMode::InitGameState()
{
	Super::InitGameState();

	if (AAPGameState* APGameState = GetGameState<AAPGameState>())
	{
		APGameState->SetInDungeon(bIsDungeonMode);
	}
}

void AAPGameMode::BeginPlay()
{
	Super::BeginPlay();
	const float Interval = GetDefault<UAPMMOSettings>()->AutosaveInterval;
	if (Interval > 0.0f)
	{
		GetWorldTimerManager().SetTimer(AutosaveTimer, this, &AAPGameMode::SaveAllPlayers, Interval, true);
	}
}

void AAPGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(AutosaveTimer);
	if (!bSavedForTravel) SaveAllPlayers();
	Super::EndPlay(EndPlayReason);
}

void AAPGameMode::PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
	Super::PreLogin(Options, Address, UniqueId, ErrorMessage);
	if (!ErrorMessage.IsEmpty()) return;
	if (MaxPlayersOverride > 0 && GetNumPlayers() >= MaxPlayersOverride)
	{
		ErrorMessage = TEXT("Server full");
		return;
	}
	// One session per account: a second login with the same account is refused.
	const FString Account = UAPMMOLibrary::DecodeOption(UGameplayStatics::ParseOption(Options, TEXT("Account")));
	if (!Account.IsEmpty())
	{
		for (const AAPPlayerState* Player : UAPMMOLibrary::GetAllPlayers(this))
		{
			if (Player->GetAccountId() == Account) { ErrorMessage = TEXT("Account already logged in"); return; }
		}
	}
}

FString AAPGameMode::InitNewPlayer(APlayerController* NewPlayerController, const FUniqueNetIdRepl& UniqueId, const FString& Options, const FString& Portal)
{
	const FString Result = Super::InitNewPlayer(NewPlayerController, UniqueId, Options, Portal);
	FAPPendingLogin Login;
	Login.AccountId = UAPMMOLibrary::DecodeOption(UGameplayStatics::ParseOption(Options, TEXT("Account")));
	Login.FamilyName = UAPMMOLibrary::DecodeOption(UGameplayStatics::ParseOption(Options, TEXT("Family")));
	Login.GivenName = UAPMMOLibrary::DecodeOption(UGameplayStatics::ParseOption(Options, TEXT("Given")));
	const FString CharacterRow = UGameplayStatics::ParseOption(Options, TEXT("Char"));
	Login.CharacterRowName = CharacterRow.IsEmpty() ? NAME_None : FName(*CharacterRow);
	if (Login.AccountId.IsEmpty() && UniqueId.IsValid())
	{
		Login.AccountId = UniqueId.ToString();
	}
	PendingLogins.Add(TWeakObjectPtr<APlayerController>(NewPlayerController), Login);
	return Result;
}

void AAPGameMode::ApplyLocalProfile(AAPPlayerState* PlayerState, FAPPendingLogin& Login) const
{
	// The listen-server host / standalone player did not connect through a URL: use its GameInstance profile.
	const UAPGameInstance* GameInstance = GetGameInstance<UAPGameInstance>();
	if (!GameInstance) return;
	if (Login.AccountId.IsEmpty() || Login.AccountId.Contains(TEXT("NULL"))) Login.AccountId = GameInstance->GetActiveCharacterAccountId();
	if (Login.FamilyName.IsEmpty()) Login.FamilyName = GameInstance->GetPlayerFamilyName().ToString();
	if (Login.GivenName.IsEmpty()) Login.GivenName = GameInstance->GetPlayerGivenName().ToString();
	if (Login.CharacterRowName.IsNone()) Login.CharacterRowName = GameInstance->GetSelectedCharacterRowName();
}

void AAPGameMode::PostLogin(APlayerController* NewPlayer)
{
	AAPPlayerState* PlayerState = NewPlayer ? NewPlayer->GetPlayerState<AAPPlayerState>() : nullptr;
	FAPPendingLogin Login;
	PendingLogins.RemoveAndCopyValue(TWeakObjectPtr<APlayerController>(NewPlayer), Login);

	FAPPlayerSaveData SaveData;
	bool bLoaded = false;
	if (PlayerState)
	{
		if (NewPlayer->IsLocalController()) ApplyLocalProfile(PlayerState, Login);
		if (Login.AccountId.IsEmpty()) Login.AccountId = FString::Printf(TEXT("Guest_%s"), *PlayerState->GetPlayerName());
		PlayerState->SetAccountId(Login.AccountId);

		FDataTableRowHandle CharacterRow;
		if (const UAPGameInstance* GameInstance = GetGameInstance<UAPGameInstance>())
		{
			CharacterRow.DataTable = GameInstance->GetCharacterTable();
			CharacterRow.RowName = Login.CharacterRowName;
		}

		// Standalone keeps the original offline flow (GameInstance snapshot across OpenLevel).
		bLoaded = UAPPersistenceLibrary::LoadPlayerData(Login.AccountId, SaveData);
		if (bLoaded)
		{
			PlayerState->ImportSaveData(SaveData);
			if (SaveData.bHasLastLocation && SaveData.LastMapName == GetWorld()->GetOutermost()->GetName()
				&& !bIsDungeonMode && !SaveData.LastLocation.ContainsNaN())
				PendingLoginLocations.Add(TWeakObjectPtr<AController>(NewPlayer), SaveData.LastLocation);
		}
		else
		{
			PlayerState->SetProfile(Login.FamilyName, Login.GivenName, CharacterRow);
		}

		if (UGameInstance* GameInstance = GetGameInstance())
		{
			if (UAPPartySubsystem* Parties = GameInstance->GetSubsystem<UAPPartySubsystem>()) Parties->HandlePlayerLogin(PlayerState);
			if (GetNetMode() != NM_Standalone)
			{
				if (UAPGuildSubsystem* Guilds = GameInstance->GetSubsystem<UAPGuildSubsystem>()) Guilds->HandlePlayerLogin(PlayerState);
			}
			// Friends / requests / block list / bus stops (sends the social snapshot to the client).
			if (UAPSocialDirectorySubsystem* Directory = GameInstance->GetSubsystem<UAPSocialDirectorySubsystem>()) Directory->HandlePlayerLogin(PlayerState);
		}
	}

	Super::PostLogin(NewPlayer);

	if (PlayerState && GetNetMode() != NM_Standalone)
	{
		UAPChatComponent::BroadcastSystemMessage(this, FString::Printf(TEXT("%s 님이 접속했습니다."), *PlayerState->GetCharacterName()));
	}
}

void AAPGameMode::Logout(AController* Exiting)
{
	if (AAPPlayerState* PlayerState = Exiting ? Exiting->GetPlayerState<AAPPlayerState>() : nullptr)
	{
		if (UAPInstanceSubsystem* Instances = UAPInstanceSubsystem::Get(this)) Instances->HandleLogout(PlayerState);
		if (UAPPartyFinderSubsystem* Finder = GetGameInstance() ? GetGameInstance()->GetSubsystem<UAPPartyFinderSubsystem>() : nullptr) Finder->HandleLogout(PlayerState);
		if (!bSavedForTravel && !GetWorld()->GetOutermost()->GetName().Contains(TEXT("Lv_TitleClassroom")))
			UAPPersistenceLibrary::SavePlayer(PlayerState);
		if (UGameInstance* GameInstance = GetGameInstance())
		{
			if (UAPPartySubsystem* Parties = GameInstance->GetSubsystem<UAPPartySubsystem>()) Parties->HandlePlayerLogout(PlayerState);
			if (UAPGuildSubsystem* Guilds = GameInstance->GetSubsystem<UAPGuildSubsystem>()) Guilds->HandlePlayerLogout(PlayerState);
			if (UAPSocialDirectorySubsystem* Directory = GameInstance->GetSubsystem<UAPSocialDirectorySubsystem>()) Directory->HandlePlayerLogout(PlayerState);
		}
		if (!bSavedForTravel && GetNetMode() != NM_Standalone)
		{
			UAPChatComponent::BroadcastSystemMessage(this, FString::Printf(TEXT("%s 님이 접속을 종료했습니다."), *PlayerState->GetCharacterName()));
		}
	}
	const TWeakObjectPtr<AController> ExitingKey(Exiting);
	if (FTimerHandle* Timer = RespawnTimers.Find(ExitingKey)) GetWorldTimerManager().ClearTimer(*Timer);
	RespawnTimers.Remove(ExitingKey);
	DeathLocations.Remove(ExitingKey);
	PendingLoginLocations.Remove(ExitingKey);
	ReturnToTownVotes.Remove(TWeakObjectPtr<APlayerController>(Cast<APlayerController>(Exiting)));
	Super::Logout(Exiting);
}

void AAPGameMode::ProcessServerTravel(const FString& URL, bool bAbsolute)
{
	SaveAllPlayers();
	bSavedForTravel = true;
	Super::ProcessServerTravel(URL, bAbsolute);
}

void AAPGameMode::SaveAllPlayers()
{
	// The title screen has no gameplay position and must not overwrite the last world.
	if (GetWorld()->GetOutermost()->GetName().Contains(TEXT("Lv_TitleClassroom"))) return;
	for (AAPPlayerState* Player : UAPMMOLibrary::GetAllPlayers(this)) UAPPersistenceLibrary::SavePlayer(Player);
}

// ------------------------------------------------------------------ death / respawn

void AAPGameMode::NotifyPlayerDied(AController* DeadController)
{
	if (!DeadController) return;
	const TWeakObjectPtr<AController> Key(DeadController);
	if (const APawn* Pawn = DeadController->GetPawn()) DeathLocations.Add(Key, Pawn->GetActorLocation());
	const float Delay = GetDefault<UAPMMOSettings>()->RespawnDelay;
	if (AAPPlayerController* PlayerController = Cast<AAPPlayerController>(DeadController)) PlayerController->ClientOnPlayerDied(Delay);
	FTimerHandle& Timer = RespawnTimers.FindOrAdd(Key);
	GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateWeakLambda(this, [this, WeakController = TWeakObjectPtr<AController>(DeadController)]()
	{
		if (AController* Controller = WeakController.Get()) RespawnPlayer(Controller);
	}), FMath::Max(0.1f, Delay), false);
}

AActor* AAPGameMode::FindRespawnPoint(AController* Controller) const
{
	const FName Tag = GetDefault<UAPMMOSettings>()->RespawnPlayerStartTag;
	const FVector* DeathLocation = DeathLocations.Find(TWeakObjectPtr<AController>(Controller));
	APlayerStart* Best = nullptr;
	double BestDistance = TNumericLimits<double>::Max();
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		if (!Tag.IsNone() && It->PlayerStartTag != Tag) continue;
		if (UAPInstanceSubsystem::IsInstanceLevel(It->GetLevel())) continue;
		const double Distance = DeathLocation ? FVector::DistSquared(*DeathLocation, It->GetActorLocation()) : 0.0;
		if (!Best || Distance < BestDistance) { Best = *It; BestDistance = Distance; }
	}
	return Best;
}

void AAPGameMode::RespawnPlayer(AController* Controller)
{
	if (!Controller) return;
	const TWeakObjectPtr<AController> Key(Controller);
	if (FTimerHandle* Timer = RespawnTimers.Find(Key)) GetWorldTimerManager().ClearTimer(*Timer);
	RespawnTimers.Remove(Key);

	AAPPlayerState* PlayerState = Controller->GetPlayerState<AAPPlayerState>();
	if (PlayerState) PlayerState->Revive(GetDefault<UAPMMOSettings>()->RespawnHealthPercent);

	if (APawn* OldPawn = Controller->GetPawn())
	{
		Controller->UnPossess();
		OldPawn->Destroy();
	}
	FTransform InstanceSpot;
	const UAPInstanceSubsystem* Instances = UAPInstanceSubsystem::Get(this);
	if (Instances && PlayerState && Instances->GetRespawnTransform(PlayerState, InstanceSpot))
	{
		// Died inside a dungeon copy: come back at its entrance.
		RestartPlayerAtTransform(Controller, InstanceSpot);
	}
	else
	{
		AActor* Start = FindRespawnPoint(Controller);
		if (!Start) Start = FindPlayerStart(Controller);
		RestartPlayerAtPlayerStart(Controller, Start);
	}
	DeathLocations.Remove(Key);
	if (AAPPlayerController* PlayerController = Cast<AAPPlayerController>(Controller)) PlayerController->ClientOnPlayerRespawned();
}

void AAPGameMode::RespawnPlayerAtTransform(AController* Controller, const FTransform& Transform)
{
	if (!Controller) return;
	const TWeakObjectPtr<AController> Key(Controller);
	if (FTimerHandle* Timer = RespawnTimers.Find(Key)) GetWorldTimerManager().ClearTimer(*Timer);
	RespawnTimers.Remove(Key);
	DeathLocations.Remove(Key);

	AAPPlayerState* PlayerState = Controller->GetPlayerState<AAPPlayerState>();
	const bool bWasDead = PlayerState && PlayerState->IsDead();
	if (bWasDead) PlayerState->Revive(GetDefault<UAPMMOSettings>()->RespawnHealthPercent);
	if (APawn* OldPawn = Controller->GetPawn())
	{
		Controller->UnPossess();
		OldPawn->Destroy();
	}
	RestartPlayerAtTransform(Controller, Transform);
	if (AAPPlayerController* PlayerController = Cast<AAPPlayerController>(Controller); PlayerController && bWasDead) PlayerController->ClientOnPlayerRespawned();
}

// ------------------------------------------------------------------ zones

bool AAPGameMode::CanLeadGroupTravel(const APlayerController* Controller)
{
	if (!Controller) return false;
	if (GetNumPlayers() <= 1 || Controller->IsLocalController()) return true; // alone, or the listen-server host
	const AAPPlayerState* PlayerState = Controller->GetPlayerState<AAPPlayerState>();
	return PlayerState && PlayerState->IsPartyLeader();
}

FString AAPGameMode::BuildTravelOptions(const AAPPlayerState* Player) const
{
	if (!Player) return FString();
	return FString::Printf(TEXT("?Account=%s?Family=%s?Given=%s?Char=%s"),
		*UAPMMOLibrary::EncodeOption(Player->GetAccountId()),
		*UAPMMOLibrary::EncodeOption(Player->GetFamilyNameText().ToString()),
		*UAPMMOLibrary::EncodeOption(Player->GetGivenNameText().ToString()),
		*Player->GetCharacterRow().RowName.ToString());
}

bool AAPGameMode::TravelPlayerToZone(AAPPlayerState* Player, const TSoftObjectPtr<UWorld>& TargetMap, const FString& TargetServerAddress, bool bRequirePartyLeader)
{
	APlayerController* Controller = Player ? Player->GetPlayerController() : nullptr;
	if (!Controller || TargetMap.IsNull()) return false;
	const FString MapPath = TargetMap.ToSoftObjectPath().GetLongPackageName();

	// Zone servers: this player alone moves to the server that hosts the map.
	if (!TargetServerAddress.IsEmpty())
	{
		UAPPersistenceLibrary::SavePlayer(Player);
		Controller->ClientTravel(TargetServerAddress + BuildTravelOptions(Player), TRAVEL_Absolute);
		return true;
	}

	// Offline: the original OpenLevel flow.
	if (GetNetMode() == NM_Standalone)
	{
		if (UAPGameInstance* GameInstance = GetGameInstance<UAPGameInstance>()) GameInstance->CaptureActivePlayerState();
		UGameplayStatics::OpenLevelBySoftObjectPtr(this, TargetMap);
		return true;
	}

	// One server: the whole group moves (host, party leader or a lone player decides).
	if (bRequirePartyLeader && !CanLeadGroupTravel(Controller))
	{
		UAPMMOLibrary::Notify(Player, TEXT("파티장(또는 호스트)만 이동을 시작할 수 있습니다."));
		return false;
	}
	UAPChatComponent::BroadcastSystemMessage(this, FString::Printf(TEXT("%s 님이 이동을 시작했습니다..."), *Player->GetCharacterName()));
	GetWorld()->ServerTravel(MapPath + (GetNetMode() == NM_ListenServer ? TEXT("?listen") : TEXT("")), false);
	return true;
}

void AAPGameMode::RequestReturnToTown(APlayerController* Requester, FName TownLevelName)
{
	if (!Requester) return;
	// Instanced dungeon: the result window's town button simply leaves the copy.
	if (AAPPlayerState* RequesterState = Requester->GetPlayerState<AAPPlayerState>(); RequesterState && RequesterState->IsInDungeonInstance())
	{
		if (UAPInstanceSubsystem* Instances = UAPInstanceSubsystem::Get(this)) Instances->LeaveInstance(RequesterState);
		return;
	}
	if (!bIsDungeonMode) return;
	const AAPGameState* State = GetGameState<AAPGameState>();
	if (!State || !State->GetDungeonResult().bFinished) return;
	const TSoftObjectPtr<UWorld>& TownMap = GetDefault<UAPMMOSettings>()->TownMap;
	// The destination must come from server-authored settings or widget defaults, never from the RPC argument.
	const AAPPlayerController* APController = Cast<AAPPlayerController>(Requester);
	const FName ConfiguredLevelName = APController ? APController->GetConfiguredTownLevelName() : NAME_None;
	FString Destination = TownMap.IsNull() ? (ConfiguredLevelName.IsNone() ? FString() : ConfiguredLevelName.ToString()) : TownMap.ToSoftObjectPath().GetLongPackageName();
	if (Destination.IsEmpty()) return;

	ReturnToTownVotes.Add(TWeakObjectPtr<APlayerController>(Requester));
	const bool bEveryoneVoted = ReturnToTownVotes.Num() >= GetNumPlayers();
	if (!CanLeadGroupTravel(Requester) && !bEveryoneVoted)
	{
		if (const AAPPlayerState* PlayerState = Requester->GetPlayerState<AAPPlayerState>())
		{
			UAPChatComponent::BroadcastSystemMessage(this, FString::Printf(TEXT("%s 님이 마을 귀환에 동의했습니다. (%d/%d)"), *PlayerState->GetCharacterName(), ReturnToTownVotes.Num(), GetNumPlayers()));
		}
		return;
	}
	ReturnToTownVotes.Reset();
	GetWorld()->ServerTravel(Destination + (GetNetMode() == NM_ListenServer ? TEXT("?listen") : TEXT("")), false);
}

// ------------------------------------------------------------------ training ground

