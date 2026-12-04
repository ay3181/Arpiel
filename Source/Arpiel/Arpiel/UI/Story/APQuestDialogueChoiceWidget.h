#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/UI/Story/APNPCDialogueData.h"
#include "APQuestDialogueChoiceWidget.generated.h"

class UButton;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAPQuestDialogueChoiceClicked, FAPNPCDialogueChoice, Choice);

/** One selectable entry. Create a Blueprint child to provide its visual design. */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPQuestDialogueChoiceWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Quest Dialogue|Choice")
	FAPQuestDialogueChoiceClicked OnChoiceClicked;

	UFUNCTION(BlueprintCallable, Category = "Quest Dialogue|Choice")
	void SetChoice(const FAPNPCDialogueChoice& InChoice);

	UFUNCTION(BlueprintPure, Category = "Quest Dialogue|Choice")
	const FAPNPCDialogueChoice& GetChoice() const { return Choice; }

protected:
	virtual void NativeOnInitialized() override;

	/** Optional WBP widget names: ChoiceButton, ChoiceText. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ChoiceButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ChoiceText;

private:
	UFUNCTION()
	void HandleChoiceButtonClicked();

	UPROPERTY(Transient)
	FAPNPCDialogueChoice Choice;
};
