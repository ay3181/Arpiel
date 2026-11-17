#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APDamageNumberWidget.generated.h"

/**
 * Base class for a single floating combat-text WBP.
 *
 * Create a Widget Blueprint from this class and add a TextBlock named
 * TXT_Damage. The base class updates that text automatically; Blueprint can
 * use bIsCritical or OnDamageNumberChanged for styling and animation.
 */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPDamageNumberWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	/** Supplies the final damage amount and visual state for this instance. */
	UFUNCTION(BlueprintCallable, Category = "Damage Number")
	void SetDamageNumber(float InDamage, bool bInIsCritical);

	UFUNCTION(BlueprintPure, Category = "Damage Number")
	FText GetDamageText() const;

	UFUNCTION(BlueprintPure, Category = "Damage Number")
	bool IsCritical() const { return bIsCritical; }

	/** Called after the damage text is refreshed. Use the critical flag for WBP styling and animations. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Damage Number")
	void OnDamageNumberChanged(int32 InDamage, bool bInIsCritical);

protected:
	UPROPERTY(BlueprintReadOnly, Category = "Damage Number")
	int32 Damage = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Damage Number")
	bool bIsCritical = false;

	/** Add a TextBlock named TXT_Damage to the WBP. Its text is set automatically. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<class UTextBlock> TXT_Damage;
};
