#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "APActorNameplateComponent.generated.h"

/**
 * Reusable screen-facing actor-name component. Set Display Name in this
 * component's Details panel and assign a UAPActorNameplateWidget Blueprint.
 */
UCLASS(ClassGroup = (UI), meta = (BlueprintSpawnableComponent))
class ARPIEL_API UAPActorNameplateComponent : public UWidgetComponent
{
	GENERATED_BODY()

public:
	UAPActorNameplateComponent();

	UFUNCTION(BlueprintCallable, Category = "Actor Nameplate")
	void SetDisplayName(const FText& InDisplayName);

	UFUNCTION(BlueprintPure, Category = "Actor Nameplate")
	FText GetDisplayName() const { return DisplayName; }

protected:
	virtual void OnRegister() override;
	virtual void BeginPlay() override;

	/** Editable in an actor Blueprint and on every placed actor instance. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actor Nameplate")
	FText DisplayName;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

private:
	void RefreshNameWidget();
};
