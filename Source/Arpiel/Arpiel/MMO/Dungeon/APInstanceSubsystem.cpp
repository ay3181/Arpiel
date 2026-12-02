#include "Arpiel/MMO/Dungeon/APInstanceSubsystem.h"

#include "Arpiel/Character/Enemy/EnemyBase.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Controller/APPlayerController.h"
#include "Arpiel/Core/APGameMode.h"
#include "Arpiel/Core/APMMOSettings.h"
#include "Arpiel/MMO/Dungeon/APDungeonNPC.h"
#include "Arpiel/MMO/Dungeon/APDungeonTypes.h"
#include "Arpiel/MMO/Dungeon/APInstanceDirector.h"
#include "Arpiel/MMO/Core/APMMOLibrary.h"
#include "Arpiel/MMO/World/APZonePortal.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/Level.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/PackageName.h"
#include "TimerManager.h"
#include "UObject/Package.h"

namespace APInstance
{
	static const TCHAR* InstanceMarker = TEXT("_APInstance_");
	/** Max 2D distance between the requester and the NPC / portal the entry window came from. */
	static constexpr double EntrySourceRange = 700.0;
}

// ------------------------------------------------------------------ lifecycle

bool UAPInstanceSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UAPInstanceSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LevelAddedHandle = FWorldDelegates::LevelAddedToWorld.AddUObject(this, &ThisClass::HandleLevelAddedOrRemoved);
	LevelRemovedHandle = FWorldDelegates::LevelRemovedFromWorld.AddUObject(this, &ThisClass::HandleLevelAddedOrRemoved);
}

void UAPInstanceSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (InWorld.GetNetMode() == NM_Client) return;
	InWorld.GetTimerManager().SetTimer(TickHandle, FTimerDelegate::CreateUObject(this, &ThisClass::TickServer), 0.2f, true);
}

void UAPInstanceSubsystem::Deinitialize()
{
	FWorldDelegates::LevelAddedToWorld.Remove(LevelAddedHandle);
	FWorldDelegates::LevelRemovedFromWorld.Remove(LevelRemovedHandle);
	if (UWorld* World = GetWorld()) World->GetTimerManager().ClearTimer(TickHandle);
	Instances.Reset();
	ReadyChecks.Reset();
	Super::Deinitialize();
}

UAPInstanceSubsystem* UAPInstanceSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UAPInstanceSubsystem>() : nullptr;
}

// ------------------------------------------------------------------ level copies

bool UAPInstanceSubsystem::IsInstanceLevel(const ULevel* Level)
{
	const UPackage* Package = Level ? Level->GetOutermost() : nullptr;
	return Package && Package->GetName().Contains(APInstance::InstanceMarker);
}

ULevelStreamingDynamic* UAPInstanceSubsystem::LoadInstanceLevel(UWorld* World, const TSoftObjectPtr<UWorld>& Map, FName PackageName, const FTransform& Transform)
{
	if (!World || Map.IsNull() || PackageName.IsNone()) return nullptr;
	const FString SourcePackage = Map.ToSoftObjectPath().GetLongPackageName();
	if (!FPackageName::DoesPackageExist(SourcePackage)) return nullptr;

	// Same steps as ULevelStreamingDynamic::LoadLevelInstance, but with a package name we choose, so the
	// server and every member's client end up with an identical name (required for replicated actors).
	ULevelStreamingDynamic* Streaming = NewObject<ULevelStreamingDynamic>(World, NAME_None, RF_Transient);
	Streaming->SetWorldAssetByPackageName(PackageName);
#if WITH_EDITOR
	if (World->IsPlayInEditor())
	{
		if (const FWorldContext* Context = GEngine->GetWorldContextFromWorld(World)) Streaming->RenameForPIE(Context->PIEInstance);
	}
#endif
	Streaming->LevelTransform = Transform;
	Streaming->PackageNameToLoad = FName(*SourcePackage);
	Streaming->bShouldBlockOnLoad = false;
	Streaming->SetShouldBeLoaded(true);
	Streaming->SetShouldBeVisible(true);
	World->AddStreamingLevel(Streaming);
	return Streaming;
}

