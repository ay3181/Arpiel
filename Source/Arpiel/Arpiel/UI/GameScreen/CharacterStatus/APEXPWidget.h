#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APEXPWidget.generated.h"

class UTextBlock;
class UProgressBar;
class AAPPlayerState;
struct FOnAttributeChangeData;

UCLASS()
class ARPIEL_API UAPEXPWidget : public UAPUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	
private:
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> LevelText;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> EXPText;
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UProgressBar> EXPBar;

	UPROPERTY(Transient)
	TObjectPtr<AAPPlayerState> PlayerState;
	FDelegateHandle LevelChangedHandle;
	FDelegateHandle EXPChangedHandle;
	
	void BindToPlayerState();
	void UnbindFromPlayerState();
	void UpdateLevel();
	void UpdateEXP();
	void HandleLevelChanged(const FOnAttributeChangeData& ChangeData);
	void HandleEXPChanged(const FOnAttributeChangeData& ChangeData);
};
