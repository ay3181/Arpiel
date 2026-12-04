#include "Arpiel/MMO/Social/APGuildSubsystem.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Core/APMMOSettings.h"
#include "Arpiel/MMO/Core/APMMOLibrary.h"
#include "Arpiel/MMO/Persistence/APPersistenceLibrary.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

void UAPGuildSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// Loaded lazily on first server use: clients never touch the guild database.
}

UWorld* UAPGuildSubsystem::GetCurrentWorld() const
{
	return GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
}

void UAPGuildSubsystem::Load()
{
	if (bLoaded) return;
	bLoaded = true;
	const FString SlotName = GetDefault<UAPMMOSettings>()->GuildSaveSlotName;
	if (UGameplayStatics::DoesSaveGameExist(SlotName, 0))
	{
		if (const UAPGuildSaveGame* SaveGame = Cast<UAPGuildSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0)))
		{
			Guilds = SaveGame->Guilds;
			for (FAPGuildRecord& Guild : Guilds)
			{
				for (FAPGuildMemberRecord& Member : Guild.Members) UAPPersistenceLibrary::FixLegacyCharacterRow(Member.CharacterRow);
				for (FAPGuildApplicationRecord& Application : Guild.Applications) UAPPersistenceLibrary::FixLegacyCharacterRow(Application.CharacterRow);
			}
		}
	}
}

void UAPGuildSubsystem::Save()
{
	UAPGuildSaveGame* SaveGame = Cast<UAPGuildSaveGame>(UGameplayStatics::CreateSaveGameObject(UAPGuildSaveGame::StaticClass()));
	if (!SaveGame) return;
	SaveGame->Guilds = Guilds;
	UGameplayStatics::SaveGameToSlot(SaveGame, GetDefault<UAPMMOSettings>()->GuildSaveSlotName, 0);
}

const FAPGuildRecord* UAPGuildSubsystem::FindGuild(const FString& GuildName) const
{
	return Guilds.FindByPredicate([&GuildName](const FAPGuildRecord& Guild) { return Guild.GuildName.Equals(GuildName, ESearchCase::IgnoreCase); });
}

FAPGuildRecord* UAPGuildSubsystem::FindGuildMutable(const FString& GuildName)
{
	return Guilds.FindByPredicate([&GuildName](const FAPGuildRecord& Guild) { return Guild.GuildName.Equals(GuildName, ESearchCase::IgnoreCase); });
}

const FAPGuildRecord* UAPGuildSubsystem::FindGuildOfAccount(const FString& AccountId) const
{
	return Guilds.FindByPredicate([&AccountId](const FAPGuildRecord& Guild) { return Guild.FindMember(AccountId) != nullptr; });
}

void UAPGuildSubsystem::SyncGuildToOnlinePlayers(const FAPGuildRecord& Guild)
{
	for (AAPPlayerState* Player : UAPMMOLibrary::GetAllPlayers(GetCurrentWorld()))
	{
		if (const FAPGuildMemberRecord* Member = Guild.FindMember(Player->GetAccountId())) Player->SetGuild(Guild.GuildName, Member->Rank);
	}
}

void UAPGuildSubsystem::NotifyGuild(const FAPGuildRecord& Guild, const FString& Text) const
{
	for (const AAPPlayerState* Player : UAPMMOLibrary::GetOnlineGuildMembers(GetCurrentWorld(), Guild.GuildName)) UAPMMOLibrary::Notify(Player, Text);
}

