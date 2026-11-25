#include "Arpiel/Character/Enemy/AnimNotify_EnemyMultiHit.h"

#include "Arpiel/Character/Enemy/EnemyBase.h"
#include "Components/SkeletalMeshComponent.h"

void UAnimNotify_EnemyMultiHit::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (MeshComp)
	{
		if (AEnemyBase* Enemy = Cast<AEnemyBase>(MeshComp->GetOwner()))
		{
			Enemy->ApplyMultiHitAttackDamage(DamageMultiplier);
		}
	}
}
