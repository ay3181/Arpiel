// Skill 09 (Ultimate) "A Thousand Paper Planes".
// 1) Intro (IntroDuration): camera blends to a close-up from the caster's right side while the caster blows
//    on the paper plane (montage = Blueprint OnIntroStarted). The caster is locked (and optionally invulnerable).
//    The game is NOT paused (multiplayer) and only the caster's own view changes.
// 2) Sweep: camera returns. A big flat box travels from behind the caster toward the mouse direction.
//    Every HitInterval, enemies overlapping the box take one hit (timer + overlap query, not BeginOverlap).
//    The many paper planes are Niagara on SweepRoot (visual only, attach it in the Blueprint).
// 3) Finisher: a giant paper plane flies onto the most crowded enemy and explodes = one hit worth
//    FinalStrikeHitWeight normal hits on everything inside FinalStrikeRadius.
// Damage budget: sweep ticks = HitCount - FinalStrikeHitWeight, so an enemy that is in the box on every tick
// and in the explosion takes exactly DamageMultiplierPercent.

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/Gameplay/Skill/APSkillActor.h"
#include "APSkill_ThousandPlanes.generated.h"

class AEnemyBase;
class UCameraComponent;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EAPThousandPlanesPhase : uint8
{
	None,
	Intro,
	Sweep,
	FinalFlight,
	Done
};

UCLASS(Blueprintable)
class ARPIEL_API AAPSkill_ThousandPlanes : public AAPSkillActor
{
	GENERATED_BODY()

public:
	AAPSkill_ThousandPlanes();

	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Swept rectangle from the caster toward the mouse. */
	virtual void DrawAimPreview(UWorld* World, const APawn* CasterPawn, const FVector& InTargetLocation, const FAPSkillDataRow& InSkillData) const override;

protected:
	// ---- 1) Intro ----

	/** Close-up camera. Placed at runtime from CloseUpOffset; tweak FOV etc. in the Blueprint. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ultimate|Intro")
	TObjectPtr<UCameraComponent> CloseUpCamera;

	/** Close-up length (s). 0 = skip the intro. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ultimate|Intro", meta = (ClampMin = "0.0"))
	float IntroDuration = 2.0f;

	/** Camera position relative to the caster: X = forward, Y = right, Z = up (cm). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ultimate|Intro")
	FVector CloseUpOffset = FVector(120.0f, 110.0f, 60.0f);

	/** The camera looks at this height above the caster's actor location (face). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ultimate|Intro")
	float CloseUpLookAtHeight = 60.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ultimate|Intro", meta = (ClampMin = "0.0"))
	float BlendInTime = 0.25f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ultimate|Intro", meta = (ClampMin = "0.0"))
	float BlendOutTime = 0.35f;

	/** Caster takes no damage during the intro (design [미정] -> default on, easy to turn off). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ultimate|Intro")
	bool bInvulnerableDuringIntro = true;

	// ---- 2) Sweep ----

	/** Box depth along the sweep direction (cm). Bigger = each enemy stays inside for more ticks. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ultimate|Sweep", meta = (ClampMin = "1.0"))
	float SweepDepth = 700.0f;

	/** Box half height (cm). Width comes from the DataTable: AreaRadius = half width. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ultimate|Sweep", meta = (ClampMin = "1.0"))
	float SweepHalfHeight = 150.0f;

	/** The box starts this far behind the caster (cm) and ends DataTable Range in front of them. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ultimate|Sweep", meta = (ClampMin = "0.0"))
	float SweepStartBehind = 300.0f;

	// ---- 3) Finisher ----

	/** The finisher counts as this many normal hits (out of the DataTable HitCount). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ultimate|Finisher", meta = (ClampMin = "1"))
	int32 FinalStrikeHitWeight = 6;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ultimate|Finisher", meta = (ClampMin = "1.0"))
	float FinalStrikeRadius = 450.0f;

	/** Flight time of the giant plane to the target (s). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ultimate|Finisher", meta = (ClampMin = "0.05"))
	float FinalFlightTime = 0.6f;

	/** The giant plane starts this far behind the target along the sweep direction, and this high (cm). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ultimate|Finisher", meta = (ClampMin = "0.0"))
	float FinalApproachDistance = 1200.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ultimate|Finisher", meta = (ClampMin = "0.0"))
	float FinalApproachHeight = 900.0f;

	/** Seconds the actor stays after the explosion so VFX can finish. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ultimate|Finisher", meta = (ClampMin = "0.1"))
	float LingerAfterExplosion = 2.0f;

	// ---- Visual anchors (attach Niagara / meshes in the Blueprint) ----

	/** Moves with the sweep box (center of the box, facing the sweep direction). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ultimate|Visual")
	TObjectPtr<USceneComponent> SweepRoot;

	/** Moves with the giant finisher plane (facing its flight direction). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ultimate|Visual")
	TObjectPtr<USceneComponent> FinalPlaneRoot;

	/** Optional placeholder mesh for the giant plane. Its +X should point forward. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ultimate|Visual")
	TObjectPtr<UStaticMesh> FinalPlaneMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ultimate|Visual")
	FVector FinalPlaneMeshScale = FVector(3.0f, 3.0f, 3.0f);

	// ---- Blueprint events ----

	/** Play the "blow on the plane" montage here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Ultimate")
	void OnIntroStarted(APawn* CasterPawn);

	/** Start the paper-plane Niagara on SweepRoot here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Ultimate")
	void OnSweepStarted(FVector Direction, float Duration);

	UFUNCTION(BlueprintImplementableEvent, Category = "Ultimate")
	void OnSweepTick(int32 TickIndex, int32 NumHit);

	UFUNCTION(BlueprintImplementableEvent, Category = "Ultimate")
	void OnFinalPlaneLaunched(FVector From, FVector To);

	/** Paper-fragment explosion here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Ultimate")
	void OnFinalExplosion(FVector Location, int32 NumHit);

	UFUNCTION(BlueprintPure, Category = "Ultimate")
	EAPThousandPlanesPhase GetPhase() const { return Phase; }

	virtual void OnSkillStarted() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> FinalPlaneMeshComponent;

	EAPThousandPlanesPhase Phase = EAPThousandPlanesPhase::None;
	float PhaseElapsed = 0.0f;

	FVector SweepDirection = FVector::ForwardVector;
	FVector SweepStart = FVector::ZeroVector;
	FVector SweepEnd = FVector::ZeroVector;
	float SweepDuration = 0.0f;
	int32 SweepTicksTotal = 0;
	int32 SweepTicksDone = 0;
	FTimerHandle SweepTimerHandle;

	/** Enemies hit at least once by the sweep (finisher target candidates). */
	TArray<TWeakObjectPtr<AEnemyBase>> SweptEnemies;

	TWeakObjectPtr<AEnemyBase> FinalTargetEnemy;
	FVector FinalFrom = FVector::ZeroVector;
	FVector FinalTo = FVector::ZeroVector;

	bool bCameraSwitched = false;
	bool bCasterLocked = false;

	APlayerController* GetCasterLocalController() const;
	void ComputeSweepPath(const APawn* CasterPawn, const FVector& InTargetLocation, float Range, FVector& OutDirection, FVector& OutStart, FVector& OutEnd) const;

	void StartIntro();
	void EndIntro();
	void StartSweep();
	void SweepTick();
	void StartFinalFlight();
	void Explode();
	void RestoreCasterState();

	/** Living enemies overlapping the sweep box right now. */
	TArray<AEnemyBase*> FindEnemiesInSweepBox() const;
	FVector PickFinalTargetLocation();
};
