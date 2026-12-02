#include "Arpiel/MMO/UI/Party/APPartyWidget.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Controller/APPlayerController.h"
#include "Arpiel/MMO/Social/APSocialComponent.h"
#include "Arpiel/UI/Common/APUILibrary.h"
#include "Components/Image.h"
#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "TimerManager.h"
#include "Components/PanelWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Blueprint/WidgetTree.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"

void UAPPartyMemberWidget::SetMember(AAPPlayerState* InMember)
{
	Member = InMember;
}

void UAPPartyMemberWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	AAPPlayerState* State = Member.Get();
	if (!State) return;
	if (NameText) NameText->SetText(State->GetCharacterNameText());
	if (LevelText) LevelText->SetText(UAPUILibrary::FormatLevel(State->GetCharacterLevel()));
	if (LevelNameText) LevelNameText->SetText(FText::FromString(FString::Printf(TEXT("LV.%d %s"), State->GetCharacterLevel(), *State->GetCharacterName())));
	if (HealthBar) HealthBar->SetPercent(State->GetMaxHealth() > 0.0f ? State->GetHealth() / State->GetMaxHealth() : 0.0f);
	if (ManaBar) ManaBar->SetPercent(State->GetMaxMana() > 0.0f ? State->GetMana() / State->GetMaxMana() : 0.0f);
	if (LeaderMark) LeaderMark->SetVisibility(State->IsPartyLeader() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	const FDataTableRowHandle CharacterRow = State->GetCharacterRow();
	if (HeadImage && (CharacterRow.RowName != ShownCharacterRow.RowName || CharacterRow.DataTable != ShownCharacterRow.DataTable))
	{
		ShownCharacterRow = CharacterRow;
		UAPUILibrary::SetImageTexture(HeadImage, UAPUILibrary::GetHeadPortrait(CharacterRow), false);
	}
	if (BuffGrid) SetBuffIcons(CollectBuffIcons(State));
	OnMemberUpdated(State, State->IsPartyLeader(), State->IsDead());
}

TArray<UTexture2D*> UAPPartyMemberWidget::CollectBuffIcons_Implementation(AAPPlayerState* InMember) const
{
	return TArray<UTexture2D*>();
}

