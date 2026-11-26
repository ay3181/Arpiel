#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "APDamageNumberComponent.generated.h"

class UAPDamageNumberWidget;
class UWidgetComponent;

/** Creates short-lived, world-positioned floating damage-number widgets. */
UCLASS(ClassGroup = (UI), meta = (BlueprintSpawnableComponent))
class ARPIEL_API UAPDamageNumberComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UAPDamageNumberComponent();

	/**
	 * Shows final damage dealt to this component's owner. Called on the server, it is multicast so every
	 * client near the owner sees the number (the dedicated server itself never creates widgets).
	 */
	UFUNCTION(BlueprintCallable, Category = "Damage Number")
	void ShowDamage(float Damage, bool bIsCritical = false);

protected:
	/** WBP class derived from UAPDamageNumberWidget. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Number")
	TSubclassOf<UAPDamageNumberWidget> DamageNumberWidgetClass;

	/** Must cover the WBP's outgoing animation before its widget component is removed. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Number", meta = (ClampMin = "0.1"))
	float WidgetLifetime = 1.0f;

	/** Z offset added for each still-visible damage number. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Number|Stacking", meta = (ClampMin = "0.0"))
	float VerticalStackSpacing = 24.0f;

	/** Random local X offset for each damage number. 10 produces a -10 to 10 range. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Number|Stacking", meta = (ClampMin = "0.0"))
	float HorizontalRandomOffset = 10.0f;

private:
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastShowDamage(float Damage, bool bIsCritical);
	void ShowDamageLocal(float Damage, bool bIsCritical);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UWidgetComponent>> ActiveDamageWidgets;

	void DestroyDamageWidget(UWidgetComponent* WidgetComponent);
};
