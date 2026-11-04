#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameState.h"
#include "APGameState.generated.h"

/** State shared by every player in the current world. */
UCLASS()
class ARPIEL_API AAPGameState : public AGameState
{
	GENERATED_BODY()

public:
	/** Normally set once by AAPGameMode::InitGameState from the map's GameMode (town = false, dungeon/tutorial = true). */
	UFUNCTION(BlueprintCallable, Category = "World State")
	void SetInDungeon(bool bNewInDungeon);

	UFUNCTION(BlueprintPure, Category = "World State")
	bool IsInDungeon() const { return bIsInDungeon; }

	UFUNCTION(BlueprintImplementableEvent, Category = "World State")
	void OnDungeonStateChanged(bool bNowInDungeon);

	/** Read this from Animation Blueprints through the current APGameState. Defaults to town (false). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "World State")
	bool bIsInDungeon = false;
};
