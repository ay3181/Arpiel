// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameMode.h"
#include "APGameMode.generated.h"

/**
 * Base game mode. Town maps use the default (bIsDungeonMode = false);
 * dungeon/tutorial maps use a child Blueprint with bIsDungeonMode = true via World Settings > GameMode Override.
 */
UCLASS()
class ARPIEL_API AAPGameMode : public AGameMode
{
	GENERATED_BODY()

public:
	AAPGameMode();

	virtual void InitGameState() override;

protected:
	/** True for dungeon/tutorial maps. Pushed into AAPGameState before any actor BeginPlay. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "World State")
	bool bIsDungeonMode = false;
};
