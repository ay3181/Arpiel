#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APPortalTravelConfirmWidget.generated.h"

class UButton;

/** Confirmation popup for a portal. The WBP supplies YesButton and NoButton. */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPPortalTravelConfirmWidget : public UAPUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;

	/** Bind a Button named YesButton in the WBP. Confirms travel through the owning player controller. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> YesButton;

	/** Bind a Button named NoButton in the WBP. Closes the portal popup. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> NoButton;

private:
	UFUNCTION()
	void HandleYesClicked();

	UFUNCTION()
	void HandleNoClicked();
};
