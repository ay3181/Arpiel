#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "APEnemyNameplateComponent.generated.h"

/**
 * World-space widget component for AEnemyBase. It passes its owner to an
 * UAPEnemyNameplateWidget as soon as the UMG widget has been created.
 */
UCLASS(ClassGroup = (UI), meta = (BlueprintSpawnableComponent))
class ARPIEL_API UAPEnemyNameplateComponent : public UWidgetComponent
{
	GENERATED_BODY()

public:
	UAPEnemyNameplateComponent();

protected:
	virtual void BeginPlay() override;
};
