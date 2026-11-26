#include "Arpiel/MMO/UI/APInvitePopupWidget.h"

#include "Arpiel/Core/APMMOSettings.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"

void UAPInvitePopupWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (AcceptButton) AcceptButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleAccept);
	if (DeclineButton) DeclineButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleDecline);
}

void UAPInvitePopupWidget::ShowInvite(EAPInviteType InInviteType, const FString& InInviterName, const FString& InContext)
{
	InviteType = InInviteType;
	InviterName = InInviterName;
	Context = InContext;
	RemainingSeconds = GetDefault<UAPMMOSettings>()->InviteTimeoutSeconds;
	if (MessageText) MessageText->SetText(GetInviteMessage());
	SetVisibility(ESlateVisibility::Visible);
	OnInviteShown(InInviteType, InInviterName, InContext);
}

FText UAPInvitePopupWidget::GetInviteMessage() const
{
	switch (InviteType)
	{
	case EAPInviteType::Party: return FText::FromString(FString::Printf(TEXT("%s 님이 파티에 초대했습니다."), *InviterName));
	case EAPInviteType::Guild: return FText::FromString(FString::Printf(TEXT("%s 님이 길드 [%s]에 초대했습니다."), *InviterName, *Context));
	case EAPInviteType::Trade: return FText::FromString(FString::Printf(TEXT("%s 님이 거래를 요청했습니다."), *InviterName));
	default: return FText::GetEmpty();
	}
}

void UAPInvitePopupWidget::Respond(bool bAccept)
{
	if (const APlayerController* PC = GetOwningPlayer())
	{
		if (UAPSocialComponent* Social = PC->FindComponentByClass<UAPSocialComponent>()) Social->RespondToInvite(bAccept);
	}
	InviteType = EAPInviteType::None;
	RemoveFromParent();
}

void UAPInvitePopupWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (InviteType == EAPInviteType::None) return;
	RemainingSeconds -= InDeltaTime;
	if (RemainingSeconds <= 0.0f) Respond(false);
}
