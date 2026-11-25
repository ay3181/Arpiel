#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APMinimapWidget.generated.h"

class UImage;
class UTexture;
class UCanvasPanel;
class UAPMinimapMarkerWidget;

/**
 * Native base class for WBP_Minimap.
 *
 * The MapImage brush in the Widget Blueprint must use a UI material with a
 * texture parameter named "MapTexture". The material is what clips the map
 * to a circle; this class only supplies the SceneCapture render target.
 */
UCLASS(Abstract)
class ARPIEL_API UAPMinimapWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	/** Applies the scene-capture render target to MapImage's UI material. */
	UFUNCTION(BlueprintCallable, Category = "Minimap")
	void SetMapTexture(UTexture* InMapTexture);

	/** Creates one marker per actor. Call once after the map's placed actors are available. */
	void InitializeActorMarkers(const TArray<AActor*>& EnemyActors, const TArray<AActor*>& NPCActors);

	/** Updates marker positions from the capture's real size and orientation. */
	void RefreshActorMarkers(const FVector& PlayerLocation, const FVector& CaptureRight, const FVector& CaptureUp, float CaptureOrthoWidth);

	/** Set this only if the UI material uses a parameter name other than MapTexture. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minimap")
	FName MapTextureParameter = TEXT("MapTexture");

	/** WBP_MinimapMarker class used for both enemy and NPC dots. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minimap|Markers")
	TSubclassOf<UAPMinimapMarkerWidget> MarkerWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minimap|Markers")
	FLinearColor EnemyMarkerColor = FLinearColor::Red;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minimap|Markers")
	FLinearColor NPCMarkerColor = FLinearColor(0.27f, 0.85f, 1.0f, 1.0f);

protected:
	/** Required: Image whose brush is the circular UI material. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> MapImage;

	/** Optional: an arrow image layered above MapImage. It stays fixed when the map rotates. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> PlayerArrow;

	/** Required: Canvas Panel layered above MapImage and below PlayerArrow. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCanvasPanel> MarkerCanvas;

private:
	struct FActorMarker
	{
		TWeakObjectPtr<AActor> Actor;
		TObjectPtr<UAPMinimapMarkerWidget> Widget;
	};

	void AddActorMarker(AActor* Actor, const FLinearColor& Color);
	TArray<FActorMarker> ActorMarkers;
};
