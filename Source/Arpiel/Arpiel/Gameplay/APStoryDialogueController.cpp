#include "Arpiel/Gameplay/APStoryDialogueController.h"

#include "Arpiel/UI/APUIManagerSubsystem.h"
#include "Arpiel/UI/Story/APStoryDialogueWidget.h"
#include "Arpiel/Core/APGameInstance.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/MMO/Progression/APQuestComponent.h"
#include "Arpiel/Character/Player/PlayerCharacterData.h"
#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

AAPStoryDialogueController::AAPStoryDialogueController()
{
	PrimaryActorTick.bCanEverTick = false;
}

bool AAPStoryDialogueController::ResolvePlayerStory(const APlayerController* InPlayerController, UDataTable*& OutTable, FName& OutPlayerCharacterId) const
{
	OutTable = nullptr;
	OutPlayerCharacterId = NAME_None;
	FPlayerCharacterDataRow CharacterData;
	const APlayerController* PlayerController = InPlayerController ? InPlayerController : GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	const AAPPlayerState* PlayerState = PlayerController ? PlayerController->GetPlayerState<AAPPlayerState>() : nullptr;
	const UAPGameInstance* GameInstance = GetGameInstance<UAPGameInstance>();
	if (PlayerState && PlayerState->GetCharacterData(CharacterData))
	{
		OutPlayerCharacterId = PlayerState->GetCharacterRow().RowName;
	}
	else if (!InPlayerController && GameInstance && GameInstance->GetSelectedPlayerCharacterData(CharacterData))
	{
		OutPlayerCharacterId = GameInstance->GetSelectedCharacterRowName();
	}
	if (CharacterData.CharacterClass == EAPCharacterClass::None)
	{
		UE_LOG(LogTemp, Warning, TEXT("Story dialogue: player class is unavailable."));
		return false;
	}
	// Dialogue rows are configured per player character in the player character data table.
	OutTable = CharacterData.StoryDialogueTable;
	if (!IsValid(OutTable) || OutTable->GetRowStruct() != FAPStoryDialogueRow::StaticStruct())
	{
		UE_LOG(LogTemp, Warning, TEXT("Story dialogue: no valid table for player class %d."), static_cast<int32>(CharacterData.CharacterClass));
		return false;
	}
	if (OutPlayerCharacterId.IsNone() || !IsValid(CharacterTable) ||
		!CharacterTable->FindRow<FAPStoryCharacterRow>(OutPlayerCharacterId, TEXT("Resolve Story Player"), false))
	{
		UE_LOG(LogTemp, Warning, TEXT("Story dialogue: character '%s' is missing from the story character table."), *OutPlayerCharacterId.ToString());
		return false;
	}
	return true;
}

bool AAPStoryDialogueController::StartStory(const FName InSceneId)
{
	return StartStoryForPlayer(InSceneId, nullptr);
}

