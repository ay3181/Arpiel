#include "Arpiel/MMO/UI/Social/APPlayerContextMenuWidget.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Controller/APPlayerController.h"
#include "Arpiel/MMO/Core/APMMOLibrary.h"
#include "Arpiel/MMO/Social/APSocialComponent.h"
#include "Arpiel/MMO/Economy/APTradeComponent.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Framework/Application/SlateApplication.h"

AAPPlayerController* UAPPlayerContextMenuWidget::GetAPController() const { return Cast<AAPPlayerController>(GetOwningPlayer()); }

UAPSocialComponent* UAPPlayerContextMenuWidget::GetSocial() const
{
	const APlayerController* PC = GetOwningPlayer();
	return PC ? PC->FindComponentByClass<UAPSocialComponent>() : nullptr;
}

void UAPPlayerContextMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (ProfileButton) ProfileButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleProfile);
	if (AddFriendButton) AddFriendButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleAddFriend);
	if (RemoveFriendButton) RemoveFriendButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleRemoveFriend);
	if (WhisperButton) WhisperButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleWhisper);
	if (TradeButton) TradeButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleTrade);
	if (PartyInviteButton) PartyInviteButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandlePartyInvite);
	if (GuildInviteButton) GuildInviteButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleGuildInvite);
	if (FollowButton) FollowButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleFollow);
	if (BlockButton) BlockButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleBlock);
	if (UnblockButton) UnblockButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleUnblock);
	if (CloseButton) CloseButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClose);
	RefreshButtons();
}

void UAPPlayerContextMenuWidget::SetTarget(const FString& InTargetName, EAPPlayerMenuContext InContext)
{
	TargetName = InTargetName;
	Context = InContext;
	bOutsideClickArmed = false;
	RefreshButtons();
	OnMenuOpened(TargetName, Context);
}

bool UAPPlayerContextMenuWidget::IsTargetOnline() const
{
	return UAPMMOLibrary::FindPlayerByName(this, TargetName) != nullptr;
}

static void APSetButtonShown(UButton* Button, bool bShown)
{
	if (Button) Button->SetVisibility(bShown ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}

void UAPPlayerContextMenuWidget::RefreshButtons()
{
	if (TargetNameText) TargetNameText->SetText(FText::FromString(TargetName));
	const AAPPlayerState* Self = GetOwningPlayerState<AAPPlayerState>();
	const AAPPlayerState* Target = UAPMMOLibrary::FindPlayerByName(this, TargetName);
	const UAPSocialComponent* Social = GetSocial();
	const bool bOnline = Target != nullptr;
	const bool bFriend = Social && Social->IsFriend(TargetName);
	const bool bBlocked = Social && Social->IsBlocked(TargetName);
	const bool bCanInviteParty = bOnline && Self && !Target->IsInParty() && (!Self->IsInParty() || Self->IsPartyLeader());
	const bool bCanInviteGuild = bOnline && Self && Self->GetGuildRank() >= EAPGuildRank::Officer && !Target->IsInGuild();
	const bool bRequestContext = Context == EAPPlayerMenuContext::SentRequest || Context == EAPPlayerMenuContext::ReceivedRequest;

	APSetButtonShown(ProfileButton, bOnline);
	APSetButtonShown(AddFriendButton, !bFriend && !bBlocked && !bRequestContext);
	APSetButtonShown(RemoveFriendButton, bFriend && Context == EAPPlayerMenuContext::Friend);
	APSetButtonShown(WhisperButton, bOnline && !bBlocked);
	APSetButtonShown(TradeButton, bOnline && !bBlocked && Self && !Self->IsInDungeonInstance());
	APSetButtonShown(PartyInviteButton, bCanInviteParty && !bBlocked);
	APSetButtonShown(GuildInviteButton, bCanInviteGuild && !bBlocked);
	APSetButtonShown(FollowButton, bFriend && Context == EAPPlayerMenuContext::Friend);
	APSetButtonShown(BlockButton, !bBlocked);
	APSetButtonShown(UnblockButton, bBlocked);
}

void UAPPlayerContextMenuWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!bCloseOnOutsideClick || !FSlateApplication::IsInitialized()) return;
	const bool bAnyPressed = FSlateApplication::Get().GetPressedMouseButtons().Num() > 0;
	if (!bAnyPressed) { bOutsideClickArmed = true; return; }
	if (bOutsideClickArmed && !IsHovered()) CloseMenu();
}

void UAPPlayerContextMenuWidget::ViewProfile()
{
	if (AAPPlayerController* PC = GetAPController()) PC->OpenPlayerProfileByName(TargetName);
	CloseMenu();
}

void UAPPlayerContextMenuWidget::AddFriend()
{
	if (AAPPlayerController* PC = GetAPController()) PC->OpenFriendRequestSendPopup(TargetName);
	CloseMenu();
}

void UAPPlayerContextMenuWidget::RemoveFriend()
{
	if (UAPSocialComponent* Social = GetSocial()) Social->RemoveFriend(TargetName);
	CloseMenu();
}

void UAPPlayerContextMenuWidget::Whisper()
{
	if (AAPPlayerController* PC = GetAPController()) PC->OpenWhisper(TargetName);
	CloseMenu();
}

void UAPPlayerContextMenuWidget::RequestTrade()
{
	if (const APlayerController* PC = GetOwningPlayer())
	{
		if (UAPTradeComponent* Trade = PC->FindComponentByClass<UAPTradeComponent>()) Trade->RequestTrade(TargetName);
	}
	CloseMenu();
}

void UAPPlayerContextMenuWidget::InviteToParty()
{
	if (UAPSocialComponent* Social = GetSocial()) Social->InviteToParty(TargetName);
	CloseMenu();
}

void UAPPlayerContextMenuWidget::InviteToGuild()
{
	if (UAPSocialComponent* Social = GetSocial()) Social->InviteToGuild(TargetName);
	CloseMenu();
}

void UAPPlayerContextMenuWidget::Follow()
{
	if (UAPSocialComponent* Social = GetSocial()) Social->FollowFriend(TargetName);
	CloseMenu();
}

void UAPPlayerContextMenuWidget::Block()
{
	if (UAPSocialComponent* Social = GetSocial()) Social->BlockPlayer(TargetName);
	CloseMenu();
}

void UAPPlayerContextMenuWidget::Unblock()
{
	if (UAPSocialComponent* Social = GetSocial()) Social->UnblockPlayer(TargetName);
	CloseMenu();
}

void UAPPlayerContextMenuWidget::CloseMenu()
{
	RemoveFromParent();
}