bool UAPGuildSubsystem::CreateGuild(AAPPlayerState* Founder, const FString& InGuildName, FString& OutError, EAPGuildJoinPolicy JoinPolicy)
{
	Load();
	const FString GuildName = InGuildName.TrimStartAndEnd().Left(16);
	const int32 Cost = GetDefault<UAPMMOSettings>()->GuildCreationCost;
	if (!Founder) return false;
	if (GuildName.Len() < 2) { OutError = TEXT("길드 이름은 2자 이상이어야 합니다."); return false; }
	if (Founder->IsInGuild() || FindGuildOfAccount(Founder->GetAccountId())) { OutError = TEXT("이미 길드에 가입되어 있습니다."); return false; }
	if (FindGuild(GuildName)) { OutError = TEXT("이미 존재하는 길드 이름입니다."); return false; }
	if (Founder->GetGold() < Cost) { OutError = FString::Printf(TEXT("길드 창설에는 %d 골드가 필요합니다."), Cost); return false; }

	Founder->AddGold(-Cost);
	RemoveApplicationsOf(Founder->GetAccountId());
	FAPGuildRecord& Guild = Guilds.AddDefaulted_GetRef();
	Guild.GuildName = GuildName;
	Guild.JoinPolicy = JoinPolicy;
	Guild.CreatedAt = FDateTime::Now();
	FAPGuildMemberRecord& Master = Guild.Members.AddDefaulted_GetRef();
	Master.AccountId = Founder->GetAccountId();
	Master.DisplayName = Founder->GetCharacterName();
	Master.Rank = EAPGuildRank::Master;
	Master.JoinedAt = FDateTime::Now();
	Master.LastLevel = Founder->GetCharacterLevel();
	Master.CharacterRow = Founder->GetCharacterRow();
	Founder->SetGuild(GuildName, EAPGuildRank::Master);
	Save();
	UAPMMOLibrary::Notify(Founder, FString::Printf(TEXT("길드 [%s]를 창설했습니다."), *GuildName));
	return true;
}

bool UAPGuildSubsystem::CanInvite(const AAPPlayerState* Inviter, FString& OutError) const
{
	const FAPGuildRecord* Guild = Inviter ? FindGuildOfAccount(Inviter->GetAccountId()) : nullptr;
	const FAPGuildMemberRecord* Member = Guild ? Guild->FindMember(Inviter->GetAccountId()) : nullptr;
	if (!Member) { OutError = TEXT("길드에 가입되어 있지 않습니다."); return false; }
	if (Member->Rank < EAPGuildRank::Officer) { OutError = TEXT("길드 간부 이상만 초대할 수 있습니다."); return false; }
	if (Guild->Members.Num() >= GetMaxMembers(*Guild)) { OutError = TEXT("길드 인원이 가득 찼습니다."); return false; }
	return true;
}

bool UAPGuildSubsystem::AddMember(AAPPlayerState* Inviter, AAPPlayerState* Invitee, FString& OutError)
{
	Load();
	if (!Inviter || !Invitee || !CanInvite(Inviter, OutError)) return false;
	if (Invitee->IsInGuild() || FindGuildOfAccount(Invitee->GetAccountId())) { OutError = TEXT("대상이 이미 길드에 가입되어 있습니다."); return false; }
	FAPGuildRecord* Guild = FindGuildMutable(Inviter->GetGuildName());
	if (!Guild) { OutError = TEXT("길드를 찾을 수 없습니다."); return false; }
	AddMemberRecord(*Guild, Invitee, EAPGuildRank::Member);
	Save();
	return true;
}

void UAPGuildSubsystem::AddMemberRecord(FAPGuildRecord& Guild, AAPPlayerState* Player, EAPGuildRank Rank)
{
	if (!Player) return;
	RemoveApplicationsOf(Player->GetAccountId());
	FAPGuildMemberRecord& Record = Guild.Members.AddDefaulted_GetRef();
	Record.AccountId = Player->GetAccountId();
	Record.DisplayName = Player->GetCharacterName();
	Record.Rank = Rank;
	Record.JoinedAt = FDateTime::Now();
	Record.LastLevel = Player->GetCharacterLevel();
	Record.CharacterRow = Player->GetCharacterRow();
	Player->SetGuild(Guild.GuildName, Rank);
	NotifyGuild(Guild, FString::Printf(TEXT("%s 님이 길드에 가입했습니다."), *Player->GetCharacterName()));
}

AAPPlayerState* UAPGuildSubsystem::FindOnlinePlayer(const FString& AccountId) const
{
	if (AccountId.IsEmpty()) return nullptr;
	for (AAPPlayerState* Player : UAPMMOLibrary::GetAllPlayers(GetCurrentWorld()))
	{
		if (Player && Player->GetAccountId() == AccountId) return Player;
	}
	return nullptr;
}

FAPGuildRecord* UAPGuildSubsystem::FindGuildOfAccountMutable(const FString& AccountId)
{
	return Guilds.FindByPredicate([&AccountId](const FAPGuildRecord& Guild) { return Guild.FindMember(AccountId) != nullptr; });
}

void UAPGuildSubsystem::RemoveApplicationsOf(const FString& AccountId)
{
	for (FAPGuildRecord& Guild : Guilds)
	{
		Guild.Applications.RemoveAll([&AccountId](const FAPGuildApplicationRecord& Application) { return Application.AccountId == AccountId; });
	}
}

