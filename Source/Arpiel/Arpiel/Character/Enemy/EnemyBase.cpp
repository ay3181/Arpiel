#include "Arpiel/Character/Enemy/EnemyBase.h"

#include "AIController.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Gameplay/APSkillDamageType.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

AEnemyBase::AEnemyBase()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(42.0f, 88.0f);
	GetCapsuleComponent()->SetCollisionProfileName(TEXT("Pawn"));
	GetCharacterMovement()->MaxWalkSpeed = MoveSpeed;

	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}

void AEnemyBase::BeginPlay()
{
	Super::BeginPlay();

	CurrentHealth = MaxHealth;
	GetCharacterMovement()->MaxWalkSpeed = MoveSpeed;
	HomeLocation = GetActorLocation();
	OnHealthChanged(CurrentHealth, MaxHealth);
}

void AEnemyBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsDead)
	{
		return;
	}

	if (bIsAttacking && GetWorld()->GetTimeSeconds() >= AttackStateEndTime)
	{
		bIsAttacking = false;
	}

	if (bIsHitReacting && GetWorld()->GetTimeSeconds() >= HitReactionEndTime)
	{
		bIsHitReacting = false;
	}

	if (bIsUsingSkill && GetWorld()->GetTimeSeconds() >= SkillStateEndTime)
	{
		bIsUsingSkill = false;
	}

	DecisionElapsed += DeltaTime;
	if (DecisionElapsed >= DecisionInterval)
	{
		DecisionElapsed = 0.0f;
		UpdateAI();
	}
}

float AEnemyBase::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

	if (bIsDead || DamageAmount <= 0.0f)
	{
		return 0.0f;
	}

	const float FinalDamage = DamageAmount * (100.0f / (100.0f + FMath::Max(0.0f, Defense)));
	CurrentHealth = FMath::Max(0.0f, CurrentHealth - FinalDamage);
	bIsHitReacting = CurrentHealth > 0.0f;
	HitReactionEndTime = GetWorld()->GetTimeSeconds() + HitReactionDuration;
	OnHealthChanged(CurrentHealth, MaxHealth);

	if (bIsHitReacting)
	{
		// Stop right away instead of waiting for the next AI decision.
		StopAIMovement();

		// A state boolean that is already true cannot re-enter an Animation Blueprint
		// state. Restart the montage explicitly so every hit begins at frame zero.
		if (HitReactionMontage)
		{
			if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
			{
				AnimInstance->Montage_Stop(0.0f, HitReactionMontage);
				AnimInstance->Montage_Play(HitReactionMontage, 1.0f, EMontagePlayReturnType::MontageLength, 0.0f, false);
			}
		}
	}

	if (CurrentHealth <= 0.0f)
	{
		Die(EventInstigator);
	}

	return FinalDamage;
}

void AEnemyBase::UpdateAI()
{
	if (bIsDead)
	{
		return;
	}

	// Stay in place while the skill or hit-reaction animation plays.
	if (bIsUsingSkill || bIsHitReacting)
	{
		StopAIMovement();
		return;
	}

	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!PlayerPawn || FVector::DistSquared2D(GetActorLocation(), PlayerPawn->GetActorLocation()) > FMath::Square(DetectionRange))
	{
		SetTarget(nullptr);
		ReturnHome();
		return;
	}

	SetTarget(PlayerPawn);
	FaceTarget();

	const float DistanceToTarget = FVector::Dist2D(GetActorLocation(), CurrentTarget->GetActorLocation());
	const float EffectiveSkillRange = FMath::Max(SkillRange, AttackRange);
	const bool bSkillReady = GetWorld()->GetTimeSeconds() >= NextSkillTime;

	if (bSkillReady && DistanceToTarget <= EffectiveSkillRange)
	{
		StopAIMovement();
		UseSkill();
		return;
	}

	if (DistanceToTarget <= AttackRange)
	{
		StopAIMovement();
		AttackTarget();
	}
	else if (bCanChaseTarget)
	{
		// Also covers "skill ready but out of skill range": keep closing the distance.
		ChaseTarget();
	}
	else
	{
		StopAIMovement();
	}
}

