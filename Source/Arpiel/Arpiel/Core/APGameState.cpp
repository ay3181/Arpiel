#include "Arpiel/Core/APGameState.h"

#include "Arpiel/Character/Enemy/EnemyBase.h"
#include "Net/UnrealNetwork.h"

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
	OnEnemyDefeated.Broadcast(Enemy, Killer);
	OnDefeatedEnemyCountChanged.Broadcast(DefeatedEnemyCount);
	ForceNetUpdate();
}

void AAPGameState::OnRep_DefeatedEnemyCount()
{
	OnDefeatedEnemyCountChanged.Broadcast(DefeatedEnemyCount);
}

void AAPGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AAPGameState, DefeatedEnemyCount);
}