void UAPInstanceSubsystem::UnloadInstanceLevel(ULevelStreamingDynamic* Streaming)
{
	if (!IsValid(Streaming)) return;
	Streaming->SetShouldBeVisible(false);
	Streaming->SetShouldBeLoaded(false);
	Streaming->SetIsRequestingUnloadAndRemoval(true);
}

// ------------------------------------------------------------------ lookups

FAPInstance* UAPInstanceSubsystem::FindInstanceOf(const AAPPlayerState* Player)
{
	if (!Player) return nullptr;
	return Instances.FindByPredicate([Player](const FAPInstance& Instance) { return Instance.Members.Contains(Player); });
}

const FAPInstance* UAPInstanceSubsystem::FindInstanceOf(const AAPPlayerState* Player) const
{
	if (!Player) return nullptr;
	return Instances.FindByPredicate([Player](const FAPInstance& Instance) { return Instance.Members.Contains(Player); });
}

bool UAPInstanceSubsystem::IsInInstance(const AAPPlayerState* Player) const
{
	return FindInstanceOf(Player) != nullptr;
}

bool UAPInstanceSubsystem::IsBusy(const AAPPlayerState* Player) const
{
	if (!Player) return false;
	if (IsInInstance(Player)) return true;
	return ReadyChecks.ContainsByPredicate([Player](const FAPDungeonReadyCheck& Check) { return Check.Entrants.Contains(Player); });
}

AAPInstanceDirector* UAPInstanceSubsystem::FindDirectorForLevel(const ULevel* Level) const
{
	if (!Level || !IsInstanceLevel(Level)) return nullptr;
	for (const FAPInstance& Instance : Instances)
	{
		if (Instance.Streaming && Instance.Streaming->GetLoadedLevel() == Level) return Instance.Director.Get();
	}
	return nullptr;
}

AAPInstanceDirector* UAPInstanceSubsystem::FindDirectorForPlayer(const AAPPlayerState* Player) const
{
	const FAPInstance* Instance = FindInstanceOf(Player);
	return Instance && Instance->bStarted ? Instance->Director.Get() : nullptr;
}

// ------------------------------------------------------------------ entry

bool UAPInstanceSubsystem::ValidateEntrants(const TArray<AAPPlayerState*>& Entrants, FName DungeonId, int32 Difficulty, FString& OutError) const
{
	const FAPDungeonRow* Row = UAPDungeonLibrary::FindDungeonRow(DungeonId);
	if (!Row) { OutError = FString::Printf(TEXT("던전 테이블에 '%s' 행이 없습니다."), *DungeonId.ToString()); return false; }
	if (Row->Map.IsNull() || !FPackageName::DoesPackageExist(Row->Map.ToSoftObjectPath().GetLongPackageName()))
	{
		OutError = TEXT("던전 맵을 찾을 수 없습니다. (던전 테이블의 Map 확인)");
		return false;
	}
	const int32 MaxInstances = GetDefault<UAPMMOSettings>()->MaxInstances;
	if (MaxInstances > 0 && Instances.Num() >= MaxInstances) { OutError = TEXT("입장 가능한 던전이 모두 사용 중입니다. 잠시 후 다시 시도해 주세요."); return false; }
	if (Row->MaxPlayers > 0 && Entrants.Num() > Row->MaxPlayers) { OutError = FString::Printf(TEXT("최대 %d명까지 입장할 수 있습니다."), Row->MaxPlayers); return false; }

	const FAPDungeonDifficulty Settings = Row->GetDifficulty(Difficulty);
	TArray<FString> Blocked;
	for (const AAPPlayerState* Player : Entrants)
	{
		if (!Player) continue;
		const FString Name = Player->GetCharacterName();
		if (IsInInstance(Player)) Blocked.Add(Name + TEXT("(다른 던전에 있음)"));
		else if (Player->IsDead() || !Player->GetPawn()) Blocked.Add(Name + TEXT("(쓰러짐)"));
		else if (Player->GetCharacterLevel() < Settings.RequiredLevel) Blocked.Add(FString::Printf(TEXT("%s(Lv.%d 미만)"), *Name, Settings.RequiredLevel));
		else if (Player->GetRemainingEntries(DungeonId) == 0) Blocked.Add(Name + TEXT("(오늘 입장 횟수 소진)"));
	}
	if (!Blocked.IsEmpty()) { OutError = FString::Printf(TEXT("입장할 수 없는 파티원: %s"), *FString::Join(Blocked, TEXT(", "))); return false; }
	return true;
}

