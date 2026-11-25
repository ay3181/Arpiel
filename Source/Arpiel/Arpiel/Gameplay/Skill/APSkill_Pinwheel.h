// Skill 03 "Spinning Pinwheel": a big paper pinwheel is planted at the mouse point. While it spins it
// - hits every enemy inside AreaRadius every HitInterval, HitCount times in total (DataTable),
// - pulls enemies inside AreaRadius toward its center every frame (giant enemies are only damaged).
// Pulling moves the enemy directly (sweep on) because RadialForce does not affect characters.
// Damage uses a timer + overlap query each tick, not BeginOverlap (design doc 0. implementation notes).

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/Gameplay/Skill/APSkillActor.h"
#include "APSkill_Pinwheel.generated.h"

class AEnemyBase;
class UStaticMesh;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class ARPIEL_API AAPSkill_Pinwheel : public AAPSkillActor
{
	GENERATED_BODY()

public:
	AAPSkill_Pinwheel();

	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Pull speed toward the center (cm/s). 0 = no pull. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pinwheel", meta = (ClampMin = "0.0"))
	float PullSpeed = 250.0f;

	/** Enemies closer than this to the center are not pulled further (stops them piling up and jittering). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pinwheel", meta = (ClampMin = "0.0"))
	float PullStopDistance = 80.0f;

	/** Seconds between the cast and the first damage tick (planting animation). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pinwheel", meta = (ClampMin = "0.0"))
	float FirstHitDelay = 0.2f;

	/** Seconds the actor stays after the last tick so VFX can fade. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pinwheel", meta = (ClampMin = "0.1"))
	float LingerAfterEnd = 1.0f;

	/** Optional placeholder mesh, spun around Z. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pinwheel|Visual")
	TObjectPtr<UStaticMesh> PinwheelMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pinwheel|Visual")
	FVector PinwheelMeshScale = FVector(1.0f, 1.0f, 1.0f);

	/** Spin speed of the placeholder mesh (deg/s). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pinwheel|Visual")
	float SpinDegreesPerSecond = 540.0f;

	/** Blueprint: one damage tick. TickIndex 0-based. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Pinwheel")
	void OnPinwheelTick(int32 TickIndex, int32 NumHit);

	/** Blueprint: the pinwheel stopped spinning. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Pinwheel")
	void OnPinwheelEnded();

	/** Total spinning time = FirstHitDelay + HitInterval x (HitCount - 1). */
	UFUNCTION(BlueprintPure, Category = "Pinwheel")
	float GetSpinDuration() const;

	virtual void OnSkillStarted() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> PinwheelMeshComponent;

	FTimerHandle DamageTimerHandle;
	int32 TicksDone = 0;
	bool bSpinning = false;

	void DamageTick();
	void PullEnemies(float DeltaSeconds);
	void EndSpin();
};
