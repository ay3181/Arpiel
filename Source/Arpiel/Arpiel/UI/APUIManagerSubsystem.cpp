#include "Arpiel/UI/APUIManagerSubsystem.h"

#include "GameFramework/PlayerController.h"

void UAPUIManagerSubsystem::Deinitialize()
{
	PopAllWidgets();
	Super::Deinitialize();
}

UAPUserWidget* UAPUIManagerSubsystem::PushWidget(TSubclassOf<UAPUserWidget> WidgetClass, const int32 ZOrder)
{
	if (!WidgetClass)
	{
		return nullptr;
	}

	CleanInvalidWidgetsFromStack();
	if (UAPUserWidget* TopWidget = GetTopWidget(); IsValid(TopWidget) && TopWidget->IsA(WidgetClass))
	{
		if (!TopWidget->IsInViewport())
		{
			TopWidget->AddToViewport(ZOrder);
		}
		return TopWidget;
	}

	APlayerController* OwningPlayer = GetOwningPlayerController();
	if (!IsValid(OwningPlayer))
	{
		return nullptr;
	}

	UAPUserWidget* Widget = CreateWidget<UAPUserWidget>(OwningPlayer, WidgetClass);
	if (!IsValid(Widget))
	{
		return nullptr;
	}

	Widget->AddToViewport(ZOrder);
	WidgetStack.Add(Widget);
	Widget->OnPushed();
	return Widget;
}

UAPUserWidget* UAPUIManagerSubsystem::ToggleWidget(TSubclassOf<UAPUserWidget> WidgetClass, const int32 ZOrder)
{
	if (!WidgetClass)
	{
		return nullptr;
	}
	if (UAPUserWidget* ExistingWidget = FindOpenWidget(WidgetClass))
	{
		CloseWidget(ExistingWidget);
		return nullptr;
	}
	return PushWidget(WidgetClass, ZOrder);
}

bool UAPUIManagerSubsystem::CloseWidget(UAPUserWidget* Widget)
{
	if (!IsValid(Widget) || Widget->IsPopRequested()) return false;
	Widget->SetPopRequested(true);
	Widget->OnPopRequested();
	return true;
}

UAPUserWidget* UAPUIManagerSubsystem::OpenWidget(TSubclassOf<UAPUserWidget> WidgetClass, const int32 ZOrder)
{
	if (!WidgetClass) return nullptr;
	if (UAPUserWidget* ExistingWidget = FindOpenWidget(WidgetClass)) return ExistingWidget;
	return PushWidget(WidgetClass, ZOrder);
}

void UAPUIManagerSubsystem::SaveWindowOffset(const UClass* WidgetClass, const FVector2D& Offset)
{
	if (WidgetClass) SavedWindowOffsets.Add(WidgetClass->GetFName(), Offset);
}

bool UAPUIManagerSubsystem::GetSavedWindowOffset(const UClass* WidgetClass, FVector2D& OutOffset) const
{
	const FVector2D* Found = WidgetClass ? SavedWindowOffsets.Find(WidgetClass->GetFName()) : nullptr;
	if (!Found) return false;
	OutOffset = *Found;
	return true;
}

bool UAPUIManagerSubsystem::RequestPopWidget()
{
	CleanInvalidWidgetsFromStack();

	UAPUserWidget* Widget = GetTopWidget();
	if (!IsValid(Widget) || Widget->IsPopRequested())
	{
		return false;
	}

	Widget->SetPopRequested(true);
	Widget->OnPopRequested();
	return true;
}

bool UAPUIManagerSubsystem::CompletePopWidget(UAPUserWidget* Widget)
{
	if (!IsValid(Widget)) return false;
	if (WidgetStack.Contains(Widget)) return RemoveWidgetFromStack(Widget, false);
	Widget->SetPopRequested(false);
	Widget->OnPopped();
	Widget->RemoveFromParent();
	return true;
}

void UAPUIManagerSubsystem::PopAllWidgets()
{
	while (UAPUserWidget* TopWidget = GetTopWidget())
	{
		if (!TopWidget->IsPopRequested())
		{
			TopWidget->SetPopRequested(true);
			TopWidget->OnPopRequested();
		}
		if (WidgetStack.Contains(TopWidget)) RemoveWidgetFromStack(TopWidget, true);
	}
	CleanInvalidWidgetsFromStack();
}

UAPUserWidget* UAPUIManagerSubsystem::GetTopWidget() const
{
	for (int32 WidgetIndex = WidgetStack.Num() - 1; WidgetIndex >= 0; --WidgetIndex)
	{
		if (UAPUserWidget* Widget = WidgetStack[WidgetIndex].Get(); IsValid(Widget))
		{
			return Widget;
		}
	}
	return nullptr;
}

UAPUserWidget* UAPUIManagerSubsystem::FindOpenWidget(TSubclassOf<UAPUserWidget> WidgetClass) const
{
	if (!WidgetClass)
	{
		return nullptr;
	}
	for (int32 WidgetIndex = WidgetStack.Num() - 1; WidgetIndex >= 0; --WidgetIndex)
	{
		if (UAPUserWidget* Widget = WidgetStack[WidgetIndex].Get(); IsValid(Widget) && Widget->IsA(WidgetClass) && Widget->IsInViewport())
		{
			return Widget;
		}
	}
	return nullptr;
}

bool UAPUIManagerSubsystem::RemoveWidgetFromStack(UAPUserWidget* Widget, const bool bForceRemove)
{
	if (!IsValid(Widget))
	{
		return false;
	}

	const int32 WidgetIndex = WidgetStack.IndexOfByPredicate(
		[Widget](const TObjectPtr<UAPUserWidget>& StackWidget)
		{
			return StackWidget.Get() == Widget;
		});
	if (WidgetIndex == INDEX_NONE)
	{
		return false;
	}

	const bool bIsTopWidget = WidgetIndex == WidgetStack.Num() - 1;
	if (!bForceRemove && !bIsTopWidget && !Widget->IsPopRequested())
	{
		return false;
	}

	WidgetStack.RemoveAt(WidgetIndex);
	Widget->SetPopRequested(false);
	Widget->OnPopped();
	Widget->RemoveFromParent();
	return true;
}

APlayerController* UAPUIManagerSubsystem::GetOwningPlayerController() const
{
	UGameInstance* GameInstance = GetGameInstance();
	return IsValid(GameInstance) ? GameInstance->GetFirstLocalPlayerController() : nullptr;
}

void UAPUIManagerSubsystem::CleanInvalidWidgetsFromStack()
{
	for (int32 WidgetIndex = WidgetStack.Num() - 1; WidgetIndex >= 0; --WidgetIndex)
	{
		if (!IsValid(WidgetStack[WidgetIndex].Get()))
		{
			WidgetStack.RemoveAt(WidgetIndex);
		}
	}
}