bool UAPInstanceSubsystem::RequestDungeon(AAPPlayerState* Requester, FName DungeonId, int32 Difficulty, AActor* Source, FString& OutError)
{
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client || !Requester) return false;
	if (IsBusy(Requester)) { OutError = TEXT("이미 던전에 있거나 입장 대기 중입니다."); return false; }

	// The window must come from an NPC / portal of this dungeon, and the requester must still be near it.
	const APawn* Pawn = Requester->GetPawn();
	const AAPDungeonNPC* Npc = Cast<AAPDungeonNPC>(Source);
	const AAPZonePortal* Portal = Cast<AAPZonePortal>(Source);
	const bool bSourceMatches = (Npc && Npc->DungeonId == DungeonId) || (Portal && Portal->DungeonId == DungeonId);
	if (!bSourceMatches || !Pawn || FVector::Dist2D(Pawn->GetActorLocation(), Source->GetActorLocation()) > APInstance::EntrySourceRange)
	{
		OutError = TEXT("입구에서 너무 멀리 떨어져 있습니다.");
		return false;
	}

	TArray<AAPPlayerState*> Entrants;
	if (Requester->GetPartyId() != 0)
	{
		if (!Requester->IsPartyLeader()) { OutError = TEXT("파티 입장은 파티장만 신청할 수 있습니다."); return false; }
		Entrants = UAPMMOLibrary::GetPartyMembers(this, Requester->GetPartyId());
	}
	if (!Entrants.Contains(Requester)) Entrants.Add(Requester);
	for (const AAPPlayerState* Player : Entrants)
	{
		if (Player != Requester && IsBusy(Player)) { OutError = FString::Printf(TEXT("%s 님은 다른 던전에 있거나 입장 대기 중입니다."), *Player->GetCharacterName()); return false; }
	}
	if (!ValidateEntrants(Entrants, DungeonId, Difficulty, OutError)) return false;

	if (Entrants.Num() == 1) return StartInstance(DungeonId, Difficulty, Entrants, OutError);

	// Party: everyone confirms first.
	FAPDungeonReadyCheck& Check = ReadyChecks.AddDefaulted_GetRef();
	Check.CheckId = NextCheckId++;
	Check.DungeonId = DungeonId;
	Check.Difficulty = Difficulty;
	Check.Leader = Requester;
	Check.Source = Source;
	const float Seconds = GetDefault<UAPMMOSettings>()->DungeonReadyCheckSeconds;
	Check.ExpireTime = World->GetTimeSeconds() + Seconds;
	for (AAPPlayerState* Player : Entrants) Check.Entrants.Add(TWeakObjectPtr<AAPPlayerState>(Player));
	Check.Accepted.Add(TWeakObjectPtr<AAPPlayerState>(Requester));

	for (AAPPlayerState* Player : Entrants)
	{
		AAPPlayerController* Controller = Cast<AAPPlayerController>(UAPMMOLibrary::GetController(Player));
		if (!Controller) continue;
		if (Player == Requester) UAPMMOLibrary::Notify(Player, TEXT("파티원들의 입장 수락을 기다리는 중입니다..."));
		else Controller->ClientDungeonReadyCheck(Check.CheckId, DungeonId, Difficulty, Requester->GetCharacterName(), Seconds);
	}
	return true;
}

