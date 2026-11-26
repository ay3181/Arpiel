#include "Arpiel/MMO/UI/APGuildWidget.h"

#include "Arpiel/MMO/APChatComponent.h"
#include "GameFramework/PlayerController.h"

UAPSocialComponent* UAPGuildWidget::GetSocial() const
{
	const APlayerController* PC = GetOwningPlayer();
	return PC ? PC->FindComponentByClass<UAPSocialComponent>() : nullptr;
}

void UAPGuildWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (UAPSocialComponent* Social = GetSocial())
	{
		Social->OnGuildRosterReceived.AddUniqueDynamic(this, &ThisClass::HandleRoster);
		Social->RequestGuildRoster();
	}
}

void UAPGuildWidget::NativeDestruct()
{
	if (UAPSocialComponent* Social = GetSocial()) Social->OnGuildRosterReceived.RemoveDynamic(this, &ThisClass::HandleRoster);
	Super::NativeDestruct();
}

void UAPGuildWidget::RefreshRoster() { if (UAPSocialComponent* Social = GetSocial()) Social->RequestGuildRoster(); }
void UAPGuildWidget::CreateGuild(const FString& GuildName) { if (UAPSocialComponent* Social = GetSocial()) { Social->CreateGuild(GuildName); Social->RequestGuildRoster(); } }
void UAPGuildWidget::InviteByName(const FString& Name) { if (UAPSocialComponent* Social = GetSocial()) Social->InviteToGuild(Name); }
void UAPGuildWidget::LeaveGuild() { if (UAPSocialComponent* Social = GetSocial()) { Social->LeaveGuild(); Social->RequestGuildRoster(); } }
void UAPGuildWidget::Kick(const FString& Name) { if (UAPSocialComponent* Social = GetSocial()) { Social->KickFromGuild(Name); Social->RequestGuildRoster(); } }
void UAPGuildWidget::Promote(const FString& Name) { if (UAPSocialComponent* Social = GetSocial()) { Social->ChangeGuildRank(Name, true); Social->RequestGuildRoster(); } }
void UAPGuildWidget::Demote(const FString& Name) { if (UAPSocialComponent* Social = GetSocial()) { Social->ChangeGuildRank(Name, false); Social->RequestGuildRoster(); } }
void UAPGuildWidget::SetNotice(const FString& Notice) { if (UAPSocialComponent* Social = GetSocial()) { Social->SetGuildNotice(Notice); Social->RequestGuildRoster(); } }

FText UAPGuildWidget::GetRankText(EAPGuildRank Rank) const
{
	switch (Rank)
	{
	case EAPGuildRank::Master: return NSLOCTEXT("Guild", "RankMaster", "길드 마스터");
	case EAPGuildRank::Officer: return NSLOCTEXT("Guild", "RankOfficer", "간부");
	case EAPGuildRank::Member: return NSLOCTEXT("Guild", "RankMember", "길드원");
	default: return FText::GetEmpty();
	}
}

// ------------------------------------------------------------------ friends

UAPSocialComponent* UAPFriendsWidget::GetSocial() const
{
	const APlayerController* PC = GetOwningPlayer();
	return PC ? PC->FindComponentByClass<UAPSocialComponent>() : nullptr;
}

void UAPFriendsWidget::NativeConstruct()
{
	Super::NativeConstruct();
	LastSignature.Reset();
	RefreshElapsed = 1.0f;
}

TArray<FAPFriendEntry> UAPFriendsWidget::GetEntries() const
{
	const UAPSocialComponent* Social = GetSocial();
	return Social ? Social->GetFriendEntries() : TArray<FAPFriendEntry>();
}

void UAPFriendsWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	RefreshElapsed += InDeltaTime;
	if (RefreshElapsed < 0.5f) return;
	RefreshElapsed = 0.0f;
	const TArray<FAPFriendEntry> Entries = GetEntries();
	FString Signature;
	for (const FAPFriendEntry& Entry : Entries) Signature += FString::Printf(TEXT("%s|%d|%d;"), *Entry.DisplayName, Entry.bOnline ? 1 : 0, Entry.Level);
	if (Signature == LastSignature) return;
	LastSignature = Signature;
	OnFriendsRefreshed(Entries);
}

void UAPFriendsWidget::AddFriend(const FString& Name) { if (UAPSocialComponent* Social = GetSocial()) Social->AddFriend(Name); }
void UAPFriendsWidget::RemoveFriend(const FString& Name) { if (UAPSocialComponent* Social = GetSocial()) Social->RemoveFriend(Name); }
void UAPFriendsWidget::InviteToParty(const FString& Name) { if (UAPSocialComponent* Social = GetSocial()) Social->InviteToParty(Name); }
void UAPFriendsWidget::Whisper(const FString& Name, const FString& Message)
{
	const APlayerController* PC = GetOwningPlayer();
	if (UAPChatComponent* Chat = PC ? PC->FindComponentByClass<UAPChatComponent>() : nullptr) Chat->SendChatMessage(EAPChatChannel::Whisper, Message, Name);
}
