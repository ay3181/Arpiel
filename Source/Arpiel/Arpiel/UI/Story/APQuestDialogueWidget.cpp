#include "Arpiel/UI/Story/APQuestDialogueWidget.h"

#include "Arpiel/UI/APUIManagerSubsystem.h"
#include "Blueprint/WidgetTree.h"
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
	if (IsValid(ChoiceList))
	{
		ChoiceList->OnChoiceSelected.AddDynamic(this, &ThisClass::HandleDialogueChoiceSelected);
	}
}

void UAPQuestDialogueWidget::OnPopped_Implementation()
{
	Super::OnPopped_Implementation();
	if (!bCloseEventBroadcast)
	{
		bCloseEventBroadcast = true;
		OnCloseRequested.Broadcast();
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
	if (IsValid(RegionNameText))
	{
		RegionNameText->SetText(CurrentViewData.RegionName);
	}
	if (IsValid(DialogueText))
	{
		DialogueText->SetText(CurrentViewData.DialogueText);
	}

	SetImageTexture(NPCBodyImage, CurrentViewData.NPCBodyTexture);
	SetImageTexture(NPCFaceImage, CurrentViewData.NPCFaceTexture);
	UWidget* PortraitContainer = IsValid(NPCContainer)
		? NPCContainer.Get()
		: (WidgetTree ? WidgetTree->FindWidget(FName(TEXT("NPCContainer"))) : nullptr);
	if (IsValid(PortraitContainer))
	{
		PortraitContainer->SetRenderScale(FVector2D(CurrentViewData.bMirrorNPC ? -1.0f : 1.0f, 1.0f));
	}
	if (IsValid(NPCFaceImage))
	{
		NPCFaceImage->SetRenderTranslation(CurrentViewData.NPCFaceOffset);
		const float FaceScale = FMath::Max(CurrentViewData.NPCFaceScale, 0.01f);
		NPCFaceImage->SetRenderScale(FVector2D(FaceScale, FaceScale));
	}
	SetQuestChoicesVisible(CurrentViewData.bShowQuestChoices, CurrentViewData.bAllowDecline);
	if (CurrentViewData.bShowQuestChoices && !IsValid(AcceptButton) && IsValid(ChoiceList))
	{
		// No dedicated Accept/Decline buttons in the WBP: show them as entries in the choice list.
		TArray<FAPNPCDialogueChoice> QuestChoices;
		FAPNPCDialogueChoice& AcceptChoice = QuestChoices.AddDefaulted_GetRef();
		AcceptChoice.ChoiceText = NSLOCTEXT("NPCDialogue", "AcceptQuestChoice", "수락");
		AcceptChoice.ChoiceType = EAPNPCDialogueChoiceType::QuestAccept;
		if (CurrentViewData.bAllowDecline && !IsValid(DeclineButton))
		{
			FAPNPCDialogueChoice& DeclineChoice = QuestChoices.AddDefaulted_GetRef();
			DeclineChoice.ChoiceText = NSLOCTEXT("NPCDialogue", "DeclineQuestChoice", "거절");
			DeclineChoice.ChoiceType = EAPNPCDialogueChoiceType::QuestDecline;
		}
		SetDialogueChoices(QuestChoices);
	}
	OnDialoguePresented(CurrentViewData);
}

void UAPQuestDialogueWidget::RequestAdvance()
{
	if (!CurrentViewData.DialogueText.IsEmptyOrWhitespace() && !CurrentViewData.bShowQuestChoices &&
		(!IsValid(ChoiceList) || !ChoiceList->HasChoices()))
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
	if (CurrentViewData.bShowQuestChoices && CurrentViewData.bAllowDecline)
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

	if (!bCloseEventBroadcast)
	{
		bCloseEventBroadcast = true;
		OnCloseRequested.Broadcast();
	}
	return UIManager->RequestPopWidget();
}

void UAPQuestDialogueWidget::SetDialogueChoices(const TArray<FAPNPCDialogueChoice>& Choices)
{
	if (IsValid(ChoiceList))
	{
		ChoiceList->SetChoices(Choices);
	}
	if (IsValid(NextButton))
	{
		NextButton->SetVisibility(Choices.IsEmpty() ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}

void UAPQuestDialogueWidget::SetNPCInteractionChoices(const FName GeneralDialogueId, const TArray<FAPNPCDialogueChoice>& TurnInQuestChoices, const TArray<FAPNPCDialogueChoice>& AvailableQuestChoices, const TArray<FAPNPCDialogueChoice>& ExtraChoices)
{
	TArray<FAPNPCDialogueChoice> Choices;
	Choices.Reserve(2 + TurnInQuestChoices.Num() + AvailableQuestChoices.Num() + ExtraChoices.Num());

	FAPNPCDialogueChoice TalkChoice;
	TalkChoice.ChoiceText = NSLOCTEXT("NPCDialogue", "TalkChoice", "대화");
	TalkChoice.ChoiceType = EAPNPCDialogueChoiceType::GeneralDialogue;
	TalkChoice.TargetId = GeneralDialogueId;
	Choices.Add(TalkChoice);

	for (FAPNPCDialogueChoice QuestChoice : TurnInQuestChoices)
	{
		QuestChoice.ChoiceType = EAPNPCDialogueChoiceType::QuestReport;
		Choices.Add(MoveTemp(QuestChoice));
	}

	for (FAPNPCDialogueChoice QuestChoice : AvailableQuestChoices)
	{
		QuestChoice.ChoiceType = EAPNPCDialogueChoiceType::QuestOffer;
		Choices.Add(MoveTemp(QuestChoice));
	}
	Choices.Append(ExtraChoices);

	FAPNPCDialogueChoice EndChoice;
	EndChoice.ChoiceText = NSLOCTEXT("NPCDialogue", "EndConversationChoice", "대화 종료");
	EndChoice.ChoiceType = EAPNPCDialogueChoiceType::EndConversation;
	Choices.Add(EndChoice);

	SetDialogueChoices(Choices);
}

void UAPQuestDialogueWidget::AddDialogueChoice(const FAPNPCDialogueChoice& Choice)
{
	if (IsValid(ChoiceList))
	{
		ChoiceList->AddChoice(Choice);
	}
}

void UAPQuestDialogueWidget::ClearDialogueChoices()
{
	if (IsValid(ChoiceList))
	{
		ChoiceList->ClearChoices();
	}
	if (IsValid(NextButton))
	{
		NextButton->SetVisibility(ESlateVisibility::Visible);
	}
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

void UAPQuestDialogueWidget::HandleDialogueChoiceSelected(FAPNPCDialogueChoice Choice)
{
	if (Choice.ChoiceType == EAPNPCDialogueChoiceType::QuestAccept)
	{
		RequestAcceptQuest();
		return;
	}
	if (Choice.ChoiceType == EAPNPCDialogueChoiceType::QuestDecline)
	{
		RequestDeclineQuest();
		return;
	}
	OnDialogueOptionSelected.Broadcast(Choice);
	if (Choice.ChoiceType == EAPNPCDialogueChoiceType::EndConversation)
	{
		RequestDialogueClose();
	}
}

void UAPQuestDialogueWidget::SetImageTexture(UImage* Image, UTexture2D* Texture) const
{
	if (IsValid(Image) && IsValid(Texture))
	{
		Image->SetBrushFromTexture(Texture, true);
	}
}

void UAPQuestDialogueWidget::SetQuestChoicesVisible(const bool bVisible, const bool bAllowDecline) const
{
	if (IsValid(QuestChoicePanel))
	{
		QuestChoicePanel->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (IsValid(AcceptButton))
	{
		AcceptButton->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (IsValid(DeclineButton))
	{
		DeclineButton->SetVisibility(bVisible && bAllowDecline ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}