void UAPInstanceSubsystem::RespondToReadyCheck(AAPPlayerState* Player, int32 CheckId, bool bAccept)
{
	const int32 Index = ReadyChecks.IndexOfByPredicate([CheckId](const FAPDungeonReadyCheck& Check) { return Check.CheckId == CheckId; });
	if (Index == INDEX_NONE || !Player) return;
	FAPDungeonReadyCheck& Check = ReadyChecks[Index];
	if (!Check.Entrants.Contains(Player)) return;
	if (!bAccept)
	{
		CancelReadyCheck(CheckId, FString::Printf(TEXT("%s 님이 입장을 거절했습니다."), *Player->GetCharacterName()));
		return;
	}
	Check.Accepted.AddUnique(TWeakObjectPtr<AAPPlayerState>(Player));
	for (const TWeakObjectPtr<AAPPlayerState>& Entrant : Check.Entrants)
	{
		if (!Check.Accepted.Contains(Entrant)) return; // still waiting
	}

	// Everyone accepted: validate again (time passed) and go.
	TArray<AAPPlayerState*> Entrants;
	for (const TWeakObjectPtr<AAPPlayerState>& Entrant : Check.Entrants) if (Entrant.IsValid()) Entrants.Add(Entrant.Get());
	const FName DungeonId = Check.DungeonId;
	const int32 Difficulty = Check.Difficulty;
	const FAPDungeonReadyCheck Finished = Check;
	ReadyChecks.RemoveAt(Index);
	for (AAPPlayerState* Entrant : Entrants)
	{
		if (AAPPlayerController* Controller = Cast<AAPPlayerController>(UAPMMOLibrary::GetController(Entrant))) Controller->ClientDungeonReadyCheckEnded(Finished.CheckId);
	}
	FString Error;
	if (!ValidateEntrants(Entrants, DungeonId, Difficulty, Error) || !StartInstance(DungeonId, Difficulty, Entrants, Error))
	{
		for (AAPPlayerState* Entrant : Entrants) UAPMMOLibrary::Notify(Entrant, Error);
	}
}

void UAPInstanceSubsystem::CancelReadyCheck(int32 CheckId, const FString& Message)
{
	const int32 Index = ReadyChecks.IndexOfByPredicate([CheckId](const FAPDungeonReadyCheck& Check) { return Check.CheckId == CheckId; });
	if (Index == INDEX_NONE) return;
	const FAPDungeonReadyCheck Check = ReadyChecks[Index];
	ReadyChecks.RemoveAt(Index);
	for (const TWeakObjectPtr<AAPPlayerState>& Entrant : Check.Entrants)
	{
		if (!Entrant.IsValid()) continue;
		UAPMMOLibrary::Notify(Entrant.Get(), FString::Printf(TEXT("던전 입장이 취소되었습니다. %s"), *Message));
		if (AAPPlayerController* Controller = Cast<AAPPlayerController>(UAPMMOLibrary::GetController(Entrant.Get()))) Controller->ClientDungeonReadyCheckEnded(CheckId);
	}
}

bool UAPInstanceSubsystem::StartInstance(FName DungeonId, int32 Difficulty, const TArray<AAPPlayerState*>& Entrants, FString& OutError)
{
	if (!CreateInstance(DungeonId, Difficulty, Entrants, OutError)) return false;
	const FAPDungeonRow* Row = UAPDungeonLibrary::FindDungeonRow(DungeonId);
	const FString DungeonName = Row ? Row->DisplayName.ToString() : DungeonId.ToString();
	for (AAPPlayerState* Player : Entrants)
	{
		Player->ConsumeDungeonEntry(DungeonId);
		const int32 Remaining = Player->GetRemainingEntries(DungeonId);
		UAPMMOLibrary::Notify(Player, Remaining >= 0
			? FString::Printf(TEXT("%s 입장! (오늘 남은 횟수 %d/%d)"), *DungeonName, Remaining, Player->GetDailyLimit(DungeonId))
			: FString::Printf(TEXT("%s 입장!"), *DungeonName));
	}
	return true;
}

