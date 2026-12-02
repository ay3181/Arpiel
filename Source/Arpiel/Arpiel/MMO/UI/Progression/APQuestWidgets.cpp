#include "Arpiel/MMO/UI/Progression/APQuestWidgets.h"
#include "Components/ComboBoxString.h"

#include "Arpiel/Character/NPC/APNPCBase.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/MMO/Progression/APQuestComponent.h"
#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"

static UAPQuestComponent* FindQuestComponent(const UUserWidget* Widget)
{
	const AAPPlayerState* State = Widget ? Widget->GetOwningPlayerState<AAPPlayerState>() : nullptr;
	return State ? State->GetQuests() : nullptr;
}

static EAPQuestState APComputeQuestState(const UAPQuestComponent* Quests, FName QuestId)
{
	if (!Quests) return EAPQuestState::Unavailable;
	if (Quests->IsQuestActive(QuestId)) return Quests->IsReadyToTurnIn(QuestId) ? EAPQuestState::ReadyToTurnIn : EAPQuestState::InProgress;
	if (Quests->CanAcceptQuest(QuestId)) return EAPQuestState::Available;
	if (Quests->IsQuestCompleted(QuestId)) return EAPQuestState::Completed;
	return EAPQuestState::Unavailable;
}

static FText APQuestStateText(EAPQuestState State)
{
	switch (State)
	{
	case EAPQuestState::Available: return NSLOCTEXT("Quest", "StateAvailable", "진행 가능");
	case EAPQuestState::InProgress: return NSLOCTEXT("Quest", "StateInProgress", "진행 중");
	case EAPQuestState::ReadyToTurnIn: return NSLOCTEXT("Quest", "StateReady", "완료 가능");
	case EAPQuestState::Completed: return NSLOCTEXT("Quest", "StateCompleted", "진행 완료");
	default: return NSLOCTEXT("Quest", "StateUnavailable", "조건 미달");
	}
}

UAPQuestComponent* UAPQuestLogWidget::GetQuestComponent() const { return FindQuestComponent(this); }

void UAPQuestLogWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (AllTabButton) AllTabButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleAllTab);
	if (AvailableTabButton) AvailableTabButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleAvailableTab);
	if (InProgressTabButton) InProgressTabButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleInProgressTab);
	if (CompletedTabButton)
	{
		CompletedTabButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCompletedTab);
		CompletedTabButton->SetVisibility(bShowCompletedTab ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (CloseButton) CloseButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClose);
	if (QuestDetail) QuestDetail->SetVisibility(ESlateVisibility::Collapsed);
	Tab = (!bShowCompletedTab && DefaultTab == EAPQuestLogTab::Completed) ? EAPQuestLogTab::InProgress : DefaultTab;
	if (UAPQuestComponent* Quests = GetQuestComponent())
	{
		Quests->OnQuestLogChanged.AddUniqueDynamic(this, &ThisClass::HandleQuestLogChanged);
	}
	HandleQuestLogChanged();
}

void UAPQuestLogWidget::NativeDestruct()
{
	if (UAPQuestComponent* Quests = GetQuestComponent()) Quests->OnQuestLogChanged.RemoveDynamic(this, &ThisClass::HandleQuestLogChanged);
	Super::NativeDestruct();
}

void UAPQuestLogWidget::HandleQuestLogChanged()
{
	RebuildList();
	if (QuestDetail && !SelectedQuest.IsNone()) QuestDetail->RefreshDetail();
	if (const UAPQuestComponent* Quests = GetQuestComponent()) OnQuestLogRefreshed(Quests->GetActiveQuests());
}

void UAPQuestLogWidget::SetTab(EAPQuestLogTab NewTab)
{
	if (!bShowCompletedTab && NewTab == EAPQuestLogTab::Completed) return;
	Tab = NewTab;
	SelectQuest(NAME_None);
	RebuildList();
}