bool AAPStoryDialogueController::StartStoryForPlayer(const FName InSceneId, APlayerController* InPlayerController)
{
	UDataTable* SelectedTable = nullptr;
	FName SelectedPlayerCharacterId;
	if (InSceneId.IsNone() || !DialogueWidgetClass || !IsValid(CharacterTable))
	{
		UE_LOG(LogTemp, Warning, TEXT("Story dialogue: '%s' needs a scene ID, Dialogue Widget Class and Character Table."), *GetName());
		return false;
	}
	if (!ResolvePlayerStory(InPlayerController, SelectedTable, SelectedPlayerCharacterId))
	{
		return false;
	}

	CancelStory();
	CloseCompactScene(false);
	ActiveStoryTable = SelectedTable;
	TArray<FAPStoryDialogueRow*> AllRows;
	ActiveStoryTable->GetAllRows(TEXT("Start Story"), AllRows);
	for (const FAPStoryDialogueRow* Row : AllRows)
	{
		if (Row && Row->SceneId == InSceneId)
		{
			ActiveRows.Add(Row);
		}
	}

	if (ActiveRows.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("Story dialogue: no rows with SceneId '%s' in %s."), *InSceneId.ToString(), *GetNameSafe(ActiveStoryTable));
		ActiveStoryTable = nullptr;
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
		ActiveStoryTable = nullptr;
		return false;
	}

	ActiveWidget->OnAdvanceRequested.AddUniqueDynamic(this, &ThisClass::HandleAdvanceRequested);
	ActiveWidget->OnChoiceSelected.AddUniqueDynamic(this, &ThisClass::HandleChoiceSelected);
	ActiveWidget->OnCloseRequested.AddUniqueDynamic(this, &ThisClass::HandleDialogueClosed);
	UAPStoryDialogueDataLibrary::ResetDialogueState(SelectedPlayerCharacterId, RuntimeState);
	ActiveSceneId = InSceneId;
	ActiveStoryPlayerController = InPlayerController ? InPlayerController : (GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr);
	PendingQuestIdToAcceptOnConfirm = NAME_None;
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

	// The previous line has just been confirmed by the player's Next/choice input.
	AcceptQuestAttachedToConfirmedRow();

	GetWorldTimerManager().ClearAllTimersForObject(this);
	if (!ActiveRows.IsValidIndex(NextRowIndex))
	{
		FinishStory();
		return false;
	}

	const FAPStoryDialogueRow* Row = ActiveRows[NextRowIndex++];

	// An empty-text row is an explicit end marker (e.g. the shared target of several
	// branches, or the row a closing choice points to). End the scene here as a normal
	// finish; if the widget closed it instead, the scene would be reported as cancelled
	// and OnStoryFinished listeners (next tutorial scene, etc.) would never run.
	if (Row && Row->DialogueText.IsEmptyOrWhitespace())
	{
		PendingQuestIdToAcceptOnConfirm = Row->QuestIdToAcceptOnConfirm;
		AcceptQuestAttachedToConfirmedRow();
		FinishStory();
		return false;
	}

	FAPStoryDialogueViewData ViewData;
	if (!Row || !UAPStoryDialogueDataLibrary::ResolveDialogueRow(this, *Row, CharacterTable, RuntimeState, ViewData))
	{
		FinishStory();
		return false;
	}

	PendingQuestIdToAcceptOnConfirm = Row->QuestIdToAcceptOnConfirm;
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
	CloseCompactScene(false);
	ClearActiveStory();
	Super::EndPlay(EndPlayReason);
}

bool AAPStoryDialogueController::StartQuestScene(FName InSceneId)
{
	return StartCompactScene(InSceneId, true);
}

bool AAPStoryDialogueController::StartMiniScene(FName InSceneId)
{
	return StartCompactScene(InSceneId, false);
}

