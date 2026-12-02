#include "Arpiel/MMO/Party/APPartySubsystem.h"

#include "Arpiel/Character/Enemy/EnemyBase.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Core/APGameState.h"
#include "Arpiel/Core/APMMOSettings.h"
#include "Arpiel/MMO/Core/APMMOLibrary.h"
#include "Arpiel/MMO/Progression/APQuestComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"

UWorld* UAPPartySubsystem::GetCurrentWorld() const
{
	return GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
}

AAPPlayerState* UAPPartySubsystem::FindOnlinePlayer(const FString& AccountId) const
{
	for (AAPPlayerState* Player : UAPMMOLibrary::GetAllPlayers(GetCurrentWorld()))
	{
		if (Player->GetAccountId() == AccountId) return Player;
	}
	return nullptr;
}

const FAPPartyRecord* UAPPartySubsystem::FindParty(int32 PartyId) const
{
	return Parties.FindByPredicate([PartyId](const FAPPartyRecord& Party) { return Party.PartyId == PartyId; });
}

FAPPartyRecord* UAPPartySubsystem::FindPartyMutable(int32 PartyId)
{
	return Parties.FindByPredicate([PartyId](const FAPPartyRecord& Party) { return Party.PartyId == PartyId; });
}

FAPPartyRecord* UAPPartySubsystem::FindPartyOfAccount(const FString& AccountId)
{
	return Parties.FindByPredicate([&AccountId](const FAPPartyRecord& Party)
	{
		return Party.Members.ContainsByPredicate([&AccountId](const FAPPartyMemberRecord& Member) { return Member.AccountId == AccountId; });
	});
}

void UAPPartySubsystem::NotifyParty(const FAPPartyRecord& Party, const FString& Text)
{
	for (const FAPPartyMemberRecord& Member : Party.Members)
	{
		if (const AAPPlayerState* Player = FindOnlinePlayer(Member.AccountId)) UAPMMOLibrary::Notify(Player, Text);
	}
}

void UAPPartySubsystem::SyncPartyToPlayers(const FAPPartyRecord& Party)
{
	for (const FAPPartyMemberRecord& Member : Party.Members)
	{
		if (AAPPlayerState* Player = FindOnlinePlayer(Member.AccountId)) Player->SetParty(Party.PartyId, Member.AccountId == Party.LeaderAccountId);
	}
}

void UAPPartySubsystem::PurgeOfflineMembers()
{
	const double Now = FPlatformTime::Seconds();
	TArray<FString> Expired;
	for (const FAPPartyRecord& Party : Parties)
		for (const FAPPartyMemberRecord& Member : Party.Members)
			if (Member.OfflineSince > 0.0 && Now - Member.OfflineSince > OfflineGraceSeconds) Expired.Add(Member.AccountId);
	for (const FString& AccountId : Expired) RemoveAccount(AccountId, true);
}

bool UAPPartySubsystem::CreateParty(AAPPlayerState* Leader, const FString& Title, int32 MaxMembers, FString& OutError)
{
	PurgeOfflineMembers();
	if (!Leader || Leader->GetAccountId().IsEmpty()) { OutError = TEXT("파티장을 찾을 수 없습니다."); return false; }
	FAPPartyRecord* Party = FindPartyOfAccount(Leader->GetAccountId());
	if (Party && Party->LeaderAccountId != Leader->GetAccountId()) { OutError = TEXT("파티장만 파티 설정을 변경할 수 있습니다."); return false; }
	const int32 Limit = FMath::Clamp(MaxMembers, 2, GetDefault<UAPMMOSettings>()->MaxPartySize);
	if (Party && Party->Members.Num() > Limit) { OutError = TEXT("현재 파티 인원보다 최대 인원을 작게 설정할 수 없습니다."); return false; }
	if (!Party)
	{
		FAPPartyRecord& NewParty = Parties.AddDefaulted_GetRef();
		NewParty.PartyId = NextPartyId++;
		NewParty.LeaderAccountId = Leader->GetAccountId();
		FAPPartyMemberRecord& LeaderRecord = NewParty.Members.AddDefaulted_GetRef();
		LeaderRecord.AccountId = Leader->GetAccountId();
		LeaderRecord.DisplayName = Leader->GetCharacterName();
		Party = &NewParty;
	}
	Party->Title = Title.TrimStartAndEnd().Left(40);
	Party->MaxMembers = Limit;
	SyncPartyToPlayers(*Party);
	return true;
}

