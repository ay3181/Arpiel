// Pop-up 1:1 whisper window (optional - without it whispers go through the chat box "/w").

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/MMO/Social/APChatTypes.h"
#include "Types/SlateEnums.h"
#include "APWhisperWindowWidget.generated.h"

class UButton;
class UEditableTextBox;
class UTextBlock;
class UAPChatComponent;
class UScrollBox;

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPWhisperWindowWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Whisper") void SetPartner(const FString& InPartnerName);
	UFUNCTION(BlueprintPure, Category = "Whisper") FString GetPartner() const { return PartnerName; }
	UFUNCTION(BlueprintCallable, Category = "Whisper") void SendWhisper(const FString& Text);
	UFUNCTION(BlueprintCallable, Category = "Whisper") void FocusInput();

	/** Every whisper with the partner (history included). Add a text row to a ScrollBox here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Whisper") void OnWhisperAdded(const FAPChatMessage& Message, const FText& FormattedText, bool bOutgoing);
	UFUNCTION(BlueprintImplementableEvent, Category = "Whisper") void OnPartnerChanged(const FString& InPartnerName);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> PartnerNameText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UEditableTextBox> MessageInput;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> SendButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CloseButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UScrollBox> MessageScrollBox;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whisper", meta = (ClampMin = "1")) int32 MaxVisibleMessages = 100;

private:
	UAPChatComponent* GetChat() const;
	bool IsWithPartner(const FAPChatMessage& Message) const;
	UFUNCTION() void HandleMessage(const FAPChatMessage& Message);
	UFUNCTION() void HandleCommitted(const FText& Text, ETextCommit::Type CommitMethod);
	UFUNCTION() void HandleSendClicked();
	UFUNCTION() void HandleCloseClicked() { CloseWindow(); }
	FString PartnerName;
};
