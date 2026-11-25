#include "Arpiel/UI/GameScreen/Minimap/APMinimapWidget.h"

#include "Arpiel/UI/GameScreen/Minimap/APMinimapMarkerWidget.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Materials/MaterialInstanceDynamic.h"

void UAPMinimapWidget::SetMapTexture(UTexture* InMapTexture)
{
	if (!MapImage || !InMapTexture)
	{
		return;
	}

	if (UMaterialInstanceDynamic* Material = MapImage->GetDynamicMaterial())
	{
		Material->SetTextureParameterValue(MapTextureParameter, InMapTexture);
	}
}

void UAPMinimapWidget::InitializeActorMarkers(const TArray<AActor*>& EnemyActors, const TArray<AActor*>& NPCActors)
{
	if (!MarkerCanvas || !MarkerWidgetClass)
	{
		return;
	}

	for (AActor* Actor : EnemyActors)
	{
		AddActorMarker(Actor, EnemyMarkerColor);
	}
	for (AActor* Actor : NPCActors)
	{
		AddActorMarker(Actor, NPCMarkerColor);
	}
}

void UAPMinimapWidget::RefreshActorMarkers(const FVector& PlayerLocation, const FVector& CaptureRight, const FVector& CaptureUp, const float CaptureOrthoWidth)
{
	if (!MapImage || CaptureOrthoWidth <= 0.0f)
	{
		return;
	}

	const FVector2D MapSize = MapImage->GetCachedGeometry().GetLocalSize();
	if (MapSize.X <= 0.0f || MapSize.Y <= 0.0f)
	{
		return;
	}

	const FVector2D Center = MapSize * 0.5f;
	const float VisibleRadius = CaptureOrthoWidth * 0.5f;
	for (FActorMarker& Marker : ActorMarkers)
	{
		if (!Marker.Widget)
		{
			continue;
		}

		AActor* Actor = Marker.Actor.Get();
		if (!IsValid(Actor))
		{
			Marker.Widget->SetVisibility(ESlateVisibility::Collapsed);
			continue;
		}

		FVector Offset = Actor->GetActorLocation() - PlayerLocation;
		Offset.Z = 0.0f;
		if (Offset.SizeSquared2D() > FMath::Square(VisibleRadius))
		{
			Marker.Widget->SetVisibility(ESlateVisibility::Hidden);
			continue;
		}

		const float ScreenX = FVector::DotProduct(Offset, CaptureRight) / CaptureOrthoWidth * MapSize.X;
		const float ScreenY = -FVector::DotProduct(Offset, CaptureUp) / CaptureOrthoWidth * MapSize.Y;
		if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Marker.Widget->Slot))
		{
			CanvasSlot->SetPosition(Center + FVector2D(ScreenX, ScreenY));
			Marker.Widget->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
	}
}

void UAPMinimapWidget::AddActorMarker(AActor* Actor, const FLinearColor& Color)
{
	if (!IsValid(Actor) || !MarkerCanvas || !MarkerWidgetClass)
	{
		return;
	}

	UAPMinimapMarkerWidget* MarkerWidget = CreateWidget<UAPMinimapMarkerWidget>(this, MarkerWidgetClass);
	if (!MarkerWidget)
	{
		return;
	}

	MarkerWidget->SetMarkerColor(Color);
	if (UCanvasPanelSlot* CanvasSlot = MarkerCanvas->AddChildToCanvas(MarkerWidget))
	{
		CanvasSlot->SetAnchors(FAnchors(0.0f, 0.0f));
		CanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	}

	FActorMarker& Marker = ActorMarkers.AddDefaulted_GetRef();
	Marker.Actor = Actor;
	Marker.Widget = MarkerWidget;
}
