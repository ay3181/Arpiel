#include "Arpiel/MMO/Dungeon/APDungeonDirector.h"

#include "Arpiel/Character/Enemy/EnemyBase.h"
#include "Engine/Level.h"
#include "Net/UnrealNetwork.h"

void AAPDungeonDirector::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AAPDungeonDirector, RemainingEnemies);
	DOREPLIFETIME(AAPDungeonDirector, RemainingBosses);
}

FText AAPDungeonDirector::GetObjectiveText() const
{
	switch (ClearRule)
	{
	case EAPDungeonClearRule::AllEnemies:  return FText::FromString(FString::Printf(TEXT("모든 적 처치 · 남은 적 %d"), RemainingEnemies));
	case EAPDungeonClearRule::BossEnemies: return FText::FromString(FString::Printf(TEXT("보스 처치 · 남은 보스 %d"), RemainingBosses));
	default:                               return FText::GetEmpty();
	}
}

void AAPDungeonDirector::RefreshCounts()
{
	int32 Enemies = 0;
	if (ULevel* Level = GetLevel())
	{
		for (AActor* Actor : Level->Actors)
		{
			AEnemyBase* Enemy = Cast<AEnemyBase>(Actor);
			if (!Enemy) continue;
			ApplyDifficultyTo(Enemy); // also catches enemies spawned later by spawners in this level
			if (!Enemy->IsDead()) ++Enemies;
		}
	}
	int32 Bosses = 0;
	for (const AEnemyBase* Boss : BossEnemies) if (IsValid(Boss) && !Boss->IsDead()) ++Bosses;
	RemainingEnemies = Enemies;
	RemainingBosses = Bosses;
}

void AAPDungeonDirector::TickInProgress(float DeltaSeconds)
{
	ScanElapsed += DeltaSeconds;
	if (ScanElapsed < 0.5f) return;
	ScanElapsed = 0.0f;
	RefreshCounts();
	if (ClearRule == EAPDungeonClearRule::AllEnemies && RemainingEnemies == 0) FinishInstance(true, TEXT("던전 클리어!"));
	else if (ClearRule == EAPDungeonClearRule::BossEnemies && !BossEnemies.IsEmpty() && RemainingBosses == 0) FinishInstance(true, TEXT("보스 처치! 던전 클리어!"));
}

void AAPDungeonDirector::OnEnemyDefeatedInInstance(AEnemyBase* Enemy)
{
	ScanElapsed = 1.0f; // re-check on the next tick
}