TArray<FName> UAPQuestLogWidget::GetQuestsForTab(EAPQuestLogTab InTab) const
{
	TArray<FName> Result;
	const UAPQuestComponent* Quests = GetQuestComponent();
	if (!Quests) return Result;
	TArray<FName> Active;
	for (const FAPQuestProgress& Progress : Quests->GetActiveQuests()) Active.Add(Progress.QuestId);
	const TArray<FName> Available = Quests->GetAllAvailableQuests();
	switch (InTab)
	{
	case EAPQuestLogTab::InProgress: Result = Active; break;
	case EAPQuestLogTab::Available: Result = Available; break;
	case EAPQuestLogTab::Completed: Result = Quests->GetCompletedQuests(); break;
	default:
		Result = Active;
		for (const FName& Id : Available) Result.AddUnique(Id);
		if (bShowCompletedTab) for (const FName& Id : Quests->GetCompletedQuests()) Result.AddUnique(Id);
		break;
	}
	return Result;
}

EAPQuestState UAPQuestLogWidget::GetQuestState(FName QuestId) const
{
	return APComputeQuestState(GetQuestComponent(), QuestId);
}

void UAPQuestLogWidget::RebuildList()
{
	const TArray<FName> QuestIds = GetQuestsForTab(Tab);
	if (QuestListPanel && QuestEntryClass)
	{
		QuestListPanel->ClearChildren();
		for (const FName& QuestId : QuestIds)
		{
			if (UAPQuestListEntryWidget* Entry = CreateWidget<UAPQuestListEntryWidget>(this, QuestEntryClass))
			{
				Entry->SetQuest(QuestId, GetQuestState(QuestId), this);
				Entry->SetSelected(QuestId == SelectedQuest);
				QuestListPanel->AddChild(Entry);
			}
		}
	}
	if (EmptyText) EmptyText->SetVisibility(QuestIds.Num() == 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (!SelectedQuest.IsNone() && !QuestIds.Contains(SelectedQuest)) SelectQuest(NAME_None);
	OnQuestListBuilt(Tab, QuestIds);
}

void UAPQuestLogWidget::SelectQuest(FName QuestId)
{
	SelectedQuest = QuestId;
	if (QuestDetail)
	{
		QuestDetail->SetQuest(QuestId);
		QuestDetail->SetVisibility(QuestId.IsNone() ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	}
	if (QuestListPanel)
	{
		for (UWidget* Child : QuestListPanel->GetAllChildren())
		{
			if (UAPQuestListEntryWidget* Entry = Cast<UAPQuestListEntryWidget>(Child)) Entry->SetSelected(Entry->GetQuestId() == QuestId && !QuestId.IsNone());
		}
	}
	OnQuestSelected(QuestId);
}

void UAPQuestLogWidget::AbandonQuest(FName QuestId)
{
	if (UAPQuestComponent* Quests = GetQuestComponent()) Quests->AbandonQuest(QuestId);
}

TArray<FText> UAPQuestLogWidget::GetObjectiveLines(FName QuestId) const
{
	TArray<FText> Lines;
	const UAPQuestComponent* Quests = GetQuestComponent();
	FAPQuestRow Quest;
	if (!Quests || !Quests->GetQuestData(QuestId, Quest)) return Lines;
	for (int32 Index = 0; Index < Quest.Objectives.Num(); ++Index)
	{
		const FAPQuestObjective& Objective = Quest.Objectives[Index];
		const FString Label = Objective.Description.IsEmpty() ? Objective.TargetId.ToString() : Objective.Description.ToString();
		Lines.Add(FText::FromString(FString::Printf(TEXT("%s (%d/%d)"), *Label, FMath::Min(Quests->GetObjectiveProgress(QuestId, Index), Objective.Count), Objective.Count)));
	}
	return Lines;
}

// ------------------------------------------------------------------ quest list row

void UAPQuestListEntryWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (TitleButton) TitleButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClicked);
}

void UAPQuestListEntryWidget::SetQuest(FName InQuestId, EAPQuestState InState, UAPQuestLogWidget* InOwnerLog)
{
	QuestId = InQuestId;
	OwnerLog = InOwnerLog;
	FAPQuestRow Quest;
	const UAPQuestComponent* Quests = FindQuestComponent(this);
	const FText Title = Quests && Quests->GetQuestData(QuestId, Quest) && !Quest.Title.IsEmpty() ? Quest.Title : FText::FromName(QuestId);
	if (TitleText) TitleText->SetText(Title);
	if (StateText) StateText->SetText(APQuestStateText(InState));
	OnQuestEntrySet(QuestId, Title, InState);
}

