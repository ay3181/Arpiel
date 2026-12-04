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
class UAPPlayerNameplateComponent;
struct FPlayerCharacterDataRow;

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
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void PawnClientRestart() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	void ZoomCamera(float Value);
	void BeginBasicAttack(AActor* Target);
	void SetBasicAttackInputHeld(bool bNewBasicAttackInputHeld);
	/**
	 * Network entry point used by the controller: plays the swing locally right away (prediction) and asks the
	 * server to perform the authoritative attack (projectile + damage). On the server/standalone it does both directly.
	 */
	void RequestBasicAttack(AActor* Target, const FVector& AimLocation, bool bKeepHorizontal);

	/** Applies the mesh/AnimBP of the PlayerState's character row (other players may use other characters). */
	UFUNCTION(BlueprintCallable, Category = "Appearance") void ApplyCharacterAppearance();

	/** Fired on every machine when this character dies / is revived (replicated). */
	UFUNCTION(BlueprintImplementableEvent, Category = "State") void OnCharacterDied();
	UFUNCTION(BlueprintImplementableEvent, Category = "State") void OnCharacterRevived();

	// ---------------------------------------------------------------- Emotes ("/인사" in chat)
	/**
	 * Plays an emote registered in EmoteMontages (key = chat command without "/", e.g. "인사").
	 * Callable from the owning client (forwarded to the server) or the server; every player sees it.
	 * Returns false when the emote is unknown or the character is busy (dead, attacking, casting, stunned).
	 */
	/**
	 * True on a dungeon map or inside an instanced dungeon copy (per player).
	 * Animation Blueprints should read this instead of APGameState.bIsInDungeon.
	 */
	UFUNCTION(BlueprintPure, Category = "Dungeon") bool IsInDungeon() const;

	/**
	 * Shows the component named WeaponComponentName only while IsInDungeon() is true.
	 * Runs on BeginPlay, possession/PlayerState arrival and whenever the player enters or
	 * leaves an instanced dungeon (same map, teleport), so it no longer depends on BeginPlay timing.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dungeon") void UpdateWeaponVisibility();

	/** Name of the weapon component in the Blueprint (BP_PlayerCharacter > Weapon). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dungeon")
	FName WeaponComponentName = TEXT("Weapon");

	UFUNCTION(BlueprintCallable, Category = "Emote") bool PlayEmote(FName EmoteName);
	UFUNCTION(BlueprintCallable, Category = "Emote") void StopEmote();
	UFUNCTION(BlueprintPure, Category = "Emote") bool HasEmote(FName EmoteName) const;
	/** Registered emote names (for an emote menu / "/감정표현" list). */
	UFUNCTION(BlueprintPure, Category = "Emote") TArray<FName> GetEmoteNames() const;
	UFUNCTION(BlueprintPure, Category = "Emote") bool IsPlayingEmote() const;
	/** Blueprint hook on every machine (speech bubble, sound...). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Emote") void OnEmotePlayed(FName EmoteName);
	/** Server: clears the dead state on this pawn after AAPPlayerState::Revive (in-place resurrection). */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "State") void ReviveInPlace();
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

	/** Name / guild / level / HP above other players. Assign a UAPPlayerNameplateWidget WBP in the character Blueprint. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI")
	TObjectPtr<UAPPlayerNameplateComponent> PlayerNameplateComponent;

	/**
	 * Chat emotes of this character Blueprint. Key = the word typed after "/" (Korean is fine: 인사, 춤, 박수...).
	 * Add several keys pointing to the same montage for aliases ("인사", "hi"). Use a full-body montage slot.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Emote")
	TMap<FName, TObjectPtr<UAnimMontage>> EmoteMontages;

	/** Emotes stop as soon as the character starts moving faster than this (cm/s). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Emote", meta = (ClampMin = "0.0"))
	float EmoteCancelSpeed = 10.0f;

	/** Server-side tolerance for the basic-attack rate (latency jitter). 0.8 = allow 20% faster than BasicAttackCooldown. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Network", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float ServerAttackRateTolerance = 0.75f;

	/** Minimum seconds between two server-accepted basic attacks (keep equal to the controller's BasicAttackCooldown). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Network", meta = (ClampMin = "0.0"))
	float ServerBasicAttackInterval = 0.45f;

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

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0.0"))
	float DodgeDistance = 450.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0.0"))
	float DodgeCooldown = 0.8f;

	/** Runtime states intended for Animation Blueprints and abilities. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "State")
	bool bIsAttacking = false;

	/** True while the basic-attack input is held, including when no valid target is under the cursor. Replicated to other players. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_BasicAttackInputHeld, Category = "Combat")
	bool bIsBasicAttackInputHeld = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Replicated, Category = "State")
	bool bIsHitReacting = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_IsDead, Category = "State")
	bool bIsDead = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "State")
	bool bIsDodging = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "State")
	bool bIsCasting = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_IsStunned, Category = "State")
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
	/** Replicated to other players so their Animation Blueprints detect each new swing. */
	UPROPERTY(Replicated)
	int32 BasicAttackSerial = 0;
	float LastServerBasicAttackTime = -1000.0f;
	FVector AttackAimLocation = FVector::ZeroVector;
	bool bHasAttackAim = false;
	float AttackStateEndTime = 0.0f;
	float HitReactionEndTime = 0.0f;
	float StunEndTime = 0.0f;
	/** Skill hits before this time do not stun (see SkillStunImmunityDuration). */
	float StunImmunityEndTime = 0.0f;
	float NextDodgeTime = 0.0f;
	bool bBasicAttackMontageEnding = false;

	UFUNCTION(Server, Reliable) void ServerBasicAttack(AActor* Target, FVector_NetQuantize AimLocation, bool bKeepHorizontal);
	UFUNCTION(Server, Reliable) void ServerSetBasicAttackInputHeld(bool bHeld);
	UFUNCTION(NetMulticast, Unreliable) void MulticastBasicAttack(AActor* Target, FVector_NetQuantize AimLocation);
	UFUNCTION(NetMulticast, Reliable) void MulticastSkillHitReacted(float Damage);
	UFUNCTION() void OnRep_IsDead();
	UFUNCTION() void OnRep_IsStunned();
	UFUNCTION() void OnRep_BasicAttackInputHeld();
	void HandleProfileChanged();
	void ApplyWeaponAppearance(const FPlayerCharacterDataRow& CharacterData);
	void PlayBasicAttackPresentation(AActor* Target);
	void EndBasicAttackMontageLoop();
	void HandleDeath();
	FDelegateHandle ProfileChangedHandle;
	FDelegateHandle InstanceChangedHandle;
	TWeakObjectPtr<class USkeletalMesh> AppliedSkeletalMesh;

	UFUNCTION(Server, Reliable) void ServerPlayEmote(FName EmoteName);
	UFUNCTION(NetMulticast, Reliable) void MulticastPlayEmote(FName EmoteName);
	UFUNCTION(NetMulticast, Reliable) void MulticastStopEmote();
	bool CanPlayEmote(FName EmoteName) const;
	void StopEmoteLocal();
	UPROPERTY(Transient) TObjectPtr<UAnimMontage> ActiveEmoteMontage;
	float EmoteStartTime = 0.0f;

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
