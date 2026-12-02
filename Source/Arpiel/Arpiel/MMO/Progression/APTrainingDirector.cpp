#include "Arpiel/MMO/Progression/APTrainingDirector.h"

#include "Arpiel/Character/Enemy/EnemyBase.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "NavigationSystem.h"
#include "Net/UnrealNetwork.h"

AAPTrainingDirector::AAPTrainingDirector()
{
	ReturnDelay = 10.0f;
	StartDelay = 5.0f;
	Rounds.SetNum(3);
	for (int32 Index = 0; Index < Rounds.Num(); ++Index)
	{
		Rounds[Index].SpawnInterval = FMath::Max(0.15f, 0.5f - 0.1f * Index);
		Rounds[Index].RewardExperience = 100 * (Index + 1);
		Rounds[Index].RewardGold = 50 * (Index + 1);
	}
}

void AAPTrainingDirector::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AAPTrainingDirector, CurrentRound);
	DOREPLIFETIME(AAPTrainingDirector, RemainingEnemies);
}

FText AAPTrainingDirector::GetObjectiveText() const
{
	if (CurrentRound <= 0) return FText::FromString(FString::Printf(TEXT("ROUND 1 / %d 준비"), Rounds.Num()));
	return FText::FromString(FString::Printf(TEXT("ROUND %d / %d · 남은 적 %d"), CurrentRound, Rounds.Num(), RemainingEnemies));
}

void AAPTrainingDirector::OnRunStarted()
{
	StartRound(0);
}

void AAPTrainingDirector::OnIntermissionFinished()
{
	StartRound(CurrentRound); // CurrentRound is 1-based => index of the next round
}

void AAPTrainingDirector::StartRound(int32 RoundIndex)
{
	if (!Rounds.IsValidIndex(RoundIndex))
	{
		FinishInstance(true, TEXT("훈련 완료!"));
		return;
	}
	CurrentRound = RoundIndex + 1;
	SpawnQueue.Reset();
	AliveEnemies.Reset();
	SpawnElapsed = 0.0f;

	const int32 PlayerCount = FMath::Max(1, GetParticipants().Num());
	const float Scale = 1.0f + ExtraEnemiesPerPlayer * (PlayerCount - 1);
	for (const FAPTrainingSpawnEntry& Entry : Rounds[RoundIndex].Spawns)
	{
		if (!Entry.EnemyClass) continue;
		const int32 Count = FMath::Max(1, FMath::RoundToInt(Entry.Count * Scale));
		for (int32 Index = 0; Index < Count; ++Index) SpawnQueue.Add(Entry);
	}
	if (SpawnQueue.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("[Training] Round %d has no Spawns / EnemyClass. Fill Rounds in %s."), CurrentRound, *GetName());
	}
	// Mixed order so different enemy types pour out together.
	for (int32 Index = SpawnQueue.Num() - 1; Index > 0; --Index) SpawnQueue.Swap(Index, FMath::RandRange(0, Index));
	RemainingEnemies = SpawnQueue.Num();

	NotifyParticipants(FString::Printf(TEXT("ROUND %d / %d 시작!"), CurrentRound, Rounds.Num()));
	SetState(EAPInstanceState::InProgress, Rounds[RoundIndex].TimeLimit);
}

void AAPTrainingDirector::TickInProgress(float DeltaSeconds)
{
	if (!Rounds.IsValidIndex(CurrentRound - 1)) return;
	SpawnElapsed += DeltaSeconds;
	const FAPTrainingRound& Round = Rounds[CurrentRound - 1];
	if (SpawnQueue.Num() > 0 && CountAlive() < Round.MaxAlive && SpawnElapsed >= Round.SpawnInterval)
	{
		SpawnElapsed = 0.0f;
		SpawnOne();
	}
	RemainingEnemies = SpawnQueue.Num() + CountAlive();
	if (RemainingEnemies <= 0) FinishRound();
}

void AAPTrainingDirector::FinishRound()
{
	const FAPTrainingRound& Round = Rounds[CurrentRound - 1];
	for (AAPPlayerState* Player : GetParticipants())
	{
		if (Round.RewardExperience > 0) Player->GainExperience(Round.RewardExperience);
		if (Round.RewardGold > 0) Player->AddGold(Round.RewardGold);
	}
	if (CurrentRound >= Rounds.Num())
	{
		FinishInstance(true, TEXT("훈련 완료!"));
		return;
	}
	NotifyParticipants(FString::Printf(TEXT("ROUND %d 클리어! 잠시 후 다음 라운드가 시작됩니다."), CurrentRound));
	SetState(EAPInstanceState::Intermission, FMath::Max(0.1f, IntermissionTime));
}

void AAPTrainingDirector::ClearEnemies()
{
	for (const TWeakObjectPtr<AEnemyBase>& Enemy : AliveEnemies) if (Enemy.IsValid()) Enemy->Destroy();
	AliveEnemies.Reset();
	SpawnQueue.Reset();
	RemainingEnemies = 0;
}

void AAPTrainingDirector::SpawnOne()
{
	if (SpawnQueue.IsEmpty()) return;
	const FAPTrainingSpawnEntry Entry = SpawnQueue.Pop(EAllowShrinking::No);
	UWorld* World = GetWorld();

	FVector Center = GetActorLocation();
	TArray<AActor*> ValidPoints;
	for (AActor* Point : SpawnPoints) if (IsValid(Point)) ValidPoints.Add(Point);
	if (ValidPoints.Num() > 0) Center = ValidPoints[FMath::RandRange(0, ValidPoints.Num() - 1)]->GetActorLocation();

	FVector Location = Center;
	const float Radius = ValidPoints.Num() > 0 ? 150.0f : SpawnRadius;
	if (UNavigationSystemV1* NavSystem = UNavigationSystemV1::GetCurrent(World))
	{
		FNavLocation NavLocation;
		if (Radius > 0.0f && NavSystem->GetRandomReachablePointInRadius(Center, Radius, NavLocation)) Location = NavLocation.Location;
	}
	Location.Z += 100.0f;

	// Spawned into this copy's level: only its participants receive the enemies, and they go away with it.
	const FTransform Transform(FRotator(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f), Location);
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.OverrideLevel = GetLevel();
	Params.bDeferConstruction = true;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	AEnemyBase* Enemy = World->SpawnActor<AEnemyBase>(Entry.EnemyClass, Transform, Params);
	if (!Enemy) return;
	if (Entry.Level > 0) Enemy->SetInitialLevel(Entry.Level);
	Enemy->FinishSpawning(Transform);
	ApplyDifficultyTo(Enemy);
	AliveEnemies.Add(Enemy);

	// Training enemies charge the nearest participant right away instead of waiting for sight range.
	APawn* Nearest = nullptr;
	double NearestDistance = TNumericLimits<double>::Max();
	for (const AAPPlayerState* Player : GetParticipants())
	{
		APawn* Pawn = Player->GetPawn();
		if (!Pawn || Player->IsDead()) continue;
		const double Distance = FVector::DistSquared(Pawn->GetActorLocation(), Location);
		if (Distance < NearestDistance) { Nearest = Pawn; NearestDistance = Distance; }
	}
	if (Nearest) Enemy->EngageTarget(Nearest);
}

int32 AAPTrainingDirector::CountAlive()
{
	AliveEnemies.RemoveAll([](const TWeakObjectPtr<AEnemyBase>& Enemy) { return !Enemy.IsValid() || Enemy->IsDead(); });
	return AliveEnemies.Num();
}
