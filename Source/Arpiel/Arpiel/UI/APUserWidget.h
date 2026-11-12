#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "APUserWidget.generated.h"

/** Base class for widgets managed by UAPUIManagerSubsystem. */
UCLASS()
class ARPIEL_API UAPUserWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, Category = "UI")
	void OnPushed();

	UFUNCTION(BlueprintNativeEvent, Category = "UI")
	void OnPopRequested();

	UFUNCTION(BlueprintNativeEvent, Category = "UI")
	void OnPopped();

	/** Completes a requested pop through the owning UI manager. */
	UFUNCTION(BlueprintCallable, Category = "UI")
	bool CompletePop();

	bool IsPopRequested() const { return bIsPopRequested; }
	void SetPopRequested(bool bInPopRequested) { bIsPopRequested = bInPopRequested; }

private:
	UPROPERTY(Transient)
	bool bIsPopRequested = false;
};
