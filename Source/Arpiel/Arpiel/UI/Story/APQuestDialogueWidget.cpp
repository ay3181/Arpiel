#include "Arpiel/UI/Story/APQuestDialogueWidget.h"

#include "Arpiel/UI/APUIManagerSubsystem.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"

void UAPQuestDialogueWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (IsValid(NextButton))
	{
		NextButton->OnClicked.AddDynamic(this, &ThisClass::HandleNextButtonClicked);
	}
	if (IsValid(AcceptButton))
	{
		AcceptButton->OnClicked.AddDynamic(this, &ThisClass::HandleAcceptButtonClicked);
	}
	if (IsValid(DeclineButton))
	{
		DeclineButton->OnClicked.AddDynamic(this, &ThisClass::HandleDeclineButtonClicked);
	}
}

void UAPQuestDialogueWidget::PresentDialogue(const FAPQuestDialogueViewData& ViewData)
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

	SetImageTexture(NPCBodyImage, CurrentViewData.NPCBodyTexture);
	SetImageTexture(NPCFaceImage, CurrentViewData.NPCFaceTexture);
	if (IsValid(NPCFaceImage))
	{
		NPCFaceImage->SetRenderTranslation(CurrentViewData.NPCFaceOffset);
		const float FaceScale = FMath::Max(CurrentViewData.NPCFaceScale, 0.01f);
		NPCFaceImage->SetRenderScale(FVector2D(FaceScale, FaceScale));
	}
	SetQuestChoicesVisible(CurrentViewData.bShowQuestChoices);
	OnDialoguePresented(CurrentViewData);
}

void UAPQuestDialogueWidget::RequestAdvance()
{
	if (!CurrentViewData.DialogueText.IsEmptyOrWhitespace() && !CurrentViewData.bShowQuestChoices)
	{
		OnAdvanceRequested.Broadcast();
	}
}

void UAPQuestDialogueWidget::RequestAcceptQuest()
{
	if (CurrentViewData.bShowQuestChoices)
	{
		OnQuestAccepted.Broadcast();
	}
}

void UAPQuestDialogueWidget::RequestDeclineQuest()
{
	if (CurrentViewData.bShowQuestChoices)
	{
		OnQuestDeclined.Broadcast();
	}
}

bool UAPQuestDialogueWidget::RequestDialogueClose()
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

void UAPQuestDialogueWidget::HandleNextButtonClicked()
{
	RequestAdvance();
}

void UAPQuestDialogueWidget::HandleAcceptButtonClicked()
{
	RequestAcceptQuest();
}

void UAPQuestDialogueWidget::HandleDeclineButtonClicked()
{
	RequestDeclineQuest();
}

void UAPQuestDialogueWidget::SetImageTexture(UImage* Image, UTexture2D* Texture) const
{
	if (IsValid(Image) && IsValid(Texture))
	{
		Image->SetBrushFromTexture(Texture, true);
	}
}

void UAPQuestDialogueWidget::SetQuestChoicesVisible(const bool bVisible) const
{
	if (IsValid(QuestChoicePanel))
	{
		QuestChoicePanel->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		return;
	}

	if (IsValid(AcceptButton))
	{
		AcceptButton->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (IsValid(DeclineButton))
	{
		DeclineButton->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}
