#include "Arpiel/MMO/UI/Party/APPartyBoardWidgets.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Core/APMMOSettings.h"
#include "Arpiel/MMO/Core/APMMOLibrary.h"
#include "Arpiel/MMO/Party/APPartyFinderComponent.h"
#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Components/EditableTextBox.h"
#include "Components/SpinBox.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"

static UAPPartyFinderComponent* APFindPartyFinder(const UUserWidget* Widget)
{
	const APlayerController* PC = Widget ? Widget->GetOwningPlayer() : nullptr;
	return PC ? PC->FindComponentByClass<UAPPartyFinderComponent>() : nullptr;
}

// ------------------------------------------------------------------ list row

void UAPPartyListEntryWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (ApplyButton) ApplyButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleApply);
}

void UAPPartyListEntryWidget::SetListing(const FAPPartyListing& InListing)
{
	Listing = InListing;
	if (PartyNameText) PartyNameText->SetText(FText::FromString(Listing.Title));
	if (LeaderNameText) LeaderNameText->SetText(FText::FromString(Listing.LeaderName));
	if (MemberCountText) MemberCountText->SetText(FText::FromString(FString::Printf(TEXT("%d/%d"), Listing.MemberCount, Listing.MaxMembers)));
	if (DungeonText)
	{
		FAPDungeonRow Row;
		const bool bHasDungeon = UAPDungeonLibrary::GetDungeonRow(Listing.DungeonId, Row);
		DungeonText->SetText(bHasDungeon ? Row.DisplayName : FText::GetEmpty());
		DungeonText->SetVisibility(bHasDungeon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (ApplyButton) ApplyButton->SetIsEnabled(!Listing.bIsMine && Listing.MemberCount < Listing.MaxMembers);
	if (ApplyButtonText)
	{
		ApplyButtonText->SetText(Listing.bIsMine ? NSLOCTEXT("Party", "Mine", "내 파티")
			: Listing.bApplied ? NSLOCTEXT("Party", "CancelApply", "신청 취소")
			: NSLOCTEXT("Party", "Apply", "가입 신청"));
	}
	OnListingSet(Listing);
}

void UAPPartyListEntryWidget::ToggleApply()
{
	UAPPartyFinderComponent* Finder = APFindPartyFinder(this);
	if (!Finder || Listing.bIsMine) return;
	if (Listing.bApplied) Finder->CancelApplication(Listing.ListingId);
	else Finder->Apply(Listing.ListingId);
	Finder->RequestListings();
}

// ------------------------------------------------------------------ create window

UAPPartyFinderComponent* UAPPartyCreateWidget::GetPartyFinder() const { return APFindPartyFinder(this); }

void UAPPartyCreateWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (PublicCheckBox) PublicCheckBox->OnCheckStateChanged.AddUniqueDynamic(this, &ThisClass::HandlePublicChecked);
	if (PrivateCheckBox) PrivateCheckBox->OnCheckStateChanged.AddUniqueDynamic(this, &ThisClass::HandlePrivateChecked);
	if (CreateButton) CreateButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCreate);
	if (CloseButton) CloseButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClose);
	ResetForm();
}

void UAPPartyCreateWidget::ResetForm()
{
	const AAPPlayerState* Self = GetOwningPlayerState<AAPPlayerState>();
	const int32 MaxPartySize = FMath::Max(2, GetDefault<UAPMMOSettings>()->MaxPartySize);
	if (PartyNameInput) PartyNameInput->SetText(FText::FromString(FString::Printf(TEXT("%s의 파티"), Self ? *Self->GetCharacterName() : TEXT(""))));
	if (MaxMembersInput) MaxMembersInput->SetText(FText::AsNumber(MaxPartySize));
	if (MaxMembersSpinBox)
	{
		MaxMembersSpinBox->SetMinValue(2.0f);
		MaxMembersSpinBox->SetMaxValue(static_cast<float>(MaxPartySize));
		MaxMembersSpinBox->SetValue(static_cast<float>(MaxPartySize));
	}
	if (ErrorText) ErrorText->SetText(FText::GetEmpty());
	SetPublic(true);
}

void UAPPartyCreateWidget::SetPublic(bool bInPublic)
{
	bPublic = bInPublic;
	if (PublicCheckBox) PublicCheckBox->SetIsChecked(bPublic);
	if (PrivateCheckBox) PrivateCheckBox->SetIsChecked(!bPublic);
}

int32 UAPPartyCreateWidget::ReadMaxMembers() const
{
	const int32 MaxPartySize = FMath::Max(2, GetDefault<UAPMMOSettings>()->MaxPartySize);
	int32 Value = MaxPartySize;
	if (MaxMembersSpinBox) Value = FMath::RoundToInt(MaxMembersSpinBox->GetValue());
	else if (MaxMembersInput) Value = FCString::Atoi(*MaxMembersInput->GetText().ToString());
	return FMath::Clamp(Value, 2, MaxPartySize);
}

void UAPPartyCreateWidget::CreateParty()
{
	const AAPPlayerState* Self = GetOwningPlayerState<AAPPlayerState>();
	if (Self && Self->IsInParty() && !Self->IsPartyLeader())
	{
		if (ErrorText) ErrorText->SetText(NSLOCTEXT("Party", "NotLeader", "파티장만 파티를 모집할 수 있습니다."));
		return;
	}
	FString PartyName = PartyNameInput ? PartyNameInput->GetText().ToString().TrimStartAndEnd() : FString();
	if (PartyName.IsEmpty() && Self) PartyName = FString::Printf(TEXT("%s의 파티"), *Self->GetCharacterName());
	const int32 MaxMembers = ReadMaxMembers();
	if (UAPPartyFinderComponent* Finder = GetPartyFinder())
	{
		if (bPublic)
		{
			Finder->CreateListing(PartyName, DungeonId, 0, 1, MaxMembers);
		}
		else
		{
			Finder->CreatePrivateParty(PartyName, MaxMembers);
			UAPMMOLibrary::Notify(GetOwningPlayer(), TEXT("비공개 파티입니다. 우클릭 메뉴의 '파티 초대'로 파티원을 초대해 주세요."));
		}
	}
	OnPartyCreated(PartyName, MaxMembers, bPublic);
	Close();
}

void UAPPartyCreateWidget::Close()
{
	if (bCollapseOnClose && GetParent()) SetVisibility(ESlateVisibility::Collapsed);
	else CloseWindow();
	OnCreateWindowClosed.Broadcast();
}
