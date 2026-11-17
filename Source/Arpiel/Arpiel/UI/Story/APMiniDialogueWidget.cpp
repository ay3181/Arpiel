#include "Arpiel/UI/Story/APMiniDialogueWidget.h"

#include "Arpiel/UI/APUIManagerSubsystem.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"

void UAPMiniDialogueWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (IsValid(NextButton))
	{
		NextButton->OnClicked.AddDynamic(this, &ThisClass::HandleNextButtonClicked);
	}
}

void UAPMiniDialogueWidget::PresentDialogue(const FAPMiniDialogueViewData& ViewData)
{
	if (ViewData.DialogueText.IsEmptyOrWhitespace())
	{
		RequestDialogueClose();
		return;
	}

	CurrentViewData = ViewData;
	if (IsValid(SpeakerNameText))
	{
		SpeakerNameText->SetText(CurrentViewData.SpeakerName);
	}
	if (IsValid(DialogueText))
	{
		DialogueText->SetText(CurrentViewData.DialogueText);
	}
	OnDialoguePresented(CurrentViewData);
}

void UAPMiniDialogueWidget::RequestAdvance()
{
	if (!CurrentViewData.DialogueText.IsEmptyOrWhitespace())
	{
		OnAdvanceRequested.Broadcast();
	}
}

bool UAPMiniDialogueWidget::RequestDialogueClose()
{
	UGameInstance* GameInstance = GetGameInstance();
	UAPUIManagerSubsystem* UIManager = IsValid(GameInstance) ? GameInstance->GetSubsystem<UAPUIManagerSubsystem>() : nullptr;
	if (!IsValid(UIManager))
	{
		return false;
	}

	OnCloseRequested.Broadcast();
	return UIManager->RequestPopWidget();
}

void UAPMiniDialogueWidget::HandleNextButtonClicked()
{
	RequestAdvance();
}
