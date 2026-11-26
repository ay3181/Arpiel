// Death screen base: countdown + optional "revive now" button.

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APRespawnWidget.generated.h"

class UButton;
class UTextBlock;

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPRespawnWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	void StartCountdown(float Seconds);

	UFUNCTION(BlueprintPure, Category = "Respawn") float GetRemainingSeconds() const { return RemainingSeconds; }
	/** Respawn right away at the closest respawn point. */
	UFUNCTION(BlueprintCallable, Category = "Respawn") void RequestRespawnNow();

	UFUNCTION(BlueprintImplementableEvent, Category = "Respawn") void OnCountdownStarted(float Seconds);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> CountdownText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> RespawnButton;

private:
	UFUNCTION() void HandleRespawnClicked();
	float RemainingSeconds = 0.0f;
};
