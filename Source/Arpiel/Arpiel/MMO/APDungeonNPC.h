// Dungeon entrance NPC: talking opens the dungeon entry window (difficulty, conditions, party check, enter).
// The dungeon itself is a row of the dungeon table (Project Settings > Arpiel MMO > Dungeon Table).

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/Character/NPC/APNPCBase.h"
#include "APDungeonNPC.generated.h"

class UAPDungeonEntryWidget;

UCLASS(Blueprintable)
class ARPIEL_API AAPDungeonNPC : public APNPCBase
{
	GENERATED_BODY()

public:
	AAPDungeonNPC();

	/** Row name in the dungeon table. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon")
	FName DungeonId;

	/** Optional window for this NPC (child of UAPDungeonEntryWidget). Empty = BP_PlayerController's DungeonEntryWidgetClass. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dungeon")
	TSubclassOf<UAPDungeonEntryWidget> EntryWidgetClass;
};
