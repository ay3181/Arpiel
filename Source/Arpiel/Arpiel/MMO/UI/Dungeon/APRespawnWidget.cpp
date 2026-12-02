#include "Arpiel/MMO/UI/Dungeon/APRespawnWidget.h"

#include "Arpiel/Controller/APPlayerController.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"

void UAPRespawnWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (RespawnButton) RespawnButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleRespawnClicked);
}

void UAPRespawnWidget::StartCountdown(float Seconds)
{
	RemainingSeconds = FMath::Max(0.0f, Seconds);
	OnCountdownStarted(RemainingSeconds);
}

void UAPRespawnWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	RemainingSeconds = FMath::Max(0.0f, RemainingSeconds - InDeltaTime);
	if (CountdownText) CountdownText->SetText(FText::AsNumber(FMath::CeilToInt(RemainingSeconds)));
}

void UAPRespawnWidget::HandleRespawnClicked() { RequestRespawnNow(); }

void UAPRespawnWidget::RequestRespawnNow()
{
	if (AAPPlayerController* PC = Cast<AAPPlayerController>(GetOwningPlayer())) PC->ServerRequestRespawn();
}
