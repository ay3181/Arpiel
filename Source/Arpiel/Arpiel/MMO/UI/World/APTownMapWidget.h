// Town map opened from a bus stop (AAPTownBus): warps to any bus stop this account already reached on foot.
// Place UAPTownStopButtonWidget pins on the map image (set StopId in the Details panel), or build a list in
// OnTownMapRefreshed. Locked stops show "아직 열리지 않은 지역입니다." when clicked.

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/MMO/World/APTownTypes.h"
#include "Arpiel/MMO/Social/APSocialTypes.h"
#include "APTownMapWidget.generated.h"

class AAPTownBus;
class UButton;
class UTextBlock;
class UWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAPTownStopClicked, FName, StopId);

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPTownStopButtonWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Town", meta = (ExposeOnSpawn = "true"))
	FName StopId;

	UPROPERTY(BlueprintAssignable, Category = "Town") FAPTownStopClicked OnStopClicked;

	UFUNCTION(BlueprintCallable, Category = "Town") void SetStopState(bool bInUnlocked, bool bInCurrent);

	UFUNCTION(BlueprintImplementableEvent, Category = "Town") void OnStopStateChanged(bool bUnlocked, bool bCurrent);

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> StopButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> NameText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidget> LockedImage;
	/** "현재 위치" marker. */
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidget> CurrentMarker;

private:
	UFUNCTION() void HandleClicked() { OnStopClicked.Broadcast(StopId); }
};

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPTownMapWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	/** Called by the controller with the bus that opened the map. */
	void SetCurrentBus(AAPTownBus* InBus);
	UFUNCTION(BlueprintPure, Category = "Town") FName GetCurrentStopId() const { return CurrentStopId; }
	UFUNCTION(BlueprintPure, Category = "Town") TArray<FAPTownStopInfo> GetStops() const;
	UFUNCTION(BlueprintPure, Category = "Town") bool IsStopUnlocked(FName StopId) const;
	/** Warps there (closes the map). Locked / current stops only show a message. */
	UFUNCTION(BlueprintCallable, Category = "Town") void TravelTo(FName StopId);
	UFUNCTION(BlueprintCallable, Category = "Town") void Close();

	UFUNCTION(BlueprintImplementableEvent, Category = "Town") void OnTownMapRefreshed(const TArray<FAPTownStopInfo>& Stops);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> CurrentStopText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> CloseButton;

	/** The map closes when the player walks this far from the bus. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Town", meta = (ClampMin = "0.0")) float CloseDistance = 700.0f;

private:
	void Refresh();
	UFUNCTION() void HandleSocialState(const FAPSocialSnapshot& Snapshot) { Refresh(); }
	UFUNCTION() void HandleStopClicked(FName StopId) { TravelTo(StopId); }
	UFUNCTION() void HandleCloseClicked() { Close(); }
	TWeakObjectPtr<AAPTownBus> CurrentBus;
	FName CurrentStopId;
};
