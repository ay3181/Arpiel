#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "EnemyBase.generated.h"

class UAnimMontage;

/**
 * NavMesh-driven enemy foundation. Uses CharacterMovement for grounded or
 * flying enemies; a Blueprint child supplies its mesh, animation, effects,
 * and the Blueprint events declared below.
 */
UCLASS()
class ARPIEL_API AEnemyBase : public ACharacter
{
	GENERATED_BODY()

public:
	AEnemyBase();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	UFUNCTION(BlueprintPure, Category = "Enemy|AI")
	APawn* GetCurrentTarget() const { return CurrentTarget; }

	UFUNCTION(BlueprintPure, Category = "Enemy|AI")
	bool HasTarget() const { return CurrentTarget != nullptr; }

	/** True while the enemy is walking back to where it spawned. */
	UFUNCTION(BlueprintPure, Category = "Enemy|AI")
	bool IsReturningHome() const { return bIsReturningHome; }

	UFUNCTION(BlueprintPure, Category = "Enemy|State")
	bool IsAttacking() const { return bIsAttacking; }

	UFUNCTION(BlueprintPure, Category = "Enemy|State")
	bool IsHitReacting() const { return bIsHitReacting; }

	UFUNCTION(BlueprintPure, Category = "Enemy|State")
	bool IsUsingSkill() const { return bIsUsingSkill; }

	UFUNCTION(BlueprintPure, Category = "Enemy|Stats")
	float GetHealth() const { return CurrentHealth; }

	UFUNCTION(BlueprintPure, Category = "Enemy|Stats")
	float GetMaxHealth() const { return MaxHealth; }

	UFUNCTION(BlueprintPure, Category = "Enemy|State")
	bool IsDead() const { return bIsDead; }

	/** Visual/audio hook invoked once when this enemy detects the player. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|AI")
	void OnTargetDetected(APawn* Target);

	/** Visual/audio hook invoked once when the player leaves the detection range. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|AI")
	void OnTargetLost();

	/** Hook for normal attack animation, VFX, and SFX. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|Combat")
	void OnBasicAttack(APawn* Target);

	/** Hook for the periodic skill animation, VFX, and SFX. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|Combat")
	void OnSkillUsed(APawn* Target);

	/** Fired whenever this enemy's health changes. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|Stats")
	void OnHealthChanged(float NewHealth, float NewMaxHealth);

	/** Fired once when health reaches zero. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|State")
	void OnEnemyDied(AController* Killer);

protected:
	/** Maximum hit points. CurrentHealth is restored to this value on spawn. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Stats", meta = (ClampMin = "1.0"))
	float MaxHealth = 100.0f;

	/** Damage reduction applied before health is reduced. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Stats", meta = (ClampMin = "0.0"))
	float Defense = 0.0f;

	/** Rewards granted by the game-specific death/reward system. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Rewards", meta = (ClampMin = "0"))
	int32 ExperienceReward = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Rewards", meta = (ClampMin = "0"))
	int32 GoldReward = 0;

	/** Time the attack state stays active after a normal attack begins. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat", meta = (ClampMin = "0.0"))
	float AttackStateDuration = 0.35f;

	/** Time the hit-reaction state stays active after taking damage. Movement is paused meanwhile. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat", meta = (ClampMin = "0.0"))
	float HitReactionDuration = 0.2f;

	/** Played from the beginning on every non-lethal hit. The montage must use a slot that the Animation Blueprint evaluates. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Combat|Animation")
	TObjectPtr<UAnimMontage> HitReactionMontage;

	/** Time the skill-casting state stays active after a skill begins. Movement is paused meanwhile. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat", meta = (ClampMin = "0.0"))
	float SkillStateDuration = 0.8f;

	/** Optional delay before destroying the actor after death. Zero keeps the corpse. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|State", meta = (ClampMin = "0.0"))
	float DeathDestroyDelay = 5.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Enemy|Stats")
	float CurrentHealth = 100.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Enemy|State")
	bool bIsAttacking = false;

	/** True while the enemy should play its hit-reaction animation. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Enemy|State")
	bool bIsHitReacting = false;

	/** True while the enemy should play its skill animation. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Enemy|State")
	bool bIsUsingSkill = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Enemy|State")
	bool bIsDead = false;

	/** Maximum distance at which the player becomes a target. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|AI", meta = (ClampMin = "0.0"))
	float DetectionRange = 1200.0f;

	/** Whether this enemy moves toward its target after detecting it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|AI")
	bool bCanChaseTarget = true;

	/** Whether this enemy walks back to its spawn location after losing its target. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|AI")
	bool bReturnToHome = true;

	/** How close to the spawn location counts as "home". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|AI", meta = (ClampMin = "0.0", EditCondition = "bReturnToHome"))
	float HomeAcceptanceRadius = 50.0f;

	/** Enemy stops here and starts using normal attacks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat", meta = (ClampMin = "0.0"))
	float AttackRange = 180.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat", meta = (ClampMin = "0.0"))
	float AttackDamage = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat", meta = (ClampMin = "0.0"))
	float AttackCooldown = 1.2f;

	/** Interval between skills. The first skill comes this long after the player is first detected. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat", meta = (ClampMin = "0.0"))
	float SkillInterval = 6.0f;

	/**
	 * The skill is only used when the target is within this distance.
	 * Values smaller than AttackRange are treated as AttackRange so the skill can always fire.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat", meta = (ClampMin = "0.0"))
	float SkillRange = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat", meta = (ClampMin = "0.0"))
	float SkillDamage = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Movement", meta = (ClampMin = "0.0"))
	float MoveSpeed = 350.0f;

	/** How often the target and navigation path are refreshed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|AI", meta = (ClampMin = "0.05"))
	float DecisionInterval = 0.2f;

private:
	UPROPERTY(Transient)
	TObjectPtr<APawn> CurrentTarget;

	FVector HomeLocation = FVector::ZeroVector;
	bool bIsReturningHome = false;

	float DecisionElapsed = 0.0f;
	float NextAttackTime = 0.0f;
	float NextSkillTime = 0.0f;
	float AttackStateEndTime = 0.0f;
	float HitReactionEndTime = 0.0f;
	float SkillStateEndTime = 0.0f;

	void UpdateAI();
	void Die(AController* Killer);
	void SetTarget(APawn* NewTarget);
	void ChaseTarget();
	void ReturnHome();
	void StopAIMovement();
	void AttackTarget();
	void UseSkill();
	void FaceTarget();
};
