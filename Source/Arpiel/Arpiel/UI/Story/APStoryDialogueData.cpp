#include "Arpiel/UI/Story/APStoryDialogueData.h"

#include "Arpiel/Core/APGameInstance.h"
#include "Engine/Texture2D.h"

namespace APStoryDialogueData
{
	const FName NpcSpeakerId(TEXT("NPC"));
	const FName PlayerSpeakerId(TEXT("Player"));
	const FName DefaultBubbleId(TEXT("Default"));
	const FName ShoutBubbleId(TEXT("Shout"));
	const FName LeftTailId(TEXT("Left"));
	const FName RightTailId(TEXT("Right"));
	const FName BothTailId(TEXT("Both"));
	const FName NoTailId(TEXT("None"));
	const FName NormalExpressionId(TEXT("Normal"));
	const FName HappyExpressionId(TEXT("Happy"));
	const FName AngryExpressionId(TEXT("Angry"));
	const FName SadExpressionId(TEXT("Sad"));
	const FName JoyExpressionId(TEXT("Joy"));
	const FName SurpriseExpressionId(TEXT("Surprise"));
	const FName ExtraExpressionId(TEXT("Extra"));
	const FName LeftSideId(TEXT("Left"));
	const FName RightSideId(TEXT("Right"));
}

bool UAPStoryDialogueDataLibrary::ResolveDialogueRow(UObject* WorldContextObject, const FAPStoryDialogueRow& DialogueRow, const UDataTable* CharacterTable, FAPStoryDialogueRuntimeState& InOutState, FAPStoryDialogueViewData& OutViewData)
{
	if (!IsValid(CharacterTable))
	{
		return false;
	}

	if (!DialogueRow.LocationLabel.IsEmptyOrWhitespace())
	{
		InOutState.CurrentLocationLabel = DialogueRow.LocationLabel;
	}
	if (!DialogueRow.NpcCharacterId.IsNone())
	{
		InOutState.CurrentNpcCharacterId = DialogueRow.NpcCharacterId;
		InOutState.CurrentNpcExpressionId = NAME_None;
	}
	if (!DialogueRow.NpcExpressionId.IsNone())
	{
		InOutState.CurrentNpcExpressionId = DialogueRow.NpcExpressionId;
	}
	if (!DialogueRow.PlayerExpressionId.IsNone())
	{
		InOutState.CurrentPlayerExpressionId = DialogueRow.PlayerExpressionId;
	}
	if (!DialogueRow.SpeakerId.IsNone())
	{
		InOutState.CurrentSpeakerId = DialogueRow.SpeakerId == APStoryDialogueData::NpcSpeakerId
			? InOutState.CurrentNpcCharacterId
			: DialogueRow.SpeakerId == APStoryDialogueData::PlayerSpeakerId
				? InOutState.PlayerCharacterId
				: DialogueRow.SpeakerId;
	}

	const FAPStoryCharacterRow* NPCRow = FindCharacterRow(CharacterTable, InOutState.CurrentNpcCharacterId);
	const FAPStoryCharacterRow* PlayerRow = FindCharacterRow(CharacterTable, InOutState.PlayerCharacterId);
	if (!PlayerRow)
	{
		return false;
	}

	if (NPCRow && InOutState.CurrentNpcExpressionId.IsNone())
	{
		InOutState.CurrentNpcExpressionId = NPCRow->DefaultExpressionId;
	}
	if (InOutState.CurrentPlayerExpressionId.IsNone())
	{
		InOutState.CurrentPlayerExpressionId = PlayerRow->DefaultExpressionId;
	}

	OutViewData = FAPStoryDialogueViewData();
	OutViewData.LocationLabel = InOutState.CurrentLocationLabel;
	OutViewData.DialogueText = UAPGameInstance::FormatPlayerNameTokens(WorldContextObject, DialogueRow.DialogueText);
	OutViewData.BubbleType = ResolveBubbleType(DialogueRow.BubbleType);
	OutViewData.TailMode = ResolveTailMode(DialogueRow.TailMode, InOutState.CurrentSpeakerId, InOutState.PlayerCharacterId);

	if (NPCRow)
	{
		OutViewData.NPCBodyTexture = NPCRow->BodyTexture.LoadSynchronous();
		OutViewData.NPCFaceTexture = LoadFaceTexture(*NPCRow, InOutState.CurrentNpcExpressionId);
		OutViewData.NPCFaceOffset = FVector2D(NPCRow->FaceOffsetX, NPCRow->FaceOffsetY);
		OutViewData.NPCFaceScale = NPCRow->FaceScale;
		OutViewData.bMirrorNPC = NPCRow->DefaultSide == APStoryDialogueData::RightSideId;
	}

	OutViewData.PlayerBodyTexture = PlayerRow->BodyTexture.LoadSynchronous();
	OutViewData.PlayerFaceTexture = LoadFaceTexture(*PlayerRow, InOutState.CurrentPlayerExpressionId);
	OutViewData.PlayerFaceOffset = FVector2D(PlayerRow->FaceOffsetX, PlayerRow->FaceOffsetY);
	OutViewData.PlayerFaceScale = PlayerRow->FaceScale;
	OutViewData.bMirrorPlayer = PlayerRow->DefaultSide == APStoryDialogueData::LeftSideId;

	if (InOutState.CurrentSpeakerId == InOutState.PlayerCharacterId)
	{
		OutViewData.SpeakerSide = EAPStorySpeakerSide::Player;
		OutViewData.SpeakerName = PlayerRow->DisplayName;
	}
	else if (NPCRow && !InOutState.CurrentSpeakerId.IsNone())
	{
		OutViewData.SpeakerSide = EAPStorySpeakerSide::NPC;
		OutViewData.SpeakerName = NPCRow->DisplayName;
	}

	return true;
}

