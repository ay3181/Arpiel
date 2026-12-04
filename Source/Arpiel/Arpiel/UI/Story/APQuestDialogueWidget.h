#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/UI/Story/APNPCDialogueData.h"
#include "Arpiel/UI/Story/APQuestDialogueChoiceListWidget.h"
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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Dialogue")
	FText RegionName;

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

	/** Mirror the portrait when DT_StoryCharacters has DefaultSide = Right. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Dialogue")
	bool bMirrorNPC = false;

	/** Shows the Accept and Decline controls. Typically true only when offering a quest. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Dialogue|Choice")
	bool bShowQuestChoices = false;

	/** False hides DeclineButton while the choices are shown (main-story quests: Accept only). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest Dialogue|Choice")
	bool bAllowDecline = true;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FAPQuestDialogueAdvanceRequested);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FAPQuestDialogueAccepted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FAPQuestDialogueDeclined);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FAPQuestDialogueCloseRequested);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAPQuestDialogueOptionSelected, FAPNPCDialogueChoice, Choice);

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

	UPROPERTY(BlueprintAssignable, Category = "Quest Dialogue|Events")
	FAPQuestDialogueOptionSelected OnDialogueOptionSelected;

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

	/** Replaces, adds, or clears the dynamic options shown in the scrollable choice list. */
	UFUNCTION(BlueprintCallable, Category = "Quest Dialogue|Choice")
	void SetDialogueChoices(const TArray<FAPNPCDialogueChoice>& Choices);

	/** Builds the standard NPC menu: Talk, turn-ins, offers, End Conversation. */
	UFUNCTION(BlueprintCallable, Category = "Quest Dialogue|Choice")
	void SetNPCInteractionChoices(FName GeneralDialogueId, const TArray<FAPNPCDialogueChoice>& TurnInQuestChoices, const TArray<FAPNPCDialogueChoice>& AvailableQuestChoices, const TArray<FAPNPCDialogueChoice>& ExtraChoices);

	UFUNCTION(BlueprintCallable, Category = "Quest Dialogue|Choice")
	void AddDialogueChoice(const FAPNPCDialogueChoice& Choice);

	UFUNCTION(BlueprintCallable, Category = "Quest Dialogue|Choice")
	void ClearDialogueChoices();

	UFUNCTION(BlueprintPure, Category = "Quest Dialogue")
	const FAPQuestDialogueViewData& GetCurrentViewData() const { return CurrentViewData; }

protected:
	virtual void NativeOnInitialized() override;
	virtual void OnPopped_Implementation() override;

	/** Implement in WBP for typewriter, standing fade, or choice-button animations. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Quest Dialogue|Animation")
	void OnDialoguePresented(const FAPQuestDialogueViewData& ViewData);

	/** WBP widget names: SpeakerNameText, DialogueText, NPCBodyImage, NPCFaceImage. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SpeakerNameText;

	/** Optional WBP widget name: RegionNameText. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RegionNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DialogueText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> NPCBodyImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> NPCFaceImage;

	/** Parent of NPCBodyImage and NPCFaceImage. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> NPCContainer;

	/** Optional WBP widget names: NextButton, AcceptButton, DeclineButton, QuestChoicePanel. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> NextButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> AcceptButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> DeclineButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> QuestChoicePanel;

	/** Optional WBP child widget name: ChoiceList. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UAPQuestDialogueChoiceListWidget> ChoiceList;

private:
	UFUNCTION()
	void HandleNextButtonClicked();

	UFUNCTION()
	void HandleAcceptButtonClicked();

	UFUNCTION()
	void HandleDeclineButtonClicked();
	UFUNCTION()
	void HandleDialogueChoiceSelected(FAPNPCDialogueChoice Choice);

	void SetImageTexture(UImage* Image, UTexture2D* Texture) const;
	void SetQuestChoicesVisible(bool bVisible, bool bAllowDecline) const;

	UPROPERTY(Transient)
	FAPQuestDialogueViewData CurrentViewData;
	bool bCloseEventBroadcast = false;
};
