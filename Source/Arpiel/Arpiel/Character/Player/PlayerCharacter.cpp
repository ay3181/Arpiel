#include "Arpiel/Character/Player/PlayerCharacter.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Character/Enemy/EnemyBase.h"
#include "Arpiel/Core/APGameState.h"
#include "Arpiel/Gameplay/APAttributeSet.h"
#include "Arpiel/Gameplay/APSkillDamageType.h"
#include "Arpiel/Object/AttackProjectile.h"
#include "Arpiel/UI/GameScreen/Damage/APDamageNumberComponent.h"
#include "Arpiel/UI/GameScreen/Minimap/APMinimapCaptureComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/SpringArmComponent.h"

APlayerCharacter::APlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 720.0f, 0.0f);
	GetCharacterMovement()->MaxWalkSpeed = 500.0f;
	DamageNumberComponent = CreateDefaultSubobject<UAPDamageNumberComponent>(TEXT("DamageNumber"));
	DamageNumberComponent->SetupAttachment(GetRootComponent());
	MinimapCaptureComponent = CreateDefaultSubobject<UAPMinimapCaptureComponent>(TEXT("MinimapCapture"));
	MinimapCaptureComponent->SetupAttachment(GetRootComponent());

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(GetCapsuleComponent());
	CameraBoom->TargetArmLength = QuarterViewArmLength;
	CameraBoom->SetUsingAbsoluteRotation(true);
	CameraBoom->SetRelativeRotation(FRotator(QuarterViewPitch, FixedCameraYaw, 0.0f));
	CameraBoom->bUsePawnControlRotation = false;
	CameraBoom->bDoCollisionTest = false;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->SetFieldOfView(QuarterViewFOV);
}

bool APlayerCharacter::CanMove() const
{
	// Movement is locked for the entire Start -> Loop -> End montage, rather
	// than only for the short per-hit bIsAttacking window. Facing still updates
	// in UpdateAttackFacing while the montage is active.
	return bCanMove && !bIsDead && !bIsStunned && !bIsKnockedDown && !IsBasicAttackMontagePlaying();
}

void APlayerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (const AAPPlayerState* APPlayerState = GetPlayerState<AAPPlayerState>())
	{
		if (const UAPAttributeSet* Attributes = APPlayerState->GetAttributes())
		{
			GetCharacterMovement()->MaxWalkSpeed = Attributes->GetMoveSpeed() * (bIsSprinting ? SprintSpeedMultiplier : 1.0f);
		}
	}
	UpdateActionStates();
	UpdateAttackFacing(DeltaTime);
	UpdateCamera(DeltaTime);
}

void APlayerCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	if (AAPPlayerState* APPlayerState = GetPlayerState<AAPPlayerState>())
	{
		APPlayerState->InitializeAbilitySystem(this);
	}
}

void APlayerCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	if (AAPPlayerState* APPlayerState = GetPlayerState<AAPPlayerState>())
	{
		APPlayerState->InitializeAbilitySystem(this);
	}
}

float APlayerCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bIsDead || bIsInvulnerable)
	{
		return 0.0f;
	}

	Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	const bool bIsSkillDamage = DamageEvent.DamageTypeClass && DamageEvent.DamageTypeClass->IsChildOf(UAPSkillDamageType::StaticClass());

	if (AAPPlayerState* APPlayerState = GetPlayerState<AAPPlayerState>())
	{
		const AEnemyBase* AttackingEnemy = Cast<AEnemyBase>(DamageCauser);
		const float FinalDamage = APPlayerState->ReceiveDamage(DamageAmount, AttackingEnemy ? AttackingEnemy->GetEnemyLevel() : 0);
		if (FinalDamage > 0.0f)
		{
			if (AAPGameState* GameState = GetWorld()->GetGameState<AAPGameState>())
			{
				GameState->RegisterPlayerHit();
				if (APPlayerState->IsDead()) GameState->RegisterPlayerIncapacitation();
			}
		}
		DamageNumberComponent->ShowDamage(FinalDamage);
		if (APPlayerState->IsDead())
		{
			bIsDead = true;
			bIsAttacking = false;
			bIsHitReacting = false;
			bCanMove = false;
			bCanAttack = false;
			GetCharacterMovement()->StopMovementImmediately();
		}
		else if (bIsSkillDamage && FinalDamage > 0.0f)
		{
			// While stunned, or shortly after a stun, skill hits only deal damage: no new or extended stun.
			const float CurrentTime = GetWorld()->GetTimeSeconds();
			if (!bIsStunned && CurrentTime >= StunImmunityEndTime)
			{
				bIsHitReacting = true;
				bIsStunned = true;
				bCanMove = false;
				bCanAttack = false;
				HitReactionEndTime = CurrentTime + HitReactionDuration;
				StunEndTime = CurrentTime + SkillHitStunDuration;
				StunImmunityEndTime = StunEndTime + SkillStunImmunityDuration;
				OnSkillHitReacted(FinalDamage);
			}
		}
		return FinalDamage;
	}

	return 0.0f;
}

