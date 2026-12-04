#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Arpiel/Item/APItemTypes.h"
#include "PlayerCharacterData.generated.h"

class UAnimInstance;
class UAnimMontage;
class USkeletalMesh;
class UStaticMesh;
class APlayerCharacter;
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

	/** Optional story dialogue table used by this character's story scenes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|Story")
	TObjectPtr<UDataTable> StoryDialogueTable = nullptr;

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

	/** Specialty label shown in the character stats/profile panel (independent of the class name). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|UI")
	FText ClassSpecialtyDisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|UI", meta = (MultiLine = "true"))
	FText ClassDescription;

	/** Media Player source for the class demonstration panel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|UI")
	TSoftObjectPtr<UMediaSource> ClassPreviewVideo;

	/**
	 * The character's own Blueprint (e.g. BP_Chiyo). When set, the GameMode spawns this class
	 * and the Blueprint's mesh / AnimBP / weapon / emotes are used as-is
	 * (SkeletalMesh, AnimationBlueprint and Weapon* below are then ignored in game).
	 * Empty = spawn the GameMode's DefaultPawnClass and dress it from this row.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	TSoftClassPtr<APlayerCharacter> CharacterBlueprint;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	TObjectPtr<USkeletalMesh> SkeletalMesh = nullptr;

	/** Weapon shown in the character's hand in dungeons (e.g. SM_Ruler50cm). Empty = keep the Blueprint's weapon mesh. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|Weapon")
	TObjectPtr<UStaticMesh> WeaponMesh = nullptr;

	/** Socket on SkeletalMesh the weapon attaches to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|Weapon")
	FName WeaponSocketName = TEXT("RHand_Socket");

	/** Weapon offset relative to the socket (copy the Weapon component's transform from BP_Chiyo). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character|Weapon")
	FTransform WeaponRelativeTransform = FTransform::Identity;

	/** Shared Animation Blueprint; it branches internally between town and dungeon locomotion. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TSubclassOf<UAnimInstance> AnimationBlueprint;

	/** Optional title-screen AnimBP for this character's own skeleton. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation|Title Preview")
	TSubclassOf<UAnimInstance> TitleAnimationBlueprint;

	/** Looping title idle montage played while this character is selected. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation|Title Preview")
	TObjectPtr<UAnimMontage> TitleSelectMontage = nullptr;

	/** Looping title idle montage played while choosing this character's class. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation|Title Preview")
	TObjectPtr<UAnimMontage> TitleCreateMontage = nullptr;
};
