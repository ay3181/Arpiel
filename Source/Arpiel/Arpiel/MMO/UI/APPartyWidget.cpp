#include "Arpiel/MMO/UI/APPartyWidget.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/MMO/APSocialComponent.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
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
	if (LevelText) LevelText->SetText(FText::FromString(FString::Printf(TEXT("Lv.%d"), State->GetCharacterLevel())));
	if (HealthBar) HealthBar->SetPercent(State->GetMaxHealth() > 0.0f ? State->GetHealth() / State->GetMaxHealth() : 0.0f);
	if (ManaBar) ManaBar->SetPercent(State->GetMaxMana() > 0.0f ? State->GetMana() / State->GetMaxMana() : 0.0f);
	OnMemberUpdated(State, State->IsPartyLeader(), State->IsDead());
}

UAPSocialComponent* UAPPartyWidget::GetSocial() const
{
	const APlayerController* PC = GetOwningPlayer();
	return PC ? PC->FindComponentByClass<UAPSocialComponent>() : nullptr;
}

void UAPPartyWidget::NativeConstruct()
{
	Super::NativeConstruct();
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
	bool bChanged = Members.Num() != LastMembers.Num() || Leader != LastLeader.Get();
	for (int32 Index = 0; !bChanged && Index < Members.Num(); ++Index) bChanged = LastMembers[Index].Get() != Members[Index];
	if (!bChanged) return;
	LastMembers.Reset();
	for (AAPPlayerState* State : Members) LastMembers.Add(State);
	LastLeader = Leader;
	OnPartyRefreshed(Members);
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
