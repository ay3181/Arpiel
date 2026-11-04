#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "APGameplayAbility.generated.h"

/** Blueprint base class for every player/enemy ability granted by APPlayerState. */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UAPGameplayAbility();
};
