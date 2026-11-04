#include "Arpiel/Core/APGameState.h"

void AAPGameState::SetInDungeon(bool bNewInDungeon)
{
	if (bIsInDungeon == bNewInDungeon)
	{
		return;
	}

	bIsInDungeon = bNewInDungeon;
	OnDungeonStateChanged(bIsInDungeon);
}
