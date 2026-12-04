#include "Arpiel/UI/APUserWidget.h"

#include "Components/Widget.h"
#include "Engine/GameInstance.h"
#include "Arpiel/UI/APUIManagerSubsystem.h"

void UAPUserWidget::OnPushed_Implementation()
{
}

void UAPUserWidget::OnPopRequested_Implementation()
{
	CompletePop();
}

void UAPUserWidget::OnPopped_Implementation()
{
}

bool UAPUserWidget::CompletePop()
{
	UGameInstance* GameInstance = GetGameInstance();
	if (!IsValid(GameInstance))
	{
		return false;
	}

	UAPUIManagerSubsystem* UIManagerSubsystem = GameInstance->GetSubsystem<UAPUIManagerSubsystem>();
	if (IsValid(UIManagerSubsystem)) return UIManagerSubsystem->CompletePopWidget(this);
	SetPopRequested(false);
	OnPopped();
	RemoveFromParent();
	return true;
}

void UAPUserWidget::CloseWindow()
{
	UGameInstance* GameInstance = GetGameInstance();
	UAPUIManagerSubsystem* UIManager = GameInstance ? GameInstance->GetSubsystem<UAPUIManagerSubsystem>() : nullptr;
	if (IsPopRequested()) return;
	SetPopRequested(true);
	OnPopRequested();
	if (!UIManager)
	{
		SetPopRequested(false);
		OnPopped();
		RemoveFromParent();
	}
}

void UAPUserWidget::NativeConstruct()
{
	Super::NativeConstruct();
	bDraggingWindow = false;
	if (bDraggableWindow && bRememberWindowPosition)
	{
		const UGameInstance* GameInstance = GetGameInstance();
		const UAPUIManagerSubsystem* UIManager = GameInstance ? GameInstance->GetSubsystem<UAPUIManagerSubsystem>() : nullptr;
		FVector2D SavedOffset;
		if (UIManager && UIManager->GetSavedWindowOffset(GetClass(), SavedOffset)) SetWindowOffset(SavedOffset);
	}
}

void UAPUserWidget::SetWindowOffset(FVector2D NewOffset)
{
	WindowOffset = NewOffset;
	SetRenderTranslation(WindowOffset);
}

void UAPUserWidget::ResetWindowPosition()
{
	SetWindowOffset(FVector2D::ZeroVector);
	UGameInstance* GameInstance = GetGameInstance();
	if (UAPUIManagerSubsystem* UIManager = GameInstance ? GameInstance->GetSubsystem<UAPUIManagerSubsystem>() : nullptr)
	{
		UIManager->SaveWindowOffset(GetClass(), WindowOffset);
	}
}

bool UAPUserWidget::IsInsideDragArea(const FVector2D& ScreenPosition) const
{
	if (!DragHandle) return true;
	if (!DragHandle->IsVisible()) return false;
	return DragHandle->GetCachedGeometry().IsUnderLocation(ScreenPosition);
}

FReply UAPUserWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bDraggableWindow && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton && IsInsideDragArea(InMouseEvent.GetScreenSpacePosition()))
	{
		bDraggingWindow = true;
		LastDragScreenPosition = InMouseEvent.GetScreenSpacePosition();
		const TSharedPtr<SWidget> SlateWidget = GetCachedWidget();
		return SlateWidget.IsValid() ? FReply::Handled().CaptureMouse(SlateWidget.ToSharedRef()) : FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UAPUserWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bDraggingWindow)
	{
		const FVector2D ScreenPosition = InMouseEvent.GetScreenSpacePosition();
		const FVector2D ScreenDelta = ScreenPosition - LastDragScreenPosition;
		LastDragScreenPosition = ScreenPosition;
		// Screen pixels -> slate units (DPI scale and any parent scale).
		const float GeometryScale = InGeometry.GetAccumulatedLayoutTransform().GetScale();
		const float Scale = GeometryScale > KINDA_SMALL_NUMBER ? GeometryScale : 1.0f;
		SetWindowOffset(WindowOffset + ScreenDelta / Scale);
		return FReply::Handled();
	}
	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

FReply UAPUserWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bDraggingWindow && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		EndWindowDrag();
		return FReply::Handled().ReleaseMouseCapture();
	}
	return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
}

void UAPUserWidget::NativeOnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent)
{
	if (bDraggingWindow) EndWindowDrag();
	Super::NativeOnMouseCaptureLost(CaptureLostEvent);
}

void UAPUserWidget::EndWindowDrag()
{
	bDraggingWindow = false;
	if (!bRememberWindowPosition) return;
	UGameInstance* GameInstance = GetGameInstance();
	if (UAPUIManagerSubsystem* UIManager = GameInstance ? GameInstance->GetSubsystem<UAPUIManagerSubsystem>() : nullptr)
	{
		UIManager->SaveWindowOffset(GetClass(), WindowOffset);
	}
}
