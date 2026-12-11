#include "Arpiel/MMO/Dungeon/APInstanceDirector.h"

#include "Arpiel/Character/Enemy/EnemyBase.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Controller/APPlayerController.h"
#include "Arpiel/Item/APInventoryComponent.h"
#include "Arpiel/Item/APItemDataAsset.h"
#include "Arpiel/MMO/Dungeon/APInstanceSubsystem.h"
#include "Arpiel/MMO/Economy/APLootDrop.h"
#include "Arpiel/MMO/Progression/APQuestComponent.h"
#include "Arpiel/MMO/Core/APMMOLibrary.h"
#include "Arpiel/MMO/UI/Dungeon/APDungeonWidgets.h"
#include "Engine/Engine.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"

AAPInstanceDirector::AAPInstanceDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1f;
	bReplicates = true;
	// Still only sent to clients that loaded this copy (level visibility) = the participants.
	bAlwaysRelevant = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void AAPInstanceDirector::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AAPInstanceDirector, State);
	DOREPLIFETIME(AAPInstanceDirector, StateEndServerTime);
	DOREPLIFETIME(AAPInstanceDirector, RunStartServerTime);
	DOREPLIFETIME(AAPInstanceDirector, DungeonId);
	DOREPLIFETIME(AAPInstanceDirector, DifficultyIndex);
	DOREPLIFETIME(AAPInstanceDirector, Participants);
}

AAPInstanceDirector* AAPInstanceDirector::GetInstanceDirector(const UObject* WorldContextObject)
{
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const APlayerController* LocalController = World ? World->GetFirstPlayerController() : nullptr;
	const AAPPlayerState* LocalPlayer = LocalController ? LocalController->GetPlayerState<AAPPlayerState>() : nullptr;
	if (!LocalPlayer) return nullptr;
	// A listen server holds every party's copy, so pick the one the local player is in.
	for (TActorIterator<AAPInstanceDirector> It(World); It; ++It)
	{
		if (It->IsParticipant(LocalPlayer)) return *It;
	}
	return nullptr;
}

void AAPInstanceDirector::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority()) SetState(EAPInstanceState::Waiting, -1.0f);
}

void AAPInstanceDirector::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsValid(LocalHUD)) LocalHUD->CloseWindow();
	LocalHUD = nullptr;
	Super::EndPlay(EndPlayReason);
}

// ------------------------------------------------------------------ queries

FText AAPInstanceDirector::GetDungeonName() const
{
	const FAPDungeonRow* Row = UAPDungeonLibrary::FindDungeonRow(DungeonId);
	return Row ? Row->DisplayName : FText::FromName(DungeonId);
}

FText AAPInstanceDirector::GetDifficultyName() const
{
	return UAPDungeonLibrary::GetDungeonDifficulty(DungeonId, DifficultyIndex).Name;
}

float AAPInstanceDirector::GetTimeRemaining() const
{
	if (StateEndServerTime < 0.0f || !GetWorld()) return -1.0f;
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	const double Now = GameState ? GameState->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
	return FMath::Max(0.0f, StateEndServerTime - static_cast<float>(Now));
}

float AAPInstanceDirector::GetElapsedTime() const
{
	if (RunStartServerTime < 0.0f || !GetWorld()) return 0.0f;
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	const double Now = GameState ? GameState->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
	return FMath::Max(0.0f, static_cast<float>(Now) - RunStartServerTime);
}

TArray<AAPPlayerState*> AAPInstanceDirector::GetParticipants() const
{
	TArray<AAPPlayerState*> Result;
	for (AAPPlayerState* Player : Participants) if (IsValid(Player)) Result.Add(Player);
	return Result;
}

bool AAPInstanceDirector::IsParticipant(const AAPPlayerState* Player) const
{
	if (!Player) return false;
	for (const TObjectPtr<AAPPlayerState>& Participant : Participants) if (Participant.Get() == Player) return true;
	return false;
}

FText AAPInstanceDirector::GetObjectiveText() const
{
	return FText::GetEmpty();
}

// ------------------------------------------------------------------ server control

