#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APMinimapMarkerWidget.generated.h"

class UImage;
class UTexture2D;

/** Native base for WBP_MinimapMarker: a single colored icon on the minimap. */
UCLASS(Abstract)
class ARPIEL_API UAPMinimapMarkerWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Minimap")
	void SetMarkerColor(FLinearColor InColor);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	/** Assign an icon in this WBP's Class Defaults, or set MarkerImage's brush in Designer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Appearance")
	TSoftObjectPtr<UTexture2D> MarkerTexture;
	/** Optional Designer Image. Its brush can also be authored directly in the WBP. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> MarkerImage;
};
