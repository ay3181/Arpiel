#pragma once

#include "Arpiel/MMO/APZonePortal.h"
#include "APTownBus.generated.h"

/** A town-to-town travel stop. Set TargetMap (and optional PopupWidgetClass) on each placed bus. */
UCLASS(Blueprintable)
class ARPIEL_API AAPTownBus : public AAPZonePortal
{
	GENERATED_BODY()

public:
	AAPTownBus();
};