int32 UAPGuildSubsystem::GetMaxMembers(const FAPGuildRecord& Guild) const
{
	const UAPMMOSettings* Settings = GetDefault<UAPMMOSettings>();
	return Settings->MaxGuildMembers + FMath::Max(0, Guild.Level - 1) * Settings->GuildMembersPerLevel;
}

static FString APFormatGuildDate(const FDateTime& Date)
{
	return Date.GetTicks() > 0 ? Date.ToString(TEXT("%Y.%m.%d")) : FString();
}

bool UAPGuildSubsystem::CheckGuildName(const FString& InGuildName, FString& OutMessage)
{
	Load();
	const FString GuildName = InGuildName.TrimStartAndEnd();
	if (GuildName.Len() < 2) { OutMessage = TEXT("길드 이름은 2자 이상이어야 합니다."); return false; }
	if (GuildName.Len() > 16) { OutMessage = TEXT("길드 이름은 16자 이하여야 합니다."); return false; }
	if (FindGuild(GuildName)) { OutMessage = TEXT("이미 존재하는 길드 이름입니다."); return false; }
	OutMessage = TEXT("사용할 수 있는 길드 이름입니다.");
	return true;
}

TArray<FAPGuildListEntry> UAPGuildSubsystem::GetGuildList(const AAPPlayerState* Viewer)
{
	Load();
	TArray<FAPGuildListEntry> Result;
	const FString ViewerAccount = Viewer ? Viewer->GetAccountId() : FString();
	for (const FAPGuildRecord& Guild : Guilds)
	{
		FAPGuildListEntry& Entry = Result.AddDefaulted_GetRef();
		Entry.GuildName = Guild.GuildName;
		Entry.Level = Guild.Level;
		Entry.MemberCount = Guild.Members.Num();
		Entry.MaxMembers = GetMaxMembers(Guild);
		Entry.JoinPolicy = Guild.JoinPolicy;
		Entry.bApplied = Guild.Applications.ContainsByPredicate([&ViewerAccount](const FAPGuildApplicationRecord& Application) { return Application.AccountId == ViewerAccount; });
		if (const FAPGuildMemberRecord* Master = Guild.Members.FindByPredicate([](const FAPGuildMemberRecord& Member) { return Member.Rank == EAPGuildRank::Master; }))
		{
			Entry.MasterName = Master->DisplayName;
		}
	}
	Result.Sort([](const FAPGuildListEntry& A, const FAPGuildListEntry& B)
	{
		if (A.Level != B.Level) return A.Level > B.Level;
		if (A.MemberCount != B.MemberCount) return A.MemberCount > B.MemberCount;
		return A.GuildName < B.GuildName;
	});
	return Result;
}

FAPGuildInfo UAPGuildSubsystem::GetGuildInfo(const AAPPlayerState* Viewer)
{
	Load();
	FAPGuildInfo Info;
	const FAPGuildRecord* Guild = Viewer ? FindGuildOfAccount(Viewer->GetAccountId()) : nullptr;
	if (!Guild) return Info;
	const UAPMMOSettings* Settings = GetDefault<UAPMMOSettings>();
	Info.bHasGuild = true;
	Info.GuildName = Guild->GuildName;
	Info.Notice = Guild->Notice;
	Info.Level = Guild->Level;
	Info.Experience = Guild->Experience;
	Info.ExperienceToNextLevel = Guild->Level >= Settings->MaxGuildLevel ? 0 : Settings->GuildExperiencePerLevel * Guild->Level;
	Info.MemberCount = Guild->Members.Num();
	Info.MaxMembers = GetMaxMembers(*Guild);
	Info.JoinPolicy = Guild->JoinPolicy;
	if (const FAPGuildMemberRecord* Self = Guild->FindMember(Viewer->GetAccountId())) Info.MyRank = Self->Rank;
	return Info;
}

