#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Arpiel/Gameplay/APProgression.h"
#include "Engine/DataTable.h"
#include "EnemyBase.generated.h"

class UAnimMontage;
class UAPEnemyNameplateComponent;
class UAPDamageNumberComponent;
class UCapsuleComponent;
class AAPLootDrop;
class AAPPlayerState;

/** One possible drop. Rolled independently when the enemy dies. */
USTRUCT(BlueprintType)
struct ARPIEL_API FAPLootEntry
{
	GENERATED_BODY()

	/** Consumable / equipment DataTable row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	FDataTableRowHandle ItemRow;

	/** 0..1 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DropChance = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot", meta = (ClampMin = "1"))
	int32 MinCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot", meta = (ClampMin = "1"))
	int32 MaxCount = 1;
};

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
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Quest "Kill" objectives match this id (or an actor tag). */
	UFUNCTION(BlueprintPure, Category = "Enemy|Quest")
	FName GetEnemyId() const { return EnemyId; }

	/** Spawner: sets the level before BeginPlay (stats are computed in BeginPlay). */
	void SetInitialLevel(int32 NewLevel) { EnemyLevel = NewLevel; }

	/** Query-only combat target. This can be larger than the movement capsule without affecting navigation or blocking. */
	UFUNCTION(BlueprintPure, Category = "Enemy|Collision")
	UCapsuleComponent* GetHitCapsule() const { return HitCapsule; }

	UFUNCTION(BlueprintPure, Category = "Enemy|AI")
	APawn* GetCurrentTarget() const { return CurrentTarget; }

	UFUNCTION(BlueprintPure, Category = "Enemy|AI")
	bool HasTarget() const { return CurrentTarget != nullptr; }

	/** Starts combat with Target immediately, bypassing this enemy's sight range. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|AI")
	void EngageTarget(APawn* Target);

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

	/** True after at least one player attack dealt positive damage during this enemy's life. */
	bool WasDamagedByPlayer() const { return bWasDamagedByPlayer; }

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|AI")
	void OnTargetDetected(APawn* Target);

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|AI")
	void OnTargetLost();

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|Combat")
	void OnBasicAttack(APawn* Target);

	UFUNCTION(BlueprintCallable, Category = "Enemy|Combat")
	void ApplyBasicAttackDamage();

	/**
	 * Applies one hit of the current basic attack without consuming its hit opportunity.
	 * Call this from every EnemyMultiHit animation notify in a multi-hit attack.
	 */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Combat")
	void ApplyMultiHitAttackDamage(float DamageMultiplier = 1.0f);

