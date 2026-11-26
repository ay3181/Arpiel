#include "Arpiel/MMO/APSocialComponent.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Core/APMMOSettings.h"
#include "Arpiel/MMO/APGuildSubsystem.h"
#include "Arpiel/MMO/APMMOLibrary.h"
#include "Arpiel/MMO/APPartySubsystem.h"
#include "Arpiel/MMO/APTradeComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"

UAPSocialComponent::UAPSocialComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

bool UAPSocialComponent::HasOwnerAuthority() const { const AActor* Owner = GetOwner(); return Owner && Owner->HasAuthority(); }
APlayerController* UAPSocialComponent::GetOwningController() const { return Cast<APlayerController>(GetOwner()); }
AAPPlayerState* UAPSocialComponent::GetOwningPlayerState() const { const APlayerController* PC = GetOwningController(); return PC ? PC->GetPlayerState<AAPPlayerState>() : nullptr; }
void UAPSocialComponent::Notify(const FString& Text) const { UAPMMOLibrary::Notify(GetOwningController(), Text); }

static UAPPartySubsystem* GetPartySubsystem(const UActorComponent* Component)
{
	const UGameInstance* GameInstance = Component && Component->GetWorld() ? Component->GetWorld()->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UAPPartySubsystem>() : nullptr;
}

static UAPGuildSubsystem* GetGuildSubsystem(const UActorComponent* Component)
{
	const UGameInstance* GameInstance = Component && Component->GetWorld() ? Component->GetWorld()->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UAPGuildSubsystem>() : nullptr;
}

// ------------------------------------------------------------------ client entry points (route to server)

void UAPSocialComponent::InviteToParty(const FString& TargetName) { ServerInviteToParty(TargetName); }
void UAPSocialComponent::LeaveParty() { ServerLeaveParty(); }
void UAPSocialComponent::KickFromParty(const FString& TargetName) { ServerKickFromParty(TargetName); }
void UAPSocialComponent::PromotePartyLeader(const FString& TargetName) { ServerPromotePartyLeader(TargetName); }
void UAPSocialComponent::CreateGuild(const FString& GuildName) { ServerCreateGuild(GuildName); }
void UAPSocialComponent::InviteToGuild(const FString& TargetName) { ServerInviteToGuild(TargetName); }
void UAPSocialComponent::LeaveGuild() { ServerLeaveGuild(); }
void UAPSocialComponent::KickFromGuild(const FString& TargetName) { ServerKickFromGuild(TargetName); }
void UAPSocialComponent::ChangeGuildRank(const FString& TargetName, bool bPromote) { ServerChangeGuildRank(TargetName, bPromote); }
void UAPSocialComponent::SetGuildNotice(const FString& Notice) { ServerSetGuildNotice(Notice); }
void UAPSocialComponent::RequestGuildRoster() { ServerRequestGuildRoster(); }
void UAPSocialComponent::AddFriend(const FString& TargetName) { ServerAddFriend(TargetName); }
void UAPSocialComponent::RemoveFriend(const FString& TargetName) { ServerRemoveFriend(TargetName); }
void UAPSocialComponent::RespondToInvite(bool bAccept)
{
	ClientPendingInvite = EAPInviteType::None;
	ServerRespondToInvite(bAccept);
}

TArray<AAPPlayerState*> UAPSocialComponent::GetPartyMembers() const
{
	const AAPPlayerState* Self = GetOwningPlayerState();
	return Self && Self->IsInParty() ? UAPMMOLibrary::GetPartyMembers(this, Self->GetPartyId()) : TArray<AAPPlayerState*>();
}

TArray<FAPFriendEntry> UAPSocialComponent::GetFriendEntries() const
{
	TArray<FAPFriendEntry> Result;
	const AAPPlayerState* Self = GetOwningPlayerState();
	if (!Self) return Result;
	for (const FString& Name : Self->GetFriends())
	{
		FAPFriendEntry& Entry = Result.AddDefaulted_GetRef();
		Entry.DisplayName = Name;
		if (const AAPPlayerState* Online = UAPMMOLibrary::FindPlayerByName(this, Name))
		{
			Entry.bOnline = true;
			Entry.Level = Online->GetCharacterLevel();
		}
	}
	Result.Sort([](const FAPFriendEntry& A, const FAPFriendEntry& B) { return A.bOnline != B.bOnline ? A.bOnline : A.DisplayName < B.DisplayName; });
	return Result;
}