bool UAPInstanceSubsystem::CreateInstance(FName DungeonId, int32 Difficulty, const TArray<AAPPlayerState*>& Members, FString& OutError)
{
	UWorld* World = GetWorld();
	const FAPDungeonRow* Row = UAPDungeonLibrary::FindDungeonRow(DungeonId);
	if (!World || !Row || Members.IsEmpty()) return false;

	const UAPMMOSettings* Settings = GetDefault<UAPMMOSettings>();
	int32 Slot = 0;
	while (Instances.ContainsByPredicate([Slot](const FAPInstance& Instance) { return Instance.Slot == Slot; })) ++Slot;
	const int32 Columns = FMath::Max(1, Settings->InstanceGridColumns);

	FAPInstance& Instance = Instances.AddDefaulted_GetRef();
	Instance.Serial = NextSerial++;
	Instance.Slot = Slot;
	Instance.DungeonId = DungeonId;
	Instance.Difficulty = FMath::Clamp(Difficulty, 0, Row->GetDifficultyCount() - 1);
	Instance.Map = Row->Map;
	Instance.Origin = FTransform(Settings->InstanceOrigin + FVector(Settings->InstanceSpacing * (Slot % Columns), Settings->InstanceSpacing * (Slot / Columns), 0.0));
	const FString SourcePackage = Row->Map.ToSoftObjectPath().GetLongPackageName();
	Instance.PackageName = FName(*FString::Printf(TEXT("%s/%s%s%d"), *FPackageName::GetLongPackagePath(SourcePackage),
		*FPackageName::GetShortName(SourcePackage), APInstance::InstanceMarker, Instance.Serial));
	Instance.CreatedTime = World->GetTimeSeconds();
	for (AAPPlayerState* Member : Members) Instance.Members.Add(TWeakObjectPtr<AAPPlayerState>(Member));

	Instance.Streaming = LoadInstanceLevel(World, Row->Map, Instance.PackageName, Instance.Origin);
	if (!Instance.Streaming)
	{
		Instances.RemoveAt(Instances.Num() - 1);
		OutError = TEXT("던전을 불러오지 못했습니다.");
		return false;
	}
	for (AAPPlayerState* Member : Members)
	{
		if (const APawn* Pawn = Member->GetPawn()) Member->SetInstanceReturn(Pawn->GetActorTransform());
		UAPMMOLibrary::Notify(Member, TEXT("던전을 준비하는 중입니다..."));
	}
	return true;
}

// ------------------------------------------------------------------ server tick

void UAPInstanceSubsystem::TickServer()
{
	UWorld* World = GetWorld();
	if (!World) return;
	const double Now = World->GetTimeSeconds();
	const float Timeout = GetDefault<UAPMMOSettings>()->InstanceLoadTimeout;

	// Ready checks that ran out of time.
	for (int32 Index = ReadyChecks.Num() - 1; Index >= 0; --Index)
	{
		if (Now < ReadyChecks[Index].ExpireTime) continue;
		TArray<FString> Waiting;
		for (const TWeakObjectPtr<AAPPlayerState>& Entrant : ReadyChecks[Index].Entrants)
		{
			if (Entrant.IsValid() && !ReadyChecks[Index].Accepted.Contains(Entrant)) Waiting.Add(Entrant->GetCharacterName());
		}
		CancelReadyCheck(ReadyChecks[Index].CheckId, FString::Printf(TEXT("(응답 없음: %s)"), *FString::Join(Waiting, TEXT(", "))));
	}

	for (int32 Index = Instances.Num() - 1; Index >= 0; --Index)
	{
		FAPInstance& Instance = Instances[Index];
		Instance.Members.RemoveAll([](const TWeakObjectPtr<AAPPlayerState>& Member) { return !Member.IsValid(); });
		if (Instance.Members.IsEmpty())
		{
			CloseInstance(Instance.Serial);
			continue;
		}
		if (Instance.bStarted) continue;

		ULevel* Level = Instance.Streaming ? Instance.Streaming->GetLoadedLevel() : nullptr;
		if (!Level || !Instance.Streaming->IsLevelVisible())
		{
			if (Now - Instance.CreatedTime > Timeout * 2.0f)
			{
				for (const TWeakObjectPtr<AAPPlayerState>& Member : Instance.Members)
				{
					UAPMMOLibrary::Notify(Member.Get(), TEXT("던전을 불러오지 못했습니다. (입장 횟수는 돌려드렸습니다)"));
					Member->RefundDungeonEntry(Instance.DungeonId);
				}
				CloseInstance(Instance.Serial);
			}
			continue;
		}

		if (!Instance.Director.IsValid())
		{
			for (AActor* Actor : Level->Actors)
			{
				if (AAPInstanceDirector* Director = Cast<AAPInstanceDirector>(Actor)) { Instance.Director = Director; break; }
			}
			if (!Instance.Director.IsValid())
			{
				for (const TWeakObjectPtr<AAPPlayerState>& Member : Instance.Members)
				{
					UAPMMOLibrary::Notify(Member.Get(), TEXT("던전 맵에 디렉터(AAPDungeonDirector / AAPTrainingDirector)가 없습니다."));
					Member->RefundDungeonEntry(Instance.DungeonId);
				}
				CloseInstance(Instance.Serial);
				continue;
			}
		}

		// The server has the copy: now the members' clients load the same one.
		if (!Instance.bClientsRequested)
		{
			Instance.bClientsRequested = true;
			Instance.CreatedTime = Now; // the client load timeout starts here
			for (const TWeakObjectPtr<AAPPlayerState>& Member : Instance.Members)
			{
				AAPPlayerController* Controller = Cast<AAPPlayerController>(UAPMMOLibrary::GetController(Member.Get()));
				if (!Controller) continue;
				if (Controller->IsLocalController()) Instance.ReadyMembers.AddUnique(Member); // listen host / standalone: already loaded
				else Controller->ClientLoadInstance(Instance.Map, Instance.PackageName, Instance.Origin);
			}
		}

		bool bAllReady = true;
		for (const TWeakObjectPtr<AAPPlayerState>& Member : Instance.Members) bAllReady &= Instance.ReadyMembers.Contains(Member);
		if (bAllReady)
		{
			BeginInstance(Instance);
		}
		else if (Now - Instance.CreatedTime > Timeout)
		{
			TArray<AAPPlayerState*> Late;
			for (const TWeakObjectPtr<AAPPlayerState>& Member : Instance.Members) if (!Instance.ReadyMembers.Contains(Member)) Late.Add(Member.Get());
			for (AAPPlayerState* Player : Late)
			{
				RemoveMember(Instance, Player, false, TEXT("던전 로딩이 너무 오래 걸려 입장하지 못했습니다. (입장 횟수는 돌려드렸습니다)"));
				Player->RefundDungeonEntry(Instance.DungeonId);
			}
			if (!Instance.Members.IsEmpty()) BeginInstance(Instance);
		}
	}
}

