// Skill 01 "Paper Crane's Greeting": one paper crane that homes in on an enemy and hits it once.
// - Enemy under the mouse at cast time -> that enemy. Otherwise a random living enemy.
// - Target dies mid-flight -> retarget a random living enemy.
// - No enemy at all (at cast or mid-flight) -> circles the caster for FizzleTime, then vanishes
//   and refunds half the mana + halves the cooldown.

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/Gameplay/Skill/APSkillActor.h"
#include "APSkill_PaperCrane.generated.h"

class AEnemyBase;
class UStaticMesh;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class ARPIEL_API AAPSkill_PaperCrane : public AAPSkillActor
{
	GENERATED_BODY()

public:
	AAPSkill_PaperCrane();

	virtual void Tick(float DeltaSeconds) override;

	/** Highlights the enemy under the mouse (nothing if there is none). */
	virtual void DrawAimPreview(UWorld* World, const APawn* CasterPawn, const FVector& InTargetLocation, const FAPSkillDataRow& InSkillData) const override;

protected:
	/** Flight speed (cm/s). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crane", meta = (ClampMin = "1.0"))
	float FlightSpeed = 1400.0f;

	/** How fast the crane can turn (degrees/s). Lower = wider, softer curves. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crane", meta = (ClampMin = "1.0"))
	float TurnRateDegrees = 540.0f;

	/** Extra distance added to the target's capsule radius to count as a hit (cm). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crane", meta = (ClampMin = "0.0"))
	float HitRadius = 40.0f;

	/** Random-target search radius around the caster (cm). 0 = whole level. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crane", meta = (ClampMin = "0.0"))
	float AutoTargetRadius = 3000.0f;

	/** Safety: the crane gives up (fizzles) after flying this long (s). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crane", meta = (ClampMin = "0.5"))
	float MaxFlightTime = 8.0f;

	/** Launch height above the caster's actor location (cm). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crane", meta = (ClampMin = "0.0"))
	float LaunchHeight = 60.0f;

	/** No enemy: seconds spent circling the caster before vanishing. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crane|Fizzle", meta = (ClampMin = "0.0"))
	float FizzleTime = 2.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crane|Fizzle", meta = (ClampMin = "0.0"))
	float FizzleOrbitRadius = 120.0f;

	/** No enemy: fraction of the mana cost given back / fraction of the cooldown kept. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crane|Fizzle", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FizzleManaRefundRatio = 0.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crane|Fizzle", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FizzleCooldownRatio = 0.5f;

	/** Optional placeholder mesh. Its +X should point forward (the actor faces its flight direction). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crane|Visual")
	TObjectPtr<UStaticMesh> CraneMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crane|Visual")
	FVector CraneMeshScale = FVector(0.3f, 0.3f, 0.3f);

	/** Blueprint: feather-paper burst at the hit point. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Crane")
	void OnCraneHit(AEnemyBase* Enemy, FVector HitLocation, float Damage);

	/** Blueprint: no enemy found, crane starts circling the caster. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Crane")
	void OnCraneFizzleStarted();

	/** Blueprint: called right before the fizzling crane disappears. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Crane")
	void OnCraneVanished();

	UFUNCTION(BlueprintPure, Category = "Crane")
	AEnemyBase* GetCurrentTarget() const { return CurrentTarget.Get(); }

	virtual void OnSkillStarted() override;
	/** The crane's homing/random retargeting is decided by the server; clients follow its replicated movement. */
	virtual bool SimulatesOnClients() const override { return false; }
	virtual void OnSkillStartedCosmetic() override;

	UFUNCTION(NetMulticast, Reliable) void MulticastCraneHit(AEnemyBase* Enemy, FVector_NetQuantize HitLocation, float Damage);
	UFUNCTION(NetMulticast, Reliable) void MulticastCraneFizzleStarted();
	UFUNCTION(NetMulticast, Reliable) void MulticastCraneVanished();
	void CreateCraneMesh();

private:
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> CraneMeshComponent;

	TWeakObjectPtr<AEnemyBase> CurrentTarget;
	FVector Velocity = FVector::ZeroVector;
	float FlightElapsed = 0.0f;

	bool bFizzling = false;
	bool bFinished = false;
	float FizzleElapsed = 0.0f;
	float FizzleAngle = 0.0f;
	FVector FizzleCenter = FVector::ZeroVector;

	/** Enemy under the caster's mouse cursor right now, or null. */
	static AEnemyBase* GetEnemyUnderCursor(const APawn* CasterPawn);

	/** Random living enemy (within AutoTargetRadius of the caster). */
	AEnemyBase* PickRandomEnemy() const;

	static bool IsValidTarget(const AEnemyBase* Enemy);

	void TickHoming(float DeltaSeconds);
	void TickFizzle(float DeltaSeconds);
	void StartFizzle();
	void FinishFizzle();
	void HitTarget(AEnemyBase* Enemy);
};