// ------------------------------------------------------------------ invites

bool UAPSocialComponent::ReceiveInvite(EAPInviteType Type, AAPPlayerState* Inviter, const FString& Context)
{
	if (!HasOwnerAuthority() || !Inviter) return false;
	const double Now = FPlatformTime::Seconds();
	if (PendingInviteType != EAPInviteType::None && PendingInviter.IsValid() && Now < PendingInviteExpireTime)
	{
		return false; // already answering another invite
	}
	PendingInviteType = Type;
	PendingInviter = Inviter;
	PendingInviteExpireTime = Now + GetDefault<UAPMMOSettings>()->InviteTimeoutSeconds;
	ClientReceiveInvite(Type, Inviter->GetCharacterName(), Context);
	return true;
}

void UAPSocialComponent::ClientReceiveInvite_Implementation(EAPInviteType Type, const FString& InviterName, const FString& Context)
{
	ClientPendingInvite = Type;
	OnInviteReceived.Broadcast(Type, InviterName, Context);
}

void UAPSocialComponent::ServerRespondToInvite_Implementation(bool bAccept)
{
	const EAPInviteType Type = PendingInviteType;
	AAPPlayerState* Inviter = PendingInviter.Get();
	const bool bExpired = FPlatformTime::Seconds() > PendingInviteExpireTime;
	PendingInviteType = EAPInviteType::None;
	PendingInviter.Reset();

	AAPPlayerState* Self = GetOwningPlayerState();
	if (Type == EAPInviteType::None || !Self) return;
	if (!Inviter || bExpired) { Notify(TEXT("초대가 만료되었습니다.")); return; }
	if (!bAccept)
	{
		UAPMMOLibrary::Notify(Inviter, FString::Printf(TEXT("%s 님이 요청을 거절했습니다."), *Self->GetCharacterName()));
		return;
	}

	FString Error;
	switch (Type)
	{
	case EAPInviteType::Party:
		if (UAPPartySubsystem* Parties = GetPartySubsystem(this); !Parties || !Parties->AddToParty(Inviter, Self, Error)) Notify(Error);
		break;
	case EAPInviteType::Guild:
		if (UAPGuildSubsystem* Guilds = GetGuildSubsystem(this); !Guilds || !Guilds->AddMember(Inviter, Self, Error)) Notify(Error);
		break;
	case EAPInviteType::Trade:
	{
		APlayerController* InviterController = UAPMMOLibrary::GetController(Inviter);
		UAPTradeComponent* InviterTrade = InviterController ? InviterController->FindComponentByClass<UAPTradeComponent>() : nullptr;
		UAPTradeComponent* MyTrade = GetOwner() ? GetOwner()->FindComponentByClass<UAPTradeComponent>() : nullptr;
		if (!InviterTrade || !MyTrade || !MyTrade->BeginTradeWith(InviterTrade, Error)) Notify(Error.IsEmpty() ? TEXT("거래를 시작할 수 없습니다.") : Error);
		break;
	}
	default:
		break;
	}
}

// ------------------------------------------------------------------ party (server)

void UAPSocialComponent::ServerInviteToParty_Implementation(const FString& TargetName)
{
	AAPPlayerState* Self = GetOwningPlayerState();
	AAPPlayerState* Target = UAPMMOLibrary::FindPlayerByName(this, TargetName);
	if (!Self || !Target || Target == Self) { Notify(FString::Printf(TEXT("'%s' 님을 찾을 수 없습니다."), *TargetName)); return; }
	if (Target->IsInParty()) { Notify(TEXT("대상이 이미 파티에 속해 있습니다.")); return; }
	if (Self->IsInParty() && !Self->IsPartyLeader()) { Notify(TEXT("파티장만 초대할 수 있습니다.")); return; }
	APlayerController* TargetController = UAPMMOLibrary::GetController(Target);
	UAPSocialComponent* TargetSocial = TargetController ? TargetController->FindComponentByClass<UAPSocialComponent>() : nullptr;
	if (!TargetSocial || !TargetSocial->ReceiveInvite(EAPInviteType::Party, Self, FString())) { Notify(TEXT("대상이 다른 요청에 응답 중입니다.")); return; }
	Notify(FString::Printf(TEXT("%s 님에게 파티 초대를 보냈습니다."), *Target->GetCharacterName()));
}

