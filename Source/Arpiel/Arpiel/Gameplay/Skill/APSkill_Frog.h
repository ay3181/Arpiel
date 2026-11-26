// Skill 02 "Hop-Hop Frog": a paper frog jumps to the mouse point and makes a shockwave on landing.
// - Jumps = living enemies inside AreaRadius of the mouse point at cast time (max MaxJumps). No enemy = 1 jump.
// - Jump 1 lands on the mouse point. Each next jump hops onto the nearest enemy it hasn't landed on yet
//   (within ChainSearchRadius of the mouse point); if there is none it lands on the mouse point again.
// - Each landing = one skill hit (DamageMultiplierPercent / HitCount) on every enemy inside AreaRadius.
// - Mana: the DataTable cost is the base cost (paid at commit). Every jump after the first costs
//   ExtraJumpManaRatio x base cost more, paid at cast time. Not enough mana = only as many jumps as affordable.

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/Gameplay/Skill/APSkillActor.h"
#include "APSkill_Frog.generated.h"

class AEnemyBase;
class UStaticMesh;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class ARPIEL_API AAPSkill_Frog : public AAPSkillActor
{
	GENERATED_BODY()

public:
	AAPSkill_Frog();

	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Max jumps (design: 3). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Frog", meta = (ClampMin = "1"))
	int32 MaxJumps = 3;

	/** Extra mana per jump after the first, as a ratio of the DataTable (base) mana cost. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Frog", meta = (ClampMin = "0.0"))
	float ExtraJumpManaRatio = 0.5f;

	/** Air time of one jump (s). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Frog", meta = (ClampMin = "0.05"))
	float JumpDuration = 0.45f;

	/** Arc height of one jump (cm). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Frog", meta = (ClampMin = "0.0"))
	float JumpHeight = 220.0f;

	/**
	 * Pause on the ground after a landing before the next jump (s). Negative = use the DataTable HitInterval.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Frog")
	float LandingPause = -1.0f;

	/** Chained jumps look for enemies within this distance of the mouse point (cm). 0 = AreaRadius x 2. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Frog", meta = (ClampMin = "0.0"))
	float ChainSearchRadius = 0.0f;

	/** Seconds the actor stays after the last landing so VFX can finish. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Frog", meta = (ClampMin = "0.1"))
	float LingerAfterLastLanding = 1.0f;

	/** Optional placeholder mesh. Its +X should point forward. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Frog|Visual")
	TObjectPtr<UStaticMesh> FrogMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Frog|Visual")
	FVector FrogMeshScale = FVector(0.5f, 0.5f, 0.5f);

	/** Blueprint: a jump starts (JumpIndex 0-based, TotalJumps decided at cast). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Frog")
	void OnFrogJump(int32 InJumpIndex, int32 InTotalJumps, FVector From, FVector To);

	/** Blueprint: round paper shockwave at the landing point. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Frog")
	void OnFrogLanded(int32 InJumpIndex, FVector Location, int32 NumHit);

	/** Blueprint: the last landing is done, the frog disappears. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Frog")
	void OnFrogVanished();

	UFUNCTION(BlueprintPure, Category = "Frog")
	int32 GetTotalJumps() const { return TotalJumps; }

	virtual void OnSkillStarted() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> FrogMeshComponent;

	int32 TotalJumps = 1;

	/** Jumps the server could pay for (extra mana), sent to clients with the cast. */
	UPROPERTY(Replicated)
	int32 ReplicatedTotalJumps = 1;
	int32 JumpIndex = 0;

	bool bInAir = false;
	bool bFinished = false;
	float StateElapsed = 0.0f;
	FVector JumpFrom = FVector::ZeroVector;
	FVector JumpTo = FVector::ZeroVector;

	/** Enemies already used as a landing spot, so chained jumps spread over the group. */
	TArray<TWeakObjectPtr<AEnemyBase>> LandedOn;

	/** Spends extra mana for jumps 2..N and returns how many jumps were paid for (>= 1). */
	int32 PayForJumps(int32 WantedJumps);

	FVector PickNextLanding();
	void StartJump(const FVector& To);
	void Land();
	void Finish();
};