bool AAPStoryDialogueController::StartCompactScene(FName InSceneId, bool bQuest)
{
	UDataTable* SelectedTable = nullptr;
	FName SelectedPlayerCharacterId;
	if (InSceneId.IsNone() || !IsValid(CharacterTable) || !ResolvePlayerStory(nullptr, SelectedTable, SelectedPlayerCharacterId) ||
		(bQuest ? !QuestDialogueWidgetClass : !MiniDialogueWidgetClass))
	{
		UE_LOG(LogTemp, Warning, TEXT("Compact dialogue: check scene ID, story table, character table and widget class."));
		return false;
	}
	TArray<FAPStoryDialogueRow*> Rows;
	SelectedTable->GetAllRows(TEXT("Start compact scene"), Rows);
	TArray<const FAPStoryDialogueRow*> Selected;
	for (const FAPStoryDialogueRow* Row : Rows)
	{
		if (Row && Row->SceneId == InSceneId) Selected.Add(Row);
	}
	Selected.Sort([](const FAPStoryDialogueRow& A, const FAPStoryDialogueRow& B) { return A.Order < B.Order; });
	if (Selected.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("Compact dialogue: scene '%s' has no rows."), *InSceneId.ToString());
		return false;
	}
	// Validate the first row before displaying an otherwise empty widget.
	FAPQuestDialogueViewData QuestView;
	FAPMiniDialogueViewData MiniView;
	FAPQuestDialogueRuntimeState TestQuest;
	FAPMiniDialogueRuntimeState TestMini;
	if (Selected[0]->DialogueText.IsEmptyOrWhitespace() ||
		!(bQuest ? UAPQuestDialogueDataLibrary::ResolveStoryDialogueRow(this, *Selected[0], CharacterTable, TestQuest, QuestView)
		          : UAPMiniDialogueDataLibrary::ResolveStoryDialogueRow(this, *Selected[0], CharacterTable, TestMini, MiniView)))
	{
		UE_LOG(LogTemp, Warning, TEXT("Compact dialogue: first row of '%s' needs text and a valid NPC character ID."), *InSceneId.ToString());
		return false;
	}
	CancelStory();
	CloseCompactScene(false);
	UGameInstance* GI = GetGameInstance();
	UAPUIManagerSubsystem* Manager = IsValid(GI) ? GI->GetSubsystem<UAPUIManagerSubsystem>() : nullptr;
	if (!IsValid(Manager)) return false;
	if (bQuest)
	{
		QuestWidget = Cast<UAPQuestDialogueWidget>(Manager->PushWidget(QuestDialogueWidgetClass, StoryZOrder));
		if (!IsValid(QuestWidget)) return false;
		QuestWidget->OnAdvanceRequested.AddUniqueDynamic(this, &ThisClass::HandleCompactAdvance);
		QuestWidget->OnCloseRequested.AddUniqueDynamic(this, &ThisClass::HandleCompactClosed);
	}
	else
	{
		MiniWidget = Cast<UAPMiniDialogueWidget>(Manager->PushWidget(MiniDialogueWidgetClass, StoryZOrder));
		if (!IsValid(MiniWidget)) return false;
		MiniWidget->OnAdvanceRequested.AddUniqueDynamic(this, &ThisClass::HandleCompactAdvance);
		MiniWidget->OnCloseRequested.AddUniqueDynamic(this, &ThisClass::HandleCompactClosed);
	}
	CompactRows = MoveTemp(Selected);
	ActiveCompactTable = SelectedTable;
	CompactSceneId = InSceneId;
	CompactIndex = 0;
	QuestState = FAPQuestDialogueRuntimeState();
	MiniState = FAPMiniDialogueRuntimeState();
	bCompactPlaying = true;
	AdvanceCompactScene();
	return bCompactPlaying;
}

void AAPStoryDialogueController::AdvanceCompactScene()
{
	if (!bCompactPlaying) return;
	GetWorldTimerManager().ClearTimer(MiniAdvanceTimer);
	if (!CompactRows.IsValidIndex(CompactIndex))
	{
		CloseCompactScene(true);
		return;
	}
	const FAPStoryDialogueRow& Row = *CompactRows[CompactIndex++];
	if (Row.DialogueText.IsEmptyOrWhitespace())
	{
		CloseCompactScene(true);
		return;
	}
	if (IsValid(QuestWidget))
	{
		FAPQuestDialogueViewData View;
		if (!UAPQuestDialogueDataLibrary::ResolveStoryDialogueRow(this, Row, CharacterTable, QuestState, View)) { CloseCompactScene(false); return; }
		QuestWidget->PresentDialogue(View);
	}
	else if (IsValid(MiniWidget))
	{
		FAPMiniDialogueViewData View;
		if (!UAPMiniDialogueDataLibrary::ResolveStoryDialogueRow(this, Row, CharacterTable, MiniState, View)) { CloseCompactScene(false); return; }
		MiniWidget->PresentDialogue(View);
		if (bCompactPlaying && IsValid(MiniWidget))
		{
			GetWorldTimerManager().SetTimer(MiniAdvanceTimer, this, &ThisClass::HandleCompactAdvance, 4.0f, false);
		}
	}
	else CloseCompactScene(false);
}

void AAPStoryDialogueController::HandleCompactAdvance() { AdvanceCompactScene(); }

void AAPStoryDialogueController::HandleCompactClosed()
{
	if (!bCompactPlaying) return;
	const FName Scene = CompactSceneId;
	ClearCompactScene();
	OnCompactSceneCancelled.Broadcast(Scene);
}

