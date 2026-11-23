#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Arpiel/Gameplay/APProgression.h"
#include "EnemyBase.generated.h"

class UAnimMontage;
class UAPEnemyNameplateComponent;
class UAPDamageNumberComponent;

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnEnemyHealthChanged, float /* NewHealth */, float /* NewMaxHealth */);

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

	UFUNCTION(BlueprintPure, Category = "Enemy|Stats")
	int32 GetEnemyLevel() const { return EnemyLevel; }

	UFUNCTION(BlueprintPure, Category = "Enemy|Stats")
	EAPEnemyRank GetEnemyRank() const { return EnemyRank; }

	UFUNCTION(BlueprintPure, Category = "Enemy|Rewards")
	int32 GetExperienceReward() const { return ExperienceReward; }

	UFUNCTION(BlueprintCallable, Category = "Enemy|Stats")
	void SetEnemyLevel(int32 NewLevel);

	UFUNCTION(BlueprintCallable, Category = "Enemy|Stats")
	void ApplyRankStats();

	UFUNCTION(BlueprintPure, Category = "Enemy|Stats")
	FText GetEnemyDisplayName() const { return EnemyDisplayName; }

	FOnEnemyHealthChanged& OnEnemyHealthChanged() { return EnemyHealthChangedDelegate; }

	UFUNCTION(BlueprintPure, Category = "Enemy|State")
	bool IsDead() const { return bIsDead; }

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|AI")
	void OnTargetDetected(APawn* Target);

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|AI")
	void OnTargetLost();

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|Combat")
	void OnBasicAttack(APawn* Target);

	UFUNCTION(BlueprintCallable, Category = "Enemy|Combat")
	void ApplyBasicAttackDamage();

	UFUNCTION(BlueprintCallable, Category = "Enemy|Combat")
	void FinishBasicAttack();

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|Combat")
	void OnSkillUsed(APawn* Target);

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|Stats")
	void OnHealthChanged(float NewHealth, float NewMaxHealth);

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|State")
	void OnEnemyDied(AController* Killer);

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Stats")
	FText EnemyDisplayName;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|UI")
	TObjectPtr<UAPEnemyNameplateComponent> EnemyNameplateComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|UI")
	TObjectPtr<UAPDamageNumberComponent> DamageNumberComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Stats")
	EAPEnemyRank EnemyRank = EAPEnemyRank::Normal;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Stats", meta = (ClampMin = "1", ClampMax = "70", UIMin = "1", UIMax = "70"))
	int32 EnemyLevel = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Stats", meta = (EditCondition = "bUseRankStats"))
	EAPEnemyToughness EnemyToughness = EAPEnemyToughness::Standard;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Stats")
	bool bUseRankStats = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Stats", meta = (ClampMin = "0.0", EditCondition = "bUseRankStats"))
	float HealthMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Stats", meta = (ClampMin = "0.0", EditCondition = "bUseRankStats"))
	float AttackMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Stats", meta = (ClampMin = "0.0", EditCondition = "bUseRankStats"))
	float DefenseMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Rewards", meta = (ClampMin = "0.0", EditCondition = "bUseRankStats"))
	float ExperienceMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Stats", meta = (ClampMin = "1.0", EditCondition = "!bUseRankStats"))
	float MaxHealth = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Stats", meta = (ClampMin = "0.0", EditCondition = "!bUseRankStats"))
	float Defense = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Rewards", meta = (ClampMin = "0", EditCondition = "!bUseRankStats"))
	int32 ExperienceReward = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Rewards", meta = (ClampMin = "0"))
	int32 GoldReward = 0;

	/** Ultimate gauge granted to the player who defeats this monster. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Rewards", meta = (ClampMin = "0.0"))
	float UltimateGaugeReward = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat", meta = (ClampMin = "0.0"))
	float HitReactionDuration = 0.2f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Combat|Animation")
	TObjectPtr<UAnimMontage> HitReactionMontage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat", meta = (ClampMin = "0.0"))
	float SkillStateDuration = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|State", meta = (ClampMin = "0.0"))
	float DeathDestroyDelay = 5.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Enemy|Stats")
	float CurrentHealth = 100.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Enemy|State")
	bool bIsAttacking = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Enemy|State")
	bool bIsHitReacting = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Enemy|State")
	bool bIsUsingSkill = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Enemy|State")
	bool bIsDead = false;

	bool bBasicAttackDamageApplied = false;
	bool bBasicAttackDamagePending = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|AI", meta = (ClampMin = "0.0"))
	float DetectionRange = 600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|AI")
	bool bCanChaseTarget = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|AI")
	bool bReturnToHome = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|AI", meta = (ClampMin = "0.0", EditCondition = "bReturnToHome"))
	float HomeAcceptanceRadius = 50.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat", meta = (ClampMin = "0.0"))
	float AttackRange = 180.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat", meta = (ClampMin = "0.0", ClampMax = "180.0"))
	float AttackHalfAngleDegrees = 60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat", meta = (ClampMin = "0.0", EditCondition = "!bUseRankStats"))
	float AttackDamage = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat", meta = (ClampMin = "0.0"))
	float AttackCooldown = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat")
	bool bCanUseSkill = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat", meta = (ClampMin = "1"))
	int32 BasicAttacksPerSkill = 4;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat", meta = (ClampMin = "0.0"))
	float SkillRange = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat", meta = (ClampMin = "0.0", EditCondition = "!bUseRankStats"))
	float SkillDamage = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Movement", meta = (ClampMin = "0.0"))
	float MoveSpeed = 350.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|AI", meta = (ClampMin = "0.05"))
	float DecisionInterval = 0.2f;

private:
	FOnEnemyHealthChanged EnemyHealthChangedDelegate;

	UPROPERTY(Transient)
	TObjectPtr<APawn> CurrentTarget;

	FVector HomeLocation = FVector::ZeroVector;
	bool bIsReturningHome = false;

	float DecisionElapsed = 0.0f;
	float NextAttackTime = 0.0f;
	float HitReactionEndTime = 0.0f;
	float SkillStateEndTime = 0.0f;
	int32 BasicAttacksSinceLastSkill = 0;

	void UpdateAI();
	void Die(AController* Killer);
	void SetTarget(APawn* NewTarget);
	void ChaseTarget();
	void ReturnHome();
	void StopAIMovement();
	bool IsHitReactionMontagePlaying() const;
	void AttackTarget();
	void UseSkill();
	void FaceTarget();
};
