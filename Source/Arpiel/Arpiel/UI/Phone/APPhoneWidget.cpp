#include "Arpiel/UI/Phone/APPhoneWidget.h"

#include "Arpiel/UI/Phone/APPhoneIconButtonWidget.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ScrollBox.h"
#include "Engine/Texture2D.h"
#include "Blueprint/WidgetLayoutLibrary.h"

void UAPPhoneWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (CloseButton) CloseButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCloseClicked);
	RebuildAppButtons();
	if (SelectedAppIndex != INDEX_NONE && Apps.IsValidIndex(SelectedAppIndex)) HandleAppClicked(SelectedAppIndex);
}

void UAPPhoneWidget::NativeDestruct()
{
	ClearCurrentContent();
	Super::NativeDestruct();
}

FReply UAPPhoneWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const FReply SuperReply = Super::NativeOnMouseMove(InGeometry, InMouseEvent);
	if (!IsDraggingWindow()) return SuperReply;

	const float ViewportScale = FMath::Max(UWidgetLayoutLibrary::GetViewportScale(this), KINDA_SMALL_NUMBER);
	const FVector2D ViewportSize = UWidgetLayoutLibrary::GetViewportSize(this) / ViewportScale;
	const FGeometry& Geometry = GetCachedGeometry();
	const FVector2D Position = Geometry.GetAbsolutePosition();
	const FVector2D Size = Geometry.GetLocalSize();
	const FVector2D ClampedPosition(
		FMath::Clamp(Position.X, 0.0f, FMath::Max(0.0f, ViewportSize.X - Size.X)),
		FMath::Clamp(Position.Y, 0.0f, FMath::Max(0.0f, ViewportSize.Y - Size.Y)));
	const float GeometryScale = FMath::Max(InGeometry.GetAccumulatedLayoutTransform().GetScale(), KINDA_SMALL_NUMBER);
	SetWindowOffset(GetWindowOffset() + (ClampedPosition - Position) / GeometryScale);
	return SuperReply;
}

void UAPPhoneWidget::SetApps(const TArray<FAPPhoneAppEntry>& InApps)
{
	Apps = InApps;
	if (IsConstructed()) RebuildAppButtons();
}

void UAPPhoneWidget::SetAppContentClass(const FName AppId, TSubclassOf<UAPUserWidget> WidgetClass)
{
	if (FAPPhoneAppEntry* Entry = Apps.FindByPredicate([AppId](const FAPPhoneAppEntry& App) { return App.AppId == AppId; }))
	{
		Entry->ContentWidgetClass = WidgetClass;
	}
}

bool UAPPhoneWidget::ShowApp(const FName AppId)
{
	const int32 Index = Apps.IndexOfByPredicate([AppId](const FAPPhoneAppEntry& App) { return App.AppId == AppId; });
	if (Index == INDEX_NONE) return false;
	SelectedAppIndex = Index;
	if (IsConstructed()) HandleAppClicked(Index);
	return true;
}

void UAPPhoneWidget::RebuildAppButtons()
{
	if (!AppList || !AppButtonWidgetClass) return;
	AppList->ClearChildren();
	for (int32 Index = 0; Index < Apps.Num(); ++Index)
	{
		UAPPhoneIconButtonWidget* Button = CreateWidget<UAPPhoneIconButtonWidget>(GetOwningPlayer(), AppButtonWidgetClass);
		if (!Button) continue;
		Button->Setup(Index, Apps[Index].Icon, Apps[Index].Label);
		Button->OnPhoneIconClicked.AddWeakLambda(this, [this](const int32 Index) { HandleAppClicked(Index); });
		AppList->AddChild(Button);
	}
}

void UAPPhoneWidget::HandleAppClicked(const int32 Index)
{
	if (!Apps.IsValidIndex(Index) || !ContentCanvas) return;
	SelectedAppIndex = Index;
	ClearCurrentContent();
	if (!Apps[Index].ContentWidgetClass) return;

	CurrentContentWidget = CreateWidget<UAPUserWidget>(GetOwningPlayer(), Apps[Index].ContentWidgetClass);
	if (!CurrentContentWidget) return;
	if (UCanvasPanelSlot* CanvasSlot = ContentCanvas->AddChildToCanvas(CurrentContentWidget))
	{
		CanvasSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		CanvasSlot->SetOffsets(FMargin(0.0f));
	}
}

void UAPPhoneWidget::ClearCurrentContent()
{
	if (IsValid(CurrentContentWidget)) CurrentContentWidget->RemoveFromParent();
	CurrentContentWidget = nullptr;
}

void UAPPhoneWidget::HandleCloseClicked()
{
	CloseWindow();
}
