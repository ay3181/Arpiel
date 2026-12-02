#include "Arpiel/MMO/Party/APPartyFinderComponent.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/MMO/Core/APMMOLibrary.h"
#include "Arpiel/MMO/Party/APPartyFinderSubsystem.h"
#include "Arpiel/MMO/Party/APPartySubsystem.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"

UAPPartyFinderComponent::UAPPartyFinderComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

AAPPlayerState* UAPPartyFinderComponent::GetOwnerPlayerState() const
{
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	return Controller ? Controller->GetPlayerState<AAPPlayerState>() : nullptr;
}

UAPPartyFinderSubsystem* UAPPartyFinderComponent::GetFinder() const
{
	const UGameInstance* GameInstance = GetOwner() ? GetOwner()->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UAPPartyFinderSubsystem>() : nullptr;
}

// ------------------------------------------------------------------ client API (forwarded to the server)

void UAPPartyFinderComponent::RequestListings() { ServerRequestListings(); }
void UAPPartyFinderComponent::CreateListing(const FString& Title, FName DungeonId, int32 Difficulty, int32 MinLevel, int32 MaxMembers) { ServerCreateListing(Title, DungeonId, Difficulty, MinLevel, MaxMembers); }
void UAPPartyFinderComponent::CreatePrivateParty(const FString& Title, int32 MaxMembers) { ServerCreatePrivateParty(Title, MaxMembers); }
void UAPPartyFinderComponent::RemoveMyListing() { ServerRemoveMyListing(); }
void UAPPartyFinderComponent::Apply(int32 ListingId) { ServerApply(ListingId); }
void UAPPartyFinderComponent::CancelApplication(int32 ListingId) { ServerCancelApplication(ListingId); }
void UAPPartyFinderComponent::RespondToApplicant(const FString& ApplicantName, bool bAccept) { ServerRespondToApplicant(ApplicantName, bAccept); }

void UAPPartyFinderComponent::ClientReceiveListings_Implementation(const TArray<FAPPartyListing>& InListings)
{
	Listings = InListings;
	OnListingsUpdated.Broadcast(Listings);
}

void UAPPartyFinderComponent::ClientReceiveApplicants_Implementation(const TArray<FAPPartyApplicant>& InApplicants)
{
	Applicants = InApplicants;
	OnApplicantsUpdated.Broadcast(Applicants);
}

// ------------------------------------------------------------------ server

void UAPPartyFinderComponent::SendBoard()
{
	UAPPartyFinderSubsystem* Finder = GetFinder();
	AAPPlayerState* Player = GetOwnerPlayerState();
	if (!Finder || !Player) return;
	ClientReceiveListings(Finder->GetListingsFor(Player));
	ClientReceiveApplicants(Finder->GetApplicantsOf(Player));
}

void UAPPartyFinderComponent::ServerRequestListings_Implementation()
{
	SendBoard();
}

void UAPPartyFinderComponent::ServerCreateListing_Implementation(const FString& Title, FName DungeonId, int32 Difficulty, int32 MinLevel, int32 MaxMembers)
{
	FString Error;
	if (UAPPartyFinderSubsystem* Finder = GetFinder(); Finder && !Finder->CreateListing(GetOwnerPlayerState(), Title, DungeonId, Difficulty, MinLevel, Error, MaxMembers) && !Error.IsEmpty())
	{
		UAPMMOLibrary::Notify(GetOwnerPlayerState(), Error);
	}
	SendBoard();
}

void UAPPartyFinderComponent::ServerCreatePrivateParty_Implementation(const FString& Title, int32 MaxMembers)
{
	UGameInstance* GameInstance = GetOwner() ? GetOwner()->GetGameInstance() : nullptr;
	UAPPartySubsystem* Parties = GameInstance ? GameInstance->GetSubsystem<UAPPartySubsystem>() : nullptr;
	FString Error;
	if (!Parties || !Parties->CreateParty(GetOwnerPlayerState(), Title, MaxMembers, Error))
	{
		if (!Error.IsEmpty()) UAPMMOLibrary::Notify(GetOwnerPlayerState(), Error);
		return;
	}
	if (UAPPartyFinderSubsystem* Finder = GetFinder()) Finder->RemoveListingOf(GetOwnerPlayerState(), false);
	UAPMMOLibrary::Notify(GetOwnerPlayerState(), TEXT("비공개 파티를 생성했습니다."));
	SendBoard();
}

void UAPPartyFinderComponent::ServerRemoveMyListing_Implementation()
{
	if (UAPPartyFinderSubsystem* Finder = GetFinder()) Finder->RemoveListingOf(GetOwnerPlayerState(), true);
	SendBoard();
}

void UAPPartyFinderComponent::ServerApply_Implementation(int32 ListingId)
{
	FString Error;
	if (UAPPartyFinderSubsystem* Finder = GetFinder(); Finder && !Finder->Apply(GetOwnerPlayerState(), ListingId, Error) && !Error.IsEmpty())
	{
		UAPMMOLibrary::Notify(GetOwnerPlayerState(), Error);
	}
	SendBoard();
}

void UAPPartyFinderComponent::ServerCancelApplication_Implementation(int32 ListingId)
{
	if (UAPPartyFinderSubsystem* Finder = GetFinder()) Finder->CancelApplication(GetOwnerPlayerState(), ListingId);
	SendBoard();
}

void UAPPartyFinderComponent::ServerRespondToApplicant_Implementation(const FString& ApplicantName, bool bAccept)
{
	FString Error;
	if (UAPPartyFinderSubsystem* Finder = GetFinder(); Finder && !Finder->RespondToApplicant(GetOwnerPlayerState(), ApplicantName, bAccept, Error) && !Error.IsEmpty())
	{
		UAPMMOLibrary::Notify(GetOwnerPlayerState(), Error);
	}
	SendBoard();
}
