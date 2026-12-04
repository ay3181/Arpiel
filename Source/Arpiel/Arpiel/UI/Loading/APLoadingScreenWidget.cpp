#include "Arpiel/UI/Loading/APLoadingScreenWidget.h"

#include "Arpiel/UI/Loading/APLoadingScreenData.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"

void UAPLoadingScreenWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	// The plugin calls Initialize() from PreLoadMap, before the movie player starts. Loading the
	// background here instead of in NativeConstruct keeps package loads out of the movie player callback.
	SelectRandomLoadingScreenEntry();
}

void UAPLoadingScreenWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// While the loading screen is up this widget is ticked on the movie player's Slate thread,
	// so no per-frame UObject queries here. Map loads are synchronous and report no percentage,
	// so the bar stays indeterminate unless SetLoadingProgress is called.
	if (IsValid(LoadingProgressBar))
	{
		LoadingProgressBar->SetIsMarquee(true);
		LoadingProgressBar->SetPercent(0.0f);
	}
	if (IsValid(ProgressText))
	{
		ProgressText->SetText(NSLOCTEXT("APLoadingScreen", "Loading", "불러오는 중"));
	}
}

void UAPLoadingScreenWidget::SetLoadingProgress(const float Progress)
{
	ApplyProgress(Progress);
}

void UAPLoadingScreenWidget::ApplyProgress(const float Progress)
{
	DisplayedProgress = FMath::Clamp(Progress, 0.0f, 1.0f);

	if (IsValid(LoadingProgressBar))
	{
		LoadingProgressBar->SetIsMarquee(false);
		LoadingProgressBar->SetPercent(DisplayedProgress);
	}
	if (IsValid(ProgressText))
	{
		ProgressText->SetText(FText::AsPercent(DisplayedProgress, 0));
	}
}

void UAPLoadingScreenWidget::SelectRandomLoadingScreenEntry()
{
	if (!IsValid(LoadingScreenDataTable))
	{
		return;
	}

	const TArray<FName> RowNames = LoadingScreenDataTable->GetRowNames();
	if (RowNames.IsEmpty())
	{
		return;
	}

	const FName SelectedRowName = RowNames[FMath::RandHelper(RowNames.Num())];
	const FAPLoadingScreenDataRow* Row = LoadingScreenDataTable->FindRow<FAPLoadingScreenDataRow>(SelectedRowName, TEXT("Loading screen row lookup"));
	if (!Row)
	{
		return;
	}

	if (IsValid(BackgroundImage))
	{
		if (UTexture2D* Texture = Row->Background.LoadSynchronous())
		{
			BackgroundImage->SetBrushFromTexture(Texture, true);
		}
	}
	if (IsValid(TitleText))
	{
		TitleText->SetText(Row->Title);
	}
	if (IsValid(DescriptionText))
	{
		DescriptionText->SetText(Row->Description);
	}
}
