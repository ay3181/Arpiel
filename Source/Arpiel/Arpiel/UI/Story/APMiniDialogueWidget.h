#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APMiniDialogueWidget.generated.h"

class UButton;
class UTextBlock;

/** Minimal notification-style dialogue: speaker name and text only. */
USTRUCT(BlueprintType)
struct FAPMiniDialogueViewData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mini Dialogue")
	FText SpeakerName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mini Dialogue", meta = (MultiLine = "true"))
	FText DialogueText;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FAPMiniDialogueAdvanceRequested);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FAPMiniDialogueCloseRequested);

/** Lightweight notification dialogue widget. It contains no character art, tails, location, or choices. */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPMiniDialogueWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Mini Dialogue|Events")
	FAPMiniDialogueAdvanceRequested OnAdvanceRequested;

	UPROPERTY(BlueprintAssignable, Category = "Mini Dialogue|Events")
	FAPMiniDialogueCloseRequested OnCloseRequested;

	/** Displays a notification. Empty text is treated as the explicit close marker. */
	UFUNCTION(BlueprintCallable, Category = "Mini Dialogue")
	void PresentDialogue(const FAPMiniDialogueViewData& ViewData);

	/** For an optional click catcher/button. Sequence ownership remains with the caller. */
	UFUNCTION(BlueprintCallable, Category = "Mini Dialogue")
	void RequestAdvance();

	UFUNCTION(BlueprintCallable, Category = "Mini Dialogue")
	bool RequestDialogueClose();

	UFUNCTION(BlueprintPure, Category = "Mini Dialogue")
	const FAPMiniDialogueViewData& GetCurrentViewData() const { return CurrentViewData; }

protected:
	virtual void NativeOnInitialized() override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Mini Dialogue|Animation")
	void OnDialoguePresented(const FAPMiniDialogueViewData& ViewData);

	/** Optional WBP widgets: SpeakerNameText, DialogueText, NextButton. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SpeakerNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DialogueText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> NextButton;

private:
	UFUNCTION()
	void HandleNextButtonClicked();

	UPROPERTY(Transient)
	FAPMiniDialogueViewData CurrentViewData;
};