void UAPQuestListEntryWidget::SetSelected(bool bInSelected)
{
	if (SelectedHighlight) SelectedHighlight->SetVisibility(bInSelected ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	OnSelectionChanged(bInSelected);
}

void UAPQuestListEntryWidget::HandleClicked()
{
	if (UAPQuestLogWidget* Log = OwnerLog.Get()) Log->SelectQuest(QuestId);
}

// ------------------------------------------------------------------ quest detail

UAPQuestComponent* UAPQuestDetailWidget::GetQuestComponent() const { return FindQuestComponent(this); }

void UAPQuestDetailWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (AbandonButton) AbandonButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleAbandon);
	if (AcceptButton) AcceptButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleAccept);
	RefreshDetail();
}

void UAPQuestDetailWidget::SetQuest(FName InQuestId)
{
	QuestId = InQuestId;
	RefreshDetail();
}

void UAPQuestDetailWidget::RefreshDetail()
{
	const UAPQuestComponent* Quests = GetQuestComponent();
	FAPQuestRow Quest;
	const bool bHasQuest = Quests && !QuestId.IsNone() && Quests->GetQuestData(QuestId, Quest);
	const EAPQuestState State = APComputeQuestState(Quests, QuestId);
	if (TitleText) TitleText->SetText(bHasQuest ? Quest.Title : FText::GetEmpty());
	if (StoryText) StoryText->SetText(bHasQuest ? Quest.Description : FText::GetEmpty());
	if (StateText) StateText->SetText(bHasQuest ? APQuestStateText(State) : FText::GetEmpty());
	if (ObjectiveText)
	{
		TArray<FString> Lines;
		if (bHasQuest)
		{
			const bool bTracked = State == EAPQuestState::InProgress || State == EAPQuestState::ReadyToTurnIn;
			for (int32 Index = 0; Index < Quest.Objectives.Num(); ++Index)
			{
				const FAPQuestObjective& Objective = Quest.Objectives[Index];
				const FString Label = Objective.Description.IsEmpty() ? Objective.TargetId.ToString() : Objective.Description.ToString();
				const int32 Progress = bTracked ? FMath::Min(Quests->GetObjectiveProgress(QuestId, Index), Objective.Count) : (State == EAPQuestState::Completed ? Objective.Count : 0);
				Lines.Add(FString::Printf(TEXT("· %s (%d/%d)"), *Label, Progress, Objective.Count));
			}
		}
		ObjectiveText->SetText(FText::FromString(FString::Join(Lines, TEXT("\n"))));
	}
	if (RewardText)
	{
		TArray<FString> Parts;
		if (bHasQuest && Quest.RewardExperience > 0) Parts.Add(FString::Printf(TEXT("EXP %d"), Quest.RewardExperience));
		if (bHasQuest && Quest.RewardGold > 0) Parts.Add(FString::Printf(TEXT("%d 골드"), Quest.RewardGold));
		if (bHasQuest && Quest.RewardItems.Num() > 0) Parts.Add(FString::Printf(TEXT("아이템 %d종"), Quest.RewardItems.Num()));
		RewardText->SetText(FText::FromString(FString::Join(Parts, TEXT(" · "))));
	}
	const bool bActive = State == EAPQuestState::InProgress || State == EAPQuestState::ReadyToTurnIn;
	if (AbandonButton) AbandonButton->SetVisibility(bHasQuest && bActive ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (AcceptButton) AcceptButton->SetVisibility(bHasQuest && State == EAPQuestState::Available && Quest.GiverNpcId.IsNone() ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (bHasQuest) OnQuestDetailRefreshed(QuestId, Quest, State);
}

void UAPQuestDetailWidget::AbandonQuest()
{
	if (UAPQuestComponent* Quests = GetQuestComponent(); Quests && !QuestId.IsNone()) Quests->AbandonQuest(QuestId);
}

void UAPQuestDetailWidget::AcceptQuest()
{
	if (UAPQuestComponent* Quests = GetQuestComponent(); Quests && !QuestId.IsNone()) Quests->AcceptQuest(QuestId, nullptr);
}

// ------------------------------------------------------------------ NPC dialog

UAPQuestComponent* UAPQuestDialogWidget::GetQuestComponent() const { return FindQuestComponent(this); }

void UAPQuestDialogWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (QuestComboBox) QuestComboBox->OnSelectionChanged.AddUniqueDynamic(this, &ThisClass::HandleSelection);
	if (AcceptButton) AcceptButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleAccept);
	if (TurnInButton) TurnInButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleTurnIn);
	if (CloseButton) CloseButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClose);
	if (UAPQuestComponent* Quests = GetQuestComponent()) Quests->OnQuestLogChanged.AddUniqueDynamic(this, &ThisClass::Refresh);
	Refresh();
}

