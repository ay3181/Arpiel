#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "APMinimapMarkerWidget.generated.h"

class UImage;

/** Native base for WBP_MinimapMarker: a single colored icon on the minimap. */
UCLASS(Abstract)
class ARPIEL_API UAPMinimapMarkerWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Minimap")
	void SetMarkerColor(FLinearColor InColor);

protected:
	/** Required: use a white circular brush so SetMarkerColor controls its tint. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> MarkerImage;
};
