#include "Arpiel/MMO/UI/Party/APPartyFinderWidget.h"

#include "Arpiel/MMO/Party/APPartyFinderComponent.h"
#include "Arpiel/MMO/UI/Party/APPartyBoardWidgets.h"
#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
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
	if (ListTabButton) ListTabButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleListTab);
	if (CreateTabButton) CreateTabButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCreateTab);
	if (CreatePartyButton) CreatePartyButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCreateTab);
	if (CloseButton) CloseButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCloseClicked);
	if (CreatePanel)
	{
		CreatePanel->OnCreateWindowClosed.RemoveAll(this);
		CreatePanel->OnCreateWindowClosed.AddUObject(this, &ThisClass::HandleCreatePanelClosed);
	}
	SetTab(0);
	if (UAPPartyFinderComponent* Finder = GetPartyFinder())
	{
		Finder->OnListingsUpdated.AddUniqueDynamic(this, &ThisClass::HandleListingsUpdated);
		Finder->OnApplicantsUpdated.AddUniqueDynamic(this, &ThisClass::HandleApplicantsUpdated);
		HandleListingsUpdated(Finder->GetListings());
		OnApplicantsUpdated(Finder->GetApplicants());
	}
	RefreshListings();
}

void UAPPartyFinderWidget::NativeDestruct()
{
	if (CreatePanel) CreatePanel->OnCreateWindowClosed.RemoveAll(this);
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
void UAPPartyFinderWidget::CreateListing(const FString& Title, FName DungeonId, int32 Difficulty, int32 MinLevel, int32 MaxMembers) { if (UAPPartyFinderComponent* Finder = GetPartyFinder()) Finder->CreateListing(Title, DungeonId, Difficulty, MinLevel, MaxMembers); }

void UAPPartyFinderWidget::SetTab(int32 TabIndex)
{
	ActiveTab = FMath::Clamp(TabIndex, 0, 1);
	if (TabSwitcher) TabSwitcher->SetActiveWidgetIndex(ActiveTab);
	if (CreatePanel)
	{
		if (ActiveTab == 1)
		{
			CreatePanel->ResetForm();
			CreatePanel->SetDungeon(DungeonFilter);
			CreatePanel->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else if (!TabSwitcher)
		{
			// Without a switcher the create form is a collapsible panel over the list.
			CreatePanel->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	if (ActiveTab == 0) RefreshListings();
}

void UAPPartyFinderWidget::HandleCreatePanelClosed()
{
	SetTab(0);
}

void UAPPartyFinderWidget::SetDungeonFilter(FName DungeonId)
{
	DungeonFilter = DungeonId;
	if (CreatePanel) CreatePanel->SetDungeon(DungeonId);
	HandleListingsUpdated(GetListings());
	RefreshListings();
}

void UAPPartyFinderWidget::HandleListingsUpdated(const TArray<FAPPartyListing>& Listings)
{
	TArray<FAPPartyListing> Shown;
	for (const FAPPartyListing& Listing : Listings)
	{
		if (DungeonFilter.IsNone() || Listing.DungeonId.IsNone() || Listing.DungeonId == DungeonFilter) Shown.Add(Listing);
	}
	if (ListingPanel && ListingEntryClass)
	{
		ListingPanel->ClearChildren();
		for (const FAPPartyListing& Listing : Shown)
		{
			if (UAPPartyListEntryWidget* Row = CreateWidget<UAPPartyListEntryWidget>(this, ListingEntryClass))
			{
				Row->SetListing(Listing);
				ListingPanel->AddChild(Row);
			}
		}
	}
	if (EmptyText) EmptyText->SetVisibility(Shown.Num() == 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	OnListingsUpdated(Shown);
}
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
