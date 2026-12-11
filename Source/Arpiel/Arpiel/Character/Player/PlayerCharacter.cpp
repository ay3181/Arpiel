#include "Arpiel/Character/Player/PlayerCharacter.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Character/Enemy/EnemyBase.h"
#include "Arpiel/Core/APGameState.h"
#include "Arpiel/Gameplay/APAttributeSet.h"
#include "Arpiel/Gameplay/APSkillDamageType.h"
#include "Arpiel/Object/AttackProjectile.h"
#include "Arpiel/UI/GameScreen/Damage/APDamageNumberComponent.h"
#include "Arpiel/UI/GameScreen/Minimap/APMinimapCaptureComponent.h"
#include "Arpiel/MMO/UI/Social/APPlayerNameplateComponent.h"
#include "Arpiel/Core/APGameMode.h"
#include "Arpiel/MMO/Dungeon/APInstanceSubsystem.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Arpiel/Character/Player/PlayerCharacterData.h"
#include "Engine/SkeletalMesh.h"
#include "Net/UnrealNetwork.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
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

	PlayerNameplateComponent = CreateDefaultSubobject<UAPPlayerNameplateComponent>(TEXT("PlayerNameplate"));
	PlayerNameplateComponent->SetupAttachment(GetRootComponent());
	PlayerNameplateComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));

	bReplicates = true;
	SetReplicateMovement(true);
	// Montages/notifies must keep ticking on a dedicated server (no rendering there).
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
}

void APlayerCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// The owner predicts its own swing/input state; everyone else receives it.
	DOREPLIFETIME_CONDITION(APlayerCharacter, bIsBasicAttackInputHeld, COND_SkipOwner);
	DOREPLIFETIME_CONDITION(APlayerCharacter, BasicAttackSerial, COND_SkipOwner);
	DOREPLIFETIME(APlayerCharacter, bIsHitReacting);
	DOREPLIFETIME(APlayerCharacter, bIsDead);
	DOREPLIFETIME(APlayerCharacter, bIsStunned);
}

void APlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	// Movement sweeps ignore only other players. World geometry, NPCs and enemies
	// keep their existing collision responses.
	for (TActorIterator<APlayerCharacter> It(GetWorld()); It; ++It)
	{
		APlayerCharacter* OtherPlayer = *It;
		if (OtherPlayer == this) continue;
		GetCapsuleComponent()->IgnoreActorWhenMoving(OtherPlayer, true);
		OtherPlayer->GetCapsuleComponent()->IgnoreActorWhenMoving(this, true);
	}
	// Only the local player's pawn renders the minimap capture.
	if (MinimapCaptureComponent && !IsLocallyControlled())
	{
		MinimapCaptureComponent->bCaptureEveryFrame = false;
		MinimapCaptureComponent->SetComponentTickEnabled(false);
	}
	HandleProfileChanged();
	// Runs after the Blueprint BeginPlay (ShowWeapon), so this result wins.
	UpdateWeaponVisibility();
}

void APlayerCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (GetWorld())
	{
		for (TActorIterator<APlayerCharacter> It(GetWorld()); It; ++It)
		{
			if (*It != this) It->GetCapsuleComponent()->IgnoreActorWhenMoving(this, false);
		}
	}
	if (AAPPlayerState* APPlayerState = GetPlayerState<AAPPlayerState>())
	{
		if (ProfileChangedHandle.IsValid()) APPlayerState->OnProfileChanged.Remove(ProfileChangedHandle);
		if (InstanceChangedHandle.IsValid()) APPlayerState->OnInstanceChanged.Remove(InstanceChangedHandle);
	}
	ProfileChangedHandle.Reset();
	InstanceChangedHandle.Reset();
	Super::EndPlay(EndPlayReason);
}

void APlayerCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();
	// Possession reached the owning client: BeginPlay may have run before the controller arrived.
	if (MinimapCaptureComponent)
	{
		MinimapCaptureComponent->InitializeForLocalPlayer();
	}
}

