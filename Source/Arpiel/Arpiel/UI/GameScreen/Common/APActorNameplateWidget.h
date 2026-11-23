#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APActorNameplateWidget.generated.h"

class UTextBlock;

/** Base widget for a simple world-space actor nameplate. */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPActorNameplateWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Actor Nameplate")
	void SetDisplayName(const FText& InDisplayName);

	UFUNCTION(BlueprintPure, Category = "Actor Nameplate")
	FText GetDisplayName() const { return DisplayName; }

protected:
	virtual void NativeConstruct() override;

	/** Add one TextBlock with this exact name in the Widget Blueprint. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ActorNameText;

private:
	FText DisplayName;
	void RefreshText();
};
