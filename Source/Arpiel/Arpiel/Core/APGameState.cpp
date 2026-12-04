#include "Arpiel/Core/APGameState.h"

#include "Arpiel/Character/Enemy/EnemyBase.h"
#include "Arpiel/Object/APDestructibleObject.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

void AAPGameState::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority()) StageStartTime = GetWorld()->GetTimeSeconds();
}

void AAPGameState::SetInDungeon(bool bNewInDungeon)
{
	if (bIsInDungeon == bNewInDungeon)
	{
		return;
	}

	bIsInDungeon = bNewInDungeon;
	OnDungeonStateChanged(bIsInDungeon);
}

void AAPGameState::RegisterEnemyDefeat(AEnemyBase* Enemy, AController* Killer)
{
	if (!HasAuthority() || !bIsInDungeon || !IsValid(Enemy))
	{
		return;
	}

	++DefeatedEnemyCount;
	if (!DungeonResult.bFinished && Enemy->WasDamagedByPlayer()) ++DungeonResult.DefeatedMonsterCount;
	OnEnemyDefeated.Broadcast(Enemy, Killer);
	OnDefeatedEnemyCountChanged.Broadcast(DefeatedEnemyCount);
	ForceNetUpdate();
}

void AAPGameState::RegisterDestructibleDestroyed(AAPDestructibleObject* Object)
{
	if (HasAuthority() && bIsInDungeon && !DungeonResult.bFinished && IsValid(Object)) ++DungeonResult.DestroyedObjectCount;
}

void AAPGameState::RegisterPlayerHit()
{
	if (HasAuthority() && bIsInDungeon && !DungeonResult.bFinished) ++DungeonResult.HitCount;
}

void AAPGameState::RegisterPlayerIncapacitation()
{
	if (HasAuthority() && bIsInDungeon && !DungeonResult.bFinished) ++DungeonResult.IncapacitationCount;
}

void AAPGameState::RegisterGoldEarned(int32 Amount)
{
	if (HasAuthority() && bIsInDungeon && !DungeonResult.bFinished && Amount > 0) DungeonResult.GoldEarned += Amount;
}

void AAPGameState::RegisterExperienceEarned(int32 Amount)
{
	if (HasAuthority() && bIsInDungeon && !DungeonResult.bFinished && Amount > 0) DungeonResult.ExperienceEarned += Amount;
}

void AAPGameState::FinishDungeon(bool bAbandoned)
{
	if (!HasAuthority() || !bIsInDungeon || DungeonResult.bFinished) return;
	DungeonResult.ClearTimeSeconds = FMath::Max(0, FMath::FloorToInt(GetWorld()->GetTimeSeconds() - StageStartTime));
	DungeonResult.bAbandoned = bAbandoned;
	DungeonResult.bCleared = !bAbandoned;
	DungeonResult.bFinished = true;

	DungeonResult.Grade = CalculateGrade(DungeonResult);
	OnDungeonResultReady.Broadcast(DungeonResult);
	ForceNetUpdate();
}

void AAPGameState::OnRep_DungeonResult()
{
	if (DungeonResult.bFinished) OnDungeonResultReady.Broadcast(DungeonResult);
}

void AAPGameState::OnRep_DefeatedEnemyCount()
{
	OnDefeatedEnemyCountChanged.Broadcast(DefeatedEnemyCount);
}

void AAPGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AAPGameState, DefeatedEnemyCount);
	DOREPLIFETIME(AAPGameState, DungeonResult);
	// Only the server has the GameMode; clients need this flag too (HUD, weapon, regen checks).
	DOREPLIFETIME(AAPGameState, bIsInDungeon);
}

EAPDungeonGrade AAPGameState::CalculateGrade(const FAPDungeonResult& Result)
{
	if (Result.bAbandoned) return EAPDungeonGrade::F;
	// Inclusive minute boundaries: 12:00 is S, 20:00 is A, 30:00 is B.
	const EAPDungeonGrade TimeGrade = Result.ClearTimeSeconds <= 720 ? EAPDungeonGrade::S
		: Result.ClearTimeSeconds <= 1200 ? EAPDungeonGrade::A
		: Result.ClearTimeSeconds <= 1800 ? EAPDungeonGrade::B : EAPDungeonGrade::C;
	const EAPDungeonGrade IncapacitationGrade = Result.IncapacitationCount <= 1 ? EAPDungeonGrade::S
		: Result.IncapacitationCount == 2 ? EAPDungeonGrade::A
		: Result.IncapacitationCount == 3 ? EAPDungeonGrade::B : EAPDungeonGrade::C;
	const uint8 MonsterGrade = static_cast<uint8>(Result.DefeatedMonsterCount == 0 ? EAPDungeonGrade::B : EAPDungeonGrade::S);
	return static_cast<EAPDungeonGrade>(FMath::Max(FMath::Max(static_cast<uint8>(TimeGrade), MonsterGrade), static_cast<uint8>(IncapacitationGrade)));
}