void UAPSocialComponent::ServerLeaveParty_Implementation()
{
	if (UAPPartySubsystem* Parties = GetPartySubsystem(this)) Parties->LeaveParty(GetOwningPlayerState());
}

void UAPSocialComponent::ServerKickFromParty_Implementation(const FString& TargetName)
{
	FString Error;
	if (UAPPartySubsystem* Parties = GetPartySubsystem(this); Parties && !Parties->KickFromParty(GetOwningPlayerState(), TargetName, Error)) Notify(Error);
}

void UAPSocialComponent::ServerPromotePartyLeader_Implementation(const FString& TargetName)
{
	FString Error;
	if (UAPPartySubsystem* Parties = GetPartySubsystem(this); Parties && !Parties->PromoteLeader(GetOwningPlayerState(), TargetName, Error)) Notify(Error);
}

// ------------------------------------------------------------------ guild (server)

void UAPSocialComponent::ServerCreateGuild_Implementation(const FString& GuildName)
{
	FString Error;
	if (UAPGuildSubsystem* Guilds = GetGuildSubsystem(this); Guilds && !Guilds->CreateGuild(GetOwningPlayerState(), GuildName, Error)) Notify(Error);
}

void UAPSocialComponent::ServerInviteToGuild_Implementation(const FString& TargetName)
{
	AAPPlayerState* Self = GetOwningPlayerState();
	AAPPlayerState* Target = UAPMMOLibrary::FindPlayerByName(this, TargetName);
	UAPGuildSubsystem* Guilds = GetGuildSubsystem(this);
	FString Error;
	if (!Self || !Guilds) return;
	if (!Target || Target == Self) { Notify(FString::Printf(TEXT("'%s' 님을 찾을 수 없습니다."), *TargetName)); return; }
	if (!Guilds->CanInvite(Self, Error)) { Notify(Error); return; }
	if (Target->IsInGuild()) { Notify(TEXT("대상이 이미 길드에 가입되어 있습니다.")); return; }
	APlayerController* TargetController = UAPMMOLibrary::GetController(Target);
	UAPSocialComponent* TargetSocial = TargetController ? TargetController->FindComponentByClass<UAPSocialComponent>() : nullptr;
	if (!TargetSocial || !TargetSocial->ReceiveInvite(EAPInviteType::Guild, Self, Self->GetGuildName())) { Notify(TEXT("대상이 다른 요청에 응답 중입니다.")); return; }
	Notify(FString::Printf(TEXT("%s 님에게 길드 초대를 보냈습니다."), *Target->GetCharacterName()));
}

void UAPSocialComponent::ServerLeaveGuild_Implementation()
{
	if (UAPGuildSubsystem* Guilds = GetGuildSubsystem(this)) Guilds->LeaveGuild(GetOwningPlayerState());
}

void UAPSocialComponent::ServerKickFromGuild_Implementation(const FString& TargetName)
{
	FString Error;
	if (UAPGuildSubsystem* Guilds = GetGuildSubsystem(this); Guilds && !Guilds->KickMember(GetOwningPlayerState(), TargetName, Error)) Notify(Error);
}

void UAPSocialComponent::ServerChangeGuildRank_Implementation(const FString& TargetName, bool bPromote)
{
	FString Error;
	if (UAPGuildSubsystem* Guilds = GetGuildSubsystem(this); Guilds && !Guilds->ChangeRank(GetOwningPlayerState(), TargetName, bPromote, Error)) Notify(Error);
}

