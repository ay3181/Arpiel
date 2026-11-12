#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APEnemyNameplateWidget.generated.h"

class AEnemyBase;
class UProgressBar;
class UTextBlock;

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPEnemyNameplateWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Enemy Nameplate")
	void SetEnemy(AEnemyBase* InEnemy);

	UFUNCTION(BlueprintPure, Category = "Enemy Nameplate")
	AEnemyBase* GetEnemy() const { return Enemy.Get(); }

protected:
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> EnemyNameText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthBar;

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy Nameplate")
	void OnEnemyHealthUpdated(float NewHealth, float NewMaxHealth);

private:
	void BindToEnemy();
	void UnbindFromEnemy();
	void RefreshName();
	void RefreshHealth();
	void HandleEnemyHealthChanged(float NewHealth, float NewMaxHealth);

	TWeakObjectPtr<AEnemyBase> Enemy;
	FDelegateHandle EnemyHealthChangedHandle;
};
