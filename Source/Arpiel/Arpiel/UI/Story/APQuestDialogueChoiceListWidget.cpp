#include "Arpiel/UI/Story/APQuestDialogueChoiceListWidget.h"

#include "Arpiel/UI/Story/APQuestDialogueChoiceWidget.h"
#include "Components/ScrollBox.h"

void UAPQuestDialogueChoiceListWidget::SetChoices(const TArray<FAPNPCDialogueChoice>& Choices)
{
	ClearChoices();
	for (const FAPNPCDialogueChoice& Choice : Choices)
	{
		AddChoice(Choice);
	}
}

void UAPQuestDialogueChoiceListWidget::AddChoice(const FAPNPCDialogueChoice& Choice)
{
	if (!IsValid(ChoiceScrollBox) || !ChoiceButtonClass)
	{
		return;
	}

	UAPQuestDialogueChoiceWidget* ChoiceWidget = CreateWidget<UAPQuestDialogueChoiceWidget>(this, ChoiceButtonClass);
	if (!IsValid(ChoiceWidget))
	{
		return;
	}

	ChoiceWidget->SetChoice(Choice);
	ChoiceWidget->OnChoiceClicked.AddDynamic(this, &ThisClass::HandleChoiceClicked);
	ChoiceScrollBox->AddChild(ChoiceWidget);
}

void UAPQuestDialogueChoiceListWidget::ClearChoices()
{
	if (IsValid(ChoiceScrollBox))
	{
		ChoiceScrollBox->ClearChildren();
	}
}

bool UAPQuestDialogueChoiceListWidget::HasChoices() const
{
	return IsValid(ChoiceScrollBox) && ChoiceScrollBox->GetChildrenCount() > 0;
}

void UAPQuestDialogueChoiceListWidget::HandleChoiceClicked(FAPNPCDialogueChoice Choice)
{
	OnChoiceSelected.Broadcast(Choice);
}