bool UAPGuildSubsystem::SetJoinPolicy(AAPPlayerState* Master, EAPGuildJoinPolicy JoinPolicy, FString& OutError)
{
	Load();
	FAPGuildRecord* Guild = Master ? FindGuildOfAccountMutable(Master->GetAccountId()) : nullptr;
	const FAPGuildMemberRecord* Self = Guild ? Guild->FindMember(Master->GetAccountId()) : nullptr;
	if (!Self || Self->Rank != EAPGuildRank::Master) { OutError = TEXT("길드 마스터만 가입 방식을 바꿀 수 있습니다."); return false; }
	Guild->JoinPolicy = JoinPolicy;
	Save();
	NotifyGuild(*Guild, JoinPolicy == EAPGuildJoinPolicy::Instant ? TEXT("길드 가입 방식이 '즉시 가입'으로 바뀌었습니다.") : TEXT("길드 가입 방식이 '승인 후 가입'으로 바뀌었습니다."));
	return true;
}

bool UAPGuildSubsystem::ApplyToGuild(AAPPlayerState* Applicant, const FString& GuildName, bool& bOutJoined, FString& OutError)
{
	Load();
	bOutJoined = false;
	if (!Applicant) return false;
	if (Applicant->IsInGuild() || FindGuildOfAccount(Applicant->GetAccountId())) { OutError = TEXT("이미 길드에 가입되어 있습니다."); return false; }
	FAPGuildRecord* Guild = FindGuildMutable(GuildName);
	if (!Guild) { OutError = TEXT("길드를 찾을 수 없습니다."); return false; }
	if (Guild->Members.Num() >= GetMaxMembers(*Guild)) { OutError = TEXT("길드 인원이 가득 찼습니다."); return false; }
	if (Guild->JoinPolicy == EAPGuildJoinPolicy::Instant)
	{
		AddMemberRecord(*Guild, Applicant, EAPGuildRank::Member);
		Save();
		bOutJoined = true;
		return true;
	}
	if (Guild->Applications.ContainsByPredicate([Applicant](const FAPGuildApplicationRecord& Application) { return Application.AccountId == Applicant->GetAccountId(); }))
	{
		OutError = TEXT("이미 가입을 신청했습니다.");
		return false;
	}
	FAPGuildApplicationRecord& Application = Guild->Applications.AddDefaulted_GetRef();
	Application.AccountId = Applicant->GetAccountId();
	Application.DisplayName = Applicant->GetCharacterName();
	Application.Level = Applicant->GetCharacterLevel();
	Application.CharacterRow = Applicant->GetCharacterRow();
	Application.AppliedAt = FDateTime::Now();
	Save();
	return true;
}

bool UAPGuildSubsystem::GetNextApplication(const AAPPlayerState* Officer, FAPGuildApplicationRecord& OutApplication)
{
	Load();
	const FAPGuildRecord* Guild = Officer ? FindGuildOfAccount(Officer->GetAccountId()) : nullptr;
	const FAPGuildMemberRecord* Self = Guild ? Guild->FindMember(Officer->GetAccountId()) : nullptr;
	if (!Self || Self->Rank < EAPGuildRank::Officer || Guild->Applications.IsEmpty()) return false;
	OutApplication = Guild->Applications[0];
	return true;
}

bool UAPGuildSubsystem::RespondToApplication(AAPPlayerState* Officer, const FString& ApplicantName, bool bAccept, FString& OutError)
{
	Load();
	FAPGuildRecord* Guild = Officer ? FindGuildOfAccountMutable(Officer->GetAccountId()) : nullptr;
	const FAPGuildMemberRecord* Self = Guild ? Guild->FindMember(Officer->GetAccountId()) : nullptr;
	if (!Self || Self->Rank < EAPGuildRank::Officer) { OutError = TEXT("길드 간부 이상만 가입 신청을 처리할 수 있습니다."); return false; }
	const int32 Index = Guild->Applications.IndexOfByPredicate([&ApplicantName](const FAPGuildApplicationRecord& Application) { return UAPMMOLibrary::NamesMatch(Application.DisplayName, ApplicantName); });
	if (Index == INDEX_NONE) { OutError = TEXT("이미 처리된 가입 신청입니다."); return false; }
	const FAPGuildApplicationRecord Application = Guild->Applications[Index];
	AAPPlayerState* Applicant = FindOnlinePlayer(Application.AccountId);
	if (!bAccept)
	{
		Guild->Applications.RemoveAt(Index);
		Save();
		if (Applicant) UAPMMOLibrary::Notify(Applicant, FString::Printf(TEXT("길드 [%s] 가입 신청이 거절되었습니다."), *Guild->GuildName));
		return true;
	}
	if (FindGuildOfAccount(Application.AccountId))
	{
		Guild->Applications.RemoveAt(Index);
		Save();
		OutError = TEXT("신청자가 이미 다른 길드에 가입했습니다.");
		return false;
	}
	if (Guild->Members.Num() >= GetMaxMembers(*Guild)) { OutError = TEXT("길드 인원이 가득 찼습니다."); return false; }
	Guild->Applications.RemoveAt(Index);
	if (Applicant)
	{
		AddMemberRecord(*Guild, Applicant, EAPGuildRank::Member);
	}
	else
	{
		// Offline: the record is enough, HandlePlayerLogin gives them the guild next time.
		RemoveApplicationsOf(Application.AccountId);
		FAPGuildMemberRecord& Record = Guild->Members.AddDefaulted_GetRef();
		Record.AccountId = Application.AccountId;
		Record.DisplayName = Application.DisplayName;
		Record.Rank = EAPGuildRank::Member;
		Record.JoinedAt = FDateTime::Now();
		Record.LastLevel = Application.Level;
		Record.CharacterRow = Application.CharacterRow;
		NotifyGuild(*Guild, FString::Printf(TEXT("%s 님이 길드에 가입했습니다."), *Application.DisplayName));
	}
	Save();
	return true;
}

