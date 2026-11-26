#include "Arpiel/MMO/UI/APQuestWidgets.h"

#include "Arpiel/Character/NPC/APNPCBase.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/MMO/APQuestComponent.h"

static UAPQuestComponent* FindQuestComponent(const UUserWidget* Widget)
{
	const AAPPlayerState* State = Widget ? Widget->GetOwningPlayerState<AAPPlayerState>() : nullptr;
	return State ? State->GetQuests() : nullptr;
}

UAPQuestComponent* UAPQuestLogWidget::GetQuestComponent() const { return FindQuestComponent(this); }

void UAPQuestLogWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (UAPQuestComponent* Quests = GetQuestComponent())
	{
		Quests->OnQuestLogChanged.AddUniqueDynamic(this, &ThisClass::HandleQuestLogChanged);
		HandleQuestLogChanged();
	}
}

void UAPQuestLogWidget::NativeDestruct()
{
	if (UAPQuestComponent* Quests = GetQuestComponent()) Quests->OnQuestLogChanged.RemoveDynamic(this, &ThisClass::HandleQuestLogChanged);
	Super::NativeDestruct();
}

void UAPQuestLogWidget::HandleQuestLogChanged()
{
	if (const UAPQuestComponent* Quests = GetQuestComponent()) OnQuestLogRefreshed(Quests->GetActiveQuests());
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

// ------------------------------------------------------------------ NPC dialog

UAPQuestComponent* UAPQuestDialogWidget::GetQuestComponent() const { return FindQuestComponent(this); }

void UAPQuestDialogWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (UAPQuestComponent* Quests = GetQuestComponent()) Quests->OnQuestLogChanged.AddUniqueDynamic(this, &ThisClass::Refresh);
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
	OnQuestDialogRefreshed(GetAvailableQuests(), GetTurnInQuests());
}