bool UAPPartySubsystem::AddToParty(AAPPlayerState* Leader, AAPPlayerState* Invitee, FString& OutError)
{
	PurgeOfflineMembers();
	if (!Leader || !Invitee || Leader == Invitee) { OutError = TEXT("초대할 수 없는 대상입니다."); return false; }
	if (Invitee->IsInParty()) { OutError = TEXT("이미 다른 파티에 속해 있습니다."); return false; }

	const int32 MaxSize = GetDefault<UAPMMOSettings>()->MaxPartySize;
	FAPPartyRecord* Party = Leader->IsInParty() ? FindPartyMutable(Leader->GetPartyId()) : nullptr;
	if (Leader->IsInParty() && (!Party || Party->LeaderAccountId != Leader->GetAccountId()))
	{
		OutError = TEXT("파티장만 초대할 수 있습니다.");
		return false;
	}
	if (!Party)
	{
		FAPPartyRecord& NewParty = Parties.AddDefaulted_GetRef();
		NewParty.PartyId = NextPartyId++;
		NewParty.LeaderAccountId = Leader->GetAccountId();
		FAPPartyMemberRecord& LeaderRecord = NewParty.Members.AddDefaulted_GetRef();
		LeaderRecord.AccountId = Leader->GetAccountId();
		LeaderRecord.DisplayName = Leader->GetCharacterName();
		Party = &NewParty;
	}
	if (Party->Members.Num() >= (Party->MaxMembers > 0 ? FMath::Min(Party->MaxMembers, MaxSize) : MaxSize)) { OutError = TEXT("파티 인원이 가득 찼습니다."); return false; }

	FAPPartyMemberRecord& Record = Party->Members.AddDefaulted_GetRef();
	Record.AccountId = Invitee->GetAccountId();
	Record.DisplayName = Invitee->GetCharacterName();
	SyncPartyToPlayers(*Party);
	NotifyParty(*Party, FString::Printf(TEXT("%s 님이 파티에 참가했습니다."), *Invitee->GetCharacterName()));
	return true;
}

void UAPPartySubsystem::RemoveAccount(const FString& AccountId, bool bNotify)
{
	FAPPartyRecord* Party = FindPartyOfAccount(AccountId);
	if (!Party) return;
	const int32 PartyId = Party->PartyId;
	FString LeftName;
	Party->Members.RemoveAll([&AccountId, &LeftName](const FAPPartyMemberRecord& Member)
	{
		if (Member.AccountId != AccountId) return false;
		LeftName = Member.DisplayName;
		return true;
	});
	if (AAPPlayerState* Player = FindOnlinePlayer(AccountId)) Player->SetParty(0, false);
	if (Party->LeaderAccountId == AccountId && Party->Members.Num() > 0)
	{
		// Leadership passes to the first online member.
		const FAPPartyMemberRecord* NewLeader = Party->Members.FindByPredicate([](const FAPPartyMemberRecord& Member) { return Member.OfflineSince <= 0.0; });
		Party->LeaderAccountId = NewLeader ? NewLeader->AccountId : Party->Members[0].AccountId;
	}
	if (bNotify && Party->Members.Num() > 0) NotifyParty(*Party, FString::Printf(TEXT("%s 님이 파티를 떠났습니다."), *LeftName));
	SyncPartyToPlayers(*Party);
	DisbandIfTooSmall(PartyId);
}

void UAPPartySubsystem::DisbandIfTooSmall(int32 PartyId)
{
	const int32 Index = Parties.IndexOfByPredicate([PartyId](const FAPPartyRecord& Party) { return Party.PartyId == PartyId; });
	if (Index == INDEX_NONE || Parties[Index].Members.Num() > 1) return;
	for (const FAPPartyMemberRecord& Member : Parties[Index].Members)
	{
		if (AAPPlayerState* Player = FindOnlinePlayer(Member.AccountId))
		{
			Player->SetParty(0, false);
			UAPMMOLibrary::Notify(Player, TEXT("파티가 해산되었습니다."));
		}
	}
	Parties.RemoveAt(Index);
}

void UAPPartySubsystem::LeaveParty(AAPPlayerState* Player)
{
	if (Player && Player->IsInParty()) RemoveAccount(Player->GetAccountId(), true);
}

