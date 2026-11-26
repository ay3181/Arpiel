// Skill 05 "Paper Flower Field": buds appear at random points in a rectangle in front of the caster,
// then all bloom (explode) at once after BloomDelay seconds.

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/Gameplay/Skill/APSkillActor.h"
#include "APSkill_FlowerField.generated.h"

class UStaticMesh;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class ARPIEL_API AAPSkill_FlowerField : public AAPSkillActor
{
	GENERATED_BODY()

protected:
	/** Number of buds to place. Fewer may appear if the area is too small for MinSpacing or has no floor. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Flower", meta = (ClampMin = "1"))
	int32 FlowerCount = 6;

	/** Rectangle length along the cast direction (cm). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Flower", meta = (ClampMin = "1.0"))
	float AreaLength = 900.0f;

	/** Rectangle width, left to right (cm). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Flower", meta = (ClampMin = "1.0"))
	float AreaWidth = 500.0f;

	/** Gap between the caster and the start of the rectangle (cm). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Flower", meta = (ClampMin = "0.0"))
	float ForwardOffset = 100.0f;

	/** Minimum distance between two buds (cm). The real spacing is the larger of this and AreaRadius * SpacingRadiusRatio. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Flower", meta = (ClampMin = "0.0"))
	float MinSpacing = 120.0f;

	/**
	 * Bud spacing as a multiple of the explosion radius (AreaRadius in the table), so spacing follows the radius.
	 * 2.0 = explosions never overlap, 1.6 = only thin edge overlap, 1.0 = heavy overlap. 0 = use MinSpacing only.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Flower", meta = (ClampMin = "0.0"))
	float SpacingRadiusRatio = 1.6f;

	/** Seconds from cast to explosion. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Flower", meta = (ClampMin = "0.0"))
	float BloomDelay = 2.0f;

	/** Seconds the actor stays alive after blooming so bloom VFX can finish. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Flower", meta = (ClampMin = "0.1"))
	float LingerAfterBloom = 3.0f;

	/** Optional placeholder bud mesh placed at each point. Leave empty if OnBudSpawned handles visuals. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Flower|Visual")
	TObjectPtr<UStaticMesh> BudMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Flower|Visual")
	FVector BudMeshScale = FVector(0.5f, 0.5f, 0.5f);

	/** Blueprint: bud VFX/SFX at a point. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Flower")
	void OnBudSpawned(int32 Index, FVector Location);

	/** Blueprint: petal burst VFX/SFX at a point. NumHit = enemies hit by this flower. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Flower")
	void OnBloom(int32 Index, FVector Location, int32 NumHit);

	virtual void OnSkillStarted() override;

public:
	/** Rectangle in front of the caster, pointing at the mouse. */
	virtual void DrawAimPreview(UWorld* World, const APawn* CasterPawn, const FVector& InTargetLocation, const FAPSkillDataRow& InSkillData) const override;

private:
	/** Shared by the preview and the real cast so both use exactly the same rectangle. */
	void ComputeArea(const APawn* CasterPawn, const FVector& InTargetLocation, FVector& OutForward, FVector& OutRight, FVector& OutStart) const;

	TArray<FVector> FlowerLocations;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> BudComponents;

	void Bloom();
};
