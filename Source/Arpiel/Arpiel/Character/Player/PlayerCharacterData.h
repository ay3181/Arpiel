#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "PlayerCharacterData.generated.h"

class UAnimInstance;
class USkeletalMesh;

/** A selectable player-character model and its shared Animation Blueprint. */
USTRUCT(BlueprintType)
struct ARPIEL_API FPlayerCharacterDataRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Unique row/model identifier, for example "Lucy". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	FName ModelName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	TObjectPtr<USkeletalMesh> SkeletalMesh = nullptr;

	/** Shared Animation Blueprint; it branches internally between town and dungeon locomotion. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TSubclassOf<UAnimInstance> AnimationBlueprint;
};