bool UAPPartySubsystem::KickFromParty(AAPPlayerState* Leader, const FString& TargetName, FString& OutError)
{
	FAPPartyRecord* Party = Leader ? FindPartyMutable(Leader->GetPartyId()) : nullptr;
	if (!Party || Party->LeaderAccountId != Leader->GetAccountId()) { OutError = TEXT("파티장만 추방할 수 있습니다."); return false; }
	const FAPPartyMemberRecord* Target = Party->Members.FindByPredicate([&TargetName](const FAPPartyMemberRecord& Member) { return Member.DisplayName.Equals(TargetName, ESearchCase::IgnoreCase); });
	if (!Target || Target->AccountId == Leader->GetAccountId()) { OutError = TEXT("파티원을 찾을 수 없습니다."); return false; }
	const FString TargetAccount = Target->AccountId;
	if (AAPPlayerState* Kicked = FindOnlinePlayer(TargetAccount)) UAPMMOLibrary::Notify(Kicked, TEXT("파티에서 추방되었습니다."));
	RemoveAccount(TargetAccount, true);
	return true;
}

bool UAPPartySubsystem::PromoteLeader(AAPPlayerState* Leader, const FString& TargetName, FString& OutError)
{
	FAPPartyRecord* Party = Leader ? FindPartyMutable(Leader->GetPartyId()) : nullptr;
	if (!Party || Party->LeaderAccountId != Leader->GetAccountId()) { OutError = TEXT("파티장만 위임할 수 있습니다."); return false; }
	const FAPPartyMemberRecord* Target = Party->Members.FindByPredicate([&TargetName](const FAPPartyMemberRecord& Member) { return Member.DisplayName.Equals(TargetName, ESearchCase::IgnoreCase); });
	if (!Target || Target->OfflineSince > 0.0) { OutError = TEXT("접속 중인 파티원을 찾을 수 없습니다."); return false; }
	Party->LeaderAccountId = Target->AccountId;
	SyncPartyToPlayers(*Party);
	NotifyParty(*Party, FString::Printf(TEXT("%s 님이 파티장이 되었습니다."), *Target->DisplayName));
	return true;
}

void UAPPartySubsystem::HandlePlayerLogin(AAPPlayerState* Player)
{
	PurgeOfflineMembers();
	if (!Player || Player->GetAccountId().IsEmpty()) return;
	FAPPartyRecord* Party = FindPartyOfAccount(Player->GetAccountId());
	if (!Party) { Player->SetParty(0, false); return; }
	for (FAPPartyMemberRecord& Member : Party->Members)
	{
		if (Member.AccountId == Player->GetAccountId()) { Member.OfflineSince = 0.0; Member.DisplayName = Player->GetCharacterName(); }
	}
	SyncPartyToPlayers(*Party);
}

void UAPPartySubsystem::HandlePlayerLogout(AAPPlayerState* Player)
{
	if (!Player || Player->GetAccountId().IsEmpty()) return;
	if (FAPPartyRecord* Party = FindPartyOfAccount(Player->GetAccountId()))
	{
		for (FAPPartyMemberRecord& Member : Party->Members)
		{
			if (Member.AccountId == Player->GetAccountId()) Member.OfflineSince = FPlatformTime::Seconds();
		}
	}
}

void UAPPartySubsystem::DistributeKillRewards(AAPPlayerState* Killer, AEnemyBase* Enemy, const FVector& Location, int32 Experience, int32 Gold, float UltimateGauge)
{
	if (!Killer) return;
	const UAPMMOSettings* Settings = GetDefault<UAPMMOSettings>();
	TArray<AAPPlayerState*> Receivers = UAPMMOLibrary::GetPartyMembersInRange(Killer, Location, Settings->PartyShareRadius);
	if (!Receivers.Contains(Killer) && !Killer->IsDead()) Receivers.Add(Killer);
	if (Receivers.IsEmpty()) return;

	const int32 Count = Receivers.Num();
	const float Bonus = 1.0f + Settings->PartyExpBonusPerMember * (Count - 1);
	const int32 ExpEach = Experience > 0 ? FMath::Max(1, FMath::RoundToInt(Experience * Bonus / Count)) : 0;
	const int32 GoldEach = Gold > 0 ? FMath::Max(1, Gold / Count) : 0;
	for (AAPPlayerState* Receiver : Receivers)
	{
		if (ExpEach > 0) Receiver->GainExperience(ExpEach);
		if (GoldEach > 0) Receiver->AddGold(GoldEach);
		if (UAPQuestComponent* Quests = Receiver->GetQuests()) Quests->NotifyEnemyKilled(Enemy);
	}
	// The ultimate gauge rewards the one who landed the kill.
	Killer->AddUltimateGauge(UltimateGauge);
}
