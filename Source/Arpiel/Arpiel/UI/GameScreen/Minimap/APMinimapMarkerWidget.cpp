#include "Arpiel/UI/GameScreen/Minimap/APMinimapMarkerWidget.h"

#include "Components/Image.h"

void UAPMinimapMarkerWidget::SetMarkerColor(const FLinearColor InColor)
{
	if (MarkerImage)
	{
		MarkerImage->SetColorAndOpacity(InColor);
	}
}