void UAPInstanceSubsystem::HandleClientReady(AAPPlayerState* Player, FName PackageName)
{
	FAPInstance* Instance = FindInstanceOf(Player);
	if (Instance && Instance->PackageName == PackageName) Instance->ReadyMembers.AddUnique(TWeakObjectPtr<AAPPlayerState>(Player));
}

void UAPInstanceSubsystem::BeginInstance(FAPInstance& Instance)
{
	AAPInstanceDirector* Director = Instance.Director.Get();
	if (!Director || Instance.bStarted) return;
	Instance.bStarted = true;

	TArray<AAPPlayerState*> Members;
	for (const TWeakObjectPtr<AAPPlayerState>& Member : Instance.Members) if (Member.IsValid()) Members.Add(Member.Get());
	for (int32 Index = 0; Index < Members.Num(); ++Index)
	{
		TeleportPlayer(Members[Index], Director->GetEntryTransform(Index));
		Members[Index]->SetActiveInstance(Instance.DungeonId, Instance.PackageName);
	}
	Director->BeginInstance(Instance.Serial, Instance.DungeonId, Instance.Difficulty, Members);
}

// ------------------------------------------------------------------ leaving

void UAPInstanceSubsystem::TeleportPlayer(AAPPlayerState* Player, const FTransform& Transform)
{
	AAPPlayerController* Controller = Player ? Cast<AAPPlayerController>(UAPMMOLibrary::GetController(Player)) : nullptr;
	if (!Controller) return;
	if (Player->IsDead() || !Controller->GetPawn())
	{
		if (AAPGameMode* GameMode = Controller->GetWorld()->GetAuthGameMode<AAPGameMode>()) GameMode->RespawnPlayerAtTransform(Controller, Transform);
		return;
	}
	Controller->TeleportPawnAuthoritative(Transform.GetLocation(), Transform.Rotator());
}

void UAPInstanceSubsystem::RemoveMember(FAPInstance& Instance, AAPPlayerState* Player, bool bTeleportHome, const FString& Message)
{
	if (!Player) return;
	Instance.Members.Remove(TWeakObjectPtr<AAPPlayerState>(Player));
	Instance.ReadyMembers.Remove(TWeakObjectPtr<AAPPlayerState>(Player));
	if (AAPInstanceDirector* Director = Instance.Director.Get()) Director->RemoveParticipant(Player);

	FTransform ReturnTransform;
	const bool bHasReturn = Player->GetInstanceReturn(ReturnTransform);
	if (bTeleportHome && bHasReturn) TeleportPlayer(Player, ReturnTransform);
	Player->ClearInstance();
	if (AAPPlayerController* Controller = Cast<AAPPlayerController>(UAPMMOLibrary::GetController(Player)); Controller && !Controller->IsLocalController())
	{
		Controller->ClientUnloadInstance(Instance.PackageName);
	}
	if (!Message.IsEmpty()) UAPMMOLibrary::Notify(Player, Message);
}

