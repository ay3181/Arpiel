#include "Arpiel/Core/APTutorialGameMode.h"

#include "Arpiel/Controller/APTutorialPlayerController.h"

AAPTutorialGameMode::AAPTutorialGameMode()
{
	PlayerControllerClass = AAPTutorialPlayerController::StaticClass();
	bIsDungeonMode = true;
}