void UAPStoryDialogueDataLibrary::ResetDialogueState(const FName PlayerCharacterId, FAPStoryDialogueRuntimeState& OutState)
{
	OutState = FAPStoryDialogueRuntimeState();
	OutState.PlayerCharacterId = PlayerCharacterId.IsNone() ? FName(TEXT("Player")) : PlayerCharacterId;
}

const FAPStoryCharacterRow* UAPStoryDialogueDataLibrary::FindCharacterRow(const UDataTable* CharacterTable, const FName CharacterId)
{
	return CharacterTable && !CharacterId.IsNone()
		? CharacterTable->FindRow<FAPStoryCharacterRow>(CharacterId, TEXT("Resolve Story Dialogue Row"), false)
		: nullptr;
}

UTexture2D* UAPStoryDialogueDataLibrary::LoadFaceTexture(const FAPStoryCharacterRow& CharacterRow, const FName ExpressionId)
{
	if (ExpressionId == APStoryDialogueData::HappyExpressionId)
	{
		return CharacterRow.FaceHappy.LoadSynchronous();
	}
	if (ExpressionId == APStoryDialogueData::AngryExpressionId)
	{
		return CharacterRow.FaceAngry.LoadSynchronous();
	}
	if (ExpressionId == APStoryDialogueData::SadExpressionId)
	{
		return CharacterRow.FaceSad.LoadSynchronous();
	}
	if (ExpressionId == APStoryDialogueData::JoyExpressionId)
	{
		return CharacterRow.FaceJoy.LoadSynchronous();
	}
	if (ExpressionId == APStoryDialogueData::SurpriseExpressionId)
	{
		return CharacterRow.FaceSurprise.LoadSynchronous();
	}
	if (ExpressionId == APStoryDialogueData::ExtraExpressionId)
	{
		return CharacterRow.FaceExtra.LoadSynchronous();
	}

	return CharacterRow.FaceNormal.LoadSynchronous();
}

EAPStoryBubbleType UAPStoryDialogueDataLibrary::ResolveBubbleType(const FName BubbleType)
{
	return BubbleType == APStoryDialogueData::ShoutBubbleId ? EAPStoryBubbleType::Shout : EAPStoryBubbleType::Default;
}

EAPStoryTailMode UAPStoryDialogueDataLibrary::ResolveTailMode(const FName TailMode, const FName SpeakerId, const FName PlayerCharacterId)
{
	if (TailMode == APStoryDialogueData::LeftTailId)
	{
		return EAPStoryTailMode::Left;
	}
	if (TailMode == APStoryDialogueData::RightTailId)
	{
		return EAPStoryTailMode::Right;
	}
	if (TailMode == APStoryDialogueData::BothTailId)
	{
		return EAPStoryTailMode::Both;
	}
	if (TailMode == APStoryDialogueData::NoTailId || SpeakerId.IsNone())
	{
		return EAPStoryTailMode::None;
	}

	return SpeakerId == PlayerCharacterId ? EAPStoryTailMode::Right : EAPStoryTailMode::Left;
}
