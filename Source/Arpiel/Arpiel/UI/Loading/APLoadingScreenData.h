#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "APLoadingScreenData.generated.h"

class UTexture2D;

/** One complete loading-screen entry: background art, title, and its matching description. */
USTRUCT(BlueprintType)
struct FAPLoadingScreenDataRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading Screen")
	TSoftObjectPtr<UTexture2D> Background;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading Screen")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading Screen", meta = (MultiLine = "true"))
	FText Description;
};
