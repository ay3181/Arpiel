#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APQuestDialogueWidget.generated.h"

class UButton;
class UImage;
class UTextBlock;
class UTexture2D;
class UWidget;

/** Data displayed by the compact, NPC-only dialogue widget. */
USTRUCT(BlueprintType)
struct FAPQuestDialogueViewData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Dialogue")
	FText SpeakerName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Dialogue", meta = (MultiLine = "true"))
	FText DialogueText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Dialogue")
	TObjectPtr<UTexture2D> NPCBodyTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Dialogue")
	TObjectPtr<UTexture2D> NPCFaceTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Dialogue|Face", meta = (MakeStructureDefaultValue = "0.0,0.0"))
	FVector2D NPCFaceOffset = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Dialogue|Face", meta = (ClampMin = "0.01"))
	float NPCFaceScale = 1.0f;

	/** Shows the Accept and Decline controls. Typically true only when offering a quest. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Dialogue|Choice")
	bool bShowQuestChoices = false;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FAPQuestDialogueAdvanceRequested);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FAPQuestDialogueAccepted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FAPQuestDialogueDeclined);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FAPQuestDialogueCloseRequested);

/**
 * NPC-only dialogue presentation widget for quest offers, reports, and compact story lines.
 * Controllers own dialogue ordering and Data Table lookup; this widget only presents resolved data.
 */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPQuestDialogueWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Quest Dialogue|Events")
	FAPQuestDialogueAdvanceRequested OnAdvanceRequested;

	UPROPERTY(BlueprintAssignable, Category = "Quest Dialogue|Events")
	FAPQuestDialogueAccepted OnQuestAccepted;

	UPROPERTY(BlueprintAssignable, Category = "Quest Dialogue|Events")
	FAPQuestDialogueDeclined OnQuestDeclined;

	UPROPERTY(BlueprintAssignable, Category = "Quest Dialogue|Events")
	FAPQuestDialogueCloseRequested OnCloseRequested;

	/** Updates NPC name, text, standing art, and choice-button visibility. Empty dialogue closes the widget. */
	UFUNCTION(BlueprintCallable, Category = "Quest Dialogue")
	void PresentDialogue(const FAPQuestDialogueViewData& ViewData);

	UFUNCTION(BlueprintCallable, Category = "Quest Dialogue")
	void RequestAdvance();

	UFUNCTION(BlueprintCallable, Category = "Quest Dialogue")
	void RequestAcceptQuest();

	UFUNCTION(BlueprintCallable, Category = "Quest Dialogue")
	void RequestDeclineQuest();

	UFUNCTION(BlueprintCallable, Category = "Quest Dialogue")
	bool RequestDialogueClose();

	UFUNCTION(BlueprintPure, Category = "Quest Dialogue")
	const FAPQuestDialogueViewData& GetCurrentViewData() const { return CurrentViewData; }

protected:
	virtual void NativeOnInitialized() override;

	/** Implement in WBP for typewriter, standing fade, or choice-button animations. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Quest Dialogue|Animation")
	void OnDialoguePresented(const FAPQuestDialogueViewData& ViewData);

	/** WBP widget names: SpeakerNameText, DialogueText, NPCBodyImage, NPCFaceImage. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SpeakerNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DialogueText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> NPCBodyImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> NPCFaceImage;

	/** Optional WBP widget names: NextButton, AcceptButton, DeclineButton, QuestChoicePanel. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> NextButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> AcceptButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> DeclineButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> QuestChoicePanel;

private:
	UFUNCTION()
	void HandleNextButtonClicked();

	UFUNCTION()
	void HandleAcceptButtonClicked();

	UFUNCTION()
	void HandleDeclineButtonClicked();

	void SetImageTexture(UImage* Image, UTexture2D* Texture) const;
	void SetQuestChoicesVisible(bool bVisible) const;

	UPROPERTY(Transient)
	FAPQuestDialogueViewData CurrentViewData;
};
