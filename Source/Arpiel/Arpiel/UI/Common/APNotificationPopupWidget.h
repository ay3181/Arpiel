// Generic "알림" popup: title, message and two buttons (예/아니오, 수락/거절 ...), optional auto-decline timer.
// Party / guild popups use 10 seconds (Project Settings > Arpiel MMO > Invite Timeout Seconds).

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APNotificationPopupWidget.generated.h"

class UButton;
class UTextBlock;

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPNotificationPopupWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	/** C++: Callback receives true for accept / yes. TimeoutSeconds <= 0 = no timer (the popup waits). */
	void ShowNotification(const FText& InTitle, const FText& InMessage, const FText& InAcceptLabel, const FText& InDeclineLabel, float InTimeoutSeconds, TFunction<void(bool)> InCallback);

	/** Blueprint version without callback (bind OnNotificationAnswered). */
	UFUNCTION(BlueprintCallable, Category = "Notification")
	void ShowSimpleNotification(FText InTitle, FText InMessage, FText InAcceptLabel, FText InDeclineLabel, float InTimeoutSeconds = 0.0f);

	/** Accept / decline buttons (also called automatically on timeout with false). */
	UFUNCTION(BlueprintCallable, Category = "Notification")
	void Respond(bool bAccept);

	UFUNCTION(BlueprintPure, Category = "Notification") FText GetTitle() const { return Title; }
	UFUNCTION(BlueprintPure, Category = "Notification") FText GetMessage() const { return Message; }
	UFUNCTION(BlueprintPure, Category = "Notification") float GetRemainingSeconds() const { return RemainingSeconds; }
	UFUNCTION(BlueprintPure, Category = "Notification") bool IsWaitingForAnswer() const { return bActive; }

	UFUNCTION(BlueprintImplementableEvent, Category = "Notification")
	void OnNotificationShown(const FText& InTitle, const FText& InMessage, float InTimeoutSeconds);

	UFUNCTION(BlueprintImplementableEvent, Category = "Notification")
	void OnNotificationAnswered(bool bAccepted);

	/** Native: fired after every answer (the controller shows the next queued popup). */
	FSimpleMulticastDelegate OnPopupClosed;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	/** Subclasses send the answer somewhere (invites -> server). Default runs the C++ callback. */
	virtual void HandleResponse(bool bAccept);

	/** "알림명" */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> TitleText;
	/** "알림 내용" */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> MessageText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> AcceptButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> DeclineButton;
	/** Text inside the buttons ("예" / "수락" ...). */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> AcceptLabelText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> DeclineLabelText;
	/** Optional countdown ("10"). Hidden when there is no timer. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> TimerText;

	/** Removes the popup from the screen after an answer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Notification")
	bool bRemoveOnRespond = true;

private:
	UFUNCTION() void HandleAcceptClicked() { Respond(true); }
	UFUNCTION() void HandleDeclineClicked() { Respond(false); }
	void ApplyTexts();

	FText Title;
	FText Message;
	FText AcceptLabel;
	FText DeclineLabel;
	float RemainingSeconds = 0.0f;
	bool bHasTimeout = false;
	bool bActive = false;
	int32 LastShownSecond = -1;
	TFunction<void(bool)> Callback;
};
