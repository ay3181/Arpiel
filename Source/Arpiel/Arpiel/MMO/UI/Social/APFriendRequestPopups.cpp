#include "Arpiel/MMO/UI/Social/APFriendRequestPopups.h"

#include "Arpiel/MMO/Social/APSocialComponent.h"
#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"

static UAPSocialComponent* APFindSocial(const UUserWidget* Widget)
{
	const APlayerController* PC = Widget ? Widget->GetOwningPlayer() : nullptr;
	return PC ? PC->FindComponentByClass<UAPSocialComponent>() : nullptr;
}

// ------------------------------------------------------------------ send

UAPSocialComponent* UAPFriendRequestSendPopupWidget::GetSocial() const { return APFindSocial(this); }

void UAPFriendRequestSendPopupWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (SendButton) SendButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleSend);
	if (CancelButton) CancelButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCancel);
}

void UAPFriendRequestSendPopupWidget::SetTargetName(const FString& InTargetName)
{
	TargetName = InTargetName.TrimStartAndEnd();
	if (MessageText) MessageText->SetText(FText::FromString(FString::Printf(TEXT("%s 님에게 친구 요청을 보내시겠습니까?"), *TargetName)));
	if (CommentInput) CommentInput->SetText(FText::GetEmpty());
	OnTargetSet(TargetName);
}

void UAPFriendRequestSendPopupWidget::Send()
{
	FString Comment = CommentInput ? CommentInput->GetText().ToString().TrimStartAndEnd() : FString();
	if (MaxCommentLength > 0) Comment = Comment.Left(MaxCommentLength);
	if (UAPSocialComponent* Social = GetSocial(); Social && !TargetName.IsEmpty()) Social->SendFriendRequest(TargetName, Comment);
	CloseWindow();
}

void UAPFriendRequestSendPopupWidget::Cancel()
{
	CloseWindow();
}

// ------------------------------------------------------------------ receive

void UAPFriendRequestReceivePopupWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (AcceptButton) AcceptButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleAccept);
	if (DeclineButton) DeclineButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleDecline);
	if (CloseButton) CloseButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClose);
}

void UAPFriendRequestReceivePopupWidget::SetRequest(const FString& InFromName, const FString& InComment)
{
	FromName = InFromName;
	Comment = InComment;
	if (MessageText) MessageText->SetText(FText::FromString(FString::Printf(TEXT("%s님으로부터\n친구 요청이 도착했습니다."), *FromName)));
	if (CommentText) CommentText->SetText(FText::FromString(Comment));
	OnRequestSet(FromName, Comment);
}

void UAPFriendRequestReceivePopupWidget::Respond(bool bAccept)
{
	if (UAPSocialComponent* Social = APFindSocial(this); Social && !FromName.IsEmpty()) Social->RespondToFriendRequest(FromName, bAccept);
	CloseWindow();
}
