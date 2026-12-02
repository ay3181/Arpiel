#include "Arpiel/MMO/Social/APSocialComponent.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Controller/APPlayerController.h"
#include "Arpiel/Core/APMMOSettings.h"
#include "Arpiel/MMO/Social/APGuildSubsystem.h"
#include "Arpiel/MMO/Core/APMMOLibrary.h"
#include "Arpiel/MMO/Party/APPartySubsystem.h"
#include "Arpiel/MMO/Social/APSocialDirectorySubsystem.h"
#include "Arpiel/MMO/World/APTownBus.h"
#include "Arpiel/MMO/World/APTownTypes.h"
#include "Arpiel/MMO/Economy/APTradeComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "TimerManager.h"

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

void UAPSocialComponent::BeginPlay()
{
	Super::BeginPlay();
	const APlayerController* PC = GetOwningController();
	if (PC && PC->IsLocalController() && GetWorld())
	{
		GetWorld()->GetTimerManager().SetTimer(GuildApplicationPollHandle, this, &ThisClass::PollGuildApplications, 3.0f, true, 2.0f);
	}
}

void UAPSocialComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (GetWorld()) GetWorld()->GetTimerManager().ClearTimer(GuildApplicationPollHandle);
	Super::EndPlay(EndPlayReason);
}

// ------------------------------------------------------------------ client entry points (route to server)

void UAPSocialComponent::InviteToParty(const FString& TargetName) { ServerInviteToParty(TargetName); }
void UAPSocialComponent::LeaveParty() { ServerLeaveParty(); }
void UAPSocialComponent::KickFromParty(const FString& TargetName) { ServerKickFromParty(TargetName); }
void UAPSocialComponent::PromotePartyLeader(const FString& TargetName) { ServerPromotePartyLeader(TargetName); }
void UAPSocialComponent::CreateGuild(const FString& GuildName) { ServerCreateGuild(GuildName, EAPGuildJoinPolicy::Instant); }
void UAPSocialComponent::CreateGuildWithPolicy(const FString& GuildName, EAPGuildJoinPolicy JoinPolicy) { ServerCreateGuild(GuildName, JoinPolicy); }
void UAPSocialComponent::InviteToGuild(const FString& TargetName) { ServerInviteToGuild(TargetName); }
void UAPSocialComponent::LeaveGuild() { ServerLeaveGuild(); }
void UAPSocialComponent::KickFromGuild(const FString& TargetName) { ServerKickFromGuild(TargetName); }
void UAPSocialComponent::ChangeGuildRank(const FString& TargetName, bool bPromote) { ServerChangeGuildRank(TargetName, bPromote); }
void UAPSocialComponent::SetGuildNotice(const FString& Notice) { ServerSetGuildNotice(Notice); }
void UAPSocialComponent::SetGuildJoinPolicy(EAPGuildJoinPolicy JoinPolicy) { ServerSetGuildJoinPolicy(JoinPolicy); }
void UAPSocialComponent::RequestGuildRoster() { ServerRequestGuildRoster(); }
void UAPSocialComponent::RequestGuildList() { ServerRequestGuildList(); }
void UAPSocialComponent::CheckGuildName(const FString& GuildName) { ServerCheckGuildName(GuildName); }
void UAPSocialComponent::ApplyToGuild(const FString& GuildName) { ServerApplyToGuild(GuildName); }
void UAPSocialComponent::RequestGuildRanking() { ServerRequestGuildRanking(); }
void UAPSocialComponent::RespondToGuildApplication(const FString& ApplicantName, bool bAccept)
{
	bGuildApplicationShown = false;
	ServerRespondToGuildApplication(ApplicantName, bAccept);
}
void UAPSocialComponent::AddFriend(const FString& TargetName) { ServerSendFriendRequest(TargetName, FString()); }
void UAPSocialComponent::RemoveFriend(const FString& TargetName) { ServerRemoveFriend(TargetName); }
void UAPSocialComponent::SendFriendRequest(const FString& TargetName, const FString& Message) { ServerSendFriendRequest(TargetName, Message); }
void UAPSocialComponent::CancelFriendRequest(const FString& TargetName) { ServerCancelFriendRequest(TargetName); }
void UAPSocialComponent::RespondToFriendRequest(const FString& FromName, bool bAccept) { ServerRespondToFriendRequest(FromName, bAccept); }
void UAPSocialComponent::FollowFriend(const FString& FriendName) { ServerFollowFriend(FriendName); }
void UAPSocialComponent::RequestSocialState() { ServerRequestSocialState(); }
void UAPSocialComponent::BlockPlayer(const FString& TargetName) { ServerSetBlocked(TargetName, true); }
void UAPSocialComponent::UnblockPlayer(const FString& TargetName) { ServerSetBlocked(TargetName, false); }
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

