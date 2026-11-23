// Data-only skill definition. Animation/VFX are attached later; damage, mana and cooldown live here.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "Arpiel/Item/APItemTypes.h" // EAPCharacterClass
#include "APSkillData.generated.h"

class AAPSkillActor;

/** Which attack attribute a skill scales from. */
UENUM(BlueprintType)
enum class EAPSkillDamageAttribute : uint8
{
	Physical UMETA(DisplayName = "물리 (PhysicalAttack)"),
	Magic    UMETA(DisplayName = "마법 (MagicAttack)")
};

/** Which column a skill appears under in the skill book. */
UENUM(BlueprintType)
enum class EAPSkillBookCategory : uint8
{
	Active UMETA(DisplayName = "액티브"),
	Passive UMETA(DisplayName = "패시브")
};

/**
 * One player skill. Create a DataTable with this row struct (or import Reference/SkillData_Sample.csv)
 * and assign it to the PlayerState Blueprint's SkillDataTable. The row name is the skill ID.
 */
USTRUCT(BlueprintType)
struct ARPIEL_API FAPSkillDataRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	FText DisplayName;

	/** Shown when the player hovers this skill in the skill book. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|UI", meta = (MultiLine = "true"))
	FText Description;

	/** Icon used by the skill book and HUD quickslots. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|UI")
	TObjectPtr<UTexture2D> Icon = nullptr;

	/**
	 * Class that can learn/use this skill. None = common skill for every class.
	 * A player whose class is still None (not chosen yet, e.g. tests) sees every skill.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Unlock")
	EAPCharacterClass RequiredClass = EAPCharacterClass::None;

	/** The skill is visible but locked until the player reaches this level. Configure only two rows as Lv.1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Unlock", meta = (ClampMin = "1"))
	int32 RequiredLevel = 1;

	/** The skill book groups each level row into Active and Passive columns. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|UI")
	EAPSkillBookCategory BookCategory = EAPSkillBookCategory::Active;

	/** Ultimate skills use the G slot and consume UltimateGauge instead of MP. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Ultimate")
	bool bIsUltimate = false;

	/** Gauge required for an ultimate cast. 100 means a full gauge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Ultimate", meta = (ClampMin = "1.0", EditCondition = "bIsUltimate"))
	float UltimateGaugeCost = 100.0f;

	/** TOTAL damage of the skill in % of ATK (basic attack = 100). Split evenly across HitCount. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Damage", meta = (ClampMin = "0.0"))
	float DamageMultiplierPercent = 300.0f;

	/** Number of hits. Each hit rolls crit separately. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Damage", meta = (ClampMin = "1"))
	int32 HitCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Damage")
	EAPSkillDamageAttribute DamageAttribute = EAPSkillDamageAttribute::Physical;

	/**
	 * Mana cost in % of the level's base MaxMana (gear-added MaxMana is not counted, so gear = more casts).
	 * Negative = automatic: 2 + 2 * (DamageMultiplierPercent / 100).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Cost")
	float ManaCostPercent = -1.0f;

	/** Seconds. Reduced by the CooldownReduction attribute. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Cost", meta = (ClampMin = "0.0"))
	float Cooldown = 8.0f;

	/**
	 * Max cast distance (horizontal) from the player to the skill's center point.
	 * The center is the ground point under the mouse; if the mouse is farther than this, it is pulled back to this distance.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Area", meta = (ClampMin = "0.0"))
	float Range = 1200.0f;

	/** Radius of the hit area around the center point (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Area", meta = (ClampMin = "1.0"))
	float AreaRadius = 300.0f;

	/** Seconds between hits. 0 = all HitCount hits land at once. Each hit re-checks the area, so enemies that walk in get hit too. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Area", meta = (ClampMin = "0.0"))
	float HitInterval = 0.0f;

	/** Max enemies hit per hit (closest to the center first). 0 = unlimited. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Area", meta = (ClampMin = "0"))
	int32 MaxTargets = 0;

	/**
	 * Optional. When set, casting spawns this actor (a Blueprint child of AAPSkillActor) and the actor runs the skill.
	 * When empty, the skill uses the generic circle-area hit (Range / AreaRadius / HitCount / HitInterval).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Actor")
	TSubclassOf<AAPSkillActor> SkillActorClass;
};