void AAPStoryDialogueController::ClearCompactScene()
{
	GetWorldTimerManager().ClearTimer(MiniAdvanceTimer);
	if (IsValid(QuestWidget))
	{
		QuestWidget->OnAdvanceRequested.RemoveDynamic(this, &ThisClass::HandleCompactAdvance);
		QuestWidget->OnCloseRequested.RemoveDynamic(this, &ThisClass::HandleCompactClosed);
	}
	if (IsValid(MiniWidget))
	{
		MiniWidget->OnAdvanceRequested.RemoveDynamic(this, &ThisClass::HandleCompactAdvance);
		MiniWidget->OnCloseRequested.RemoveDynamic(this, &ThisClass::HandleCompactClosed);
	}
	QuestWidget = nullptr;
	MiniWidget = nullptr;
	CompactRows.Reset();
	ActiveCompactTable = nullptr;
	CompactSceneId = NAME_None;
	CompactIndex = 0;
	bCompactPlaying = false;
}

void AAPStoryDialogueController::CloseCompactScene(bool bFinished)
{
	if (!bCompactPlaying) return;
	const FName Scene = CompactSceneId;
	UAPQuestDialogueWidget* Quest = QuestWidget;
	UAPMiniDialogueWidget* Mini = MiniWidget;
	ClearCompactScene();
	// Only request a pop if this dialogue is on top of the UI stack.
	UGameInstance* GI = GetGameInstance();
	UAPUIManagerSubsystem* Manager = IsValid(GI) ? GI->GetSubsystem<UAPUIManagerSubsystem>() : nullptr;
	UAPUserWidget* Widget = Quest ? static_cast<UAPUserWidget*>(Quest) : static_cast<UAPUserWidget*>(Mini);
	if (IsValid(Manager) && Manager->GetTopWidget() == Widget) Manager->RequestPopWidget();
	if (bFinished) OnCompactSceneFinished.Broadcast(Scene);
	else OnCompactSceneCancelled.Broadcast(Scene);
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
	ActiveStoryTable = nullptr;
	ActiveChoiceTargets.Reset();
	ActiveWidget = nullptr;
	RuntimeState = FAPStoryDialogueRuntimeState();
	ActiveSceneId = NAME_None;
	PendingQuestIdToAcceptOnConfirm = NAME_None;
	ActiveStoryPlayerController.Reset();
	NextRowIndex = 0;
	bIsStoryPlaying = false;
}

void AAPStoryDialogueController::AcceptQuestAttachedToConfirmedRow()
{
	const FName QuestId = PendingQuestIdToAcceptOnConfirm;
	PendingQuestIdToAcceptOnConfirm = NAME_None;
	if (QuestId.IsNone()) return;

	APlayerController* PlayerController = ActiveStoryPlayerController.Get();
	if (!IsValid(PlayerController) && GetWorld()) PlayerController = GetWorld()->GetFirstPlayerController();
	AAPPlayerState* PlayerState = PlayerController ? PlayerController->GetPlayerState<AAPPlayerState>() : nullptr;
	UAPQuestComponent* Quests = PlayerState ? PlayerState->GetQuests() : nullptr;
	FAPQuestRow Quest;
	if (!Quests || !Quests->GetQuestData(QuestId, Quest))
	{
		UE_LOG(LogTemp, Warning, TEXT("Story row in scene '%s' references unknown quest '%s'."), *ActiveSceneId.ToString(), *QuestId.ToString());
		return;
	}
	if (!Quest.GiverNpcId.IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("Main-story quest '%s' must have an empty GiverNpcId for automatic acceptance."), *QuestId.ToString());
		return;
	}
	if (!Quests->CanAcceptQuest(QuestId))
	{
		UE_LOG(LogTemp, Warning, TEXT("Main-story quest '%s' is not currently available for acceptance."), *QuestId.ToString());
		return;
	}

	Quests->AcceptQuest(QuestId, nullptr);
}

int32 AAPStoryDialogueController::FindActiveRowIndex(const FName RowName) const
{
	if (RowName.IsNone() || !IsValid(ActiveStoryTable))
	{
		return INDEX_NONE;
	}

	const FAPStoryDialogueRow* TargetRow = ActiveStoryTable->FindRow<FAPStoryDialogueRow>(RowName, TEXT("Find Story Branch Target"), false);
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
