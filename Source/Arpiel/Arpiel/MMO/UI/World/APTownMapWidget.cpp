#include "Arpiel/MMO/UI/World/APTownMapWidget.h"

#include "Arpiel/Controller/APPlayerController.h"
#include "Arpiel/MMO/Core/APMMOLibrary.h"
#include "Arpiel/MMO/Social/APSocialComponent.h"
#include "Arpiel/MMO/World/APTownBus.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "GameFramework/Pawn.h"

// ------------------------------------------------------------------ stop pin

void UAPTownStopButtonWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	if (NameText && !StopId.IsNone())
	{
		FAPTownStopRow Row;
		NameText->SetText(UAPTownLibrary::GetTownStopRow(StopId, Row) ? Row.DisplayName : FText::FromName(StopId));
	}
}

void UAPTownStopButtonWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (StopButton) StopButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClicked);
}

void UAPTownStopButtonWidget::SetStopState(bool bInUnlocked, bool bInCurrent)
{
	FAPTownStopRow Row;
	if (NameText) NameText->SetText(UAPTownLibrary::GetTownStopRow(StopId, Row) ? Row.DisplayName : FText::FromName(StopId));
	if (LockedImage) LockedImage->SetVisibility(bInUnlocked ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	if (CurrentMarker) CurrentMarker->SetVisibility(bInCurrent ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	OnStopStateChanged(bInUnlocked, bInCurrent);
}

// ------------------------------------------------------------------ map

static UAPSocialComponent* APTownMapSocial(const UUserWidget* Widget)
{
	const APlayerController* PC = Widget ? Widget->GetOwningPlayer() : nullptr;
	return PC ? PC->FindComponentByClass<UAPSocialComponent>() : nullptr;
}

void UAPTownMapWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (CloseButton) CloseButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCloseClicked);
	if (WidgetTree)
	{
		WidgetTree->ForEachWidget([this](UWidget* Widget)
		{
			if (UAPTownStopButtonWidget* Pin = Cast<UAPTownStopButtonWidget>(Widget)) Pin->OnStopClicked.AddUniqueDynamic(this, &ThisClass::HandleStopClicked);
		});
	}
	if (UAPSocialComponent* Social = APTownMapSocial(this))
	{
		Social->OnSocialStateUpdated.AddUniqueDynamic(this, &ThisClass::HandleSocialState);
		Social->RequestSocialState();
	}
	Refresh();
}

void UAPTownMapWidget::NativeDestruct()
{
	if (UAPSocialComponent* Social = APTownMapSocial(this)) Social->OnSocialStateUpdated.RemoveDynamic(this, &ThisClass::HandleSocialState);
	Super::NativeDestruct();
}

void UAPTownMapWidget::SetCurrentBus(AAPTownBus* InBus)
{
	CurrentBus = InBus;
	CurrentStopId = InBus ? InBus->StopId : NAME_None;
	Refresh();
}

bool UAPTownMapWidget::IsStopUnlocked(FName StopId) const
{
	if (StopId == CurrentStopId && !StopId.IsNone()) return true; // being here unlocks it (the server agrees a moment later)
	const UAPSocialComponent* Social = APTownMapSocial(this);
	return Social && Social->GetSocialStateRef().UnlockedTownStops.Contains(StopId);
}

TArray<FAPTownStopInfo> UAPTownMapWidget::GetStops() const
{
	TArray<FAPTownStopInfo> Result;
	for (const FName& StopId : UAPTownLibrary::GetAllTownStopIds())
	{
		FAPTownStopInfo& Info = Result.AddDefaulted_GetRef();
		Info.StopId = StopId;
		UAPTownLibrary::GetTownStopRow(StopId, Info.Row);
		Info.bUnlocked = IsStopUnlocked(StopId);
		Info.bCurrent = StopId == CurrentStopId;
	}
	return Result;
}

void UAPTownMapWidget::Refresh()
{
	FAPTownStopRow CurrentRow;
	if (CurrentStopText) CurrentStopText->SetText(UAPTownLibrary::GetTownStopRow(CurrentStopId, CurrentRow) ? CurrentRow.DisplayName : FText::FromName(CurrentStopId));
	if (WidgetTree)
	{
		WidgetTree->ForEachWidget([this](UWidget* Widget)
		{
			if (UAPTownStopButtonWidget* Pin = Cast<UAPTownStopButtonWidget>(Widget)) Pin->SetStopState(IsStopUnlocked(Pin->StopId), Pin->StopId == CurrentStopId);
		});
	}
	OnTownMapRefreshed(GetStops());
}

void UAPTownMapWidget::TravelTo(FName StopId)
{
	AAPPlayerController* PC = Cast<AAPPlayerController>(GetOwningPlayer());
	if (!PC || StopId.IsNone()) return;
	if (StopId == CurrentStopId) { UAPMMOLibrary::Notify(PC, TEXT("이미 이 정류장에 있습니다.")); return; }
	if (!IsStopUnlocked(StopId)) { UAPMMOLibrary::Notify(PC, TEXT("아직 열리지 않은 지역입니다.")); return; }
	PC->ServerTravelToTownStop(CurrentBus.Get(), StopId);
	Close();
}

void UAPTownMapWidget::Close()
{
	CloseWindow();
}

void UAPTownMapWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	const APawn* Pawn = GetOwningPlayerPawn();
	if (CloseDistance > 0.0f && Pawn && CurrentBus.IsValid() && FVector::Dist2D(Pawn->GetActorLocation(), CurrentBus->GetActorLocation()) > CloseDistance) Close();
}
