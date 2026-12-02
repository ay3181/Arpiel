#include "Arpiel/MMO/Party/APPartyFinderSubsystem.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Core/APMMOSettings.h"
#include "Arpiel/MMO/Core/APMMOLibrary.h"
#include "Arpiel/MMO/Party/APPartyFinderComponent.h"
#include "Arpiel/MMO/Party/APPartySubsystem.h"
#include "Arpiel/MMO/Party/APPartySubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

AAPPlayerState* UAPPartyFinderSubsystem::FindPlayerByAccount(const FString& AccountId) const
{
	const UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	if (!World || AccountId.IsEmpty()) return nullptr;
	for (AAPPlayerState* Player : UAPMMOLibrary::GetAllPlayers(World))
	{
		if (Player && Player->GetAccountId() == AccountId) return Player;
	}
	return nullptr;
}

FAPPartyFinderEntry* UAPPartyFinderSubsystem::FindListingOf(const AAPPlayerState* Leader)
{
	if (!Leader) return nullptr;
	const FString AccountId = Leader->GetAccountId();
	return Listings.FindByPredicate([&AccountId](const FAPPartyFinderEntry& Entry) { return Entry.LeaderAccountId == AccountId; });
}

int32 UAPPartyFinderSubsystem::GetMaxMembers(const FAPPartyFinderEntry& Entry) const
{
	int32 MaxMembers = FMath::Max(2, GetDefault<UAPMMOSettings>()->MaxPartySize);
	if (Entry.MaxMembers > 0) MaxMembers = FMath::Clamp(Entry.MaxMembers, 2, MaxMembers);
	if (const FAPDungeonRow* Row = UAPDungeonLibrary::FindDungeonRow(Entry.DungeonId); Row && Row->MaxPlayers > 0) MaxMembers = FMath::Min(MaxMembers, Row->MaxPlayers);
	return MaxMembers;
}

int32 UAPPartyFinderSubsystem::GetMemberCount(const AAPPlayerState* Leader) const
{
	if (!Leader) return 0;
	if (Leader->GetPartyId() == 0) return 1;
	return FMath::Max(1, UAPMMOLibrary::GetPartyMembers(Leader, Leader->GetPartyId()).Num());
}

void UAPPartyFinderSubsystem::Cleanup()
{
	for (int32 Index = Listings.Num() - 1; Index >= 0; --Index)
	{
		FAPPartyFinderEntry& Entry = Listings[Index];
		AAPPlayerState* Leader = FindPlayerByAccount(Entry.LeaderAccountId);
		const bool bLeaderValid = Leader && (Leader->GetPartyId() == 0 || Leader->IsPartyLeader());
		const bool bFull = Leader && GetMemberCount(Leader) >= GetMaxMembers(Entry);
		if (!bLeaderValid || bFull)
		{
			if (Leader && bFull) UAPMMOLibrary::Notify(Leader, TEXT("파티 인원이 모두 모여 파티 모집을 마감했습니다."));
			Listings.RemoveAt(Index);
			continue;
		}
		// Applicants who logged out or joined some party meanwhile.
		Entry.ApplicantAccountIds.RemoveAll([this](const FString& AccountId)
		{
			const AAPPlayerState* Applicant = FindPlayerByAccount(AccountId);
			return !Applicant || Applicant->GetPartyId() != 0;
		});
	}
}

bool UAPPartyFinderSubsystem::CreateListing(AAPPlayerState* Leader, const FString& Title, FName DungeonId, int32 Difficulty, int32 MinLevel, FString& OutError, int32 MaxMembers)
{
	Cleanup();
	if (!Leader) return false;
	if (Leader->GetPartyId() != 0 && !Leader->IsPartyLeader()) { OutError = TEXT("파티장만 파티 모집을 등록할 수 있습니다."); return false; }
	if (!DungeonId.IsNone() && !UAPDungeonLibrary::FindDungeonRow(DungeonId)) { OutError = TEXT("알 수 없는 던전입니다."); return false; }
	UAPPartySubsystem* Parties = GetGameInstance() ? GetGameInstance()->GetSubsystem<UAPPartySubsystem>() : nullptr;
	if (!Parties || !Parties->CreateParty(Leader, Title, MaxMembers > 0 ? MaxMembers : GetDefault<UAPMMOSettings>()->MaxPartySize, OutError)) return false;

	FAPPartyFinderEntry* Entry = FindListingOf(Leader);
	if (!Entry)
	{
		Entry = &Listings.AddDefaulted_GetRef();
		Entry->ListingId = NextListingId++;
		Entry->LeaderAccountId = Leader->GetAccountId();
	}
	Entry->Title = Title.TrimStartAndEnd().Left(40);
	if (Entry->Title.IsEmpty()) Entry->Title = TEXT("같이 가실 분!");
	Entry->DungeonId = DungeonId;
	Entry->Difficulty = FMath::Max(0, Difficulty);
	Entry->MinLevel = FMath::Max(1, MinLevel);
	Entry->MaxMembers = FMath::Max(0, MaxMembers);
	if (GetMemberCount(Leader) >= GetMaxMembers(*Entry))
	{
		Listings.RemoveAll([Leader](const FAPPartyFinderEntry& Item) { return Item.LeaderAccountId == Leader->GetAccountId(); });
		OutError = TEXT("이미 파티 인원이 가득 찼습니다.");
		return false;
	}
	UAPMMOLibrary::Notify(Leader, TEXT("파티 모집을 등록했습니다."));
	return true;
}