void UAPQuestDialogWidget::NativeDestruct()
{
	if (UAPQuestComponent* Quests = GetQuestComponent()) Quests->OnQuestLogChanged.RemoveDynamic(this, &ThisClass::Refresh);
	Super::NativeDestruct();
}

void UAPQuestDialogWidget::SetNpc(APNPCBase* InNpc)
{
	Npc = InNpc;
	Refresh();
}

TArray<FName> UAPQuestDialogWidget::GetAvailableQuests() const
{
	const UAPQuestComponent* Quests = GetQuestComponent();
	return Quests && Npc.IsValid() ? Quests->GetAvailableQuestsFromNpc(Npc->GetNpcId()) : TArray<FName>();
}

TArray<FName> UAPQuestDialogWidget::GetTurnInQuests() const
{
	const UAPQuestComponent* Quests = GetQuestComponent();
	return Quests && Npc.IsValid() ? Quests->GetTurnInQuestsForNpc(Npc->GetNpcId()) : TArray<FName>();
}

void UAPQuestDialogWidget::AcceptQuest(FName QuestId) { if (UAPQuestComponent* Quests = GetQuestComponent()) Quests->AcceptQuest(QuestId, Npc.Get()); }
void UAPQuestDialogWidget::TurnInQuest(FName QuestId) { if (UAPQuestComponent* Quests = GetQuestComponent()) Quests->TurnInQuest(QuestId, Npc.Get()); }

void UAPQuestDialogWidget::Refresh()
{
	const TArray<FName> Available = GetAvailableQuests();
	const TArray<FName> TurnIn = GetTurnInQuests();
	ListedQuests = TurnIn;
	for (FName Id : Available) ListedQuests.AddUnique(Id);
	if (!ListedQuests.Contains(SelectedQuest)) SelectedQuest = ListedQuests.IsEmpty() ? NAME_None : ListedQuests[0];
	bRefreshing = true;
	if (QuestComboBox)
	{
		QuestComboBox->ClearOptions();
		const UAPQuestComponent* Quests = GetQuestComponent();
		for (int32 Index = 0; Index < ListedQuests.Num(); ++Index)
		{
			FAPQuestRow Row;
			if (Quests) Quests->GetQuestData(ListedQuests[Index], Row);
			QuestComboBox->AddOption(FString::Printf(TEXT("%d. [%s] %s"), Index + 1,
				TurnIn.Contains(ListedQuests[Index]) ? TEXT("완료") : TEXT("수락"), *Row.Title.ToString()));
		}
		QuestComboBox->SetSelectedIndex(ListedQuests.IndexOfByKey(SelectedQuest));
	}
	bRefreshing = false;
	RefreshSelection();
	OnQuestDialogRefreshed(Available, TurnIn);
}

void UAPQuestDialogWidget::HandleSelection(FString Item, ESelectInfo::Type SelectionType)
{
	if (bRefreshing || !QuestComboBox) return;
	const int32 Index = QuestComboBox->GetSelectedIndex();
	SelectedQuest = ListedQuests.IsValidIndex(Index) ? ListedQuests[Index] : NAME_None;
	RefreshSelection();
}

void UAPQuestDialogWidget::RefreshSelection()
{
	FAPQuestRow Row;
	const UAPQuestComponent* Quests = GetQuestComponent();
	const bool bValid = !SelectedQuest.IsNone() && Quests && Quests->GetQuestData(SelectedQuest, Row);
	if (TitleText) TitleText->SetText(bValid ? Row.Title : FText::GetEmpty());
	if (StoryText) StoryText->SetText(bValid ? Row.Description : FText::GetEmpty());
	if (AcceptButton) AcceptButton->SetVisibility(GetAvailableQuests().Contains(SelectedQuest) ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (TurnInButton) TurnInButton->SetVisibility(GetTurnInQuests().Contains(SelectedQuest) ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (EmptyText)
	{
		EmptyText->SetText(NSLOCTEXT("Quest", "NpcEmpty", "현재 받을 수 있거나 완료할 퀘스트가 없습니다."));
		EmptyText->SetVisibility(ListedQuests.IsEmpty() ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}