	UFUNCTION(BlueprintCallable, Category = "Enemy|Combat")
	void FinishBasicAttack();

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|Combat")
	void OnSkillUsed(APawn* Target);

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|Stats")
	void OnHealthChanged(float NewHealth, float NewMaxHealth);

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|State")
	void OnEnemyDied(AController* Killer);

protected:
	/** Independent hit target used by player attacks and skills. Edit its Shape in child Blueprints; it never blocks movement. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Collision")
	TObjectPtr<UCapsuleComponent> HitCapsule;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Stats")
	FText EnemyDisplayName;

	/** Stable id for quests ("Slime", "Wolf"...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Quest")
	FName EnemyId;

	/** Independent drop rolls on death. Items appear in a loot bag owned by the killer's party for a while. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Rewards")
	TArray<FAPLootEntry> LootTable;

	/** Loot bag Blueprint. Empty = Project Settings > Arpiel MMO > Default Loot Drop Class. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Rewards")
	TSubclassOf<AAPLootDrop> LootDropClass;

	/** Drop gold in the loot bag instead of adding it directly to the killers. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Rewards")
	bool bDropGoldAsLoot = false;

	/** Leash: give up and go home when the target is this far from home (0 = DetectionRange * 3). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|AI", meta = (ClampMin = "0.0"))
	float LeashRange = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|UI")
	TObjectPtr<UAPEnemyNameplateComponent> EnemyNameplateComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|UI")
	TObjectPtr<UAPDamageNumberComponent> DamageNumberComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Stats")
	EAPEnemyRank EnemyRank = EAPEnemyRank::Normal;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Enemy|Stats", meta = (ClampMin = "1", ClampMax = "70", UIMin = "1", UIMax = "70"))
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

	UPROPERTY(EditAnywhere, BlueprintReadOnly, ReplicatedUsing = OnRep_Health, Category = "Enemy|Stats", meta = (ClampMin = "1.0", EditCondition = "!bUseRankStats"))
	float MaxHealth = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Stats", meta = (ClampMin = "0.0", EditCondition = "!bUseRankStats"))
	float Defense = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Rewards", meta = (ClampMin = "0", EditCondition = "!bUseRankStats"))
	int32 ExperienceReward = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Rewards", meta = (ClampMin = "0"))
	int32 GoldReward = 0;

	/** Ultimate gauge granted to the player who defeats this monster. 3.0 = about 34 kills to fill a 100-point gauge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Rewards", meta = (ClampMin = "0.0"))
	float UltimateGaugeReward = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat", meta = (ClampMin = "0.0"))
	float HitReactionDuration = 0.2f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Combat|Animation")
	TObjectPtr<UAnimMontage> HitReactionMontage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat", meta = (ClampMin = "0.0"))
	float SkillStateDuration = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|State", meta = (ClampMin = "0.0"))
	float DeathDestroyDelay = 5.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_Health, Category = "Enemy|Stats")
	float CurrentHealth = 100.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Replicated, Category = "Enemy|State")
	bool bIsAttacking = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Replicated, Category = "Enemy|State")
	bool bIsHitReacting = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Replicated, Category = "Enemy|State")
	bool bIsUsingSkill = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_IsDead, Category = "Enemy|State")
	bool bIsDead = false;

	bool bBasicAttackDamageApplied = false;
	bool bBasicAttackDamagePending = false;
	bool bWasDamagedByPlayer = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|AI", meta = (ClampMin = "0.0"))
	float DetectionRange = 600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|AI")
	bool bCanChaseTarget = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|AI")
	bool bReturnToHome = true;

	/** When damaged, alert other living enemies inside this radius to attack the same player. Set to 0 to disable pack aggro. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|AI|Pack Aggro", meta = (ClampMin = "0.0"))
	float PackAggroRadius = 700.0f;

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

	UPROPERTY(Transient, Replicated)
	TObjectPtr<APawn> CurrentTarget;

	FVector HomeLocation = FVector::ZeroVector;
	UPROPERTY(Replicated)
	bool bIsReturningHome = false;

	/** Server: accumulated threat per attacker. The highest valid entry is the target. */
	TMap<TWeakObjectPtr<APawn>, float> ThreatTable;

	float DecisionElapsed = 0.0f;
	float NextAttackTime = 0.0f;
	float HitReactionEndTime = 0.0f;
	float SkillStateEndTime = 0.0f;
	int32 BasicAttacksSinceLastSkill = 0;

	UFUNCTION() void OnRep_Health();
	UFUNCTION() void OnRep_IsDead();
	UFUNCTION(NetMulticast, Unreliable) void MulticastBasicAttack(APawn* Target);
	UFUNCTION(NetMulticast, Reliable) void MulticastSkillUsed(APawn* Target);
	UFUNCTION(NetMulticast, Unreliable) void MulticastHitReaction();
	void PlayHitReactionMontage();
	void ApplyDeathPresentation(AController* Killer);
	void AddThreat(APawn* Attacker, float Amount);
	APawn* SelectTarget();
	APawn* FindNearestPlayerPawn(float MaxDistance) const;
	void SpawnLoot(AAPPlayerState* LootOwner);

	void UpdateAI();
	void Die(AController* Killer);
	void SetTarget(APawn* NewTarget);
	void AlertNearbyEnemies(APawn* Target);
	void ChaseTarget();
	void ReturnHome();
	void StopAIMovement();
	bool IsHitReactionMontagePlaying() const;
	void AttackTarget();
	void UseSkill();
	void FaceTarget();
	bool CanDamageCurrentTarget() const;
};
