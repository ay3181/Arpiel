#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APCharacterDeleteConfirmWidget.generated.h"

class UButton;
class UEditableTextBox;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAPCharacterDeleteConfirmed, int32, SlotIndex);

/** Behavior for a Blueprint-designed confirmation dialog requiring the full character name.
 *  Cancel and confirm both close through CloseWindow -> OnPopRequested -> CompletePop (play a close animation in OnPopRequested if needed). */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPCharacterDeleteConfirmWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	void OpenForCharacter(int32 SlotIndex, const FString& FullName);

	UPROPERTY(BlueprintAssignable, Category = "Character|Delete")
	FAPCharacterDeleteConfirmed OnDeleteConfirmed;

protected:
	virtual void NativeConstruct() override;
	/** Bind an EditableTextBox named NameInput in the WBP. */
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UEditableTextBox> NameInput;
	/** Bind a Button named ConfirmButton in the WBP. */
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> ConfirmButton;
	/** Optional Button named CancelButton in the WBP. Can be omitted if the WBP calls CloseWindow itself. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CancelButton;

private:
	UFUNCTION() void HandleTextChanged(const FText& Text);
	UFUNCTION() void HandleConfirmClicked();
	UFUNCTION() void HandleCancelClicked();
	void UpdateConfirmEnabled();

	int32 PendingSlotIndex = INDEX_NONE;
	FString ExpectedName;
};
