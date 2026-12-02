#include "Arpiel/UI/Common/APNotificationPopupWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"

void UAPNotificationPopupWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (AcceptButton) AcceptButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleAcceptClicked);
	if (DeclineButton) DeclineButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleDeclineClicked);
	ApplyTexts();
}

void UAPNotificationPopupWidget::ShowNotification(const FText& InTitle, const FText& InMessage, const FText& InAcceptLabel, const FText& InDeclineLabel, float InTimeoutSeconds, TFunction<void(bool)> InCallback)
{
	Title = InTitle;
	Message = InMessage;
	AcceptLabel = InAcceptLabel.IsEmpty() ? NSLOCTEXT("Notification", "Yes", "예") : InAcceptLabel;
	DeclineLabel = InDeclineLabel.IsEmpty() ? NSLOCTEXT("Notification", "No", "아니오") : InDeclineLabel;
	bHasTimeout = InTimeoutSeconds > 0.0f;
	RemainingSeconds = bHasTimeout ? InTimeoutSeconds : 0.0f;
	LastShownSecond = -1;
	Callback = MoveTemp(InCallback);
	bActive = true;
	ApplyTexts();
	SetVisibility(ESlateVisibility::Visible);
	OnNotificationShown(Title, Message, InTimeoutSeconds);
}

void UAPNotificationPopupWidget::ShowSimpleNotification(FText InTitle, FText InMessage, FText InAcceptLabel, FText InDeclineLabel, float InTimeoutSeconds)
{
	ShowNotification(InTitle, InMessage, InAcceptLabel, InDeclineLabel, InTimeoutSeconds, nullptr);
}

void UAPNotificationPopupWidget::ApplyTexts()
{
	if (TitleText) TitleText->SetText(Title);
	if (MessageText) MessageText->SetText(Message);
	if (AcceptLabelText) AcceptLabelText->SetText(AcceptLabel);
	if (DeclineLabelText) DeclineLabelText->SetText(DeclineLabel);
	if (TimerText) TimerText->SetVisibility(bHasTimeout ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void UAPNotificationPopupWidget::Respond(bool bAccept)
{
	if (!bActive) return;
	bActive = false;
	HandleResponse(bAccept);
	OnNotificationAnswered(bAccept);
	if (bRemoveOnRespond) RemoveFromParent();
	OnPopupClosed.Broadcast();
}

void UAPNotificationPopupWidget::HandleResponse(bool bAccept)
{
	if (Callback)
	{
		TFunction<void(bool)> LocalCallback = MoveTemp(Callback);
		Callback = nullptr;
		LocalCallback(bAccept);
	}
}

void UAPNotificationPopupWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!bActive || !bHasTimeout) return;
	RemainingSeconds -= InDeltaTime;
	const int32 Second = FMath::Max(0, FMath::CeilToInt(RemainingSeconds));
	if (TimerText && Second != LastShownSecond)
	{
		LastShownSecond = Second;
		TimerText->SetText(FText::AsNumber(Second));
	}
	if (RemainingSeconds <= 0.0f) Respond(false);
}
