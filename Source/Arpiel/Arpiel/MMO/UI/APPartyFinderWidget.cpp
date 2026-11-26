#include "Arpiel/MMO/UI/APPartyFinderWidget.h"

#include "Arpiel/MMO/APPartyFinderComponent.h"
#include "Components/Button.h"
#include "GameFramework/PlayerController.h"

UAPPartyFinderComponent* UAPPartyFinderWidget::GetPartyFinder() const
{
	const APlayerController* Controller = GetOwningPlayer();
	return Controller ? Controller->FindComponentByClass<UAPPartyFinderComponent>() : nullptr;
}

void UAPPartyFinderWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (RefreshButton) RefreshButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleRefreshClicked);
	if (UAPPartyFinderComponent* Finder = GetPartyFinder())
	{
		Finder->OnListingsUpdated.AddUniqueDynamic(this, &ThisClass::HandleListingsUpdated);
		Finder->OnApplicantsUpdated.AddUniqueDynamic(this, &ThisClass::HandleApplicantsUpdated);
		OnListingsUpdated(Finder->GetListings());
		OnApplicantsUpdated(Finder->GetApplicants());
	}
	RefreshListings();
}

void UAPPartyFinderWidget::NativeDestruct()
{
	if (UAPPartyFinderComponent* Finder = GetPartyFinder())
	{
		Finder->OnListingsUpdated.RemoveDynamic(this, &ThisClass::HandleListingsUpdated);
		Finder->OnApplicantsUpdated.RemoveDynamic(this, &ThisClass::HandleApplicantsUpdated);
	}
	Super::NativeDestruct();
}

void UAPPartyFinderWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (AutoRefreshSeconds <= 0.0f) return;
	RefreshElapsed += InDeltaTime;
	if (RefreshElapsed >= AutoRefreshSeconds) { RefreshElapsed = 0.0f; RefreshListings(); }
}

void UAPPartyFinderWidget::RefreshListings() { if (UAPPartyFinderComponent* Finder = GetPartyFinder()) Finder->RequestListings(); }
void UAPPartyFinderWidget::CreateListing(const FString& Title, FName DungeonId, int32 Difficulty, int32 MinLevel) { if (UAPPartyFinderComponent* Finder = GetPartyFinder()) Finder->CreateListing(Title, DungeonId, Difficulty, MinLevel); }
void UAPPartyFinderWidget::RemoveMyListing() { if (UAPPartyFinderComponent* Finder = GetPartyFinder()) Finder->RemoveMyListing(); }
void UAPPartyFinderWidget::Apply(int32 ListingId) { if (UAPPartyFinderComponent* Finder = GetPartyFinder()) Finder->Apply(ListingId); }
void UAPPartyFinderWidget::CancelApplication(int32 ListingId) { if (UAPPartyFinderComponent* Finder = GetPartyFinder()) Finder->CancelApplication(ListingId); }
void UAPPartyFinderWidget::AcceptApplicant(const FString& ApplicantName) { if (UAPPartyFinderComponent* Finder = GetPartyFinder()) Finder->RespondToApplicant(ApplicantName, true); }
void UAPPartyFinderWidget::DeclineApplicant(const FString& ApplicantName) { if (UAPPartyFinderComponent* Finder = GetPartyFinder()) Finder->RespondToApplicant(ApplicantName, false); }

TArray<FAPPartyListing> UAPPartyFinderWidget::GetListings() const
{
	const UAPPartyFinderComponent* Finder = GetPartyFinder();
	return Finder ? Finder->GetListings() : TArray<FAPPartyListing>();
}

TArray<FAPPartyApplicant> UAPPartyFinderWidget::GetApplicants() const
{
	const UAPPartyFinderComponent* Finder = GetPartyFinder();
	return Finder ? Finder->GetApplicants() : TArray<FAPPartyApplicant>();
}

bool UAPPartyFinderWidget::HasMyListing() const
{
	for (const FAPPartyListing& Listing : GetListings()) if (Listing.bIsMine) return true;
	return false;
}

TArray<FName> UAPPartyFinderWidget::GetDungeonIds() const
{
	return UAPDungeonLibrary::GetAllDungeonIds();
}
