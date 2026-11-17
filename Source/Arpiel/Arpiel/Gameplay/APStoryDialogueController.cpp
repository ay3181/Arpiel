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
	if (Row->AutoAdvanceSeconds > 0.0f)
	{
		FTimerHandle AutoAdvanceTimer;
		GetWorldTimerManager().SetTimer(AutoAdvanceTimer, this, &ThisClass::HandleAutoAdvance, Row->AutoAdvanceSeconds, false);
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

void AAPStoryDialogueController::HandleDialogueClosed()
{
	if (bIsStoryPlaying)
	{
		const FName CancelledSceneId = ActiveSceneId;
		ClearActiveStory();
		OnStoryCancelled.Broadcast(CancelledSceneId);
	}
}

void AAPStoryDialogueController::HandleAutoAdvance()
{
	AdvanceStory();
}

void AAPStoryDialogueController::ClearActiveStory()
{
	GetWorldTimerManager().ClearAllTimersForObject(this);
	if (IsValid(ActiveWidget))
	{
		ActiveWidget->OnAdvanceRequested.RemoveDynamic(this, &ThisClass::HandleAdvanceRequested);
		ActiveWidget->OnCloseRequested.RemoveDynamic(this, &ThisClass::HandleDialogueClosed);
	}
	ActiveRows.Reset();
	ActiveWidget = nullptr;
	RuntimeState = FAPStoryDialogueRuntimeState();
	ActiveSceneId = NAME_None;
	NextRowIndex = 0;
	bIsStoryPlaying = false;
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
