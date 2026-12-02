// Training-ground NPC (BP_Chikaya: reparent it to this class). Same as AAPDungeonNPC with DungeonId "Training":
// add a "Training" row to the dungeon table (Map = the training level, DailyLimit = 3).

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/MMO/Dungeon/APDungeonNPC.h"
#include "APTrainingNPC.generated.h"

UCLASS(Blueprintable)
class ARPIEL_API AAPTrainingNPC : public AAPDungeonNPC
{
	GENERATED_BODY()

public:
	AAPTrainingNPC();
};
