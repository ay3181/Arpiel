#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APCharacterWidget.generated.h"

class UAPEquipmentWidget;

/** Character-window container. Compose it from profile, stats, and equipment child widgets. */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPCharacterWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Character")
	void RefreshCharacter();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void OnPushed_Implementation() override;

	/** Optional WBP_Equipment child for embedding the equipment layout directly in this window. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UAPEquipmentWidget> EquipmentWidget;

private:
	void RefreshEquipment();
};
