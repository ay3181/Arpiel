#include "Arpiel/UI/GameScreen/Minimap/APMinimapWidget.h"

#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Texture2D.h"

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
	if (!MarkerCanvas)
	{
		return;
	}

	for (AActor* Actor : EnemyActors)
	{
		AddActorMarker(Actor, EnemyMarkerImage, EnemyMarkerSize);
	}
	for (AActor* Actor : NPCActors)
	{
		AddActorMarker(Actor, NPCMarkerImage, NPCMarkerSize);
	}
}

void UAPMinimapWidget::RefreshActorMarkers(const FVector& PlayerLocation, const FVector& PlayerForward, const FVector& CaptureRight, const FVector& CaptureUp, const float CaptureOrthoWidth)
{
	if (PlayerArrow)
	{
		const float Right = FVector::DotProduct(PlayerForward, CaptureRight);
		const float Up = FVector::DotProduct(PlayerForward, CaptureUp);
		PlayerArrow->SetRenderTransformAngle(FMath::RadiansToDegrees(FMath::Atan2(Right, Up)));
	}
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
		UImage* MarkerImage = Marker.Widget.Get();
		if (!MarkerImage)
		{
			continue;
		}

		AActor* Actor = Marker.Actor.Get();
		if (!IsValid(Actor))
		{
			MarkerImage->SetVisibility(ESlateVisibility::Collapsed);
			continue;
		}

		FVector Offset = Actor->GetActorLocation() - PlayerLocation;
		Offset.Z = 0.0f;
		if (Offset.SizeSquared2D() > FMath::Square(VisibleRadius))
		{
			MarkerImage->SetVisibility(ESlateVisibility::Hidden);
			continue;
		}

		const float ScreenX = FVector::DotProduct(Offset, CaptureRight) / CaptureOrthoWidth * MapSize.X;
		const float ScreenY = -FVector::DotProduct(Offset, CaptureUp) / CaptureOrthoWidth * MapSize.Y;
		if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(MarkerImage->Slot))
		{
			CanvasSlot->SetPosition(Center + FVector2D(ScreenX, ScreenY));
			MarkerImage->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
	}
}

void UAPMinimapWidget::AddActorMarker(AActor* Actor, UTexture2D* Texture, FVector2D Size)
{
	if (!IsValid(Actor) || !MarkerCanvas || !Texture)
	{
		return;
	}

	UImage* MarkerWidget = NewObject<UImage>(this);
	if (!MarkerWidget)
	{
		return;
	}

	MarkerWidget->SetBrushFromTexture(Texture);
	MarkerWidget->SetVisibility(ESlateVisibility::Hidden);
	if (UCanvasPanelSlot* CanvasSlot = MarkerCanvas->AddChildToCanvas(MarkerWidget))
	{
		CanvasSlot->SetAnchors(FAnchors(0.0f, 0.0f));
		CanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		CanvasSlot->SetSize(Size);
	}

	FActorMarker& Marker = ActorMarkers.AddDefaulted_GetRef();
	Marker.Actor = Actor;
	Marker.Widget = MarkerWidget;
}

void UAPMinimapWidget::SyncDynamicMarkers(const TArray<AActor*>& EnemyActors, const TArray<AActor*>& PlayerActors)
{
	if (!MarkerCanvas)
	{
		return;
	}

	// Drop markers whose actor is gone.
	for (int32 Index = ActorMarkers.Num() - 1; Index >= 0; --Index)
	{
		if (!ActorMarkers[Index].Actor.IsValid())
		{
			if (UImage* Widget = ActorMarkers[Index].Widget.Get()) Widget->RemoveFromParent();
			ActorMarkers.RemoveAtSwap(Index);
		}
	}

	auto IsTracked = [this](const AActor* Actor)
	{
		return ActorMarkers.ContainsByPredicate([Actor](const FActorMarker& Marker) { return Marker.Actor.Get() == Actor; });
	};
	for (AActor* Actor : EnemyActors) if (!IsTracked(Actor)) AddActorMarker(Actor, EnemyMarkerImage, EnemyMarkerSize);
	for (AActor* Actor : PlayerActors) if (!IsTracked(Actor)) AddActorMarker(Actor, PlayerMarkerImage, PlayerMarkerSize);
}
