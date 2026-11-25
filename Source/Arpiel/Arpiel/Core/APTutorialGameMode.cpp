#include "Arpiel/Core/APTutorialGameMode.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Controller/APTutorialPlayerController.h"
#include "UObject/ConstructorHelpers.h"

AAPTutorialGameMode::AAPTutorialGameMode()
{
	PlayerControllerClass = AAPTutorialPlayerController::StaticClass();
	bIsDungeonMode = true;

	// BP_PlayerState owns the SkillDataTable and other editor-configured player defaults.
	// The native AAPGameMode default is intentionally data-free, so use the configured CDO class here.
	static ConstructorHelpers::FClassFinder<AAPPlayerState> PlayerStateBlueprint(
		TEXT("/Game/Arpiel/Blueprints/Core/BP_PlayerState"));
	if (PlayerStateBlueprint.Class)
	{
		PlayerStateClass = PlayerStateBlueprint.Class;
	}
}
