// Base class for skills that need their own world logic (summons, delayed explosions, projectiles...).
// The controller spawns a Blueprint child of this class after TryCommitSkill succeeds, then calls InitSkill.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Arpiel/Gameplay/APSkillData.h"
#include "APSkillActor.generated.h"

class AAPPlayerState;
class AEnemyBase;

UCLASS(Abstract, Blueprintable)
class ARPIEL_API AAPSkillActor : public AActor
{
	GENERATED_BODY()

public:
	AAPSkillActor();

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/**
	 * Server: called once by the controller right after the skill was committed (mana/cooldown already spent).
	 * The cast info replicates; every client then runs the same skill logic locally for visuals,
	 * while damage, pulls, mana and refunds only happen on the server (see HasAuthority checks).
	 * InTargetActor: enemy under the caster's cursor (homing skills), may be null.
	 */
	void InitSkill(FName InSkillId, AAPPlayerState* InCaster, const FVector& InTargetLocation, AActor* InTargetActor = nullptr);

	/**
	 * Draws the aiming preview for one frame while the player is choosing where to cast.
	 * Called on the class default object (no spawned instance), so it may only read default properties.
	 * Default: max range circle around the caster + AreaRadius circle at the target. Override for other shapes.
	 */
	virtual void DrawAimPreview(UWorld* World, const APawn* CasterPawn, const FVector& InTargetLocation, const FAPSkillDataRow& InSkillData) const;

	/**
	 * Giant enemies (actor tag "Size.Giant") can't be pulled or pushed (design doc 0. common rules).
	 * Put the tag in the enemy Blueprint's Actor > Tags. Anything without it counts as small.
	 */
	UFUNCTION(BlueprintPure, Category = "Skill")
	static bool IsGiantEnemy(const AActor* Enemy);

	/** Actor tag that marks a giant enemy. */
	static const FName GiantSizeTag;

	/** Horizontal direction caster -> InTargetLocation (caster forward if they overlap). */
	static FVector GetCastDirection2D(const APawn* CasterPawn, const FVector& InTargetLocation);

protected:
	/** Override in C++ children to start the skill. SkillId / SkillData / Caster / TargetLocation are valid here. Runs on server and clients. */
	virtual void OnSkillStarted() {}

	/**
	 * False: clients do not run OnSkillStarted/Tick logic, they only follow the server (replicated movement)
	 * and call OnSkillStartedCosmetic. Use for skills whose decisions are random/target dependent.
	 */
	virtual bool SimulatesOnClients() const { return true; }
	/** Client-only setup for non-simulating skills (meshes etc.). */
	virtual void OnSkillStartedCosmetic() {}

	/** True on clients running a visual copy of the skill. */
	bool IsCosmeticCopy() const { return !HasAuthority(); }
	/** Random numbers that match on the server and every client (seeded from the replicated cast info). */
	FRandomStream RandomStream;
	/** Enemy that was under the caster's cursor when the skill was cast (may be null). */
	UPROPERTY(Replicated, VisibleInstanceOnly, BlueprintReadOnly, Category = "Skill")
	TObjectPtr<AActor> TargetActor;

	/** Blueprint hook fired right after OnSkillStarted (sounds, cast VFX...). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Skill")
	void ReceiveSkillStarted();

	/** One skill hit on every living enemy within Radius of Center (closest first, MaxTargets 0 = all). Returns the number hit. */
	UFUNCTION(BlueprintCallable, Category = "Skill")
	int32 HitEnemiesInRadius(const FVector& Center, float Radius, int32 MaxTargets = 0);

	/** Living enemies within Radius of Center (vertical cylinder test), closest first. MaxTargets 0 = all. */
	TArray<AEnemyBase*> FindEnemiesInRadius(const FVector& Center, float Radius, int32 MaxTargets = 0) const;

	/**
	 * One skill hit (SkillData damage / HitCount, crit rolled) on a single enemy. Returns damage dealt.
	 * HitScale multiplies this one hit (e.g. the ultimate's finisher = several hits worth).
	 */
	UFUNCTION(BlueprintCallable, Category = "Skill")
	float HitEnemy(AEnemyBase* Enemy, float HitScale = 1.0f);

	/** Moves the point onto the floor (same ground channel as click-to-move). False if no floor was found. */
	bool SnapToGround(FVector& InOutLocation) const;

	UFUNCTION(BlueprintPure, Category = "Skill")
	APawn* GetCasterPawn() const;

	/** Draw debug shapes (area, hit circles). Turn off once the VFX are in. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skill|Debug")
	bool bDrawDebug = true;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_CastInfo, Category = "Skill")
	FName SkillId;

	/** Ground point under the mouse at cast time (already clamped to the skill's Range). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Replicated, Category = "Skill")
	FVector TargetLocation = FVector::ZeroVector;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Skill")
	FAPSkillDataRow SkillData;

	TWeakObjectPtr<AAPPlayerState> Caster;

private:
	UPROPERTY(ReplicatedUsing = OnRep_CastInfo)
	TObjectPtr<AAPPlayerState> ReplicatedCaster;

	UPROPERTY(Replicated)
	int32 RandomSeed = 0;

	bool bSkillStarted = false;
	bool bLocalBeginPlayDone = false;

	UFUNCTION()
	void OnRep_CastInfo();
	/** Client: starts the local copy once SkillId and the caster are both known. */
	void TryStartFromReplication();
	void StartSkill();
};
