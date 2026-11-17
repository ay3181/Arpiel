#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Arpiel/Gameplay/APProgression.h"
#include "APEquipmentEnhancementRow.generated.h"

/**
 * One enhancement step (+0 ~ +12). Import Reference/ItemDataTables/DT_EquipmentEnhancement.csv with this row
 * structure, then assign the table in Project Settings > Game > Arpiel Progression > Equipment Enhancement Table.
 * The row for level N describes reaching +N: the gem used for +2 -> +3 is the +3 row's RequiredGemGrade.
 */
USTRUCT(BlueprintType)
struct ARPIEL_API FAPEquipmentEnhancementRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enhancement", meta = (ClampMin = "0", ClampMax = "12"))
	int32 EnhancementLevel = 0;

	/** Displayed grade at this level (하급 +0~2 / 중급 +3~5 / 상급 +6~8 / 최상급 +9~12). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enhancement")
	EAPEquipmentTier Tier = EAPEquipmentTier::Basic;

	/** Multiplier applied to the item's +0 stats. 1.0 at +0. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enhancement", meta = (ClampMin = "0.0"))
	float StatMultiplier = 1.0f;

	/** StatMultiplier minus the previous level's. Reference only. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enhancement")
	float IncreaseFromPrev = 0.0f;

	/** Gem consumed to reach this level. Ignored on the +0 row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enhancement")
	EAPEnhancementGemGrade RequiredGemGrade = EAPEnhancementGemGrade::Lower;

	/** Gems consumed to reach this level. 0 on the +0 row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enhancement", meta = (ClampMin = "0"))
	int32 GemCount = 1;
};
