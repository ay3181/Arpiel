// Town bus stops (town map warps). Row name = stop id = AAPTownBus::StopId.
// Table: Project Settings > Arpiel MMO > Town Travel > Town Stop Table.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "APTownTypes.generated.h"

class UTexture2D;
class UWorld;

USTRUCT(BlueprintType)
struct ARPIEL_API FAPTownStopRow : public FTableRowBase
{
	GENERATED_BODY()

	/** "중앙 광장" */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Town")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Town", meta = (MultiLine = true))
	FText Description;

	/** Map that has the AAPTownBus with this StopId. Empty = the current map. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Town")
	TSoftObjectPtr<UWorld> Map;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Town", meta = (ClampMin = "1"))
	int32 RequiredLevel = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Town")
	TSoftObjectPtr<UTexture2D> Thumbnail;

	/** Order on the map list (lower first). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Town")
	int32 SortOrder = 0;
};

/** What the town map shows for one stop. */
USTRUCT(BlueprintType)
struct ARPIEL_API FAPTownStopInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Town") FName StopId;
	UPROPERTY(BlueprintReadOnly, Category = "Town") FAPTownStopRow Row;
	/** Reached on foot at least once. */
	UPROPERTY(BlueprintReadOnly, Category = "Town") bool bUnlocked = false;
	/** The bus the map was opened from. */
	UPROPERTY(BlueprintReadOnly, Category = "Town") bool bCurrent = false;
};

UCLASS()
class ARPIEL_API UAPTownLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Town")
	static bool GetTownStopRow(FName StopId, FAPTownStopRow& OutRow);

	/** Every stop of the table, ordered by SortOrder. */
	UFUNCTION(BlueprintPure, Category = "Town")
	static TArray<FName> GetAllTownStopIds();

	static const FAPTownStopRow* FindTownStopRow(FName StopId);
};