void UAPInstanceSubsystem::LeaveInstance(AAPPlayerState* Player)
{
	FAPInstance* Instance = FindInstanceOf(Player);
	if (!Instance) return;
	const int32 Serial = Instance->Serial;
	RemoveMember(*Instance, Player, true, TEXT("던전에서 나왔습니다."));
	if (Instance->Members.IsEmpty()) CloseInstance(Serial);
}

void UAPInstanceSubsystem::HandleLogout(AAPPlayerState* Player)
{
	for (int32 Index = ReadyChecks.Num() - 1; Index >= 0; --Index)
	{
		if (ReadyChecks[Index].Entrants.Contains(Player))
		{
			CancelReadyCheck(ReadyChecks[Index].CheckId, FString::Printf(TEXT("%s 님이 접속을 종료했습니다."), *Player->GetCharacterName()));
		}
	}
	FAPInstance* Instance = FindInstanceOf(Player);
	if (!Instance) return;
	Instance->Members.Remove(TWeakObjectPtr<AAPPlayerState>(Player));
	Instance->ReadyMembers.Remove(TWeakObjectPtr<AAPPlayerState>(Player));
	if (AAPInstanceDirector* Director = Instance->Director.Get()) Director->RemoveParticipant(Player);
	// The return transform stays on the PlayerState so the logout save uses it.
	if (Instance->Members.IsEmpty()) CloseInstance(Instance->Serial);
}

bool UAPInstanceSubsystem::GetRespawnTransform(const AAPPlayerState* Player, FTransform& OutTransform) const
{
	const FAPInstance* Instance = FindInstanceOf(Player);
	if (!Instance || !Instance->bStarted || !Instance->Director.IsValid()) return false;
	OutTransform = Instance->Director->GetEntryTransform(FMath::RandRange(0, 7));
	return true;
}

void UAPInstanceSubsystem::CloseInstance(int32 Serial)
{
	const int32 Index = Instances.IndexOfByPredicate([Serial](const FAPInstance& Instance) { return Instance.Serial == Serial; });
	if (Index == INDEX_NONE) return;

	// Move the entry out first: RemoveMember / teleports may call back into this subsystem.
	FAPInstance Instance = MoveTemp(Instances[Index]);
	Instances.RemoveAt(Index);

	const TArray<TWeakObjectPtr<AAPPlayerState>> Members = Instance.Members;
	for (const TWeakObjectPtr<AAPPlayerState>& Member : Members)
	{
		if (Member.IsValid()) RemoveMember(Instance, Member.Get(), true, FString());
	}
	if (AAPInstanceDirector* Director = Instance.Director.Get()) Director->EndInstance();
	UnloadInstanceLevel(Instance.Streaming);
}

// ------------------------------------------------------------------ statistics

void UAPInstanceSubsystem::NotifyEnemyDefeated(AEnemyBase* Enemy, AController* Killer)
{
	const UAPInstanceSubsystem* Subsystem = Enemy && Enemy->HasAuthority() ? Get(Enemy) : nullptr;
	if (AAPInstanceDirector* Director = Subsystem ? Subsystem->FindDirectorForLevel(Enemy->GetLevel()) : nullptr) Director->RegisterEnemyDefeated(Enemy, Killer);
}

void UAPInstanceSubsystem::NotifyPlayerHit(AAPPlayerState* Player, bool bIncapacitated)
{
	const UAPInstanceSubsystem* Subsystem = Player && Player->HasAuthority() ? Get(Player) : nullptr;
	if (AAPInstanceDirector* Director = Subsystem ? Subsystem->FindDirectorForPlayer(Player) : nullptr) Director->RegisterPlayerHit(Player, bIncapacitated);
}

void UAPInstanceSubsystem::NotifyEarned(AAPPlayerState* Player, int32 Gold, int32 Experience)
{
	const UAPInstanceSubsystem* Subsystem = Player && Player->HasAuthority() ? Get(Player) : nullptr;
	if (AAPInstanceDirector* Director = Subsystem ? Subsystem->FindDirectorForPlayer(Player) : nullptr) Director->RegisterEarned(Player, Gold, Experience);
}