void UAPPartyFinderSubsystem::RemoveListingOf(AAPPlayerState* Leader, bool bNotify)
{
	if (!Leader) return;
	const FString AccountId = Leader->GetAccountId();
	if (Listings.RemoveAll([&AccountId](const FAPPartyFinderEntry& Entry) { return Entry.LeaderAccountId == AccountId; }) > 0 && bNotify)
	{
		UAPMMOLibrary::Notify(Leader, TEXT("파티 모집을 내렸습니다."));
	}
}

TArray<FAPPartyListing> UAPPartyFinderSubsystem::GetListingsFor(const AAPPlayerState* Viewer)
{
	Cleanup();
	TArray<FAPPartyListing> Result;
	const FString ViewerAccount = Viewer ? Viewer->GetAccountId() : FString();
	for (const FAPPartyFinderEntry& Entry : Listings)
	{
		const AAPPlayerState* Leader = FindPlayerByAccount(Entry.LeaderAccountId);
		if (!Leader) continue;
		FAPPartyListing& Listing = Result.AddDefaulted_GetRef();
		Listing.ListingId = Entry.ListingId;
		Listing.LeaderName = Leader->GetCharacterName();
		Listing.LeaderLevel = Leader->GetCharacterLevel();
		Listing.DungeonId = Entry.DungeonId;
		Listing.Difficulty = Entry.Difficulty;
		Listing.Title = Entry.Title;
		Listing.MinLevel = Entry.MinLevel;
		Listing.MemberCount = GetMemberCount(Leader);
		Listing.MaxMembers = GetMaxMembers(Entry);
		Listing.bIsMine = Entry.LeaderAccountId == ViewerAccount;
		Listing.bApplied = Entry.ApplicantAccountIds.Contains(ViewerAccount);
	}
	return Result;
}

bool UAPPartyFinderSubsystem::Apply(AAPPlayerState* Applicant, int32 ListingId, FString& OutError)
{
	Cleanup();
	FAPPartyFinderEntry* Entry = Listings.FindByPredicate([ListingId](const FAPPartyFinderEntry& Item) { return Item.ListingId == ListingId; });
	if (!Applicant || !Entry) { OutError = TEXT("모집이 이미 마감되었습니다."); return false; }
	if (Entry->LeaderAccountId == Applicant->GetAccountId()) { OutError = TEXT("내 모집에는 신청할 수 없습니다."); return false; }
	if (Applicant->GetPartyId() != 0) { OutError = TEXT("이미 파티에 속해 있습니다. 파티를 나간 뒤 신청해 주세요."); return false; }
	if (Applicant->GetCharacterLevel() < Entry->MinLevel) { OutError = FString::Printf(TEXT("Lv.%d 이상만 신청할 수 있습니다."), Entry->MinLevel); return false; }
	if (Entry->ApplicantAccountIds.Contains(Applicant->GetAccountId())) { OutError = TEXT("이미 신청했습니다."); return false; }

	Entry->ApplicantAccountIds.Add(Applicant->GetAccountId());
	UAPMMOLibrary::Notify(Applicant, TEXT("파티 참가를 신청했습니다. 파티장의 수락을 기다려 주세요."));
	if (AAPPlayerState* Leader = FindPlayerByAccount(Entry->LeaderAccountId))
	{
		UAPMMOLibrary::Notify(Leader, FString::Printf(TEXT("[파티 모집] %s (Lv.%d) 님이 참가를 신청했습니다."), *Applicant->GetCharacterName(), Applicant->GetCharacterLevel()));
		PushApplicants(Leader);
	}
	return true;
}

