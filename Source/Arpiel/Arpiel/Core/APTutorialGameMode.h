#pragma once

#include "CoreMinimal.h"
#include "Arpiel/Core/APGameMode.h"
#include "APTutorialGameMode.generated.h"

/** Game mode assigned only to the tutorial map. */
UCLASS(Blueprintable)
class ARPIEL_API AAPTutorialGameMode : public AAPGameMode
{
	GENERATED_BODY()

public:
	AAPTutorialGameMode();
};
