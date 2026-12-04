#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "APLoadingScreenWidget.generated.h"

class UDataTable;
class UImage;
class UProgressBar;
class UTextBlock;

/** Base class for the full-screen Widget Blueprint used by Async Loading Screen. */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPLoadingScreenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Optional runtime progress update for project-specific async loading flows. Values are clamped to [0, 1]. */
	UFUNCTION(BlueprintCallable, Category = "Loading Screen")
	void SetLoadingProgress(float Progress);

protected:
	/** Runs from Widget->Initialize() in the plugin's PreLoadMap handler, a safe point to load the background texture. */
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;

	/** Assign the Data Table asset in the Widget Blueprint's class defaults. One row is chosen per widget instance. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Loading Screen|Data")
	TObjectPtr<UDataTable> LoadingScreenDataTable;

	UPROPERTY(BlueprintReadOnly, Category = "Loading Screen|Widgets", meta = (BindWidget))
	TObjectPtr<UImage> BackgroundImage;

	UPROPERTY(BlueprintReadOnly, Category = "Loading Screen|Widgets", meta = (BindWidget))
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(BlueprintReadOnly, Category = "Loading Screen|Widgets", meta = (BindWidget))
	TObjectPtr<UTextBlock> DescriptionText;

	UPROPERTY(BlueprintReadOnly, Category = "Loading Screen|Widgets", meta = (BindWidget))
	TObjectPtr<UProgressBar> LoadingProgressBar;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ProgressText;

private:
	void SelectRandomLoadingScreenEntry();
	void ApplyProgress(float Progress);

	float DisplayedProgress = 0.0f;
};
