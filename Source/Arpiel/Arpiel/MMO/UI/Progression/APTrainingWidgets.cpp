#include "Arpiel/MMO/UI/Progression/APTrainingWidgets.h"

#include "Arpiel/MMO/Progression/APTrainingDirector.h"
#include "Components/TextBlock.h"

AAPTrainingDirector* UAPTrainingHUDWidget::GetTrainingDirector() const
{
	return Cast<AAPTrainingDirector>(GetDirector());
}

void UAPTrainingHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	const AAPTrainingDirector* Director = GetTrainingDirector();
	if (!Director) return;
	if (RoundText) RoundText->SetText(FText::FromString(FString::Printf(TEXT("ROUND %d / %d"), FMath::Max(1, Director->GetCurrentRound()), Director->GetTotalRounds())));
	if (RemainingText) RemainingText->SetText(FText::FromString(FString::Printf(TEXT("남은 적 %d"), Director->GetRemainingEnemies())));
}
