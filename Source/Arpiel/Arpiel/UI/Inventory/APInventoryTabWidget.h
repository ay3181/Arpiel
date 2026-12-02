#pragma once
#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/Item/APItemTypes.h"
#include "APInventoryTabWidget.generated.h"
class UButton; class UTextBlock;
DECLARE_MULTICAST_DELEGATE_OneParam(FAPOnInventoryTabSelected,EAPItemCategory);
UCLASS(Abstract)
class ARPIEL_API UAPInventoryTabWidget : public UAPUserWidget
{ GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable,Category="Inventory") void SetSelected(bool bInSelected);
	UFUNCTION(BlueprintPure,Category="Inventory") EAPItemCategory GetCategory() const{return Category;}
	FAPOnInventoryTabSelected OnTabSelected;
	UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Inventory") EAPItemCategory Category=EAPItemCategory::Equipment;
	UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Inventory") FText TabLabel;
	/** Off by default so the Button's transparent/normal brushes made in the WBP are preserved. */
	UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Style") bool bTintButtonBackgroundOnSelection=false;
	UPROPERTY(EditAnywhere,Category="Style") FLinearColor SelectedBackground=FLinearColor(0.02f,0.62f,0.92f,1);
	UPROPERTY(EditAnywhere,Category="Style") FLinearColor UnselectedBackground=FLinearColor(0.08f,0.12f,0.18f,1);
	/** Active tab text uses navy blue for a clear but non-background-based selection state. */
	UPROPERTY(EditAnywhere,Category="Style") FLinearColor SelectedTextColor=FLinearColor(0.02f,0.12f,0.55f,1.0f);
	/** Default tab text is black; only the selected tab uses SelectedTextColor. */
	UPROPERTY(EditAnywhere,Category="Style") FLinearColor UnselectedTextColor=FLinearColor::Black;
protected:
	virtual void NativeConstruct() override;
	UPROPERTY(meta=(BindWidget)) TObjectPtr<UButton> CategoryButton;
	UPROPERTY(meta=(BindWidget)) TObjectPtr<UTextBlock> CategoryText;
private: UFUNCTION() void HandleClicked(); bool bSelected=false; };
