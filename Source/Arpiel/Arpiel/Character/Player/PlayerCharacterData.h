#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Arpiel/Item/APItemTypes.h"
#include "PlayerCharacterData.generated.h"

class UAnimInstance;
class USkeletalMesh;
class UTexture2D;
class UMediaSource;

/**
 * One selectable player character and their level-one base combat stats.
 * The Initial* values are divided by the shared Lv1 curve (HP 640 / MP 300 / ATK 120 / DEF 49)
 * and that ratio is applied at every level, so a character keeps its identity while growing on the curve.
 *
 * Create the table with this row type and use the row name as the stable
 * character identifier.  The explicit ModelName remains for UI/debug display
 * and preserves compatibility with the existing character-selection flow.
 */
USTRUCT(BlueprintType)
struct ARPIEL_API FPlayerCharacterDataRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Unique row/model identifier, for example "Lucy". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	FName ModelName;

	/** Character job/class used for equipment restrictions and combat behavior. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	EAPCharacterClass CharacterClass = EAPCharacterClass::None;

	/** Fixed school year for this character class. Zero means unspecified. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|UI", meta = (ClampMin = "0", ClampMax = "3"))
	int32 CharacterGrade = 0;

	/** Primary attack attribute for this character. Set this to Physical or Magic. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	EAPEquipmentAttackType PrimaryAttackType = EAPEquipmentAttackType::Physical;

	/** Starting maximum and current HP at level 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "1.0"))
	float InitialHealth = 640.0f;

	/** Starting maximum and current MP at level 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0.0"))
	float InitialMana = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0.0"))
	float InitialPhysicalAttack = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0.0"))
	float InitialMagicAttack = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0.0"))
	float InitialDefense = 49.0f;

	/** Profile image shown by the character window. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|UI")
	TSoftObjectPtr<UTexture2D> Portrait;

	/** ID photo used by both character selection and recruitment. Falls back to Portrait. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|UI")
	TSoftObjectPtr<UTexture2D> CertificatePortrait;

	/** Head shot (party frames on the game screen, small profile icons). Falls back to Portrait. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|UI")
	TSoftObjectPtr<UTexture2D> HeadPortrait;

	/** Class weapon picture used as the class icon (user list, friends, guild members). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|UI")
	TSoftObjectPtr<UTexture2D> WeaponIcon;

	/** Fill / background picture of this class's ultimate gauge progress bar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|UI")
	TSoftObjectPtr<UTexture2D> UltimateGaugeImage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|UI")
	FText ClassDisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|UI", meta = (MultiLine = "true"))
	FText ClassDescription;

	/** Media Player source for the class demonstration panel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|UI")
	TSoftObjectPtr<UMediaSource> ClassPreviewVideo;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	TObjectPtr<USkeletalMesh> SkeletalMesh = nullptr;

	/** Shared Animation Blueprint; it branches internally between town and dungeon locomotion. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TSubclassOf<UAnimInstance> AnimationBlueprint;
};
