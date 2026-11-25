#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "PlayerCharacter.generated.h"

class AController;
class UCameraComponent;
class USpringArmComponent;
class UAnimMontage;
class AAttackProjectile;
class UAPDamageNumberComponent;
class UAPMinimapCaptureComponent;

/** Player pawn: camera, movement presentation, and damage forwarding only. */
UCLASS()
class ARPIEL_API APlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	APlayerCharacter();

	virtual void Tick(float DeltaTime) override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_PlayerState() override;
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	void ZoomCamera(float Value);
	void BeginBasicAttack(AActor* Target);
	void SetBasicAttackInputHeld(bool bNewBasicAttackInputHeld);
	/** Spawns this character's configured basic-attack projectile toward the captured mouse aim point. */
	void FireBasicAttackProjectile(const FVector& AimLocation, bool bKeepHorizontal);

	/** World location the character should face while attacking (cursor point or target). Updated by the controller every frame while attacking. */
	void SetAttackAimLocation(const FVector& NewAimLocation);

	UFUNCTION(BlueprintPure, Category = "State") bool IsDead() const { return bIsDead; }
	UFUNCTION(BlueprintPure, Category = "State") bool CanMove() const;
	UFUNCTION(BlueprintPure, Category = "Combat") bool CanAttack() const { return bCanAttack && !bIsDead && !bIsStunned && !bIsKnockedDown; }

	/**
	 * Locks movement/attacks while a skill plays a cast pose (e.g. the ultimate's close-up).
	 * bInvulnerable also blocks incoming damage until EndSkillCastLock.
	 */
	UFUNCTION(BlueprintCallable, Category = "Combat|Skill") void BeginSkillCastLock(bool bInvulnerable);
	UFUNCTION(BlueprintCallable, Category = "Combat|Skill") void EndSkillCastLock();
	UFUNCTION(BlueprintPure, Category = "Combat|Skill") bool IsCasting() const { return bIsCasting; }
	UFUNCTION(BlueprintPure, Category = "Combat") bool IsAttacking() const { return bIsAttacking; }
	UFUNCTION(BlueprintPure, Category = "Combat") bool IsBasicAttackInputHeld() const { return bIsBasicAttackInputHeld; }
	UFUNCTION(BlueprintPure, Category = "Combat") float GetBasicAttackRange() const { return BasicAttackRange; }
	/** Height of the horizontal aim plane used to make a projectile visually follow the cursor in quarter view. */
	UFUNCTION(BlueprintPure, Category = "Combat|Projectile") float GetBasicAttackProjectileAimHeight() const { return GetActorLocation().Z + ProjectileSpawnHeightOffset; }

	/** Increases by 1 every time a basic attack actually fires. Animation Blueprints compare it with the previous value to detect a new swing. */
	UFUNCTION(BlueprintPure, Category = "Combat") int32 GetBasicAttackSerial() const { return BasicAttackSerial; }
	UFUNCTION(BlueprintPure, Category = "Combat") AActor* GetCurrentTarget() const { return CurrentTarget; }

	/** Animation/VFX hook fired after the controller performs a normal attack. Target is null when attacking empty space. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Combat")
	void OnBasicAttack(AActor* Target);

	/** Called only when an enemy skill hits this player. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Combat")
	void OnSkillHitReacted(float Damage);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI")
	TObjectPtr<UAPDamageNumberComponent> DamageNumberComponent;

	/** Top-down SceneCapture and persistent local-player minimap UI. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI")
	TObjectPtr<UAPMinimapCaptureComponent> MinimapCaptureComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Zoom")
	float QuarterViewArmLength = 900.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Zoom")
	float FullBodyArmLength = 600.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Zoom")
	float UpperBodyArmLength = 360.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Zoom")
	float TopViewArmLength = 1200.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Zoom")
	float QuarterViewPitch = -45.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Zoom")
	float FullBodyPitch = -32.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Zoom")
	float UpperBodyPitch = -15.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Zoom")
	float TopViewPitch = -82.0f;

	/** World-space direction used by every zoom level. The camera never rotates from mouse input. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera")
	float FixedCameraYaw = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Zoom")
	float QuarterViewFOV = 85.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Zoom")
	float FullBodyFOV = 70.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Zoom")
	float UpperBodyFOV = 58.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Zoom")
	float TopViewFOV = 90.0f;

	/** Zoom level 3: head + upper body (bust shot). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Zoom|CloseUp")
	float BustArmLength = 240.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Zoom|CloseUp")
	float BustPitch = -8.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Zoom|CloseUp")
	float BustFOV = 50.0f;

	/** Height above the capsule center the camera looks at (chest/neck). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Zoom|CloseUp")
	float BustTargetHeight = 45.0f;

	/** Zoom level 4 (max): face close-up. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Zoom|CloseUp")
	float FaceArmLength = 150.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Zoom|CloseUp")
	float FacePitch = -3.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Zoom|CloseUp")
	float FaceFOV = 40.0f;

	/** Height above the capsule center the camera looks at (face). Tune to the character's head height. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Zoom|CloseUp")
	float FaceTargetHeight = 65.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Zoom", meta = (ClampMin = "0.0"))
	float CameraInterpolationSpeed = 10.0f;

	/** Animation/ability state durations. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Combat", meta = (ClampMin = "0.0"))
	float BasicAttackRange = 1200.0f;

	/** Projectile Blueprint used by this character's normal attack. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Projectile")
	TSubclassOf<AAttackProjectile> BasicAttackProjectileClass;

	/** Spawn placement in front of, and above, the character capsule center. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Projectile", meta = (ClampMin = "0.0"))
	float ProjectileSpawnForwardOffset = 65.0f;

	/** Local Y offset. Negative values place the projectile to the character's left. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Projectile")
	float ProjectileSpawnRightOffset = -15.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Projectile")
	float ProjectileSpawnHeightOffset = 50.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0.0"))
	float AttackStateDuration = 0.35f;

	/**
	 * Montage with Start -> Loop -> End sections. Start raises the weapon/arms,
	 * Loop keeps the attack pose while the input is held, and End lowers it.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Animation")
	TObjectPtr<UAnimMontage> BasicAttackMontage;

	/** Section played once after the basic-attack input is released. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Animation")
	FName BasicAttackEndSection = TEXT("End");

	/** Yaw speed (deg/s) used to keep facing the mouse while attacking or holding the attack input. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0.0"))
	float AttackTurnRate = 900.0f;

	/** If true, each new basic attack instantly faces the current aim point before the swing starts. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
	bool bSnapToAimOnAttack = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0.0"))
	float HitReactionDuration = 0.2f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0.0"))
	float SkillHitStunDuration = 1.0f;

	/**
	 * After a skill stun wears off, further skill hits still deal damage but cannot stun again for this long (s).
	 * Stops several enemies from chaining their skills into a permanent stun lock.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0.0"))
	float SkillStunImmunityDuration = 2.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "1.0"))
	float SprintSpeedMultiplier = 1.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0.0"))
	float DodgeDistance = 450.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0.0"))
	float DodgeCooldown = 0.8f;

	/** Runtime states intended for Animation Blueprints and abilities. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "State")
	bool bIsAttacking = false;

	/** True while the basic-attack input is held, including when no valid target is under the cursor. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Combat")
	bool bIsBasicAttackInputHeld = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "State")
	bool bIsHitReacting = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "State")
	bool bIsDead = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "State")
	bool bIsDodging = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "State")
	bool bIsSprinting = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "State")
	bool bIsCasting = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "State")
	bool bIsStunned = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "State")
	bool bIsKnockedDown = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "State")
	bool bIsInvulnerable = false;

	/** True when bIsInvulnerable was turned on by BeginSkillCastLock (so EndSkillCastLock only clears its own). */
	bool bInvulnerableFromCastLock = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "State")
	bool bCanMove = true;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "State")
	bool bCanAttack = true;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<AActor> CurrentTarget;

private:
	// -1 = top view, 0 = quarter view, 1 = full body, 2 = upper body, 3 = head + upper body (bust), 4 = face.
	static constexpr int32 MinZoomLevel = -1;
	static constexpr int32 MaxZoomLevel = 4;
	int32 ZoomLevel = 0;
	int32 BasicAttackSerial = 0;
	FVector AttackAimLocation = FVector::ZeroVector;
	bool bHasAttackAim = false;
	float AttackStateEndTime = 0.0f;
	float HitReactionEndTime = 0.0f;
	float StunEndTime = 0.0f;
	/** Skill hits before this time do not stun (see SkillStunImmunityDuration). */
	float StunImmunityEndTime = 0.0f;
	float NextDodgeTime = 0.0f;
	bool bBasicAttackMontageEnding = false;

	void UpdateCamera(float DeltaTime);
	void UpdateActionStates();
	void UpdateAttackFacing(float DeltaTime);
	bool IsBasicAttackMontagePlaying() const;
	void FaceAimLocation(float DeltaTime, bool bInstant);
	float GetTargetArmLength() const;
	float GetTargetPitch() const;
	float GetTargetFOV() const;
	float GetTargetHeight() const;
};
