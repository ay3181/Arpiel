#include "Arpiel/UI/GameScreen/Minimap/APMinimapMarkerWidget.h"

#include "Components/Image.h"
#include "Blueprint/WidgetTree.h"

TSharedRef<SWidget> UAPMinimapMarkerWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		MarkerImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("MarkerImage"));
		WidgetTree->RootWidget = MarkerImage;
	}
	if (MarkerImage && !MarkerTexture.IsNull()) MarkerImage->SetBrushFromTexture(MarkerTexture.LoadSynchronous());
	return Super::RebuildWidget();
}

void UAPMinimapMarkerWidget::SetMarkerColor(const FLinearColor InColor)
{
	if (MarkerImage)
	{
		MarkerImage->SetColorAndOpacity(InColor);
	}
}
