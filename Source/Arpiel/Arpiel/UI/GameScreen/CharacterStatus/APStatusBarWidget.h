#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APStatusBarWidget.generated.h"

class UTextBlock;
class UProgressBar;
class AAPPlayerState;
struct FOnAttributeChangeData;

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPStatusBarWidget : public UAPUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	
private:
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> HPText;
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UProgressBar> HPBar;
	
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> MPText;
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UProgressBar> MPBar;
	
	UPROPERTY(Transient)
	TObjectPtr<AAPPlayerState> PlayerState;

	FDelegateHandle HealthChangedHandle;
	FDelegateHandle ManaChangedHandle;

	void BindToPlayerState();
	void UnbindFromPlayerState();
	void UpdateHealth();
	void UpdateMana();
	void HandleHealthChanged(const FOnAttributeChangeData& ChangeData);
	void HandleManaChanged(const FOnAttributeChangeData& ChangeData);
};
