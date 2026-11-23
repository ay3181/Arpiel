#include "Arpiel/UI/GameScreen/Common/APActorNameplateWidget.h"

#include "Components/TextBlock.h"

void UAPActorNameplateWidget::NativeConstruct()
{
	Super::NativeConstruct();
	RefreshText();
}

void UAPActorNameplateWidget::SetDisplayName(const FText& InDisplayName)
{
	DisplayName = InDisplayName;
	RefreshText();
}

void UAPActorNameplateWidget::RefreshText()
{
	if (ActorNameText)
	{
		ActorNameText->SetText(DisplayName);
	}
}