void AAPInstanceDirector::BeginInstance(int32 InInstanceSerial, FName InDungeonId, int32 InDifficultyIndex, const TArray<AAPPlayerState*>& InParticipants)
{
	if (!HasAuthority()) return;
	InstanceSerial = InInstanceSerial;
	DungeonId = InDungeonId;
	DifficultyIndex = InDifficultyIndex;
	Difficulty = UAPDungeonLibrary::GetDungeonDifficulty(DungeonId, DifficultyIndex);
	Participants.Reset();
	Results.Reset();
	for (AAPPlayerState* Player : InParticipants)
	{
		if (!Player) continue;
		Participants.Add(Player);
		Results.Add(TWeakObjectPtr<AAPPlayerState>(Player));
	}
	DefeatedMonsterCount = 0;
	DestroyedObjectCount = 0;
	bResultsLocked = false;
	RunStartServerTime = -1.0f;
	ApplyDifficultyToLevelEnemies();
	OnRep_Participants();
	OnPartyArrived();
	if (StartDelay > 0.0f) NotifyParticipants(FString::Printf(TEXT("%s [%s] - %d초 후 시작합니다."), *GetDungeonName().ToString(), *GetDifficultyName().ToString(), FMath::RoundToInt(StartDelay)));
	SetState(EAPInstanceState::Waiting, FMath::Max(0.1f, StartDelay));
}

void AAPInstanceDirector::RemoveParticipant(AAPPlayerState* Player)
{
	if (!HasAuthority() || !Player) return;
	const int32 Removed = Participants.RemoveAll([Player](const TObjectPtr<AAPPlayerState>& Participant) { return Participant.Get() == Player; });
	if (Removed == 0) return;
	ForceNetUpdate();
	OnRep_Participants();
}

void AAPInstanceDirector::EndInstance()
{
	if (!HasAuthority()) return;
	Participants.Reset();
	Results.Reset();
	InstanceSerial = 0;
	OnRep_Participants();
	SetState(EAPInstanceState::Waiting, -1.0f);
}

FTransform AAPInstanceDirector::GetEntryTransform(int32 Index) const
{
	TArray<const AActor*> Points;
	for (const AActor* Point : EntryPoints) if (IsValid(Point)) Points.Add(Point);
	if (Points.Num() > 0)
	{
		const AActor* Point = Points[FMath::Abs(Index) % Points.Num()];
		FVector Location = Point->GetActorLocation();
		Location.Z += 100.0f; // stand above the marker, the capsule settles on the floor
		return FTransform(Point->GetActorRotation(), Location);
	}
	const float Angle = FMath::DegreesToRadians(45.0f * Index);
	const FVector Location = GetActorLocation() + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f) * 250.0f + FVector(0.0f, 0.0f, 100.0f);
	return FTransform((GetActorLocation() - Location).GetSafeNormal2D().Rotation(), Location);
}

void AAPInstanceDirector::ApplyDifficultyTo(AEnemyBase* Enemy) const
{
	if (Enemy && !Enemy->HasDifficultyApplied())
	{
		Enemy->ApplyDifficulty(Difficulty.EnemyLevelBonus, Difficulty.EnemyHealthMultiplier, Difficulty.EnemyDamageMultiplier, Difficulty.RewardMultiplier);
	}
}

void AAPInstanceDirector::ApplyDifficultyToLevelEnemies()
{
	if (ULevel* Level = GetLevel())
	{
		for (AActor* Actor : Level->Actors) if (AEnemyBase* Enemy = Cast<AEnemyBase>(Actor)) ApplyDifficultyTo(Enemy);
	}
}

void AAPInstanceDirector::CompleteDungeon()
{
	if (HasAuthority() && IsRunning()) FinishInstance(true, TEXT("던전 클리어!"));
}

void AAPInstanceDirector::FailDungeon()
{
	if (HasAuthority() && IsRunning()) FinishInstance(false, TEXT("던전 실패"));
}

// ------------------------------------------------------------------ statistics

void AAPInstanceDirector::RegisterEnemyDefeated(AEnemyBase* Enemy, AController* Killer)
{
	if (!IsRunning() || bResultsLocked) return;
	if (Enemy && Enemy->WasDamagedByPlayer()) ++DefeatedMonsterCount;
	OnEnemyDefeatedInInstance(Enemy);
}

void AAPInstanceDirector::RegisterPlayerHit(AAPPlayerState* Player, bool bIncapacitated)
{
	if (!IsRunning() || bResultsLocked) return;
	if (FAPDungeonResult* Result = Results.Find(TWeakObjectPtr<AAPPlayerState>(Player)))
	{
		++Result->HitCount;
		if (bIncapacitated) ++Result->IncapacitationCount;
	}
}