void APlayerCharacter::BeginSkillCastLock(bool bInvulnerable)
{
	if (bIsDead)
	{
		return;
	}

	bIsCasting = true;
	bCanMove = false;
	bCanAttack = false;
	bIsBasicAttackInputHeld = false;
	if (bInvulnerable && !bIsInvulnerable)
	{
		bIsInvulnerable = true;
		bInvulnerableFromCastLock = true;
	}

	if (AController* OwningController = GetController())
	{
		OwningController->StopMovement();
	}
	GetCharacterMovement()->StopMovementImmediately();
}

void APlayerCharacter::EndSkillCastLock()
{
	if (!bIsCasting)
	{
		return;
	}

	bIsCasting = false;
	if (bInvulnerableFromCastLock)
	{
		bIsInvulnerable = false;
		bInvulnerableFromCastLock = false;
	}
	bCanMove = !bIsDead && !bIsStunned && !bIsKnockedDown;
	bCanAttack = !bIsDead && !bIsStunned && !bIsKnockedDown;
}

void APlayerCharacter::BeginBasicAttack(AActor* Target)
{
	if (!CanAttack())
	{
		return;
	}

	// Cancel an existing click-to-move request immediately. CanMove() prevents
	// new movement requests until the attack montage has finished.
	if (AController* OwningController = GetController())
	{
		OwningController->StopMovement();
	}
	GetCharacterMovement()->StopMovementImmediately();

	CurrentTarget = Target;
	bIsAttacking = true;
	++BasicAttackSerial;
	AttackStateEndTime = GetWorld()->GetTimeSeconds() + AttackStateDuration;

	// Each swing starts toward the current mouse/target direction.
	if (bSnapToAimOnAttack && bHasAttackAim)
	{
		FaceAimLocation(0.0f, true);
	}

	// Do not restart the montage for every hit. Its Loop section maintains the
	// raised attack pose; only releasing the input transitions it to End.
	if (BasicAttackMontage)
	{
		if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
		{
			if (!AnimInstance->Montage_IsPlaying(BasicAttackMontage) || bBasicAttackMontageEnding)
			{
				AnimInstance->Montage_Play(BasicAttackMontage, 1.0f, EMontagePlayReturnType::MontageLength, 0.0f, true);
			}
			bBasicAttackMontageEnding = false;
		}
	}
	else
	{
		// Temporary compatibility path for existing Character Blueprint effects.
		// Remove the old OnBasicAttack animation graph after assigning the sequence.
		OnBasicAttack(Target);
	}
}

void APlayerCharacter::FireBasicAttackProjectile(const FVector& AimLocation, bool bKeepHorizontal)
{
	if (!BasicAttackProjectileClass || !GetWorld())
	{
		return;
	}

	const AAPPlayerState* APPlayerState = GetPlayerState<AAPPlayerState>();
	const UAPAttributeSet* Attributes = APPlayerState ? APPlayerState->GetAttributes() : nullptr;
	if (!Attributes)
	{
		return;
	}

	const FVector SpawnLocation = GetActorLocation()
		+ GetActorForwardVector() * ProjectileSpawnForwardOffset
		+ GetActorRightVector() * ProjectileSpawnRightOffset
		+ FVector::UpVector * ProjectileSpawnHeightOffset;

	FVector LaunchDirection = AimLocation - SpawnLocation;
	if (bKeepHorizontal)
	{
		// Empty-space shots use the projectile-height aim plane so their
		// screen trajectory matches the cursor in quarter view.
		LaunchDirection.Z = 0.0f;
	}
	if (LaunchDirection.IsNearlyZero())
	{
		LaunchDirection = GetActorForwardVector();
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.Instigator = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (AAttackProjectile* Projectile = GetWorld()->SpawnActor<AAttackProjectile>(
		BasicAttackProjectileClass,
		SpawnLocation,
		LaunchDirection.Rotation(),
		SpawnParameters))
	{
		// Basic attack = 100% PhysicalAttack, crit rolled per shot.
		bool bCritical = false;
		Projectile->LaunchInDirection(LaunchDirection, APPlayerState->RollBasicAttackDamage(bCritical), bCritical);
	}
}

void APlayerCharacter::SetBasicAttackInputHeld(bool bNewBasicAttackInputHeld)
{
	if (bIsBasicAttackInputHeld && !bNewBasicAttackInputHeld && BasicAttackMontage)
	{
		if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance(); AnimInstance && AnimInstance->Montage_IsPlaying(BasicAttackMontage))
		{
			// The first section may still be named Default in an artist-authored
			// montage, so transition from whatever section is active right now.
			const FName CurrentSection = AnimInstance->Montage_GetCurrentSection(BasicAttackMontage);
			if (!CurrentSection.IsNone())
			{
				AnimInstance->Montage_SetNextSection(CurrentSection, BasicAttackEndSection, BasicAttackMontage);
				bBasicAttackMontageEnding = true;
			}
		}
	}

	bIsBasicAttackInputHeld = bNewBasicAttackInputHeld;
}

