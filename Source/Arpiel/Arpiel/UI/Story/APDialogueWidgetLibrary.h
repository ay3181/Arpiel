#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Arpiel/UI/Story/APMiniDialogueWidget.h"
#include "Arpiel/UI/Story/APQuestDialogueWidget.h"
#include "APDialogueWidgetLibrary.generated.h"

/** Blueprint entry points for opening the compact dialogue widgets. */
UCLASS()
class ARPIEL_API UAPDialogueWidgetLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Pushes a quest dialogue widget and immediately supplies its presentation data. */
	UFUNCTION(BlueprintCallable, Category = "Quest Dialogue", meta = (WorldContext = "WorldContextObject", DefaultToSelf = "WorldContextObject"))
	static UAPQuestDialogueWidget* StartQuestDialogue(UObject* WorldContextObject, TSubclassOf<UAPQuestDialogueWidget> WidgetClass, const FAPQuestDialogueViewData& ViewData, int32 ZOrder = 10);

	/** Pushes a minimal dialogue widget and immediately supplies its presentation data. */
	UFUNCTION(BlueprintCallable, Category = "Mini Dialogue", meta = (WorldContext = "WorldContextObject", DefaultToSelf = "WorldContextObject"))
	static UAPMiniDialogueWidget* StartMiniDialogue(UObject* WorldContextObject, TSubclassOf<UAPMiniDialogueWidget> WidgetClass, const FAPMiniDialogueViewData& ViewData, int32 ZOrder = 10);
};
