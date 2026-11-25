#pragma once

#include "CoreMinimal.h"
#include "Components/SceneCaptureComponent2D.h"
#include "APMinimapCaptureComponent.generated.h"

class UAPMinimapWidget;

/**
 * A top-down SceneCapture attached to the player. It creates the local
 * player's persistent minimap widget and keeps the capture facing the pawn.
 */
UCLASS(ClassGroup = (UI), meta = (BlueprintSpawnableComponent))
class ARPIEL_API UAPMinimapCaptureComponent : public USceneCaptureComponent2D
{
	GENERATED_BODY()

public:
	UAPMinimapCaptureComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** The WBP_Minimap class, derived from UAPMinimapWidget. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minimap|UI")
	TSubclassOf<UAPMinimapWidget> MinimapWidgetClass;

	/** Higher values draw above the regular game-screen HUD. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minimap|UI")
	int32 WidgetZOrder = 20;

	/** When enabled, the map turns with the player and the PlayerArrow can remain upright. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minimap")
	bool bRotateMapWithOwner = true;

	/** Runtime widget instance for the locally controlled player only. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Minimap|UI")
	TObjectPtr<UAPMinimapWidget> MinimapWidget;

private:
	void UpdateCaptureRotation();
	void InitializePlacedActorMarkers();
};
