#include "Arpiel/UI/Story/APQuestDialogueData.h"

#include "Arpiel/Core/APGameInstance.h"
#include "Engine/Texture2D.h"

namespace APQuestDialogueData
{
	const FName HappyExpressionId(TEXT("Happy"));
	const FName AngryExpressionId(TEXT("Angry"));
	const FName SadExpressionId(TEXT("Sad"));
	const FName JoyExpressionId(TEXT("Joy"));
	const FName SurpriseExpressionId(TEXT("Surprise"));
	const FName ExtraExpressionId(TEXT("Extra"));
}

void UAPQuestDialogueDataLibrary::ResetDialogueState(FAPQuestDialogueRuntimeState& OutState)
{
	OutState = FAPQuestDialogueRuntimeState();
}

bool UAPQuestDialogueDataLibrary::ResolveQuestDialogueRow(UObject* WorldContextObject, const FAPQuestDialogueRow& DialogueRow, const UDataTable* CharacterTable, FAPQuestDialogueRuntimeState& InOutState, FAPQuestDialogueViewData& OutViewData)
{
	if (!DialogueRow.NpcCharacterId.IsNone())
	{
		InOutState.CurrentNpcCharacterId = DialogueRow.NpcCharacterId;
		InOutState.CurrentNpcExpressionId = NAME_None;
	}
	if (!DialogueRow.NpcExpressionId.IsNone())
	{
		InOutState.CurrentNpcExpressionId = DialogueRow.NpcExpressionId;
	}

	return BuildViewData(InOutState.CurrentNpcCharacterId, InOutState.CurrentNpcExpressionId, UAPGameInstance::FormatPlayerNameTokens(WorldContextObject, DialogueRow.DialogueText), DialogueRow.bShowQuestChoices, CharacterTable, OutViewData);
}

bool UAPQuestDialogueDataLibrary::ResolveNPCDialogueRow(UObject* WorldContextObject, const FAPNPCDialogueRow& DialogueRow, const UDataTable* CharacterTable, FAPQuestDialogueRuntimeState& InOutState, FAPQuestDialogueViewData& OutViewData)
{
	if (!DialogueRow.NpcCharacterId.IsNone())
	{
		InOutState.CurrentNpcCharacterId = DialogueRow.NpcCharacterId;
		InOutState.CurrentNpcExpressionId = NAME_None;
	}
	if (!DialogueRow.NpcExpressionId.IsNone())
	{
		InOutState.CurrentNpcExpressionId = DialogueRow.NpcExpressionId;
	}

	const FText FormattedText = UAPGameInstance::FormatPlayerNameTokens(WorldContextObject, DialogueRow.DialogueText);
	if (!BuildViewData(InOutState.CurrentNpcCharacterId, InOutState.CurrentNpcExpressionId, FormattedText, false, CharacterTable, OutViewData))
	{
		return false;
	}
	OutViewData.RegionName = DialogueRow.RegionName;
	return true;
}

bool UAPQuestDialogueDataLibrary::ResolveStoryDialogueRow(UObject* WorldContextObject, const FAPStoryDialogueRow& DialogueRow, const UDataTable* CharacterTable, FAPQuestDialogueRuntimeState& InOutState, FAPQuestDialogueViewData& OutViewData)
{
	if (!DialogueRow.NpcCharacterId.IsNone())
	{
		InOutState.CurrentNpcCharacterId = DialogueRow.NpcCharacterId;
		InOutState.CurrentNpcExpressionId = NAME_None;
	}
	if (!DialogueRow.NpcExpressionId.IsNone())
	{
		InOutState.CurrentNpcExpressionId = DialogueRow.NpcExpressionId;
	}

	// NPC-only dialogue deliberately ignores player speaker/expression/tail columns.
	return BuildViewData(InOutState.CurrentNpcCharacterId, InOutState.CurrentNpcExpressionId, UAPGameInstance::FormatPlayerNameTokens(WorldContextObject, DialogueRow.DialogueText), false, CharacterTable, OutViewData);
}

