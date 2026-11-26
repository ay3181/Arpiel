// Chat box base. Design the WBP freely: add an EditableTextBox named "ChatInput" (optional) and
// render messages in OnChatMessageAdded (e.g. add a text row to a ScrollBox).

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/MMO/APChatTypes.h"
#include "Types/SlateEnums.h"
#include "APChatWidget.generated.h"

class UEditableTextBox;
class UAPChatComponent;

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPChatWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	/** Sends the input text (slash commands allowed) on the active channel and clears the box. */
	UFUNCTION(BlueprintCallable, Category = "Chat") void SubmitText(const FString& Text);
	/** Keyboard focus into ChatInput (Enter key). */
	UFUNCTION(BlueprintCallable, Category = "Chat") void FocusInput();
	/** Gives focus back to the game (mouse click-to-move keeps working). */
	UFUNCTION(BlueprintCallable, Category = "Chat") void ReleaseFocus();
	UFUNCTION(BlueprintCallable, Category = "Chat") void SetActiveChannel(EAPChatChannel Channel);
	UFUNCTION(BlueprintPure, Category = "Chat") EAPChatChannel GetActiveChannel() const { return ActiveChannel; }
	UFUNCTION(BlueprintPure, Category = "Chat") UAPChatComponent* GetChatComponent() const;

	/** "[파티] 타마데 치유: 안녕" style line. */
	UFUNCTION(BlueprintPure, Category = "Chat") static FText FormatMessage(const FAPChatMessage& Message);
	/** Suggested color per channel (override freely in the WBP). */
	UFUNCTION(BlueprintPure, Category = "Chat") static FLinearColor GetChannelColor(EAPChatChannel Channel);

	/** Called for every message (history included when the widget is created). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Chat") void OnChatMessageAdded(const FAPChatMessage& Message, const FText& FormattedText);
	UFUNCTION(BlueprintImplementableEvent, Category = "Chat") void OnActiveChannelChanged(EAPChatChannel Channel);
	UFUNCTION(BlueprintImplementableEvent, Category = "Chat") void OnInputFocusChanged(bool bFocused);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UEditableTextBox> ChatInput;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chat") EAPChatChannel ActiveChannel = EAPChatChannel::Say;

private:
	UFUNCTION() void HandleMessage(const FAPChatMessage& Message);
	UFUNCTION() void HandleInputCommitted(const FText& Text, ETextCommit::Type CommitMethod);
};
