#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Arpiel/UI/Story/APMiniDialogueWidget.h"
#include "Arpiel/UI/Story/APStoryDialogueData.h"
#include "APMiniDialogueData.generated.h"

/** NPC state retained while compact notifications walk sparse story-dialogue rows. */
USTRUCT(BlueprintType)
struct FAPMiniDialogueRuntimeState
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mini Dialogue")
	FName CurrentNpcCharacterId;
};

/** Helpers for using the existing story-character and story-dialogue tables with UAPMiniDialogueWidget. */
UCLASS()
class ARPIEL_API UAPMiniDialogueDataLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Mini Dialogue", meta = (WorldContext = "WorldContextObject", DefaultToSelf = "WorldContextObject"))
	static void ResetDialogueState(FAPMiniDialogueRuntimeState& OutState);

	/** Resolves a story row into only its current NPC name and dialogue text, without loading art or player data. */
	UFUNCTION(BlueprintCallable, Category = "Mini Dialogue", meta = (WorldContext = "WorldContextObject", DefaultToSelf = "WorldContextObject"))
	static bool ResolveStoryDialogueRow(UObject* WorldContextObject, const FAPStoryDialogueRow& DialogueRow, const UDataTable* CharacterTable, UPARAM(ref) FAPMiniDialogueRuntimeState& InOutState, FAPMiniDialogueViewData& OutViewData);

	/** Finds an existing FAPStoryDialogueRow by name and resolves it for the minimal widget. */
	UFUNCTION(BlueprintCallable, Category = "Mini Dialogue")
	static bool ResolveStoryDialogueTableRow(UObject* WorldContextObject, const UDataTable* StoryDialogueTable, FName RowName, const UDataTable* CharacterTable, UPARAM(ref) FAPMiniDialogueRuntimeState& InOutState, FAPMiniDialogueViewData& OutViewData);
};
