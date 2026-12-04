#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Arpiel/UI/Story/APQuestDialogueWidget.h"
#include "Arpiel/UI/Story/APNPCDialogueData.h"
#include "Arpiel/UI/Story/APStoryDialogueData.h"
#include "APQuestDialogueData.generated.h"

/** Which scene of a quest a DT_QuestDialogue row belongs to. */
UENUM(BlueprintType)
enum class EAPQuestDialoguePhase : uint8
{
	/** "부탁" lines. For main quests: the final lines shown after the story script. */
	Offer,
	/** "보고" lines (sub quests). The conversation ends after the last one. */
	Report
};

/**
 * Row format for the quest offer/report dialogue Data Table (DT_QuestDialogue).
 * Rows with the same QuestId + Phase play in Order. Blank NPC state values keep their prior values
 * (blank NpcCharacterId on the first row = the NPC being talked to).
 */
USTRUCT(BlueprintType)
struct FAPQuestDialogueRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Dialogue")
	FName QuestId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Dialogue")
	EAPQuestDialoguePhase Phase = EAPQuestDialoguePhase::Offer;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Dialogue")
	int32 Order = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Dialogue|State")
	FName NpcCharacterId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Dialogue|State")
	FName NpcExpressionId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Dialogue", meta = (MultiLine = "true"))
	FText DialogueText;

	/**
	 * Offer rows: the line that shows the choices (sub = Accept/Decline, main = Accept only).
	 * Rows after it are not shown. If no row sets it, a Title + Description prompt is added at the end.
	 * Ignored on Report rows.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Dialogue|Choice")
	bool bShowQuestChoices = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Dialogue")
	FName EventId;
};

/** Retained NPC state while a controller walks either quest or story rows in the compact UI. */
USTRUCT(BlueprintType)
struct FAPQuestDialogueRuntimeState
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quest Dialogue")
	FName CurrentNpcCharacterId;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quest Dialogue")
	FName CurrentNpcExpressionId;
};

/** Resolves quest rows and existing FAPStoryDialogueRow rows into NPC-only view data. */
UCLASS()
class ARPIEL_API UAPQuestDialogueDataLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Quest Dialogue")
	static void ResetDialogueState(FAPQuestDialogueRuntimeState& OutState);

	UFUNCTION(BlueprintCallable, Category = "Quest Dialogue", meta = (DisplayName = "Resolve Quest Dialogue Row", WorldContext = "WorldContextObject", DefaultToSelf = "WorldContextObject"))
	static bool ResolveQuestDialogueRow(UObject* WorldContextObject, const FAPQuestDialogueRow& DialogueRow, const UDataTable* CharacterTable, UPARAM(ref) FAPQuestDialogueRuntimeState& InOutState, FAPQuestDialogueViewData& OutViewData);

	UFUNCTION(BlueprintCallable, Category = "Quest Dialogue", meta = (DisplayName = "Resolve NPC Dialogue Row", WorldContext = "WorldContextObject", DefaultToSelf = "WorldContextObject"))
	static bool ResolveNPCDialogueRow(UObject* WorldContextObject, const FAPNPCDialogueRow& DialogueRow, const UDataTable* CharacterTable, UPARAM(ref) FAPQuestDialogueRuntimeState& InOutState, FAPQuestDialogueViewData& OutViewData);

	/** Uses the existing two-person story-row schema, but only resolves its NPC presentation fields. */
	UFUNCTION(BlueprintCallable, Category = "Quest Dialogue", meta = (DisplayName = "Resolve Story Row For Quest Dialogue", WorldContext = "WorldContextObject", DefaultToSelf = "WorldContextObject"))
	static bool ResolveStoryDialogueRow(UObject* WorldContextObject, const FAPStoryDialogueRow& DialogueRow, const UDataTable* CharacterTable, UPARAM(ref) FAPQuestDialogueRuntimeState& InOutState, FAPQuestDialogueViewData& OutViewData);

	/** Finds a row in a FAPQuestDialogueRow Data Table and resolves it for this widget. */
	UFUNCTION(BlueprintCallable, Category = "Quest Dialogue", meta = (WorldContext = "WorldContextObject", DefaultToSelf = "WorldContextObject"))
	static bool ResolveQuestDialogueTableRow(UObject* WorldContextObject, const UDataTable* QuestDialogueTable, FName RowName, const UDataTable* CharacterTable, UPARAM(ref) FAPQuestDialogueRuntimeState& InOutState, FAPQuestDialogueViewData& OutViewData);

	/** Finds a row in the existing FAPStoryDialogueRow Data Table and resolves it for this widget. */
	UFUNCTION(BlueprintCallable, Category = "Quest Dialogue", meta = (WorldContext = "WorldContextObject", DefaultToSelf = "WorldContextObject"))
	static bool ResolveStoryDialogueTableRow(UObject* WorldContextObject, const UDataTable* StoryDialogueTable, FName RowName, const UDataTable* CharacterTable, UPARAM(ref) FAPQuestDialogueRuntimeState& InOutState, FAPQuestDialogueViewData& OutViewData);

private:
	static bool BuildViewData(FName NpcCharacterId, FName NpcExpressionId, const FText& DialogueText, bool bShowQuestChoices, const UDataTable* CharacterTable, FAPQuestDialogueViewData& OutViewData);
	static UTexture2D* LoadFaceTexture(const FAPStoryCharacterRow& CharacterRow, FName ExpressionId);
};