void UAPGuildSubsystem::AddContribution(AAPPlayerState* Player, int32 Amount)
{
	const UWorld* World = GetCurrentWorld();
	if (!Player || Amount <= 0 || !World || World->GetNetMode() == NM_Client) return;
	Load();
	FAPGuildRecord* Guild = FindGuildOfAccountMutable(Player->GetAccountId());
	FAPGuildMemberRecord* Member = Guild ? Guild->FindMember(Player->GetAccountId()) : nullptr;
	if (!Member) return;
	const UAPMMOSettings* Settings = GetDefault<UAPMMOSettings>();
	Member->Contribution += Amount;
	Guild->Experience += Amount;
	while (Guild->Level < Settings->MaxGuildLevel && Guild->Experience >= Settings->GuildExperiencePerLevel * Guild->Level)
	{
		Guild->Experience -= Settings->GuildExperiencePerLevel * Guild->Level;
		++Guild->Level;
		NotifyGuild(*Guild, FString::Printf(TEXT("길드 레벨이 %d(으)로 올랐습니다!"), Guild->Level));
	}
	if (Guild->Level >= Settings->MaxGuildLevel) Guild->Experience = 0;
	Save();
}

TArray<FAPPlayerRowData> UAPGuildSubsystem::GetContributionRanking(const FString& GuildName)
{
	Load();
	TArray<FAPPlayerRowData> Result;
	FAPGuildRecord* Guild = FindGuildMutable(GuildName);
	if (!Guild) return Result;
	const FString DayKey = AAPPlayerState::GetCurrentDayKey();
	if (Guild->RankingDayKey != DayKey)
	{
		Guild->RankingDayKey = DayKey;
		Guild->RankingSnapshot.Reset();
		for (const FAPGuildMemberRecord& Member : Guild->Members)
		{
			FAPGuildContributionRecord& Record = Guild->RankingSnapshot.AddDefaulted_GetRef();
			Record.AccountId = Member.AccountId;
			Record.DisplayName = Member.DisplayName;
			Record.Contribution = Member.Contribution;
		}
		Guild->RankingSnapshot.StableSort([](const FAPGuildContributionRecord& A, const FAPGuildContributionRecord& B) { return A.Contribution > B.Contribution; });
		Save();
	}
	for (int32 Index = 0; Index < Guild->RankingSnapshot.Num(); ++Index)
	{
		const FAPGuildContributionRecord& Record = Guild->RankingSnapshot[Index];
		FAPPlayerRowData& Row = Result.AddDefaulted_GetRef();
		Row.Name = Record.DisplayName;
		Row.Contribution = Record.Contribution;
		Row.Ranking = Index + 1;
		if (const FAPGuildMemberRecord* Member = Guild->FindMember(Record.AccountId))
		{
			Row.GuildRank = Member->Rank;
			Row.Level = Member->LastLevel;
			Row.CharacterRow = Member->CharacterRow;
		}
		Row.bOnline = FindOnlinePlayer(Record.AccountId) != nullptr;
	}
	return Result;
}

