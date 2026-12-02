#include "Arpiel/MMO/UI/Social/APPlayerNameplateComponent.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

void UAPPlayerNameplateWidget::SetPlayerState(AAPPlayerState* InPlayerState)
{
	ShownPlayerState = InPlayerState;
	RefreshElapsed = 1.0f;
}

bool UAPPlayerNameplateWidget::IsPartyMemberOfLocalPlayer() const
{
	const AAPPlayerState* Local = GetOwningPlayerState<AAPPlayerState>();
	const AAPPlayerState* Shown = ShownPlayerState.Get();
	return Local && Shown && Local != Shown && Local->IsPartyMemberOf(Shown);
}

bool UAPPlayerNameplateWidget::IsGuildMemberOfLocalPlayer() const
{
	const AAPPlayerState* Local = GetOwningPlayerState<AAPPlayerState>();
	const AAPPlayerState* Shown = ShownPlayerState.Get();
	return Local && Shown && Local != Shown && Local->IsInGuild() && Local->GetGuildName() == Shown->GetGuildName();
}

void UAPPlayerNameplateWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	RefreshElapsed += InDeltaTime;
	AAPPlayerState* State = ShownPlayerState.Get();
	if (!State || RefreshElapsed < 0.2f) return;
	RefreshElapsed = 0.0f;
	if (NameText) NameText->SetText(State->GetCharacterNameText());
	if (GuildText)
	{
		GuildText->SetText(State->IsInGuild() ? FText::FromString(FString::Printf(TEXT("<%s>"), *State->GetGuildName())) : FText::GetEmpty());
		GuildText->SetVisibility(State->IsInGuild() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (LevelText) LevelText->SetText(FText::FromString(FString::Printf(TEXT("Lv.%d"), State->GetCharacterLevel())));
	if (HealthBar) HealthBar->SetPercent(State->GetMaxHealth() > 0.0f ? State->GetHealth() / State->GetMaxHealth() : 0.0f);
	OnNameplateUpdated(State);
}

UAPPlayerNameplateComponent::UAPPlayerNameplateComponent()
{
	SetWidgetSpace(EWidgetSpace::Screen);
	SetDrawAtDesiredSize(true);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.25f;
}

void UAPPlayerNameplateComponent::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() == NM_DedicatedServer)
	{
		SetComponentTickEnabled(false);
		SetVisibility(false);
		return;
	}
	if (PendingPlayerState.IsValid()) SetPlayerState(PendingPlayerState.Get());
	RefreshVisibility();
}

void UAPPlayerNameplateComponent::SetPlayerState(AAPPlayerState* InPlayerState)
{
	PendingPlayerState = InPlayerState;
	if (!HasBegunPlay() || GetNetMode() == NM_DedicatedServer) return;
	InitWidget();
	if (UAPPlayerNameplateWidget* NameplateWidget = Cast<UAPPlayerNameplateWidget>(GetUserWidgetObject())) NameplateWidget->SetPlayerState(InPlayerState);
	RefreshVisibility();
}

void UAPPlayerNameplateComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	RefreshVisibility();
}

void UAPPlayerNameplateComponent::RefreshVisibility()
{
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	bool bShouldBeVisible = OwnerPawn && (bShowForLocalPlayer || !OwnerPawn->IsLocallyControlled());
	if (bShouldBeVisible && MaxVisibleDistance > 0.0f)
	{
		const APlayerController* LocalController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
		const APawn* ViewPawn = LocalController ? LocalController->GetPawn() : nullptr;
		bShouldBeVisible = !ViewPawn || FVector::DistSquared(ViewPawn->GetActorLocation(), OwnerPawn->GetActorLocation()) <= FMath::Square(MaxVisibleDistance);
	}
	if (IsVisible() != bShouldBeVisible) SetVisibility(bShouldBeVisible);
}