void UAPPartyMemberWidget::SetBuffIcons(const TArray<UTexture2D*>& Icons)
{
	if (!BuffGrid || !WidgetTree) return;
	const int32 MaxIcons = FMath::Max(1, BuffColumns) * FMath::Max(1, BuffRows);
	const int32 Count = FMath::Min(Icons.Num(), MaxIcons);
	bool bSame = Count == ShownBuffIcons.Num();
	for (int32 Index = 0; bSame && Index < Count; ++Index) bSame = ShownBuffIcons[Index].Get() == Icons[Index];
	if (bSame) return;
	ShownBuffIcons.Reset();
	BuffGrid->ClearChildren();
	for (int32 Index = 0; Index < Count; ++Index)
	{
		UTexture2D* Icon = Icons[Index];
		ShownBuffIcons.Add(Icon);
		UImage* Image = WidgetTree->ConstructWidget<UImage>();
		if (!Image) continue;
		if (Icon) Image->SetBrushFromTexture(Icon);
		Image->SetDesiredSizeOverride(BuffIconSize);
		if (UUniformGridSlot* GridSlot = BuffGrid->AddChildToUniformGrid(Image, Index / FMath::Max(1, BuffColumns), Index % FMath::Max(1, BuffColumns)))
		{
			GridSlot->SetHorizontalAlignment(HAlign_Center);
			GridSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
}

FReply UAPPartyMemberWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const AAPPlayerState* State = Member.Get();
	if (State && State != GetOwningPlayerState() && InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		if (AAPPlayerController* PC = Cast<AAPPlayerController>(GetOwningPlayer())) PC->OpenPlayerContextMenu(State->GetCharacterName(), EAPPlayerMenuContext::Party);
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

// ------------------------------------------------------------------ party HUD frames

void UAPPartyHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	LastMembers.Reset();
	bBuiltOnce = false;
	RefreshMembers();
	if (GetWorld()) GetWorld()->GetTimerManager().SetTimer(RefreshTimer, this, &ThisClass::RefreshMembers, 0.25f, true);
}

void UAPPartyHUDWidget::NativeDestruct()
{
	if (GetWorld()) GetWorld()->GetTimerManager().ClearTimer(RefreshTimer);
	Super::NativeDestruct();
}

void UAPPartyHUDWidget::RefreshMembers()
{
	const APlayerController* PC = GetOwningPlayer();
	const UAPSocialComponent* Social = PC ? PC->FindComponentByClass<UAPSocialComponent>() : nullptr;
	TArray<AAPPlayerState*> Members = Social ? Social->GetPartyMembers() : TArray<AAPPlayerState*>();
	if (!bIncludeSelf) Members.Remove(GetOwningPlayerState<AAPPlayerState>());
	bool bChanged = !bBuiltOnce || Members.Num() != LastMembers.Num();
	for (int32 Index = 0; !bChanged && Index < Members.Num(); ++Index) bChanged = LastMembers[Index].Get() != Members[Index];
	if (bChanged) Rebuild(Members);
	const AAPPlayerState* Self = GetOwningPlayerState<AAPPlayerState>();
	if (bHideWhenNotInParty) SetVisibility(Self && Self->IsInParty() ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
}

void UAPPartyHUDWidget::Rebuild(const TArray<AAPPlayerState*>& Members)
{
	bBuiltOnce = true;
	LastMembers.Reset();
	for (AAPPlayerState* State : Members) LastMembers.Add(State);
	if (MemberPanel)
	{
		MemberPanel->ClearChildren();
		if (MemberWidgetClass)
		{
			for (AAPPlayerState* State : Members)
			{
				if (UAPPartyMemberWidget* Frame = CreateWidget<UAPPartyMemberWidget>(this, MemberWidgetClass))
				{
					Frame->SetMember(State);
					MemberPanel->AddChild(Frame);
				}
			}
		}
	}
	const AAPPlayerState* Self = GetOwningPlayerState<AAPPlayerState>();
	const bool bInParty = Self && Self->IsInParty();
	if (bHideWhenNotInParty) SetVisibility(bInParty ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	OnPartyFramesRebuilt(Members);
}

UAPSocialComponent* UAPPartyWidget::GetSocial() const
{
	const APlayerController* PC = GetOwningPlayer();
	return PC ? PC->FindComponentByClass<UAPSocialComponent>() : nullptr;
}

void UAPPartyWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (InviteButton) InviteButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleInvite);
	if (LeaveButton) LeaveButton->OnClicked.AddUniqueDynamic(this, &ThisClass::LeaveParty);
	if (CloseButton) CloseButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClose);
	bBuiltOnce = false;
	LastMembers.Reset();
	RefreshElapsed = 1.0f; // refresh on the first tick
}

void UAPPartyWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	RefreshElapsed += InDeltaTime;
	if (RefreshElapsed < 0.25f) return;
	RefreshElapsed = 0.0f;

	const UAPSocialComponent* Social = GetSocial();
	const TArray<AAPPlayerState*> Members = Social ? Social->GetPartyMembers() : TArray<AAPPlayerState*>();
	AAPPlayerState* Leader = Members.Num() > 0 && Members[0]->IsPartyLeader() ? Members[0] : nullptr;
	bool bChanged = !bBuiltOnce || Members.Num() != LastMembers.Num() || Leader != LastLeader.Get();
	for (int32 Index = 0; !bChanged && Index < Members.Num(); ++Index) bChanged = LastMembers[Index].Get() != Members[Index];
	if (!bChanged) return;
	bBuiltOnce = true;
	LastMembers.Reset();
	for (AAPPlayerState* State : Members) LastMembers.Add(State);
	LastLeader = Leader;
	if (MemberPanel)
	{
		MemberPanel->ClearChildren();
		if (MemberWidgetClass) for (AAPPlayerState* State : Members)
		{
			if (UAPPartyMemberWidget* Frame = CreateWidget<UAPPartyMemberWidget>(this, MemberWidgetClass))
			{
				Frame->SetMember(State);
				MemberPanel->AddChild(Frame);
			}
		}
	}
	if (MemberCountText) MemberCountText->SetText(FText::AsNumber(Members.Num()));
	if (EmptyText)
	{
		EmptyText->SetText(NSLOCTEXT("Party", "NoParty", "가입한 파티가 없습니다."));
		EmptyText->SetVisibility(Members.IsEmpty() ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (LeaveButton) LeaveButton->SetIsEnabled(!Members.IsEmpty());
	OnPartyRefreshed(Members);
}

void UAPPartyWidget::HandleInvite()
{
	if (InviteNameInput) InviteByName(InviteNameInput->GetText().ToString().TrimStartAndEnd());
}

bool UAPPartyWidget::IsLocalPlayerLeader() const
{
	const AAPPlayerState* State = GetOwningPlayerState<AAPPlayerState>();
	return State && State->IsPartyLeader();
}

void UAPPartyWidget::InviteByName(const FString& Name) { if (UAPSocialComponent* Social = GetSocial()) Social->InviteToParty(Name); }
void UAPPartyWidget::LeaveParty() { if (UAPSocialComponent* Social = GetSocial()) Social->LeaveParty(); }
void UAPPartyWidget::Kick(const FString& Name) { if (UAPSocialComponent* Social = GetSocial()) Social->KickFromParty(Name); }
void UAPPartyWidget::PromoteToLeader(const FString& Name) { if (UAPSocialComponent* Social = GetSocial()) Social->PromotePartyLeader(Name); }
