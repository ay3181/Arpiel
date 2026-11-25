#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APStoryDialogueWidget.generated.h"

class UButton;
class UImage;
class UTextBlock;
class UTexture2D;
class UWidget;

UENUM(BlueprintType)
enum class EAPStorySpeakerSide : uint8
{
	None,
	NPC,
	Player
};

/** The visible tail state. The dialogue bubble itself remains visible for the whole conversation. */
UENUM(BlueprintType)
enum class EAPStoryTailMode : uint8
{
	None,
	Left,
	Right,
	Both
};

/** The persistent dialogue-bubble body style. Tails are selected separately with EAPStoryTailMode. */
UENUM(BlueprintType)
enum class EAPStoryBubbleType : uint8
{
	Default,
	Shout
};

/** Fully resolved presentation data. A dialogue controller resolves Keep values before calling the widget. */
USTRUCT(BlueprintType)
struct FAPStoryDialogueViewData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue")
	FText LocationLabel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue")
	FText SpeakerName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue", meta = (MultiLine = "true"))
	FText DialogueText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue")
	TObjectPtr<UTexture2D> NPCBodyTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue")
	TObjectPtr<UTexture2D> NPCFaceTexture = nullptr;

	/** Per-character face placement relative to NPCFaceImage's WBP design position. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue|Face", meta = (MakeStructureDefaultValue = "0.0,0.0"))
	FVector2D NPCFaceOffset = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue|Face", meta = (ClampMin = "0.01"))
	float NPCFaceScale = 1.0f;

	/** True when the current NPC's authored default facing direction is Right. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue")
	bool bMirrorNPC = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue")
	TObjectPtr<UTexture2D> PlayerBodyTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue")
	TObjectPtr<UTexture2D> PlayerFaceTexture = nullptr;

	/** Per-character face placement relative to PlayerFaceImage's WBP design position. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue|Face", meta = (MakeStructureDefaultValue = "0.0,0.0"))
	FVector2D PlayerFaceOffset = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue|Face", meta = (ClampMin = "0.01"))
	float PlayerFaceScale = 1.0f;

	/** True when the selected player's authored default facing direction is Left. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue")
	bool bMirrorPlayer = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue")
	EAPStorySpeakerSide SpeakerSide = EAPStorySpeakerSide::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue")
	EAPStoryTailMode TailMode = EAPStoryTailMode::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue")
	EAPStoryBubbleType BubbleType = EAPStoryBubbleType::Default;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FAPStoryDialogueAdvanceRequested);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FAPStoryDialogueCloseRequested);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAPStoryDialogueChoiceSelected, int32, ChoiceIndex);

/**
 * Presentation-only story dialogue widget. It does not own story order or Data Tables;
 * a controller resolves the current row and calls PresentDialogue.
 */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPStoryDialogueWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	/** Broadcast when the player asks the story controller for the next line. */
	UPROPERTY(BlueprintAssignable, Category = "Story Dialogue|Events")
	FAPStoryDialogueAdvanceRequested OnAdvanceRequested;

	/** Broadcast just before this widget asks the UI stack to close it. */
	UPROPERTY(BlueprintAssignable, Category = "Story Dialogue|Events")
	FAPStoryDialogueCloseRequested OnCloseRequested;

	/** Broadcast when SelectChoice selects one of the currently visible choices. */
	UPROPERTY(BlueprintAssignable, Category = "Story Dialogue|Events")
	FAPStoryDialogueChoiceSelected OnChoiceSelected;

	/** Updates the persistent bubble, location, name, standees, emphasis, and tails. Empty dialogue closes the widget. */
	UFUNCTION(BlueprintCallable, Category = "Story Dialogue")
	void PresentDialogue(const FAPStoryDialogueViewData& ViewData);

	/** Call from a WBP button, click catcher, or input action. Story advancement remains owned by the controller. */
	UFUNCTION(BlueprintCallable, Category = "Story Dialogue")
	void RequestAdvance();

	/** Shows one to three choices; unused WBP choice slots remain in the layout but are hidden. */
	UFUNCTION(BlueprintCallable, Category = "Story Dialogue|Choices")
	void PresentChoices(const TArray<FText>& Choices);

	/** Call from the corresponding WBP choice button (zero-based: 0, 1, or 2). */
	UFUNCTION(BlueprintCallable, Category = "Story Dialogue|Choices")
	void SelectChoice(int32 ChoiceIndex);

	UFUNCTION(BlueprintPure, Category = "Story Dialogue|Choices")
	const TArray<FText>& GetCurrentChoices() const { return CurrentChoices; }

	/** Requests removal through UAPUIManagerSubsystem. */
	UFUNCTION(BlueprintCallable, Category = "Story Dialogue")
	bool RequestStoryClose();

	UFUNCTION(BlueprintCallable, Category = "Story Dialogue")
	void SetTailMode(EAPStoryTailMode NewTailMode);

	/** Immediately applies tail visibility. Leave bWidgetControlsTailVisibility false to use this default behavior. */
	UFUNCTION(BlueprintCallable, Category = "Story Dialogue")
	void ApplyTailModeInstant(EAPStoryTailMode NewTailMode);

	UFUNCTION(BlueprintCallable, Category = "Story Dialogue")
	void SetBubbleType(EAPStoryBubbleType NewBubbleType);

	UFUNCTION(BlueprintCallable, Category = "Story Dialogue")
	void SetStandingEmphasis(EAPStorySpeakerSide ActiveSpeaker);

	/** Mirrors NPCContainer as one unit so its body, face, and face offset stay aligned. */
	UFUNCTION(BlueprintCallable, Category = "Story Dialogue")
	void SetNPCMirrored(bool bShouldMirror);

	/** Mirrors PlayerContainer as one unit so its body, face, and face offset stay aligned. */
	UFUNCTION(BlueprintCallable, Category = "Story Dialogue")
	void SetPlayerMirrored(bool bShouldMirror);

	UFUNCTION(BlueprintPure, Category = "Story Dialogue")
	const FAPStoryDialogueViewData& GetCurrentViewData() const { return CurrentViewData; }