void UAPPartyFinderSubsystem::CancelApplication(AAPPlayerState* Applicant, int32 ListingId)
{
	FAPPartyFinderEntry* Entry = Applicant ? Listings.FindByPredicate([ListingId](const FAPPartyFinderEntry& Item) { return Item.ListingId == ListingId; }) : nullptr;
	if (!Entry || Entry->ApplicantAccountIds.Remove(Applicant->GetAccountId()) == 0) return;
	if (AAPPlayerState* Leader = FindPlayerByAccount(Entry->LeaderAccountId)) PushApplicants(Leader);
}

TArray<FAPPartyApplicant> UAPPartyFinderSubsystem::GetApplicantsOf(const AAPPlayerState* Leader)
{
	TArray<FAPPartyApplicant> Result;
	const FAPPartyFinderEntry* Entry = FindListingOf(Leader);
	if (!Entry) return Result;
	for (const FString& AccountId : Entry->ApplicantAccountIds)
	{
		const AAPPlayerState* Applicant = FindPlayerByAccount(AccountId);
		if (!Applicant) continue;
		FAPPartyApplicant& Item = Result.AddDefaulted_GetRef();
		Item.Name = Applicant->GetCharacterName();
		Item.Level = Applicant->GetCharacterLevel();
		Item.CharacterClass = Applicant->GetCharacterClass();
	}
	return Result;
}

bool UAPPartyFinderSubsystem::RespondToApplicant(AAPPlayerState* Leader, const FString& ApplicantName, bool bAccept, FString& OutError)
{
	Cleanup();
	FAPPartyFinderEntry* Entry = FindListingOf(Leader);
	if (!Entry) { OutError = TEXT("등록된 파티 모집이 없습니다."); return false; }
	AAPPlayerState* Applicant = nullptr;
	for (const FString& AccountId : Entry->ApplicantAccountIds)
	{
		AAPPlayerState* Candidate = FindPlayerByAccount(AccountId);
		if (Candidate && Candidate->GetCharacterName().Equals(ApplicantName, ESearchCase::IgnoreCase)) { Applicant = Candidate; break; }
	}
	if (!Applicant) { OutError = TEXT("신청자를 찾을 수 없습니다."); PushApplicants(Leader); return false; }

	const FString ApplicantAccount = Applicant->GetAccountId();
	Entry->ApplicantAccountIds.Remove(ApplicantAccount);
	if (!bAccept)
	{
		UAPMMOLibrary::Notify(Applicant, FString::Printf(TEXT("%s 님의 파티 모집에 참가하지 못했습니다."), *Leader->GetCharacterName()));
		PushApplicants(Leader);
		return true;
	}

	if (GetMemberCount(Leader) >= GetMaxMembers(*Entry))
	{
		OutError = TEXT("파티 인원이 가득 찼습니다.");
		PushApplicants(Leader);
		return false;
	}
	UAPPartySubsystem* Parties = GetGameInstance() ? GetGameInstance()->GetSubsystem<UAPPartySubsystem>() : nullptr;
	if (!Parties || !Parties->AddToParty(Leader, Applicant, OutError))
	{
		PushApplicants(Leader);
		return false;
	}
	// Joined: withdraw their other applications.
	for (FAPPartyFinderEntry& Other : Listings) Other.ApplicantAccountIds.Remove(ApplicantAccount);
	Cleanup(); // closes the listing when the party became full
	PushApplicants(Leader);
	return true;
}

void UAPPartyFinderSubsystem::HandleLogout(AAPPlayerState* Player)
{
	if (!Player) return;
	const FString AccountId = Player->GetAccountId();
	Listings.RemoveAll([&AccountId](const FAPPartyFinderEntry& Entry) { return Entry.LeaderAccountId == AccountId; });
	for (FAPPartyFinderEntry& Entry : Listings)
	{
		if (Entry.ApplicantAccountIds.Remove(AccountId) > 0)
		{
			if (AAPPlayerState* Leader = FindPlayerByAccount(Entry.LeaderAccountId)) PushApplicants(Leader);
		}
	}
}

void UAPPartyFinderSubsystem::PushApplicants(AAPPlayerState* Leader)
{
	APlayerController* Controller = UAPMMOLibrary::GetController(Leader);
	if (UAPPartyFinderComponent* Finder = Controller ? Controller->FindComponentByClass<UAPPartyFinderComponent>() : nullptr)
	{
		Finder->ClientReceiveApplicants(GetApplicantsOf(Leader));
	}
}
