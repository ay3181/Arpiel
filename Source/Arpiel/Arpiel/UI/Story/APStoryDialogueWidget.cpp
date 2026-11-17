#include "Arpiel/UI/Story/APStoryDialogueWidget.h"

#include "Arpiel/UI/APUIManagerSubsystem.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"

void UAPStoryDialogueWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (IsValid(NextButton))
	{
		NextButton->OnClicked.AddDynamic(this, &ThisClass::HandleNextButtonClicked);
	}
}

void UAPStoryDialogueWidget::PresentDialogue(const FAPStoryDialogueViewData& ViewData)
{
	// An empty row is the explicit end marker used by the dialogue controller.
	if (ViewData.DialogueText.IsEmptyOrWhitespace())
	{
		RequestStoryClose();
		return;
	}

	CurrentViewData = ViewData;

	if (IsValid(LocationText))
	{
		LocationText->SetText(CurrentViewData.LocationLabel);
	}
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
	SetImageTexture(PlayerBodyImage, CurrentViewData.PlayerBodyTexture);
	SetImageTexture(PlayerFaceImage, CurrentViewData.PlayerFaceTexture);
	ApplyFaceTransform(NPCFaceImage, CurrentViewData.NPCFaceOffset, CurrentViewData.NPCFaceScale);
	ApplyFaceTransform(PlayerFaceImage, CurrentViewData.PlayerFaceOffset, CurrentViewData.PlayerFaceScale);
	SetStandingEmphasis(CurrentViewData.SpeakerSide);
	SetBubbleType(CurrentViewData.BubbleType);
	SetTailMode(CurrentViewData.TailMode);
	OnDialoguePresented(CurrentViewData);
}

void UAPStoryDialogueWidget::RequestAdvance()
{
	if (!CurrentViewData.DialogueText.IsEmptyOrWhitespace())
	{
		OnAdvanceRequested.Broadcast();
	}
}

bool UAPStoryDialogueWidget::RequestStoryClose()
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

void UAPStoryDialogueWidget::SetTailMode(const EAPStoryTailMode NewTailMode)
{
	const EAPStoryTailMode PreviousTailMode = CurrentViewData.TailMode;
	CurrentViewData.TailMode = NewTailMode;

	if (!bWidgetControlsTailVisibility)
	{
		ApplyTailModeInstant(NewTailMode);
	}

	OnTailModeChanged(PreviousTailMode, NewTailMode);
}

void UAPStoryDialogueWidget::ApplyTailModeInstant(const EAPStoryTailMode NewTailMode)
{
	if (IsValid(LeftTailImage))
	{
		LeftTailImage->SetVisibility(NewTailMode == EAPStoryTailMode::Left || NewTailMode == EAPStoryTailMode::Both
			? ESlateVisibility::Visible
			: ESlateVisibility::Hidden);
	}
	if (IsValid(RightTailImage))
	{
		RightTailImage->SetVisibility(NewTailMode == EAPStoryTailMode::Right || NewTailMode == EAPStoryTailMode::Both
			? ESlateVisibility::Visible
			: ESlateVisibility::Hidden);
	}
}

void UAPStoryDialogueWidget::SetBubbleType(const EAPStoryBubbleType NewBubbleType)
{
	CurrentViewData.BubbleType = NewBubbleType;

	if (IsValid(DefaultBubble))
	{
		DefaultBubble->SetVisibility(NewBubbleType == EAPStoryBubbleType::Default
			? ESlateVisibility::Visible
			: ESlateVisibility::Hidden);
	}
	if (IsValid(ShoutBubble))
	{
		ShoutBubble->SetVisibility(NewBubbleType == EAPStoryBubbleType::Shout
			? ESlateVisibility::Visible
			: ESlateVisibility::Hidden);
	}

	OnBubbleTypeChanged(NewBubbleType);
}

void UAPStoryDialogueWidget::SetStandingEmphasis(const EAPStorySpeakerSide ActiveSpeaker)
{
	CurrentViewData.SpeakerSide = ActiveSpeaker;

	const float NPCBrightness = ActiveSpeaker == EAPStorySpeakerSide::NPC ? ActiveStandingBrightness : InactiveStandingBrightness;
	const float PlayerBrightness = ActiveSpeaker == EAPStorySpeakerSide::Player ? ActiveStandingBrightness : InactiveStandingBrightness;

	if (IsValid(NPCBodyImage))
	{
		NPCBodyImage->SetColorAndOpacity(FLinearColor(NPCBrightness, NPCBrightness, NPCBrightness, 1.0f));
	}
	if (IsValid(NPCFaceImage))
	{
		NPCFaceImage->SetColorAndOpacity(FLinearColor(NPCBrightness, NPCBrightness, NPCBrightness, 1.0f));
	}
	if (IsValid(PlayerBodyImage))
	{
		PlayerBodyImage->SetColorAndOpacity(FLinearColor(PlayerBrightness, PlayerBrightness, PlayerBrightness, 1.0f));
	}
	if (IsValid(PlayerFaceImage))
	{
		PlayerFaceImage->SetColorAndOpacity(FLinearColor(PlayerBrightness, PlayerBrightness, PlayerBrightness, 1.0f));
	}
}

void UAPStoryDialogueWidget::HandleNextButtonClicked()
{
	RequestAdvance();
}

void UAPStoryDialogueWidget::SetImageTexture(UImage* Image, UTexture2D* Texture) const
{
	if (IsValid(Image) && IsValid(Texture))
	{
		Image->SetBrushFromTexture(Texture, true);
	}
}

void UAPStoryDialogueWidget::ApplyFaceTransform(UImage* FaceImage, const FVector2D& FaceOffset, const float FaceScale) const
{
	if (!IsValid(FaceImage))
	{
		return;
	}

	FaceImage->SetRenderTranslation(FaceOffset);
	const float ClampedFaceScale = FMath::Max(FaceScale, 0.01f);
	FaceImage->SetRenderScale(FVector2D(ClampedFaceScale, ClampedFaceScale));
}
