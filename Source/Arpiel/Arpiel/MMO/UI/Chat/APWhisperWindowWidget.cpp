#include "Arpiel/MMO/UI/Chat/APWhisperWindowWidget.h"

#include "Arpiel/MMO/Social/APChatComponent.h"
#include "Arpiel/MMO/Core/APMMOLibrary.h"
#include "Arpiel/MMO/UI/Chat/APChatWidget.h"
#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Components/TextBlock.h"
#include "Components/ScrollBox.h"
#include "Blueprint/WidgetTree.h"
#include "GameFramework/PlayerController.h"

UAPChatComponent* UAPWhisperWindowWidget::GetChat() const
{
	const APlayerController* PC = GetOwningPlayer();
	return PC ? PC->FindComponentByClass<UAPChatComponent>() : nullptr;
}

void UAPWhisperWindowWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (SendButton) SendButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleSendClicked);
	if (CloseButton) CloseButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCloseClicked);
	if (MessageInput) MessageInput->OnTextCommitted.AddUniqueDynamic(this, &ThisClass::HandleCommitted);
	if (UAPChatComponent* Chat = GetChat()) Chat->OnChatMessageReceived.AddUniqueDynamic(this, &ThisClass::HandleMessage);
	SetPartner(PartnerName);
}

void UAPWhisperWindowWidget::NativeDestruct()
{
	if (UAPChatComponent* Chat = GetChat()) Chat->OnChatMessageReceived.RemoveDynamic(this, &ThisClass::HandleMessage);
	Super::NativeDestruct();
}

bool UAPWhisperWindowWidget::IsWithPartner(const FAPChatMessage& Message) const
{
	if (Message.Channel != EAPChatChannel::Whisper) return false;
	return Message.bOutgoingWhisper ? UAPMMOLibrary::NamesMatch(Message.TargetName, PartnerName) : UAPMMOLibrary::NamesMatch(Message.SenderName, PartnerName);
}

void UAPWhisperWindowWidget::SetPartner(const FString& InPartnerName)
{
	PartnerName = InPartnerName;
	if (MessageScrollBox) MessageScrollBox->ClearChildren();
	if (PartnerNameText) PartnerNameText->SetText(FText::FromString(PartnerName));
	OnPartnerChanged(PartnerName);
	if (const UAPChatComponent* Chat = GetChat())
	{
		for (const FAPChatMessage& Message : Chat->GetHistory())
		{
			HandleMessage(Message);
		}
	}
	FocusInput();
}

void UAPWhisperWindowWidget::HandleMessage(const FAPChatMessage& Message)
{
	if (!IsWithPartner(Message)) return;
	if (MessageScrollBox && WidgetTree)
	{
		UTextBlock* Line = WidgetTree->ConstructWidget<UTextBlock>();
		Line->SetText(UAPChatWidget::FormatMessage(Message));
		Line->SetColorAndOpacity(FSlateColor(UAPChatWidget::GetChannelColor(Message.Channel)));
		Line->SetAutoWrapText(true);
		MessageScrollBox->AddChild(Line);
		while (MessageScrollBox->GetChildrenCount() > FMath::Max(1, MaxVisibleMessages)) MessageScrollBox->RemoveChildAt(0);
		MessageScrollBox->ScrollToEnd();
	}
	OnWhisperAdded(Message, UAPChatWidget::FormatMessage(Message), Message.bOutgoingWhisper);
}

void UAPWhisperWindowWidget::SendWhisper(const FString& Text)
{
	if (UAPChatComponent* Chat = GetChat(); Chat && !PartnerName.IsEmpty() && !Text.TrimStartAndEnd().IsEmpty())
	{
		Chat->SendChatMessage(EAPChatChannel::Whisper, Text, PartnerName);
	}
	if (MessageInput) MessageInput->SetText(FText::GetEmpty());
}

void UAPWhisperWindowWidget::FocusInput()
{
	if (MessageInput) MessageInput->SetKeyboardFocus();
}

void UAPWhisperWindowWidget::HandleCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod == ETextCommit::OnEnter) SendWhisper(Text.ToString());
}

void UAPWhisperWindowWidget::HandleSendClicked()
{
	if (MessageInput) SendWhisper(MessageInput->GetText().ToString());
}
