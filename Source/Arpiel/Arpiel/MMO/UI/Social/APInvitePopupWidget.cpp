#include "Arpiel/MMO/UI/Social/APInvitePopupWidget.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Core/APMMOSettings.h"
#include "GameFramework/PlayerController.h"

void UAPInvitePopupWidget::ShowInvite(EAPInviteType InInviteType, const FString& InInviterName, const FString& InContext)
{
	InviteType = InInviteType;
	InviterName = InInviterName;
	Context = InContext;
	ShowNotification(GetInviteTitle(), GetInviteMessage(),
		NSLOCTEXT("Invite", "Accept", "수락"), NSLOCTEXT("Invite", "Decline", "거절"),
		GetDefault<UAPMMOSettings>()->InviteTimeoutSeconds, nullptr);
	OnInviteShown(InInviteType, InInviterName, InContext);
}

FText UAPInvitePopupWidget::GetInviteTitle() const
{
	switch (InviteType)
	{
	case EAPInviteType::Party: return NSLOCTEXT("Invite", "PartyTitle", "파티 초대");
	case EAPInviteType::Guild: return NSLOCTEXT("Invite", "GuildTitle", "길드 초대");
	case EAPInviteType::Trade: return NSLOCTEXT("Invite", "TradeTitle", "거래 요청");
	default: return FText::GetEmpty();
	}
}

FText UAPInvitePopupWidget::GetInviteMessage() const
{
	switch (InviteType)
	{
	case EAPInviteType::Party: return FText::FromString(FString::Printf(TEXT("%s 님이 파티에 초대했습니다."), *InviterName));
	case EAPInviteType::Guild:
	{
		const AAPPlayerState* Self = GetOwningPlayerState<AAPPlayerState>();
		const FString MyName = Self ? Self->GetCharacterName() : FString();
		return FText::FromString(FString::Printf(TEXT("%s 님을 길드 [%s]에 초대합니다!\n(초대한 사람: %s)"), *MyName, *Context, *InviterName));
	}
	case EAPInviteType::Trade: return FText::FromString(FString::Printf(TEXT("%s 님이 거래를 요청했습니다."), *InviterName));
	default: return FText::GetEmpty();
	}
}

void UAPInvitePopupWidget::HandleResponse(bool bAccept)
{
	if (const APlayerController* PC = GetOwningPlayer())
	{
		if (UAPSocialComponent* Social = PC->FindComponentByClass<UAPSocialComponent>()) Social->RespondToInvite(bAccept);
	}
	InviteType = EAPInviteType::None;
}
