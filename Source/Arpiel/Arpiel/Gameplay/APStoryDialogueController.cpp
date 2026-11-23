#include "Arpiel/Gameplay/APStoryDialogueController.h"

#include "Arpiel/UI/APUIManagerSubsystem.h"
#include "Arpiel/UI/Story/APStoryDialogueWidget.h"
#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "TimerManager.h"

AAPStoryDialogueController::AAPStoryDialogueController()
{
	PrimaryActorTick.bCanEverTick = false;
}

bool AAPStoryDialogueController::StartStory(const FName InSceneId)
{
	if (InSceneId.IsNone() || !DialogueWidgetClass || !IsValid(StoryDialogueTable) || !IsValid(CharacterTable))
	{
		return false;
	}

	CancelStory();
	TArray<FAPStoryDialogueRow*> AllRows;
	StoryDialogueTable->GetAllRows(TEXT("Start Story"), AllRows);
	for (const FAPStoryDialogueRow* Row : AllRows)
	{
		if (Row && Row->SceneId == InSceneId)
		{
			ActiveRows.Add(Row);
		}
	}

	if (ActiveRows.IsEmpty())
	{
		return false;
	}

	ActiveRows.Sort([](const FAPStoryDialogueRow& A, const FAPStoryDialogueRow& B)
	{
		return A.Order < B.Order;
	});

	UGameInstance* GameInstance = GetGameInstance();
	UAPUIManagerSubsystem* UIManager = IsValid(GameInstance) ? GameInstance->GetSubsystem<UAPUIManagerSubsystem>() : nullptr;
	ActiveWidget = IsValid(UIManager) ? Cast<UAPStoryDialogueWidget>(UIManager->PushWidget(DialogueWidgetClass, StoryZOrder)) : nullptr;
	if (!IsValid(ActiveWidget))
	{
		ActiveRows.Reset();
		return false;
	}

	ActiveWidget->OnAdvanceRequested.AddUniqueDynamic(this, &ThisClass::HandleAdvanceRequested);
	ActiveWidget->OnChoiceSelected.AddUniqueDynamic(this, &ThisClass::HandleChoiceSelected);
	ActiveWidget->OnCloseRequested.AddUniqueDynamic(this, &ThisClass::HandleDialogueClosed);
	UAPStoryDialogueDataLibrary::ResetDialogueState(PlayerCharacterId, RuntimeState);
	ActiveSceneId = InSceneId;
	NextRowIndex = 0;
	bIsStoryPlaying = true;
	OnStoryStarted.Broadcast(ActiveSceneId);
	return AdvanceStory();
}

bool AAPStoryDialogueController::AdvanceStory()
{
	if (!bIsStoryPlaying || !IsValid(ActiveWidget))
	{
		return false;
	}

	GetWorldTimerManager().ClearAllTimersForObject(this);
	if (!ActiveRows.IsValidIndex(NextRowIndex))
	{
		FinishStory();
		return false;
	}

	const FAPStoryDialogueRow* Row = ActiveRows[NextRowIndex++];
	FAPStoryDialogueViewData ViewData;
	if (!Row || !UAPStoryDialogueDataLibrary::ResolveDialogueRow(this, *Row, CharacterTable, RuntimeState, ViewData))
	{
		FinishStory();
		return false;
	}

	ActiveWidget->PresentDialogue(ViewData);

	TArray<FText> ChoiceTexts;
	ActiveChoiceTargets.Reset();
	AddChoiceIfValid(Row->Choice1Text, Row->Choice1NextRow, ChoiceTexts, ActiveChoiceTargets);
	AddChoiceIfValid(Row->Choice2Text, Row->Choice2NextRow, ChoiceTexts, ActiveChoiceTargets);
	AddChoiceIfValid(Row->Choice3Text, Row->Choice3NextRow, ChoiceTexts, ActiveChoiceTargets);
	if (!ChoiceTexts.IsEmpty())
	{
		ActiveWidget->PresentChoices(ChoiceTexts);
		return true;
	}

	if (!Row->NextRow.IsNone())
	{
		const int32 NextIndex = FindActiveRowIndex(Row->NextRow);
		if (NextIndex != INDEX_NONE)
		{
			NextRowIndex = NextIndex;
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("Story row in scene '%s' references missing NextRow '%s'. Continuing by Order."), *ActiveSceneId.ToString(), *Row->NextRow.ToString());
		}
	}

	return true;
}