void UAPSocialComponent::ServerSetGuildNotice_Implementation(const FString& Notice)
{
	FString Error;
	if (UAPGuildSubsystem* Guilds = GetGuildSubsystem(this); Guilds && !Guilds->SetNotice(GetOwningPlayerState(), Notice, Error)) Notify(Error);
}

void UAPSocialComponent::ServerRequestGuildRoster_Implementation()
{
	const AAPPlayerState* Self = GetOwningPlayerState();
	UAPGuildSubsystem* Guilds = GetGuildSubsystem(this);
	const FAPGuildRecord* Guild = Self && Guilds ? Guilds->FindGuildOfAccount(Self->GetAccountId()) : nullptr;
	TArray<FAPGuildRosterEntry> Roster;
	if (!Guild) { ClientReceiveGuildRoster(FString(), Roster); return; }
	for (const FAPGuildMemberRecord& Member : Guild->Members)
	{
		FAPGuildRosterEntry& Entry = Roster.AddDefaulted_GetRef();
		Entry.DisplayName = Member.DisplayName;
		Entry.Rank = Member.Rank;
		for (const AAPPlayerState* Player : UAPMMOLibrary::GetAllPlayers(this))
		{
			if (Player->GetAccountId() == Member.AccountId) { Entry.bOnline = true; Entry.Level = Player->GetCharacterLevel(); break; }
		}
	}
	Roster.Sort([](const FAPGuildRosterEntry& A, const FAPGuildRosterEntry& B)
	{
		if (A.Rank != B.Rank) return A.Rank > B.Rank;
		if (A.bOnline != B.bOnline) return A.bOnline;
		return A.DisplayName < B.DisplayName;
	});
	ClientReceiveGuildRoster(Guild->Notice, Roster);
}

void UAPSocialComponent::ClientReceiveGuildRoster_Implementation(const FString& Notice, const TArray<FAPGuildRosterEntry>& Roster)
{
	OnGuildRosterReceived.Broadcast(Notice, Roster);
}

// ------------------------------------------------------------------ friends (server)

void UAPSocialComponent::ServerAddFriend_Implementation(const FString& TargetName)
{
	AAPPlayerState* Self = GetOwningPlayerState();
	if (!Self) return;
	const AAPPlayerState* Target = UAPMMOLibrary::FindPlayerByName(this, TargetName);
	// Friends are stored by character name; the player must be online once to be added (avoids typos).
	if (!Target || Target == Self) { Notify(FString::Printf(TEXT("'%s' 님을 찾을 수 없습니다. (접속 중인 캐릭터만 추가 가능)"), *TargetName)); return; }
	TArray<FString> Friends = Self->GetFriends();
	if (Friends.ContainsByPredicate([Target](const FString& Name) { return Name.Equals(Target->GetCharacterName(), ESearchCase::IgnoreCase); })) { Notify(TEXT("이미 친구입니다.")); return; }
	if (Friends.Num() >= GetDefault<UAPMMOSettings>()->MaxFriends) { Notify(TEXT("친구 목록이 가득 찼습니다.")); return; }
	Friends.Add(Target->GetCharacterName());
	Self->SetFriends(Friends);
	Notify(FString::Printf(TEXT("%s 님을 친구로 추가했습니다."), *Target->GetCharacterName()));
	UAPMMOLibrary::Notify(Target, FString::Printf(TEXT("%s 님이 당신을 친구로 추가했습니다."), *Self->GetCharacterName()));
}

void UAPSocialComponent::ServerRemoveFriend_Implementation(const FString& TargetName)
{
	AAPPlayerState* Self = GetOwningPlayerState();
	if (!Self) return;
	TArray<FString> Friends = Self->GetFriends();
	if (Friends.RemoveAll([&TargetName](const FString& Name) { return Name.Equals(TargetName, ESearchCase::IgnoreCase); }) > 0)
	{
		Self->SetFriends(Friends);
		Notify(FString::Printf(TEXT("%s 님을 친구 목록에서 삭제했습니다."), *TargetName));
	}
}
