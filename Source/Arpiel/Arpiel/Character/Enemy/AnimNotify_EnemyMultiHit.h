#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "AnimNotify_EnemyMultiHit.generated.h"

/**
 * Add one of these at every impact frame of an enemy multi-hit attack animation.
 * DamageMultiplier scales the enemy's configured basic attack damage for this hit.
 */
UCLASS(meta = (DisplayName = "Enemy Multi Hit"))
class ARPIEL_API UAnimNotify_EnemyMultiHit : public UAnimNotify
{
	GENERATED_BODY()

public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat", meta = (ClampMin = "0.0"))
	float DamageMultiplier = 1.0f;
};