void APlayerCharacter::HandleProfileChanged()
{
	AAPPlayerState* APPlayerState = GetPlayerState<AAPPlayerState>();
	if (!APPlayerState) return;
	if (!ProfileChangedHandle.IsValid())
	{
		ProfileChangedHandle = APPlayerState->OnProfileChanged.AddUObject(this, &APlayerCharacter::ApplyCharacterAppearance);
	}
	if (!InstanceChangedHandle.IsValid())
	{
		InstanceChangedHandle = APPlayerState->OnInstanceChanged.AddUObject(this, &APlayerCharacter::UpdateWeaponVisibility);
	}
	ApplyCharacterAppearance();
	if (PlayerNameplateComponent) PlayerNameplateComponent->SetPlayerState(APPlayerState);
	UpdateWeaponVisibility();
}

void APlayerCharacter::UpdateWeaponVisibility()
{
	const bool bShowWeapon = IsInDungeon();
	TInlineComponentArray<UPrimitiveComponent*> Components(this);
	for (UPrimitiveComponent* Component : Components)
	{
		if (Component && Component->GetFName() == WeaponComponentName)
		{
			Component->SetVisibility(bShowWeapon, true);
		}
	}
}

void APlayerCharacter::ApplyCharacterAppearance()
{
	const AAPPlayerState* APPlayerState = GetPlayerState<AAPPlayerState>();
	FPlayerCharacterDataRow CharacterData;
	if (!APPlayerState || !GetMesh() || !APPlayerState->GetCharacterData(CharacterData))
	{
		return; // keep whatever the character Blueprint already uses
	}
	// Spawned from the row's own Blueprint (BP_Chiyo, BP_CustomChiyo...): it already has the right
	// mesh, AnimBP and weapon, so don't overwrite them (modular characters would break).
	if (const UClass* RowClass = CharacterData.CharacterBlueprint.Get(); RowClass && GetClass()->IsChildOf(RowClass))
	{
		UpdateWeaponVisibility();
		return;
	}
	if (!CharacterData.SkeletalMesh)
	{
		return;
	}
	if (AppliedSkeletalMesh.Get() == CharacterData.SkeletalMesh && GetMesh()->GetSkeletalMeshAsset() == CharacterData.SkeletalMesh)
	{
		return;
	}
	AppliedSkeletalMesh = CharacterData.SkeletalMesh;
	if (GetMesh()->GetSkeletalMeshAsset() != CharacterData.SkeletalMesh)
	{
		GetMesh()->SetSkeletalMeshAsset(CharacterData.SkeletalMesh);
	}
	if (CharacterData.AnimationBlueprint && GetMesh()->GetAnimClass() != CharacterData.AnimationBlueprint)
	{
		GetMesh()->SetAnimInstanceClass(CharacterData.AnimationBlueprint);
	}
	ApplyWeaponAppearance(CharacterData);
}