void UAPInstanceSubsystem::NotifyDestructibleDestroyed(AActor* Object)
{
	const UAPInstanceSubsystem* Subsystem = Object && Object->HasAuthority() ? Get(Object) : nullptr;
	if (AAPInstanceDirector* Director = Subsystem ? Subsystem->FindDirectorForLevel(Object->GetLevel()) : nullptr) Director->RegisterDestructibleDestroyed();
}

// ------------------------------------------------------------------ local screen isolation

void UAPInstanceSubsystem::HandleLevelAddedOrRemoved(ULevel* Level, UWorld* World)
{
	if (World == GetWorld() && World && World->GetNetMode() != NM_DedicatedServer) RefreshLocalIsolation();
}

void UAPInstanceSubsystem::RestoreLocalIsolation()
{
	for (const TWeakObjectPtr<AActor>& Actor : IsolatedActors) if (Actor.IsValid()) Actor->SetActorHiddenInGame(false);
	for (const TWeakObjectPtr<APostProcessVolume>& Volume : IsolatedVolumes) if (Volume.IsValid()) Volume->bEnabled = true;
	for (const TWeakObjectPtr<UAudioComponent>& Sound : IsolatedSounds) if (Sound.IsValid()) Sound->Play();
	IsolatedActors.Reset();
	IsolatedVolumes.Reset();
	IsolatedSounds.Reset();
}

void UAPInstanceSubsystem::RefreshLocalIsolation()
{
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer || bRefreshingIsolation) return;
	TGuardValue<bool> Guard(bRefreshingIsolation, true);
	RestoreLocalIsolation();

	// Which level is the local player in? Their dungeon copy, or the town (= every non-instance level).
	const APlayerController* LocalController = World->GetFirstPlayerController();
	const AAPPlayerState* LocalPlayer = LocalController ? LocalController->GetPlayerState<AAPPlayerState>() : nullptr;
	const FName ActivePackage = LocalPlayer ? LocalPlayer->GetActiveInstancePackage() : NAME_None;
	const ULevel* ActiveInstanceLevel = nullptr;
	if (!ActivePackage.IsNone())
	{
		for (ULevel* Level : World->GetLevels())
		{
			if (Level && IsInstanceLevel(Level) && UWorld::RemovePIEPrefix(Level->GetOutermost()->GetName()) == ActivePackage.ToString())
			{
				ActiveInstanceLevel = Level;
				break;
			}
		}
	}

	auto CanIsolate = [](const AActor* Actor)
	{
		if (!IsValid(Actor) || Actor->GetIsReplicated() || Actor->GetOwner()) return false;
		if (Actor->IsA<APawn>() || Actor->IsA<AController>() || Actor->IsA<APlayerCameraManager>() || Actor->IsA<AHUD>()
			|| Actor->IsA<AWorldSettings>() || Actor->IsA<AGameStateBase>() || Actor->IsA<AGameModeBase>() || Actor->IsA<APlayerState>()) return false;
		for (const AActor* Parent = Actor->GetAttachParentActor(); Parent; Parent = Parent->GetAttachParentActor())
		{
			if (Parent->IsA<APawn>() || Parent->GetIsReplicated()) return false; // e.g. locally spawned weapons
		}
		return true;
	};

	for (ULevel* Level : World->GetLevels())
	{
		if (!Level) continue;
		const bool bHide = ActiveInstanceLevel ? Level != ActiveInstanceLevel : IsInstanceLevel(Level);
		if (!bHide) continue;
		for (AActor* Actor : Level->Actors)
		{
			if (!CanIsolate(Actor)) continue;
			if (APostProcessVolume* Volume = Cast<APostProcessVolume>(Actor); Volume && Volume->bEnabled)
			{
				Volume->bEnabled = false;
				IsolatedVolumes.Add(Volume);
			}
			TArray<UAudioComponent*> Sounds;
			Actor->GetComponents(Sounds);
			for (UAudioComponent* Sound : Sounds)
			{
				if (Sound && Sound->IsPlaying()) { Sound->Stop(); IsolatedSounds.Add(Sound); }
			}
			if (!Actor->IsHidden())
			{
				Actor->SetActorHiddenInGame(true);
				IsolatedActors.Add(Actor);
			}
		}
	}
}
