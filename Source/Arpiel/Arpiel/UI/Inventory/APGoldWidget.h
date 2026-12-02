#pragma once
#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "APGoldWidget.generated.h"
class AAPPlayerState; class UTextBlock;
UCLASS(Abstract)
class ARPIEL_API UAPGoldWidget : public UAPUserWidget
{ GENERATED_BODY()
public: UFUNCTION(BlueprintCallable,Category="Inventory") void RefreshGold(); UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Inventory") FText CurrencyLabel=FText::FromString(TEXT("골드"));
protected: virtual void NativeConstruct() override; virtual void NativeDestruct() override; UPROPERTY(meta=(BindWidget)) TObjectPtr<UTextBlock> GoldText;
private: void BindPlayerState(); void HandleGoldChanged(int32 NewGold); TWeakObjectPtr<AAPPlayerState> PlayerState; };
