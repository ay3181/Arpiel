#include "Arpiel/MMO/UI/APChatWidget.h"

#include "Arpiel/MMO/APChatComponent.h"
#include "Components/EditableTextBox.h"
#include "GameFramework/PlayerController.h"

UAPChatComponent* UAPChatWidget::GetChatComponent() const
{
	const APlayerController* PC = GetOwningPlayer();
	return PC ? PC->FindComponentByClass<UAPChatComponent>() : nullptr;
}

void UAPChatWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (UAPChatComponent* Chat = GetChatComponent())
	{
		Chat->OnChatMessageReceived.AddUniqueDynamic(this, &ThisClass::HandleMessage);
		for (const FAPChatMessage& Message : Chat->GetHistory()) OnChatMessageAdded(Message, FormatMessage(Message));
	}
	if (ChatInput) ChatInput->OnTextCommitted.AddUniqueDynamic(this, &ThisClass::HandleInputCommitted);
}

void UAPChatWidget::NativeDestruct()
{
	if (UAPChatComponent* Chat = GetChatComponent()) Chat->OnChatMessageReceived.RemoveDynamic(this, &ThisClass::HandleMessage);
	Super::NativeDestruct();
}

void UAPChatWidget::HandleMessage(const FAPChatMessage& Message)
{
	OnChatMessageAdded(Message, FormatMessage(Message));
}

void UAPChatWidget::HandleInputCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod == ETextCommit::OnEnter)
	{
		SubmitText(Text.ToString());
		ReleaseFocus();
	}
	else if (CommitMethod == ETextCommit::OnCleared)
	{
		ReleaseFocus();
	}
}

void UAPChatWidget::SubmitText(const FString& Text)
{
	if (UAPChatComponent* Chat = GetChatComponent()) Chat->SubmitChatLine(Text, ActiveChannel);
	if (ChatInput) ChatInput->SetText(FText::GetEmpty());
}

void UAPChatWidget::FocusInput()
{
	APlayerController* PC = GetOwningPlayer();
	if (!PC || !ChatInput) return;
	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(ChatInput->TakeWidget());
	InputMode.SetHideCursorDuringCapture(false);
	PC->SetInputMode(InputMode);
	ChatInput->SetKeyboardFocus();
	OnInputFocusChanged(true);
}

void UAPChatWidget::ReleaseFocus()
{
	if (APlayerController* PC = GetOwningPlayer())
	{
		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		PC->SetInputMode(InputMode);
	}
	OnInputFocusChanged(false);
}

void UAPChatWidget::SetActiveChannel(EAPChatChannel Channel)
{
	if (Channel == EAPChatChannel::System || Channel == EAPChatChannel::Whisper) return;
	ActiveChannel = Channel;
	OnActiveChannelChanged(Channel);
}

FText UAPChatWidget::FormatMessage(const FAPChatMessage& Message)
{
	switch (Message.Channel)
	{
	case EAPChatChannel::System: return FText::FromString(FString::Printf(TEXT("[알림] %s"), *Message.Message));
	case EAPChatChannel::Party: return FText::FromString(FString::Printf(TEXT("[파티] %s: %s"), *Message.SenderName, *Message.Message));
	case EAPChatChannel::Guild: return FText::FromString(FString::Printf(TEXT("[길드] %s: %s"), *Message.SenderName, *Message.Message));
	case EAPChatChannel::World: return FText::FromString(FString::Printf(TEXT("[전체] %s: %s"), *Message.SenderName, *Message.Message));
	case EAPChatChannel::Whisper:
		return Message.bOutgoingWhisper
			? FText::FromString(FString::Printf(TEXT("[귓속말] %s 님에게: %s"), *Message.TargetName, *Message.Message))
			: FText::FromString(FString::Printf(TEXT("[귓속말] %s: %s"), *Message.SenderName, *Message.Message));
	default: return FText::FromString(FString::Printf(TEXT("%s: %s"), *Message.SenderName, *Message.Message));
	}
}

FLinearColor UAPChatWidget::GetChannelColor(EAPChatChannel Channel)
{
	switch (Channel)
	{
	case EAPChatChannel::System: return FLinearColor(1.0f, 0.85f, 0.3f);
	case EAPChatChannel::Party: return FLinearColor(0.45f, 0.75f, 1.0f);
	case EAPChatChannel::Guild: return FLinearColor(0.45f, 1.0f, 0.55f);
	case EAPChatChannel::Whisper: return FLinearColor(1.0f, 0.55f, 0.9f);
	case EAPChatChannel::World: return FLinearColor(1.0f, 0.65f, 0.35f);
	default: return FLinearColor::White;
	}
}