void AEnemyBase::SetTarget(APawn* NewTarget)
{
	if (CurrentTarget == NewTarget)
	{
		return;
	}

	APawn* PreviousTarget = CurrentTarget;
	const bool bHadTarget = PreviousTarget != nullptr;
	CurrentTarget = NewTarget;

	if (CurrentTarget)
	{
		bIsReturningHome = false;

		// Start the skill timer on first contact so the skill doesn't fire immediately.
		if (!bHadTarget)
		{
			NextSkillTime = GetWorld()->GetTimeSeconds() + SkillInterval;
		}

		if (AAPPlayerState* APPlayerState = CurrentTarget->GetPlayerState<AAPPlayerState>())
		{
			APPlayerState->EnterCombat(this);
		}
		OnTargetDetected(CurrentTarget);
	}
	else if (bHadTarget)
	{
		if (AAPPlayerState* APPlayerState = PreviousTarget->GetPlayerState<AAPPlayerState>())
		{
			APPlayerState->ExitCombat(this);
		}
		StopAIMovement();
		OnTargetLost();
	}
}

void AEnemyBase::ChaseTarget()
{
	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		AIController->MoveToActor(CurrentTarget, AttackRange * 0.8f, true);
	}
}

void AEnemyBase::ReturnHome()
{
	if (!bReturnToHome)
	{
		bIsReturningHome = false;
		return;
	}

	// A little slack because path following stops slightly before the exact point.
	const float ArrivalRadius = HomeAcceptanceRadius + 25.0f;
	if (FVector::DistSquared2D(GetActorLocation(), HomeLocation) <= FMath::Square(ArrivalRadius))
	{
		if (bIsReturningHome)
		{
			bIsReturningHome = false;
			StopAIMovement();
		}
		return;
	}

	bIsReturningHome = true;
	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		AIController->MoveToLocation(HomeLocation, HomeAcceptanceRadius, /*bStopOnOverlap=*/false);
	}
}

void AEnemyBase::StopAIMovement()
{
	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		AIController->StopMovement();
	}
}

void AEnemyBase::AttackTarget()
{
	const float CurrentTime = GetWorld()->GetTimeSeconds();
	if (CurrentTime < NextAttackTime || !CurrentTarget)
	{
		return;
	}

	NextAttackTime = CurrentTime + AttackCooldown;
	bIsAttacking = true;
	AttackStateEndTime = CurrentTime + AttackStateDuration;
	UGameplayStatics::ApplyDamage(CurrentTarget, AttackDamage, GetController(), this, nullptr);
	OnBasicAttack(CurrentTarget);
}

void AEnemyBase::Die(AController* Killer)
{
	if (bIsDead)
	{
		return;
	}

	bIsDead = true;
	bIsAttacking = false;
	bIsHitReacting = false;
	bIsUsingSkill = false;
	bIsReturningHome = false;
	SetTarget(nullptr);
	StopAIMovement();

	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetCanBeDamaged(false);
	OnEnemyDied(Killer);

	if (DeathDestroyDelay > 0.0f)
	{
		SetLifeSpan(DeathDestroyDelay);
	}
}

void AEnemyBase::UseSkill()
{
	const float CurrentTime = GetWorld()->GetTimeSeconds();
	NextSkillTime = CurrentTime + SkillInterval;
	if (!CurrentTarget)
	{
		return;
	}

	bIsAttacking = false;
	bIsUsingSkill = true;
	SkillStateEndTime = CurrentTime + SkillStateDuration;
	UGameplayStatics::ApplyDamage(CurrentTarget, SkillDamage, GetController(), this, UAPSkillDamageType::StaticClass());
	OnSkillUsed(CurrentTarget);
}

void AEnemyBase::FaceTarget()
{
	if (!CurrentTarget)
	{
		return;
	}

	FVector Direction = CurrentTarget->GetActorLocation() - GetActorLocation();
	Direction.Z = 0.0f;
	if (!Direction.IsNearlyZero())
	{
		const FRotator TargetRotation = Direction.Rotation();
		SetActorRotation(FRotator(0.0f, TargetRotation.Yaw, 0.0f));
	}
}
