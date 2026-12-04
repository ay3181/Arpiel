#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/UI/Story/APNPCDialogueData.h"
#include "APQuestDialogueChoiceListWidget.generated.h"

class UScrollBox;
class UAPQuestDialogueChoiceWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAPQuestDialogueChoiceSelected, FAPNPCDialogueChoice, Choice);

/** Scrollable list that creates one choice widget for every supplied entry. */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPQuestDialogueChoiceListWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Quest Dialogue|Choice")
	FAPQuestDialogueChoiceSelected OnChoiceSelected;

	/** Replaces all displayed entries. The list has no fixed choice count. */
	UFUNCTION(BlueprintCallable, Category = "Quest Dialogue|Choice")
	void SetChoices(const TArray<FAPNPCDialogueChoice>& Choices);

	UFUNCTION(BlueprintCallable, Category = "Quest Dialogue|Choice")
	void AddChoice(const FAPNPCDialogueChoice& Choice);

	UFUNCTION(BlueprintCallable, Category = "Quest Dialogue|Choice")
	void ClearChoices();

	UFUNCTION(BlueprintPure, Category = "Quest Dialogue|Choice")
	bool HasChoices() const;

protected:
	/** WBP widget name: ChoiceScrollBox. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UScrollBox> ChoiceScrollBox;

	/** Set this to a Blueprint child of UAPQuestDialogueChoiceWidget in the list WBP defaults. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest Dialogue|Choice")
	TSubclassOf<UAPQuestDialogueChoiceWidget> ChoiceButtonClass;

private:
	UFUNCTION()
	void HandleChoiceClicked(FAPNPCDialogueChoice Choice);
};
