#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APUIManagerSubsystem.generated.h"

/** Owns the viewport widget stack. */
UCLASS()
class ARPIEL_API UAPUIManagerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "UI")
	UAPUserWidget* PushWidget(TSubclassOf<UAPUserWidget> WidgetClass, int32 ZOrder = 0);

	/** Opens a widget, or closes the existing instance when the same action is used again. Use this for toggle-key UI. */
	UFUNCTION(BlueprintCallable, Category = "UI")
	UAPUserWidget* ToggleWidget(TSubclassOf<UAPUserWidget> WidgetClass, int32 ZOrder = 0);

	UFUNCTION(BlueprintCallable, Category = "UI")
	bool RequestPopWidget();

	UFUNCTION(BlueprintCallable, Category = "UI")
	bool CompletePopWidget(UAPUserWidget* Widget);

	UFUNCTION(BlueprintCallable, Category = "UI")
	void PopAllWidgets();

	UFUNCTION(BlueprintPure, Category = "UI")
	UAPUserWidget* GetTopWidget() const;

	/** Returns an open instance of WidgetClass even when another window is above it. */
	UFUNCTION(BlueprintPure, Category = "UI")
	UAPUserWidget* FindOpenWidget(TSubclassOf<UAPUserWidget> WidgetClass) const;

private:
	class APlayerController* GetOwningPlayerController() const;
	bool RemoveWidgetFromStack(UAPUserWidget* Widget, bool bForceRemove);
	void CleanInvalidWidgetsFromStack();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UAPUserWidget>> WidgetStack;
};