void AAPInstanceDirector::RegisterEarned(AAPPlayerState* Player, int32 Gold, int32 Experience)
{
	if (!IsRunning() || bResultsLocked) return;
	if (FAPDungeonResult* Result = Results.Find(TWeakObjectPtr<AAPPlayerState>(Player)))
	{
		Result->GoldEarned += FMath::Max(0, Gold);
		Result->ExperienceEarned += FMath::Max(0, Experience);
	}
}

void AAPInstanceDirector::RegisterDestructibleDestroyed()
{
	if (IsRunning() && !bResultsLocked) ++DestroyedObjectCount;
}

// ------------------------------------------------------------------ state machine

void AAPInstanceDirector::SetState(EAPInstanceState NewState, float Duration)
{
	if (!HasAuthority()) return;
	State = NewState;
	StateEndServerTime = Duration > 0.0f ? static_cast<float>(GetWorld()->GetTimeSeconds()) + Duration : -1.0f;
	ForceNetUpdate();
	OnRep_State(); // server / listen host also fires the BP event
}

void AAPInstanceDirector::OnRep_State()
{
	UpdateLocalHUD();
	OnInstanceStateChanged(State);
}

void AAPInstanceDirector::OnRep_Participants()
{
	UpdateLocalHUD();
}

void AAPInstanceDirector::UpdateLocalHUD()
{
	if (GetNetMode() == NM_DedicatedServer || !GetWorld()) return;
	APlayerController* LocalController = GetWorld()->GetFirstPlayerController();
	const bool bLocalInside = LocalController && LocalController->IsLocalController() && IsParticipant(LocalController->GetPlayerState<AAPPlayerState>());
	if (bLocalInside && !IsValid(LocalHUD) && HUDWidgetClass)
	{
		LocalHUD = CreateWidget<UAPInstanceHUDWidget>(LocalController, HUDWidgetClass);
		if (LocalHUD) LocalHUD->AddToViewport(HUDZOrder);
	}
	else if (!bLocalInside && IsValid(LocalHUD))
	{
		LocalHUD->CloseWindow();
		LocalHUD = nullptr;
	}
}

void AAPInstanceDirector::NotifyParticipants(const FString& Text) const
{
	for (const AAPPlayerState* Player : Participants) if (IsValid(Player)) UAPMMOLibrary::Notify(Player, Text);
}

bool AAPInstanceDirector::AreAllParticipantsDown() const
{
	const TArray<AAPPlayerState*> Players = GetParticipants();
	if (Players.IsEmpty()) return false;
	for (const AAPPlayerState* Player : Players) if (!Player->IsDead()) return false;
	return true;
}

void AAPInstanceDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority() || InstanceSerial == 0) return;

	const float Now = static_cast<float>(GetWorld()->GetTimeSeconds());
	const bool bTimerDone = StateEndServerTime >= 0.0f && Now >= StateEndServerTime;
	switch (State)
	{
	case EAPInstanceState::Waiting:
		if (bTimerDone)
		{
			RunStartServerTime = Now;
			const float Limit = Difficulty.TimeLimit > 0.0f ? Difficulty.TimeLimit : TimeLimit;
			SetState(EAPInstanceState::InProgress, Limit);
			OnRunStarted();
		}
		break;

	case EAPInstanceState::InProgress:
		if (bTimerDone) { FinishInstance(false, TEXT("시간 초과! 던전 실패")); break; }
		if (bFailWhenAllPlayersDown && AreAllParticipantsDown()) { FinishInstance(false, TEXT("전원 쓰러졌습니다. 던전 실패")); break; }
		TickInProgress(DeltaSeconds);
		break;

	case EAPInstanceState::Intermission:
		if (bTimerDone) OnIntermissionFinished();
		break;

	case EAPInstanceState::Cleared:
	case EAPInstanceState::Failed:
		// Result shown for ReturnDelay seconds, then everyone goes home and the copy is unloaded.
		if (bTimerDone)
		{
			const int32 Serial = InstanceSerial;
			InstanceSerial = 0;
			if (UAPInstanceSubsystem* Subsystem = UAPInstanceSubsystem::Get(this)) Subsystem->CloseInstance(Serial);
		}
		break;
	}
}