bool UAPSocialComponent::IsFriend(const FString& Name) const
{
	const AAPPlayerState* Self = GetOwningPlayerState();
	return Self && Self->GetFriends().ContainsByPredicate([&Name](const FString& Entry) { return UAPMMOLibrary::NamesMatch(Entry, Name); });
}

bool UAPSocialComponent::IsBlocked(const FString& Name) const
{
	return SocialState.BlockedNames.ContainsByPredicate([&Name](const FString& Entry) { return UAPMMOLibrary::NamesMatch(Entry, Name); });
}

void UAPSocialComponent::ClientReceiveSocialState_Implementation(const FAPSocialSnapshot& Snapshot)
{
	SocialState = Snapshot;
	OnSocialStateUpdated.Broadcast(SocialState);
}

void UAPSocialComponent::ClientFriendRequestReceived_Implementation(const FString& FromName, const FString& Message)
{
	OnFriendRequestReceived.Broadcast(FromName, Message);
}

// ------------------------------------------------------------------ invites

bool UAPSocialComponent::ReceiveInvite(EAPInviteType Type, AAPPlayerState* Inviter, const FString& Context)
{
	if (!HasOwnerAuthority() || !Inviter) return false;
	const AAPPlayerState* Self = GetOwningPlayerState();
	if (UAPSocialDirectorySubsystem* Directory = UAPSocialDirectorySubsystem::Get(this); Directory && Self && Directory->IsBlocking(Self->GetAccountId(), Inviter->GetCharacterName()))
	{
		return false; // blocked players cannot send popups
	}
	const double Now = FPlatformTime::Seconds();
	if (PendingInviteType != EAPInviteType::None && PendingInviter.IsValid() && Now < PendingInviteExpireTime)
	{
		return false; // already answering another invite
	}
	PendingInviteType = Type;
	PendingInviter = Inviter;
	PendingInviteExpireTime = Now + GetDefault<UAPMMOSettings>()->InviteTimeoutSeconds + 2.0; // small network grace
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
	if (!TargetSocial || !TargetSocial->ReceiveInvite(EAPInviteType::Party, Self, FString())) { Notify(TEXT("대상이 다른 요청에 응답 중이거나 초대를 받을 수 없습니다.")); return; }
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

void UAPSocialComponent::ServerCreateGuild_Implementation(const FString& GuildName, EAPGuildJoinPolicy JoinPolicy)
{
	FString Error;
	UAPGuildSubsystem* Guilds = GetGuildSubsystem(this);
	if (!Guilds) return;
	if (!Guilds->CreateGuild(GetOwningPlayerState(), GuildName, Error, JoinPolicy)) { Notify(Error); return; }
	ServerRequestGuildRoster_Implementation();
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
	if (!TargetSocial || !TargetSocial->ReceiveInvite(EAPInviteType::Guild, Self, Self->GetGuildName())) { Notify(TEXT("대상이 다른 요청에 응답 중이거나 초대를 받을 수 없습니다.")); return; }
	Notify(FString::Printf(TEXT("%s 님에게 길드 초대를 보냈습니다."), *Target->GetCharacterName()));
}

void UAPSocialComponent::ServerLeaveGuild_Implementation()
{
	if (UAPGuildSubsystem* Guilds = GetGuildSubsystem(this)) Guilds->LeaveGuild(GetOwningPlayerState());
	ServerRequestGuildRoster_Implementation();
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

void UAPSocialComponent::ServerSetGuildJoinPolicy_Implementation(EAPGuildJoinPolicy JoinPolicy)
{
	FString Error;
	if (UAPGuildSubsystem* Guilds = GetGuildSubsystem(this); Guilds && !Guilds->SetJoinPolicy(GetOwningPlayerState(), JoinPolicy, Error)) Notify(Error);
	ServerRequestGuildRoster_Implementation();
}

void UAPSocialComponent::ServerRequestGuildRoster_Implementation()
{
	const AAPPlayerState* Self = GetOwningPlayerState();
	UAPGuildSubsystem* Guilds = GetGuildSubsystem(this);
	TArray<FAPGuildRosterEntry> Roster;
	if (!Self || !Guilds) { ClientReceiveGuildRoster(FString(), Roster); return; }
	const FAPGuildInfo Info = Guilds->GetGuildInfo(Self);
	if (!Info.bHasGuild)
	{
		ClientReceiveGuildInfo(Info, TArray<FAPPlayerRowData>());
		ClientReceiveGuildRoster(FString(), Roster);
		return;
	}
	const TArray<FAPPlayerRowData> Members = Guilds->GetMemberRows(Info.GuildName);
	for (const FAPPlayerRowData& Member : Members)
	{
		FAPGuildRosterEntry& Entry = Roster.AddDefaulted_GetRef();
		Entry.DisplayName = Member.Name;
		Entry.Rank = Member.GuildRank;
		Entry.bOnline = Member.bOnline;
		Entry.Level = Member.Level;
		Entry.JoinedDate = Member.JoinedDate;
		Entry.Contribution = Member.Contribution;
		Entry.CharacterRow = Member.CharacterRow;
	}
	ClientReceiveGuildInfo(Info, Members);
	ClientReceiveGuildRoster(Info.Notice, Roster);
}

void UAPSocialComponent::ClientReceiveGuildRoster_Implementation(const FString& Notice, const TArray<FAPGuildRosterEntry>& Roster)
{
	OnGuildRosterReceived.Broadcast(Notice, Roster);
}

void UAPSocialComponent::ClientReceiveGuildInfo_Implementation(const FAPGuildInfo& Info, const TArray<FAPPlayerRowData>& Members)
{
	OnGuildInfoReceived.Broadcast(Info, Members);
}

void UAPSocialComponent::ServerRequestGuildList_Implementation()
{
	UAPGuildSubsystem* Guilds = GetGuildSubsystem(this);
	ClientReceiveGuildList(Guilds ? Guilds->GetGuildList(GetOwningPlayerState()) : TArray<FAPGuildListEntry>());
}

void UAPSocialComponent::ClientReceiveGuildList_Implementation(const TArray<FAPGuildListEntry>& Guilds)
{
	OnGuildListReceived.Broadcast(Guilds);
}

void UAPSocialComponent::ServerCheckGuildName_Implementation(const FString& GuildName)
{
	FString Message;
	UAPGuildSubsystem* Guilds = GetGuildSubsystem(this);
	const bool bAvailable = Guilds && Guilds->CheckGuildName(GuildName, Message);
	ClientGuildNameChecked(GuildName, bAvailable, Message);
}

void UAPSocialComponent::ClientGuildNameChecked_Implementation(const FString& GuildName, bool bAvailable, const FString& Message)
{
	OnGuildNameChecked.Broadcast(GuildName, bAvailable, Message);
}

void UAPSocialComponent::ServerApplyToGuild_Implementation(const FString& GuildName)
{
	UAPGuildSubsystem* Guilds = GetGuildSubsystem(this);
	if (!Guilds) return;
	bool bJoined = false;
	FString Error;
	if (!Guilds->ApplyToGuild(GetOwningPlayerState(), GuildName, bJoined, Error)) { Notify(Error); return; }
	if (!bJoined) Notify(FString::Printf(TEXT("길드 [%s]에 가입을 신청했습니다. 길드장의 승인을 기다려 주세요."), *GuildName));
	ServerRequestGuildList_Implementation();
	ServerRequestGuildRoster_Implementation();
}

void UAPSocialComponent::PollGuildApplications()
{
	const AAPPlayerState* Self = GetOwningPlayerState();
	if (!Self) return;
	if (!bInitialSocialStateRequested)
	{
		// Friends / block list / bus stops for the HUD and chat filter (the server also pushes it on login).
		bInitialSocialStateRequested = true;
		RequestSocialState();
	}
	if (bGuildApplicationShown || bGuildApplicationRequestInFlight) return;
	// Only masters / officers in town get the popup; inside a dungeon it waits until they are back.
	if (Self->GetGuildRank() < EAPGuildRank::Officer || Self->IsInDungeonInstance()) return;
	bGuildApplicationRequestInFlight = true;
	ServerRequestNextGuildApplication();
}

void UAPSocialComponent::ServerRequestNextGuildApplication_Implementation()
{
	UAPGuildSubsystem* Guilds = GetGuildSubsystem(this);
	FAPGuildApplicationRecord Application;
	const bool bHasApplication = Guilds && Guilds->GetNextApplication(GetOwningPlayerState(), Application);
	ClientReceiveGuildApplication(Application.DisplayName, Application.Level, bHasApplication);
}

void UAPSocialComponent::ClientReceiveGuildApplication_Implementation(const FString& ApplicantName, int32 ApplicantLevel, bool bHasApplication)
{
	bGuildApplicationRequestInFlight = false;
	if (!bHasApplication || ApplicantName.IsEmpty()) return;
	bGuildApplicationShown = true;
	OnGuildApplicationReceived.Broadcast(ApplicantName, ApplicantLevel);
	if (!OnGuildApplicationReceived.IsBound()) bGuildApplicationShown = false;
}

void UAPSocialComponent::ServerRespondToGuildApplication_Implementation(const FString& ApplicantName, bool bAccept)
{
	FString Error;
	if (UAPGuildSubsystem* Guilds = GetGuildSubsystem(this); Guilds && !Guilds->RespondToApplication(GetOwningPlayerState(), ApplicantName, bAccept, Error)) Notify(Error);
}

void UAPSocialComponent::ServerRequestGuildRanking_Implementation()
{
	const AAPPlayerState* Self = GetOwningPlayerState();
	UAPGuildSubsystem* Guilds = GetGuildSubsystem(this);
	ClientReceiveGuildRanking(Self && Guilds && Self->IsInGuild() ? Guilds->GetContributionRanking(Self->GetGuildName()) : TArray<FAPPlayerRowData>());
}

void UAPSocialComponent::ClientReceiveGuildRanking_Implementation(const TArray<FAPPlayerRowData>& Ranking)
{
	OnGuildRankingReceived.Broadcast(Ranking);
}

// ------------------------------------------------------------------ friends / block (server)

void UAPSocialComponent::ServerSendFriendRequest_Implementation(const FString& TargetName, const FString& Message)
{
	FString Error;
	if (UAPSocialDirectorySubsystem* Directory = UAPSocialDirectorySubsystem::Get(this); Directory && !Directory->SendFriendRequest(GetOwningPlayerState(), TargetName, Message, Error)) Notify(Error);
}

void UAPSocialComponent::ServerCancelFriendRequest_Implementation(const FString& TargetName)
{
	FString Error;
	if (UAPSocialDirectorySubsystem* Directory = UAPSocialDirectorySubsystem::Get(this); Directory && !Directory->CancelFriendRequest(GetOwningPlayerState(), TargetName, Error)) Notify(Error);
}

void UAPSocialComponent::ServerRespondToFriendRequest_Implementation(const FString& FromName, bool bAccept)
{
	FString Error;
	if (UAPSocialDirectorySubsystem* Directory = UAPSocialDirectorySubsystem::Get(this); Directory && !Directory->RespondToFriendRequest(GetOwningPlayerState(), FromName, bAccept, Error)) Notify(Error);
}

void UAPSocialComponent::ServerRemoveFriend_Implementation(const FString& TargetName)
{
	FString Error;
	if (UAPSocialDirectorySubsystem* Directory = UAPSocialDirectorySubsystem::Get(this); Directory && !Directory->RemoveFriend(GetOwningPlayerState(), TargetName, Error)) Notify(Error);
}

void UAPSocialComponent::ServerRequestSocialState_Implementation()
{
	if (UAPSocialDirectorySubsystem* Directory = UAPSocialDirectorySubsystem::Get(this)) Directory->PushSnapshot(GetOwningPlayerState());
}

void UAPSocialComponent::ServerSetBlocked_Implementation(const FString& TargetName, bool bBlock)
{
	FString Error;
	if (UAPSocialDirectorySubsystem* Directory = UAPSocialDirectorySubsystem::Get(this); Directory && !Directory->SetBlocked(GetOwningPlayerState(), TargetName, bBlock, Error)) Notify(Error);
}

void UAPSocialComponent::ServerFollowFriend_Implementation(const FString& FriendName)
{
	AAPPlayerState* Self = GetOwningPlayerState();
	AAPPlayerController* Controller = Cast<AAPPlayerController>(GetOwningController());
	if (!Self || !Controller || !Controller->GetPawn()) return;
	if (!Self->GetFriends().ContainsByPredicate([&FriendName](const FString& Name) { return UAPMMOLibrary::NamesMatch(Name, FriendName); }))
	{
		Notify(TEXT("친구 목록에 있는 캐릭터만 따라갈 수 있습니다."));
		return;
	}
	const AAPPlayerState* Target = UAPMMOLibrary::FindPlayerByName(this, FriendName);
	const APawn* TargetPawn = Target ? Target->GetPawn() : nullptr;
	if (!Target || !TargetPawn) { Notify(FString::Printf(TEXT("%s 님은 접속 중이 아니거나 다른 채널에 있습니다."), *FriendName)); return; }
	if (Self->IsInDungeonInstance()) { Notify(TEXT("던전 안에서는 따라가기를 사용할 수 없습니다.")); return; }
	if (Target->IsInDungeonInstance()) { Notify(FString::Printf(TEXT("%s 님은 던전에 있어 따라갈 수 없습니다."), *Target->GetCharacterName())); return; }

	// The friend's area = the closest bus stop. A stop this account never reached on foot is still locked.
	const AAPTownBus* ClosestBus = nullptr;
	float ClosestDistanceSquared = TNumericLimits<float>::Max();
	for (TActorIterator<AAPTownBus> It(GetWorld()); It; ++It)
	{
		if (It->StopId.IsNone()) continue;
		const float DistanceSquared = FVector::DistSquared2D(It->GetActorLocation(), TargetPawn->GetActorLocation());
		if (DistanceSquared < ClosestDistanceSquared) { ClosestDistanceSquared = DistanceSquared; ClosestBus = *It; }
	}
	if (!ClosestBus || ClosestDistanceSquared > FMath::Square(ClosestBus->RegionRadius))
	{
		Notify(TEXT("친구의 지역을 확인할 수 없어 따라갈 수 없습니다."));
		return;
	}
	UAPSocialDirectorySubsystem* Directory = UAPSocialDirectorySubsystem::Get(this);
	if (!Directory || !Directory->IsTownStopUnlocked(Self, ClosestBus->StopId))
	{
		Notify(TEXT("아직 열리지 않은 지역입니다."));
		return;
	}
	FAPTownStopRow StopRow;
	if (UAPTownLibrary::GetTownStopRow(ClosestBus->StopId, StopRow) && Self->GetCharacterLevel() < StopRow.RequiredLevel)
	{
		Notify(TEXT("아직 열리지 않은 지역입니다."));
		return;
	}
	const FVector Offset = -TargetPawn->GetActorForwardVector() * 120.0f;
	Controller->TeleportPawnAuthoritative(TargetPawn->GetActorLocation() + Offset, TargetPawn->GetActorRotation());
	Notify(FString::Printf(TEXT("%s 님에게 이동했습니다."), *Target->GetCharacterName()));
}