void APlayerCharacter::SetAttackAimLocation(const FVector& NewAimLocation)
{
	AttackAimLocation = NewAimLocation;
	bHasAttackAim = true;
}

void APlayerCharacter::UpdateAttackFacing(float DeltaTime)
{
	const bool bWantsAimFacing = (bIsAttacking || bIsBasicAttackInputHeld) && !bIsDead && !bIsStunned && !bIsKnockedDown;
	if (!bWantsAimFacing)
	{
		bHasAttackAim = false;
	}

	// While aiming, movement must not rotate the character back toward its velocity.
	const bool bAiming = bWantsAimFacing && bHasAttackAim;
	GetCharacterMovement()->bOrientRotationToMovement = !bAiming;
	if (bAiming)
	{
		FaceAimLocation(DeltaTime, false);
	}
}

bool APlayerCharacter::IsBasicAttackMontagePlaying() const
{
	const UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	return BasicAttackMontage && AnimInstance && AnimInstance->Montage_IsPlaying(BasicAttackMontage);
}

void APlayerCharacter::FaceAimLocation(float DeltaTime, bool bInstant)
{
	const FVector ToAim = (AttackAimLocation - GetActorLocation()).GetSafeNormal2D();
	if (ToAim.IsNearlyZero())
	{
		return;
	}

	const FRotator Current = GetActorRotation();
	const FRotator Desired(0.0f, ToAim.Rotation().Yaw, 0.0f);
	SetActorRotation(bInstant ? Desired : FMath::RInterpConstantTo(Current, Desired, DeltaTime, AttackTurnRate));
}

void APlayerCharacter::ZoomCamera(float Value)
{
	if (!FMath::IsNearlyZero(Value))
	{
		ZoomLevel = FMath::Clamp(ZoomLevel + (Value > 0.0f ? 1 : -1), MinZoomLevel, MaxZoomLevel);
	}
}

void APlayerCharacter::UpdateCamera(float DeltaTime)
{
	if (!CameraBoom || !FollowCamera)
	{
		return;
	}

	const FRotator TargetRotation(GetTargetPitch(), FixedCameraYaw, 0.0f);
	CameraBoom->TargetOffset = FMath::VInterpTo(CameraBoom->TargetOffset, FVector(0.0f, 0.0f, GetTargetHeight()), DeltaTime, CameraInterpolationSpeed);
	CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, GetTargetArmLength(), DeltaTime, CameraInterpolationSpeed);
	CameraBoom->SetWorldRotation(FMath::RInterpTo(CameraBoom->GetComponentRotation(), TargetRotation, DeltaTime, CameraInterpolationSpeed));
	FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView, GetTargetFOV(), DeltaTime, CameraInterpolationSpeed));
}

void APlayerCharacter::UpdateActionStates()
{
	const float CurrentTime = GetWorld()->GetTimeSeconds();
	if (bIsAttacking && CurrentTime >= AttackStateEndTime)
	{
		bIsAttacking = false;
	}

	if (bIsHitReacting && CurrentTime >= HitReactionEndTime)
	{
		bIsHitReacting = false;
	}

	if (bIsStunned && CurrentTime >= StunEndTime)
	{
		bIsStunned = false;
		bCanMove = !bIsDead && !bIsKnockedDown && !bIsCasting;
		bCanAttack = !bIsDead && !bIsKnockedDown && !bIsCasting;
	}
}

float APlayerCharacter::GetTargetArmLength() const
{
	switch (ZoomLevel)
	{
	case -1: return TopViewArmLength;
	case 1: return FullBodyArmLength;
	case 2: return UpperBodyArmLength;
	case 3: return BustArmLength;
	case 4: return FaceArmLength;
	default: return QuarterViewArmLength;
	}
}

float APlayerCharacter::GetTargetPitch() const
{
	switch (ZoomLevel)
	{
	case -1: return TopViewPitch;
	case 1: return FullBodyPitch;
	case 2: return UpperBodyPitch;
	case 3: return BustPitch;
	case 4: return FacePitch;
	default: return QuarterViewPitch;
	}
}

float APlayerCharacter::GetTargetFOV() const
{
	switch (ZoomLevel)
	{
	case -1: return TopViewFOV;
	case 1: return FullBodyFOV;
	case 2: return UpperBodyFOV;
	case 3: return BustFOV;
	case 4: return FaceFOV;
	default: return QuarterViewFOV;
	}
}

float APlayerCharacter::GetTargetHeight() const
{
	switch (ZoomLevel)
	{
	case 3: return BustTargetHeight;
	case 4: return FaceTargetHeight;
	default: return 0.0f;
	}
}