// ------------------------------------------------------------------ result

void AAPInstanceDirector::GrantClearRewards(AAPPlayerState* Player, FAPDungeonResult& Result) const
{
	Result.ClearExperience = Difficulty.ClearExperience;
	Result.ClearGold = Difficulty.ClearGold;
	if (Difficulty.ClearExperience > 0) Player->GainExperience(Difficulty.ClearExperience);
	if (Difficulty.ClearGold > 0) Player->AddGold(Difficulty.ClearGold);

	// Personal item rolls.
	UAPInventoryComponent* Inventory = Player->GetInventory();
	bool bDroppedAny = false;
	for (const FAPLootEntry& Entry : Difficulty.ClearRewards)
	{
		if (FMath::FRand() >= Entry.DropChance) continue;
		UAPItemDataAsset* Item = Player->ResolveItemDataTableRow(Entry.ItemRow);
		if (!Item) continue;
		const int32 Count = FMath::RandRange(FMath::Max(1, Entry.MinCount), FMath::Max(Entry.MinCount, Entry.MaxCount));
		const int32 Stacks = Item->IsEquipment() ? Count : 1;
		for (int32 Index = 0; Index < Stacks; ++Index)
		{
			FAPItemSlot Slot;
			Slot.Item = Item;
			Slot.Quantity = Item->IsEquipment() ? 1 : Count;
			Result.RewardItems.Add(Slot);
			bool bStored = false;
			if (Inventory)
			{
				if (Item->IsEquipment()) bStored = Inventory->AddEquipmentItem(Slot);
				else
				{
					int32 Added = 0;
					Inventory->AddItem(Item, Slot.Quantity, Added);
					Slot.Quantity -= Added;
					bStored = Slot.Quantity <= 0;
				}
			}
			if (!bStored)
			{
				// Bag full: it drops at the player's feet (personal, pick it up before leaving).
				const APawn* Pawn = Player->GetPawn();
				AAPLootDrop::SpawnPersonalDrop(GetWorld(), TSubclassOf<AAPLootDrop>(), Player, Slot, 0, Pawn ? Pawn->GetActorLocation() : GetActorLocation(), GetLevel(), Pawn);
				bDroppedAny = true;
			}
		}
	}
	APItemSlots::SyncRefs(Result.RewardItems);
	if (bDroppedAny) UAPMMOLibrary::Notify(Player, TEXT("가방이 가득 차서 일부 보상이 발밑에 떨어졌습니다."));
}

void AAPInstanceDirector::FinishInstance(bool bCleared, const FString& Message)
{
	if (!HasAuthority() || bResultsLocked) return;
	bResultsLocked = true;

	const int32 ClearTime = RunStartServerTime >= 0.0f ? FMath::FloorToInt(static_cast<float>(GetWorld()->GetTimeSeconds()) - RunStartServerTime) : 0;
	for (AAPPlayerState* Player : GetParticipants())
	{
		FAPDungeonResult Result = Results.FindRef(TWeakObjectPtr<AAPPlayerState>(Player));
		Result.bFinished = true;
		Result.bCleared = bCleared;
		Result.bAbandoned = !bCleared;
		Result.ClearTimeSeconds = FMath::Max(0, ClearTime);
		Result.DefeatedMonsterCount = DefeatedMonsterCount;
		Result.DestroyedObjectCount = DestroyedObjectCount;
		Result.DungeonId = DungeonId;
		Result.DungeonName = GetDungeonName();
		Result.DifficultyName = GetDifficultyName();
		Result.Grade = AAPGameState::CalculateGrade(Result);
		if (bCleared)
		{
			GrantClearRewards(Player, Result);
			if (UAPQuestComponent* Quests = Player->GetQuests()) Quests->NotifyDungeonCleared(DungeonId, DifficultyIndex);
		}
		if (AAPPlayerController* Controller = Cast<AAPPlayerController>(UAPMMOLibrary::GetController(Player))) Controller->ClientShowInstanceResult(Result);
	}
	OnInstanceFinished(bCleared);
	NotifyParticipants(FString::Printf(TEXT("%s %d초 후 원래 위치로 돌아갑니다."), *Message, FMath::RoundToInt(ReturnDelay)));
	SetState(bCleared ? EAPInstanceState::Cleared : EAPInstanceState::Failed, ReturnDelay);
}
