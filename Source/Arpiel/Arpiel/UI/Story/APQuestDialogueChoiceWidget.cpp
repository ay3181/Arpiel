#include "Arpiel/UI/Story/APQuestDialogueChoiceWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"

void UAPQuestDialogueChoiceWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// BindWidgetOptional only binds variables marked as Is Variable in the WBP.
	// Fall back to the first button in the choice WBP so a renamed/unmarked button still works.
	if (!IsValid(ChoiceButton) && WidgetTree)
	{
		TArray<UWidget*> Widgets;
		WidgetTree->GetAllWidgets(Widgets);
		for (UWidget* Widget : Widgets)
		{
			if (UButton* CandidateButton = Cast<UButton>(Widget))
			{
				ChoiceButton = CandidateButton;
				break;
			}
		}
	}

	if (IsValid(ChoiceButton))
	{
		ChoiceButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleChoiceButtonClicked);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("NPC dialogue choice widget '%s' has no UButton child to bind."), *GetNameSafe(this));
	}
}

void UAPQuestDialogueChoiceWidget::SetChoice(const FAPNPCDialogueChoice& InChoice)
{
	Choice = InChoice;
	if (IsValid(ChoiceText))
	{
		ChoiceText->SetText(Choice.ChoiceText);
	}
}

void UAPQuestDialogueChoiceWidget::HandleChoiceButtonClicked()
{
	UE_LOG(LogTemp, Log, TEXT("NPC dialogue choice button clicked: '%s' (target '%s')."), *Choice.ChoiceText.ToString(), *Choice.TargetId.ToString());
	OnChoiceClicked.Broadcast(Choice);
}
