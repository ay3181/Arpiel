#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APMinimapWidget.generated.h"

class UImage;
class UTexture;
class UCanvasPanel;
class UTexture2D;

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

	/**
	 * Adds markers for actors that appeared after InitializeActorMarkers (spawner enemies, replicated
	 * enemies, other players) and removes markers of destroyed actors. Already-tracked actors are skipped.
	 */
	void SyncDynamicMarkers(const TArray<AActor*>& EnemyActors, const TArray<AActor*>& PlayerActors);

	/** Updates marker positions from the capture's real size and orientation. */
	void RefreshActorMarkers(const FVector& PlayerLocation, const FVector& PlayerForward, const FVector& CaptureRight, const FVector& CaptureUp, float CaptureOrthoWidth);

	/** Set this only if the UI material uses a parameter name other than MapTexture. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minimap")
	FName MapTextureParameter = TEXT("MapTexture");

	/** Textures are displayed in their original colors. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minimap|Markers")
	TObjectPtr<UTexture2D> EnemyMarkerImage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minimap|Markers")
	FVector2D EnemyMarkerSize = FVector2D(12.0f, 12.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minimap|Markers")
	TObjectPtr<UTexture2D> NPCMarkerImage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minimap|Markers")
	FVector2D NPCMarkerSize = FVector2D(12.0f, 12.0f);

	/** Other players (online). Leave empty to hide them on the minimap. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minimap|Markers")
	TObjectPtr<UTexture2D> PlayerMarkerImage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minimap|Markers")
	FVector2D PlayerMarkerSize = FVector2D(10.0f, 10.0f);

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
		TWeakObjectPtr<UImage> Widget;
	};

	void AddActorMarker(AActor* Actor, UTexture2D* Texture, FVector2D Size);
	TArray<FActorMarker> ActorMarkers;
};