void APlayerCharacter::ApplyWeaponAppearance(const FPlayerCharacterDataRow& CharacterData)
{
	UStaticMeshComponent* WeaponComponent = nullptr;
	TInlineComponentArray<UStaticMeshComponent*> Components(this);
	for (UStaticMeshComponent* Component : Components)
	{
		if (Component && Component->GetFName() == WeaponComponentName) { WeaponComponent = Component; break; }
	}
	if (!WeaponComponent || !GetMesh())
	{
		return;
	}
	if (CharacterData.WeaponMesh)
	{
		WeaponComponent->SetStaticMesh(CharacterData.WeaponMesh);
	}
	// The Blueprint attaches on BeginPlay, before the row's skeletal mesh exists (socket not found).
	// Re-attach now that the real mesh and its socket are there.
	if (!CharacterData.WeaponSocketName.IsNone() && GetMesh()->DoesSocketExist(CharacterData.WeaponSocketName))
	{
		WeaponComponent->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, CharacterData.WeaponSocketName);
		if (CharacterData.WeaponMesh)
		{
			WeaponComponent->SetRelativeTransform(CharacterData.WeaponRelativeTransform);
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Weapon socket '%s' not found on %s"), *CharacterData.WeaponSocketName.ToString(), *GetNameSafe(GetMesh()->GetSkeletalMeshAsset()));
	}
	UpdateWeaponVisibility();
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
			GetCharacterMovement()->MaxWalkSpeed = Attributes->GetMoveSpeed();
		}
	}
	UpdateActionStates();
	// Walking away cancels an emote on every machine (velocity is replicated for other players).
	if (ActiveEmoteMontage && GetWorld()->GetTimeSeconds() - EmoteStartTime > 0.3f && GetVelocity().SizeSquared2D() > FMath::Square(EmoteCancelSpeed))
	{
		StopEmoteLocal();
	}
	if (IsLocallyControlled() || HasAuthority())
	{
		UpdateAttackFacing(DeltaTime);
	}
	if (IsLocallyControlled())
	{
		UpdateCamera(DeltaTime);
	}
}

void APlayerCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	if (AAPPlayerState* APPlayerState = GetPlayerState<AAPPlayerState>())
	{
		APPlayerState->InitializeAbilitySystem(this);
	}
	HandleProfileChanged();
	// Listen-server host / standalone: the local pawn is possessed on this machine.
	if (IsLocallyControlled() && MinimapCaptureComponent)
	{
		MinimapCaptureComponent->InitializeForLocalPlayer();
	}
}

void APlayerCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	if (AAPPlayerState* APPlayerState = GetPlayerState<AAPPlayerState>())
	{
		APPlayerState->InitializeAbilitySystem(this);
	}
	HandleProfileChanged();
}

float APlayerCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (!HasAuthority() || bIsDead || bIsInvulnerable)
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
			UAPInstanceSubsystem::NotifyPlayerHit(APPlayerState, APPlayerState->IsDead());
		}
		DamageNumberComponent->ShowDamage(FinalDamage);
		if (APPlayerState->IsDead())
		{
			HandleDeath();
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
				MulticastSkillHitReacted(FinalDamage);
			}
		}
		return FinalDamage;
	}

	return 0.0f;
}

void APlayerCharacter::BeginSkillCastLock(bool bInvulnerable)
{
	StopEmoteLocal();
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
	StopEmoteLocal();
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

	PlayBasicAttackPresentation(Target);
}

