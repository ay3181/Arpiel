#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "InputCoreTypes.h"
#include "Framework/Commands/InputChord.h"
#include "APSettingsWidgets.generated.h"

class UAPClientSettingsSubsystem;
class UButton;
class UWidgetSwitcher;
class USlider;
class UCheckBox;
class UComboBoxString;
class USpinBox;
class UVerticalBox;
class UTextBlock;
class UInputKeySelector;
class UAPKeySettingsTabWidget;

USTRUCT(BlueprintType)
struct FAPKeyBindingInfo
{
	GENERATED_BODY()
	UPROPERTY(BlueprintReadOnly) FName ActionName;
	UPROPERTY(BlueprintReadOnly) FKey Key;
};

/** Four content panels are independent WBPs; this widget only owns the tab bar and switcher. */
UCLASS()
class ARPIEL_API UAPSettingsWidget : public UAPUserWidget
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category = "Settings") void SelectTab(int32 Index);
protected:
	virtual void NativeConstruct() override;
	UPROPERTY(EditDefaultsOnly, Category = "Settings|Tabs") TSubclassOf<UUserWidget> GameTabClass;
	UPROPERTY(EditDefaultsOnly, Category = "Settings|Tabs") TSubclassOf<UUserWidget> GraphicsTabClass;
	UPROPERTY(EditDefaultsOnly, Category = "Settings|Tabs") TSubclassOf<UUserWidget> SoundTabClass;
	UPROPERTY(EditDefaultsOnly, Category = "Settings|Tabs") TSubclassOf<UUserWidget> KeysTabClass;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidgetSwitcher> TabSwitcher;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> GameTabButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> GraphicsTabButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> SoundTabButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> KeysTabButton;
private:
	UFUNCTION() void OpenGameTab();
	UFUNCTION() void OpenGraphicsTab();
	UFUNCTION() void OpenSoundTab();
	UFUNCTION() void OpenKeysTab();
};

UCLASS()
class ARPIEL_API UAPGameSettingsTabWidget : public UAPUserWidget
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintPure, Category = "Settings|Game") float GetCameraZoomSensitivity() const;
	UFUNCTION(BlueprintPure, Category = "Settings|Game") bool IsCameraZoomInverted() const;
	UFUNCTION(BlueprintCallable, Category = "Settings|Game") void SetCameraZoomSensitivity(float Value);
	UFUNCTION(BlueprintCallable, Category = "Settings|Game") void SetCameraZoomInverted(bool bInverted);
protected:
	virtual void NativeConstruct() override;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<USlider> ZoomSensitivitySlider;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UCheckBox> InvertZoomCheckBox;
private:
	UFUNCTION() void HandleZoomChanged(float Value);
	UFUNCTION() void HandleInvertChanged(bool bChecked);
};

UCLASS()
class ARPIEL_API UAPGraphicsSettingsTabWidget : public UAPUserWidget
{
	GENERATED_BODY()
public:
	/** 0=fullscreen, 1=borderless, 2=windowed. */
	UFUNCTION(BlueprintPure, Category = "Settings|Graphics") int32 GetWindowMode() const;
	UFUNCTION(BlueprintPure, Category = "Settings|Graphics") FIntPoint GetResolution() const;
	UFUNCTION(BlueprintPure, Category = "Settings|Graphics") float GetResolutionScale() const;
	UFUNCTION(BlueprintPure, Category = "Settings|Graphics") int32 GetOverallQuality() const;
	UFUNCTION(BlueprintCallable, Category = "Settings|Graphics") void ApplyGraphics(int32 WindowMode, FIntPoint Resolution, float ResolutionScale, int32 OverallQuality);
protected:
	virtual void NativeConstruct() override;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UComboBoxString> WindowModeComboBox;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<USpinBox> WidthSpinBox;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<USpinBox> HeightSpinBox;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<USlider> ResolutionScaleSlider;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UComboBoxString> QualityComboBox;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> ApplyButton;
private:
	UFUNCTION() void HandleApplyClicked();
};

UCLASS()
class ARPIEL_API UAPSoundSettingsTabWidget : public UAPUserWidget
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintPure, Category = "Settings|Sound") float GetMasterVolume() const;
	UFUNCTION(BlueprintPure, Category = "Settings|Sound") float GetMusicVolume() const;
	UFUNCTION(BlueprintPure, Category = "Settings|Sound") float GetEffectsVolume() const;
	UFUNCTION(BlueprintPure, Category = "Settings|Sound") float GetVoiceVolume() const;
	UFUNCTION(BlueprintCallable, Category = "Settings|Sound") void ApplyVolumes(float Master, float Music, float Effects, float Voice);
protected:
	virtual void NativeConstruct() override;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<USlider> MasterSlider;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<USlider> MusicSlider;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<USlider> EffectsSlider;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<USlider> VoiceSlider;
private:
	UFUNCTION() void HandleSliderChanged(float Value);
};

UCLASS()
class ARPIEL_API UAPKeyBindingRowWidget : public UAPUserWidget
{
	GENERATED_BODY()
public:
	void Setup(FName InActionName, FKey CurrentKey, UAPKeySettingsTabWidget* InOwner);
protected:
	virtual void NativeConstruct() override;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> ActionNameText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UInputKeySelector> KeySelector;
private:
	UFUNCTION() void HandleKeySelected(FInputChord Chord);
	FName ActionName;
	TWeakObjectPtr<UAPKeySettingsTabWidget> OwnerTab;
};

UCLASS()
class ARPIEL_API UAPKeySettingsTabWidget : public UAPUserWidget
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category = "Settings|Keys") TArray<FAPKeyBindingInfo> GetBindings() const;
	/** Returns false for an unknown action, an invalid key, or Escape (reserved for cancel). */
	UFUNCTION(BlueprintCallable, Category = "Settings|Keys") bool RebindAction(FName ActionName, FKey NewKey);
protected:
	virtual void NativeConstruct() override;
	UPROPERTY(EditDefaultsOnly, Category = "Settings|Keys") TSubclassOf<UAPKeyBindingRowWidget> RowWidgetClass;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UVerticalBox> BindingList;
};