TArray<FAPPlayerRowData> UAPGuildSubsystem::GetMemberRows(const FString& GuildName) const
{
	TArray<FAPPlayerRowData> Result;
	const FAPGuildRecord* Guild = FindGuild(GuildName);
	if (!Guild) return Result;
	for (const FAPGuildMemberRecord& Member : Guild->Members)
	{
		FAPPlayerRowData& Row = Result.AddDefaulted_GetRef();
		Row.Name = Member.DisplayName;
		Row.GuildRank = Member.Rank;
		Row.JoinedDate = APFormatGuildDate(Member.JoinedAt);
		Row.Contribution = Member.Contribution;
		Row.Level = Member.LastLevel;
		Row.CharacterRow = Member.CharacterRow;
		if (const AAPPlayerState* Online = FindOnlinePlayer(Member.AccountId))
		{
			Row.bOnline = true;
			Row.Name = Online->GetCharacterName();
			Row.Level = Online->GetCharacterLevel();
			Row.CharacterRow = Online->GetCharacterRow();
			Row.CombatPower = FMath::RoundToInt(Online->GetCombatPower());
		}
	}
	Result.Sort([](const FAPPlayerRowData& A, const FAPPlayerRowData& B)
	{
		if (A.GuildRank != B.GuildRank) return A.GuildRank > B.GuildRank;
		if (A.bOnline != B.bOnline) return A.bOnline;
		return A.Name < B.Name;
	});
	return Result;
}

void UAPGuildSubsystem::LeaveGuild(AAPPlayerState* Player)
{
	Load();
	if (!Player) return;
	const int32 Index = Guilds.IndexOfByPredicate([Player](const FAPGuildRecord& Guild) { return Guild.FindMember(Player->GetAccountId()) != nullptr; });
	if (Index == INDEX_NONE) { Player->SetGuild(FString(), EAPGuildRank::None); return; }
	FAPGuildRecord& Guild = Guilds[Index];
	const bool bWasMaster = Guild.FindMember(Player->GetAccountId())->Rank == EAPGuildRank::Master;
	Guild.Members.RemoveAll([Player](const FAPGuildMemberRecord& Member) { return Member.AccountId == Player->GetAccountId(); });
	Player->SetGuild(FString(), EAPGuildRank::None);
	UAPMMOLibrary::Notify(Player, FString::Printf(TEXT("길드 [%s]에서 탈퇴했습니다."), *Guild.GuildName));
	if (Guild.Members.IsEmpty())
	{
		Guilds.RemoveAt(Index);
	}
	else
	{
		if (bWasMaster)
		{
			// Highest remaining rank inherits the guild.
			Guild.Members.Sort([](const FAPGuildMemberRecord& A, const FAPGuildMemberRecord& B) { return A.Rank > B.Rank; });
			Guild.Members[0].Rank = EAPGuildRank::Master;
			NotifyGuild(Guild, FString::Printf(TEXT("%s 님이 새 길드 마스터가 되었습니다."), *Guild.Members[0].DisplayName));
		}
		NotifyGuild(Guild, FString::Printf(TEXT("%s 님이 길드를 떠났습니다."), *Player->GetCharacterName()));
		SyncGuildToOnlinePlayers(Guild);
	}
	Save();
}

bool UAPGuildSubsystem::KickMember(AAPPlayerState* Officer, const FString& TargetName, FString& OutError)
{
	Load();
	FAPGuildRecord* Guild = Officer ? FindGuildMutable(Officer->GetGuildName()) : nullptr;
	const FAPGuildMemberRecord* Self = Guild ? Guild->FindMember(Officer->GetAccountId()) : nullptr;
	if (!Self || Self->Rank < EAPGuildRank::Officer) { OutError = TEXT("길드 간부 이상만 추방할 수 있습니다."); return false; }
	const int32 TargetIndex = Guild->Members.IndexOfByPredicate([&TargetName](const FAPGuildMemberRecord& Member) { return Member.DisplayName.Equals(TargetName, ESearchCase::IgnoreCase); });
	if (TargetIndex == INDEX_NONE) { OutError = TEXT("길드원을 찾을 수 없습니다."); return false; }
	if (Guild->Members[TargetIndex].Rank >= Self->Rank) { OutError = TEXT("같거나 높은 계급은 추방할 수 없습니다."); return false; }
	const FString TargetAccount = Guild->Members[TargetIndex].AccountId;
	const FString TargetDisplay = Guild->Members[TargetIndex].DisplayName;
	Guild->Members.RemoveAt(TargetIndex);
	for (AAPPlayerState* Player : UAPMMOLibrary::GetAllPlayers(GetCurrentWorld()))
	{
		if (Player->GetAccountId() == TargetAccount)
		{
			Player->SetGuild(FString(), EAPGuildRank::None);
			UAPMMOLibrary::Notify(Player, TEXT("길드에서 추방되었습니다."));
		}
	}
	NotifyGuild(*Guild, FString::Printf(TEXT("%s 님이 길드에서 추방되었습니다."), *TargetDisplay));
	Save();
	return true;
}