void APlayerCharacter::PlayBasicAttackPresentation(AActor* Target)
{
	if (GetNetMode() == NM_DedicatedServer && !BasicAttackMontage)
	{
		return;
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

void APlayerCharacter::RequestBasicAttack(AActor* Target, const FVector& AimLocation, bool bKeepHorizontal)
{
	if (!CanAttack() || !IsInDungeon())
	{
		return;
	}
	SetAttackAimLocation(AimLocation);
	if (HasAuthority())
	{
		LastServerBasicAttackTime = GetWorld()->GetTimeSeconds();
		BeginBasicAttack(Target);
		FireBasicAttackProjectile(AimLocation, bKeepHorizontal);
		MulticastBasicAttack(Target, AimLocation);
		return;
	}
	// Owning client: animate immediately, the server spawns the (replicated) projectile.
	BeginBasicAttack(Target);
	ServerBasicAttack(Target, AimLocation, bKeepHorizontal);
}

void APlayerCharacter::ServerBasicAttack_Implementation(AActor* Target, FVector_NetQuantize AimLocation, bool bKeepHorizontal)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (!CanAttack() || !IsInDungeon() || Now - LastServerBasicAttackTime < ServerBasicAttackInterval * ServerAttackRateTolerance)
	{
		return; // too fast (speed hack / packet burst) or not allowed right now
	}
	// Reject targets/aim points far outside the attack range.
	if (FVector::DistSquared2D(GetActorLocation(), AimLocation) > FMath::Square(BasicAttackRange + 500.0f) && Target)
	{
		Target = nullptr;
	}
	LastServerBasicAttackTime = Now;
	SetAttackAimLocation(AimLocation);
	BeginBasicAttack(Target);
	FireBasicAttackProjectile(AimLocation, bKeepHorizontal);
	MulticastBasicAttack(Target, AimLocation);
}

void APlayerCharacter::MulticastBasicAttack_Implementation(AActor* Target, FVector_NetQuantize AimLocation)
{
	// The server and the owning client already played it.
	if (HasAuthority() || IsLocallyControlled())
	{
		return;
	}
	CurrentTarget = Target;
	SetAttackAimLocation(AimLocation);
	bIsAttacking = true;
	AttackStateEndTime = GetWorld()->GetTimeSeconds() + AttackStateDuration;
	FaceAimLocation(0.0f, true);
	PlayBasicAttackPresentation(Target);
}

void APlayerCharacter::MulticastSkillHitReacted_Implementation(float Damage)
{
	OnSkillHitReacted(Damage);
}

void APlayerCharacter::HandleDeath()
{
	StopEmoteLocal();
	if (bIsDead) return;
	bIsDead = true;
	bIsAttacking = false;
	bIsHitReacting = false;
	bIsStunned = false;
	bCanMove = false;
	bCanAttack = false;
	bIsBasicAttackInputHeld = false;
	GetCharacterMovement()->StopMovementImmediately();
	if (AController* OwningController = GetController()) OwningController->StopMovement();
	OnCharacterDied();
	if (HasAuthority())
	{
		if (AAPGameMode* GameMode = GetWorld()->GetAuthGameMode<AAPGameMode>())
		{
			GameMode->NotifyPlayerDied(GetController());
		}
		ForceNetUpdate();
	}
}

void APlayerCharacter::ReviveInPlace()
{
	if (!HasAuthority() || !bIsDead) return;
	bIsDead = false;
	bIsStunned = false;
	bCanMove = true;
	bCanAttack = true;
	OnCharacterRevived();
	ForceNetUpdate();
}

void APlayerCharacter::OnRep_IsDead()
{
	if (bIsDead)
	{
		bIsDead = false; // let HandleDeath run its one-time logic
		HandleDeath();
	}
	else
	{
		bCanMove = !bIsStunned && !bIsKnockedDown && !bIsCasting;
		bCanAttack = bCanMove;
		OnCharacterRevived();
	}
}

void APlayerCharacter::OnRep_IsStunned()
{
	bCanMove = !bIsDead && !bIsStunned && !bIsKnockedDown && !bIsCasting;
	bCanAttack = bCanMove;
	if (bIsStunned)
	{
		if (AController* OwningController = GetController()) OwningController->StopMovement();
		GetCharacterMovement()->StopMovementImmediately();
	}
}

void APlayerCharacter::OnRep_BasicAttackInputHeld()
{
	if (!bIsBasicAttackInputHeld) EndBasicAttackMontageLoop();
}

void APlayerCharacter::ServerSetBasicAttackInputHeld_Implementation(bool bHeld)
{
	SetBasicAttackInputHeld(bHeld);
}

void APlayerCharacter::FireBasicAttackProjectile(const FVector& AimLocation, bool bKeepHorizontal)
{
	if (!BasicAttackProjectileClass || !GetWorld() || !HasAuthority())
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
	if (bIsBasicAttackInputHeld && !bNewBasicAttackInputHeld)
	{
		EndBasicAttackMontageLoop();
	}

	const bool bChanged = bIsBasicAttackInputHeld != bNewBasicAttackInputHeld;
	bIsBasicAttackInputHeld = bNewBasicAttackInputHeld;
	// Other players see the raised/lowered pose through replication.
	if (bChanged && !HasAuthority() && IsLocallyControlled())
	{
		ServerSetBasicAttackInputHeld(bNewBasicAttackInputHeld);
	}
}

void APlayerCharacter::EndBasicAttackMontageLoop()
{
	if (!BasicAttackMontage) return;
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

	// Hit reaction / stun timers belong to the server; clients receive the flags through replication.
	if (!HasAuthority())
	{
		return;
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

// ------------------------------------------------------------------ Emotes

bool APlayerCharacter::HasEmote(FName EmoteName) const
{
	const TObjectPtr<UAnimMontage>* Montage = EmoteMontages.Find(EmoteName);
	return Montage && *Montage;
}

TArray<FName> APlayerCharacter::GetEmoteNames() const
{
	TArray<FName> Names;
	for (const TPair<FName, TObjectPtr<UAnimMontage>>& Pair : EmoteMontages)
	{
		if (Pair.Value) Names.Add(Pair.Key);
	}
	return Names;
}

bool APlayerCharacter::IsPlayingEmote() const
{
	const UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	return ActiveEmoteMontage && AnimInstance && AnimInstance->Montage_IsPlaying(ActiveEmoteMontage);
}

bool APlayerCharacter::CanPlayEmote(FName EmoteName) const
{
	return HasEmote(EmoteName) && !bIsDead && !bIsStunned && !bIsKnockedDown && !bIsCasting && !bIsAttacking
		&& !IsBasicAttackMontagePlaying();
}

bool APlayerCharacter::PlayEmote(FName EmoteName)
{
	if (!CanPlayEmote(EmoteName))
	{
		return false;
	}
	if (!HasAuthority())
	{
		ServerPlayEmote(EmoteName);
		return true;
	}
	// Stop click-to-move so the emote is not cancelled on its first frame.
	if (AController* OwningController = GetController()) OwningController->StopMovement();
	GetCharacterMovement()->StopMovementImmediately();
	MulticastPlayEmote(EmoteName);
	return true;
}

void APlayerCharacter::ServerPlayEmote_Implementation(FName EmoteName)
{
	PlayEmote(EmoteName);
}

void APlayerCharacter::MulticastPlayEmote_Implementation(FName EmoteName)
{
	const TObjectPtr<UAnimMontage>* Montage = EmoteMontages.Find(EmoteName);
	UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (!Montage || !*Montage || !AnimInstance)
	{
		return;
	}
	if (IsLocallyControlled())
	{
		if (AController* OwningController = GetController()) OwningController->StopMovement();
	}
	StopEmoteLocal();
	ActiveEmoteMontage = *Montage;
	EmoteStartTime = GetWorld()->GetTimeSeconds();
	AnimInstance->Montage_Play(ActiveEmoteMontage, 1.0f);
	OnEmotePlayed(EmoteName);
}

void APlayerCharacter::StopEmote()
{
	if (HasAuthority()) MulticastStopEmote();
	else StopEmoteLocal();
}

void APlayerCharacter::MulticastStopEmote_Implementation()
{
	StopEmoteLocal();
}

void APlayerCharacter::StopEmoteLocal()
{
	if (!ActiveEmoteMontage) return;
	if (UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
	{
		if (AnimInstance->Montage_IsPlaying(ActiveEmoteMontage)) AnimInstance->Montage_Stop(0.2f, ActiveEmoteMontage);
	}
	ActiveEmoteMontage = nullptr;
}

bool APlayerCharacter::IsInDungeon() const
{
	const AAPGameState* GameState = GetWorld() ? GetWorld()->GetGameState<AAPGameState>() : nullptr;
	const AAPPlayerState* APPlayerState = GetPlayerState<AAPPlayerState>();
	return (GameState && GameState->IsInDungeon()) || (APPlayerState && APPlayerState->IsInDungeonInstance());
}
