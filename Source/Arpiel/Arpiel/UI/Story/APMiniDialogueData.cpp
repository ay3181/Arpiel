#include "Arpiel/UI/Story/APMiniDialogueData.h"

#include "Arpiel/Core/APGameInstance.h"

void UAPMiniDialogueDataLibrary::ResetDialogueState(FAPMiniDialogueRuntimeState& OutState)
{
	OutState = FAPMiniDialogueRuntimeState();
}

bool UAPMiniDialogueDataLibrary::ResolveStoryDialogueRow(UObject* WorldContextObject, const FAPStoryDialogueRow& DialogueRow, const UDataTable* CharacterTable, FAPMiniDialogueRuntimeState& InOutState, FAPMiniDialogueViewData& OutViewData)
{
	if (!DialogueRow.NpcCharacterId.IsNone())
	{
		InOutState.CurrentNpcCharacterId = DialogueRow.NpcCharacterId;
	}

	if (!IsValid(CharacterTable) || InOutState.CurrentNpcCharacterId.IsNone())
	{
		return false;
	}

	const FAPStoryCharacterRow* NPCRow = CharacterTable->FindRow<FAPStoryCharacterRow>(InOutState.CurrentNpcCharacterId, TEXT("Resolve Mini Dialogue Story Row"), false);
	if (!NPCRow)
	{
		return false;
	}

	OutViewData = FAPMiniDialogueViewData();
	OutViewData.SpeakerName = NPCRow->DisplayName;
	OutViewData.DialogueText = UAPGameInstance::FormatPlayerNameTokens(WorldContextObject, DialogueRow.DialogueText);
	return true;
}

bool UAPMiniDialogueDataLibrary::ResolveStoryDialogueTableRow(UObject* WorldContextObject, const UDataTable* StoryDialogueTable, const FName RowName, const UDataTable* CharacterTable, FAPMiniDialogueRuntimeState& InOutState, FAPMiniDialogueViewData& OutViewData)
{
	const FAPStoryDialogueRow* Row = IsValid(StoryDialogueTable)
		? StoryDialogueTable->FindRow<FAPStoryDialogueRow>(RowName, TEXT("Resolve Mini Dialogue Story Table Row"), false)
		: nullptr;
	return Row && ResolveStoryDialogueRow(WorldContextObject, *Row, CharacterTable, InOutState, OutViewData);
}
