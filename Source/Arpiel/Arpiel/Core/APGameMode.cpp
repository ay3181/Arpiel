// Fill out your copyright notice in the Description page of Project Settings.


#include "APGameMode.h"

#include "Arpiel/Character/Player/PlayerCharacter.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Controller/APPlayerController.h"
#include "Arpiel/Core/APGameState.h"

AAPGameMode::AAPGameMode()
{
	DefaultPawnClass = APlayerCharacter::StaticClass();
	PlayerControllerClass = AAPPlayerController::StaticClass();
	PlayerStateClass = AAPPlayerState::StaticClass();
	GameStateClass = AAPGameState::StaticClass();
}

void AAPGameMode::InitGameState()
{
	Super::InitGameState();

	if (AAPGameState* APGameState = GetGameState<AAPGameState>())
	{
		APGameState->SetInDungeon(bIsDungeonMode);
	}
}