protected:
	virtual void NativeOnInitialized() override;

	/** Implement in WBP to play typewriter, standee fade, or tail rise/fall animations. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Story Dialogue|Animation")
	void OnDialoguePresented(const FAPStoryDialogueViewData& ViewData);

	/** When WBP controls tail visibility, play the outgoing/incoming tail animations here and call ApplyTailModeInstant when finished. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Story Dialogue|Animation")
	void OnTailModeChanged(EAPStoryTailMode PreviousTailMode, EAPStoryTailMode NewTailMode);

	/** Use this for a punch-in or shake animation when the bubble body changes to Shout. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Story Dialogue|Animation")
	void OnBubbleTypeChanged(EAPStoryBubbleType NewBubbleType);

	/** Widget names expected in WBP: LocationText, SpeakerNameText, DialogueText. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LocationText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SpeakerNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DialogueText;

	/** WBP bubble-body widget names: DefaultBubble and ShoutBubble. Text and tails can remain outside these widgets. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> DefaultBubble;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> ShoutBubble;

	/** WBP NPC character root. Put NPCBodyImage and NPCFaceImage under this container. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> NPCContainer;

	/** WBP player character root. Put PlayerBodyImage and PlayerFaceImage under this container. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> PlayerContainer;

	/** Widget names expected in WBP: NPCBodyImage, NPCFaceImage, PlayerBodyImage, PlayerFaceImage. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> NPCBodyImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> NPCFaceImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> PlayerBodyImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> PlayerFaceImage;

	/** Widget names expected in WBP: LeftTailImage, RightTailImage. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> LeftTailImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> RightTailImage;

	/** Optional WBP button. A full-screen click catcher can call RequestAdvance instead. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> NextButton;

	/** Choice container and children in WBP_StoryDialogue. Select is collapsed whenever the current row has no choices. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Select;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ChoiceButton1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ChoiceButton2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ChoiceButton3;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ChoiceText1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ChoiceText2;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ChoiceText3;

	/** Multiplies RGB for the speaking character while keeping it fully opaque. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Story Dialogue|Appearance", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ActiveStandingBrightness = 1.0f;

	/** Multiplies RGB (HSV value) for the non-speaking character; alpha always remains 1. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Story Dialogue|Appearance", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float InactiveStandingBrightness = 0.5f;

	/** Enable in WBP when tail rise/fall animations should control exactly when each image is hidden. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Story Dialogue|Animation")
	bool bWidgetControlsTailVisibility = false;

private:
	UFUNCTION()
	void HandleNextButtonClicked();

	UFUNCTION()
	void HandleChoiceButton1Clicked();

	UFUNCTION()
	void HandleChoiceButton2Clicked();

	UFUNCTION()
	void HandleChoiceButton3Clicked();

	void SetImageTexture(UImage* Image, UTexture2D* Texture) const;
	void ApplyFaceTransform(UImage* FaceImage, const FVector2D& FaceOffset, float FaceScale) const;
	void UpdateChoiceWidgets();

	UPROPERTY(Transient)
	FAPStoryDialogueViewData CurrentViewData;

	UPROPERTY(Transient)
	TArray<FText> CurrentChoices;
};