bool UAPQuestDialogueDataLibrary::ResolveQuestDialogueTableRow(UObject* WorldContextObject, const UDataTable* QuestDialogueTable, const FName RowName, const UDataTable* CharacterTable, FAPQuestDialogueRuntimeState& InOutState, FAPQuestDialogueViewData& OutViewData)
{
	const FAPQuestDialogueRow* Row = IsValid(QuestDialogueTable)
		? QuestDialogueTable->FindRow<FAPQuestDialogueRow>(RowName, TEXT("Resolve Quest Dialogue Table Row"), false)
		: nullptr;
	return Row && ResolveQuestDialogueRow(WorldContextObject, *Row, CharacterTable, InOutState, OutViewData);
}

bool UAPQuestDialogueDataLibrary::ResolveStoryDialogueTableRow(UObject* WorldContextObject, const UDataTable* StoryDialogueTable, const FName RowName, const UDataTable* CharacterTable, FAPQuestDialogueRuntimeState& InOutState, FAPQuestDialogueViewData& OutViewData)
{
	const FAPStoryDialogueRow* Row = IsValid(StoryDialogueTable)
		? StoryDialogueTable->FindRow<FAPStoryDialogueRow>(RowName, TEXT("Resolve Story Dialogue Table Row"), false)
		: nullptr;
	return Row && ResolveStoryDialogueRow(WorldContextObject, *Row, CharacterTable, InOutState, OutViewData);
}

bool UAPQuestDialogueDataLibrary::BuildViewData(const FName NpcCharacterId, FName NpcExpressionId, const FText& DialogueText, const bool bShowQuestChoices, const UDataTable* CharacterTable, FAPQuestDialogueViewData& OutViewData)
{
	if (!IsValid(CharacterTable) || NpcCharacterId.IsNone())
	{
		return false;
	}

	const FAPStoryCharacterRow* NPCRow = CharacterTable->FindRow<FAPStoryCharacterRow>(NpcCharacterId, TEXT("Resolve Quest Dialogue Row"), false);
	if (!NPCRow)
	{
		return false;
	}
	if (NpcExpressionId.IsNone())
	{
		NpcExpressionId = NPCRow->DefaultExpressionId;
	}

	OutViewData = FAPQuestDialogueViewData();
	OutViewData.SpeakerName = NPCRow->DisplayName;
	OutViewData.DialogueText = DialogueText;
	OutViewData.NPCBodyTexture = NPCRow->BodyTexture.LoadSynchronous();
	OutViewData.NPCFaceTexture = LoadFaceTexture(*NPCRow, NpcExpressionId);
	OutViewData.NPCFaceOffset = FVector2D(NPCRow->FaceOffsetX, NPCRow->FaceOffsetY);
	OutViewData.NPCFaceScale = NPCRow->FaceScale;
	OutViewData.bMirrorNPC = NPCRow->DefaultSide == FName(TEXT("Right"));
	OutViewData.bShowQuestChoices = bShowQuestChoices;
	return true;
}

UTexture2D* UAPQuestDialogueDataLibrary::LoadFaceTexture(const FAPStoryCharacterRow& CharacterRow, const FName ExpressionId)
{
	if (ExpressionId == APQuestDialogueData::HappyExpressionId)
	{
		return CharacterRow.FaceHappy.LoadSynchronous();
	}
	if (ExpressionId == APQuestDialogueData::AngryExpressionId)
	{
		return CharacterRow.FaceAngry.LoadSynchronous();
	}
	if (ExpressionId == APQuestDialogueData::SadExpressionId)
	{
		return CharacterRow.FaceSad.LoadSynchronous();
	}
	if (ExpressionId == APQuestDialogueData::JoyExpressionId)
	{
		return CharacterRow.FaceJoy.LoadSynchronous();
	}
	if (ExpressionId == APQuestDialogueData::SurpriseExpressionId)
	{
		return CharacterRow.FaceSurprise.LoadSynchronous();
	}
	if (ExpressionId == APQuestDialogueData::ExtraExpressionId)
	{
		return CharacterRow.FaceExtra.LoadSynchronous();
	}

	return CharacterRow.FaceNormal.LoadSynchronous();
}