void AAPStoryDialogueController::CancelStory()
{
	if (!bIsStoryPlaying)
	{
		return;
	}

	const FName CancelledSceneId = ActiveSceneId;
	UAPStoryDialogueWidget* WidgetToClose = ActiveWidget;
	ClearActiveStory();
	if (IsValid(WidgetToClose))
	{
		WidgetToClose->RequestStoryClose();
	}
	OnStoryCancelled.Broadcast(CancelledSceneId);
}

void AAPStoryDialogueController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearActiveStory();
	Super::EndPlay(EndPlayReason);
}

void AAPStoryDialogueController::HandleAdvanceRequested()
{
	AdvanceStory();
}

void AAPStoryDialogueController::HandleChoiceSelected(const int32 ChoiceIndex)
{
	if (!bIsStoryPlaying || !ActiveChoiceTargets.IsValidIndex(ChoiceIndex))
	{
		return;
	}

	const int32 TargetIndex = FindActiveRowIndex(ActiveChoiceTargets[ChoiceIndex]);
	if (TargetIndex == INDEX_NONE)
	{
		UE_LOG(LogTemp, Warning, TEXT("Story choice references missing row '%s'."), *ActiveChoiceTargets[ChoiceIndex].ToString());
		return;
	}

	NextRowIndex = TargetIndex;
	ActiveChoiceTargets.Reset();
	AdvanceStory();
}

void AAPStoryDialogueController::HandleDialogueClosed()
{
	if (bIsStoryPlaying)
	{
		const FName CancelledSceneId = ActiveSceneId;
		ClearActiveStory();
		OnStoryCancelled.Broadcast(CancelledSceneId);
	}
}

void AAPStoryDialogueController::ClearActiveStory()
{
	GetWorldTimerManager().ClearAllTimersForObject(this);
	if (IsValid(ActiveWidget))
	{
		ActiveWidget->OnAdvanceRequested.RemoveDynamic(this, &ThisClass::HandleAdvanceRequested);
		ActiveWidget->OnChoiceSelected.RemoveDynamic(this, &ThisClass::HandleChoiceSelected);
		ActiveWidget->OnCloseRequested.RemoveDynamic(this, &ThisClass::HandleDialogueClosed);
	}
	ActiveRows.Reset();
	ActiveChoiceTargets.Reset();
	ActiveWidget = nullptr;
	RuntimeState = FAPStoryDialogueRuntimeState();
	ActiveSceneId = NAME_None;
	NextRowIndex = 0;
	bIsStoryPlaying = false;
}

int32 AAPStoryDialogueController::FindActiveRowIndex(const FName RowName) const
{
	if (RowName.IsNone() || !IsValid(StoryDialogueTable))
	{
		return INDEX_NONE;
	}

	const FAPStoryDialogueRow* TargetRow = StoryDialogueTable->FindRow<FAPStoryDialogueRow>(RowName, TEXT("Find Story Branch Target"), false);
	return TargetRow ? ActiveRows.IndexOfByKey(TargetRow) : INDEX_NONE;
}

void AAPStoryDialogueController::AddChoiceIfValid(const FText& ChoiceText, const FName TargetRowName, TArray<FText>& OutChoiceTexts, TArray<FName>& OutChoiceTargets) const
{
	if (ChoiceText.IsEmptyOrWhitespace() || TargetRowName.IsNone())
	{
		return;
	}

	if (FindActiveRowIndex(TargetRowName) == INDEX_NONE)
	{
		UE_LOG(LogTemp, Warning, TEXT("Story choice '%s' references missing row '%s' in scene '%s'."), *ChoiceText.ToString(), *TargetRowName.ToString(), *ActiveSceneId.ToString());
		return;
	}

	OutChoiceTexts.Add(ChoiceText);
	OutChoiceTargets.Add(TargetRowName);
}

void AAPStoryDialogueController::FinishStory()
{
	const FName FinishedSceneId = ActiveSceneId;
	UAPStoryDialogueWidget* WidgetToClose = ActiveWidget;
	ClearActiveStory();
	if (IsValid(WidgetToClose))
	{
		WidgetToClose->RequestStoryClose();
	}
	OnStoryFinished.Broadcast(FinishedSceneId);
}
