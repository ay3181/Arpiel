#pragma once

#include "CoreMinimal.h"
#include "GameFramework/DamageType.h"
#include "APSkillDamageType.generated.h"

/** Damage marker for enemy skills that should trigger a player hit reaction and stun. */
UCLASS()
class ARPIEL_API UAPSkillDamageType : public UDamageType
{
	GENERATED_BODY()
};