bool UAPGuildSubsystem::ChangeRank(AAPPlayerState* Master, const FString& TargetName, bool bPromote, FString& OutError)
{
	Load();
	FAPGuildRecord* Guild = Master ? FindGuildMutable(Master->GetGuildName()) : nullptr;
	FAPGuildMemberRecord* Self = Guild ? Guild->FindMember(Master->GetAccountId()) : nullptr;
	if (!Self || Self->Rank != EAPGuildRank::Master) { OutError = TEXT("길드 마스터만 계급을 바꿀 수 있습니다."); return false; }
	FAPGuildMemberRecord* Target = Guild->Members.FindByPredicate([&TargetName](const FAPGuildMemberRecord& Member) { return Member.DisplayName.Equals(TargetName, ESearchCase::IgnoreCase); });
	if (!Target || Target == Self) { OutError = TEXT("길드원을 찾을 수 없습니다."); return false; }
	if (bPromote)
	{
		if (Target->Rank == EAPGuildRank::Officer)
		{
			// Promoting an officer hands over the guild.
			Target->Rank = EAPGuildRank::Master;
			Self->Rank = EAPGuildRank::Officer;
		}
		else Target->Rank = EAPGuildRank::Officer;
	}
	else
	{
		Target->Rank = EAPGuildRank::Member;
	}
	SyncGuildToOnlinePlayers(*Guild);
	NotifyGuild(*Guild, FString::Printf(TEXT("%s 님의 계급이 변경되었습니다."), *Target->DisplayName));
	Save();
	return true;
}

bool UAPGuildSubsystem::SetNotice(AAPPlayerState* Officer, const FString& Notice, FString& OutError)
{
	Load();
	FAPGuildRecord* Guild = Officer ? FindGuildMutable(Officer->GetGuildName()) : nullptr;
	const FAPGuildMemberRecord* Self = Guild ? Guild->FindMember(Officer->GetAccountId()) : nullptr;
	if (!Self || Self->Rank < EAPGuildRank::Officer) { OutError = TEXT("길드 간부 이상만 공지를 바꿀 수 있습니다."); return false; }
	Guild->Notice = Notice.Left(200);
	NotifyGuild(*Guild, FString::Printf(TEXT("[길드 공지] %s"), *Guild->Notice));
	Save();
	return true;
}

void UAPGuildSubsystem::HandlePlayerLogin(AAPPlayerState* Player)
{
	Load();
	if (!Player) return;
	const FAPGuildRecord* Guild = FindGuildOfAccount(Player->GetAccountId());
	if (!Guild) { Player->SetGuild(FString(), EAPGuildRank::None); return; }
	// Keep the roster name / level / class current.
	if (FAPGuildRecord* Mutable = FindGuildMutable(Guild->GuildName))
	{
		if (FAPGuildMemberRecord* Member = Mutable->FindMember(Player->GetAccountId()))
		{
			Member->DisplayName = Player->GetCharacterName();
			Member->LastLevel = Player->GetCharacterLevel();
			Member->CharacterRow = Player->GetCharacterRow();
			if (Member->JoinedAt.GetTicks() == 0) Member->JoinedAt = FDateTime::Now();
		}
	}
	Player->SetGuild(Guild->GuildName, Guild->FindMember(Player->GetAccountId())->Rank);
	if (!Guild->Notice.IsEmpty()) UAPMMOLibrary::Notify(Player, FString::Printf(TEXT("[길드 공지] %s"), *Guild->Notice));
}

void UAPGuildSubsystem::HandlePlayerLogout(AAPPlayerState* Player)
{
	if (!Player || !bLoaded) return;
	FAPGuildRecord* Guild = FindGuildOfAccountMutable(Player->GetAccountId());
	FAPGuildMemberRecord* Member = Guild ? Guild->FindMember(Player->GetAccountId()) : nullptr;
	if (!Member) return;
	Member->LastLevel = Player->GetCharacterLevel();
	Member->CharacterRow = Player->GetCharacterRow();
	Save();
}
