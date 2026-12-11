#include "Arpiel/UI/Settings/APSettingsWidgets.h"

#include "Arpiel/Controller/APPlayerController.h"
#include "Arpiel/UI/Settings/APClientSettingsSubsystem.h"
#include "Components/Button.h"
#include "Components/WidgetSwitcher.h"
#include "Components/Slider.h"
#include "Components/CheckBox.h"
#include "Components/ComboBoxString.h"
#include "Components/SpinBox.h"
#include "Components/VerticalBox.h"
#include "Components/TextBlock.h"
#include "Components/InputKeySelector.h"
#include "EnhancedActionKeyMapping.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/LocalPlayer.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	UAPClientSettingsSubsystem* Preferences(const UUserWidget* Widget)
	{
		return Widget && Widget->GetGameInstance() ? Widget->GetGameInstance()->GetSubsystem<UAPClientSettingsSubsystem>() : nullptr;
	}
}

void UAPSettingsWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (GameTabButton) GameTabButton->OnClicked.AddUniqueDynamic(this, &ThisClass::OpenGameTab);
	if (GraphicsTabButton) GraphicsTabButton->OnClicked.AddUniqueDynamic(this, &ThisClass::OpenGraphicsTab);
	if (SoundTabButton) SoundTabButton->OnClicked.AddUniqueDynamic(this, &ThisClass::OpenSoundTab);
	if (KeysTabButton) KeysTabButton->OnClicked.AddUniqueDynamic(this, &ThisClass::OpenKeysTab);
	if (!TabSwitcher) return;
	TabSwitcher->ClearChildren();
	const TSubclassOf<UUserWidget> Tabs[] = {
		GameTabClass ? GameTabClass.Get() : UAPGameSettingsTabWidget::StaticClass(),
		GraphicsTabClass ? GraphicsTabClass.Get() : UAPGraphicsSettingsTabWidget::StaticClass(),
		SoundTabClass ? SoundTabClass.Get() : UAPSoundSettingsTabWidget::StaticClass(),
		KeysTabClass ? KeysTabClass.Get() : UAPKeySettingsTabWidget::StaticClass()
	};
	for (const TSubclassOf<UUserWidget>& TabClass : Tabs)
	{
		if (TabClass) TabSwitcher->AddChild(CreateWidget<UUserWidget>(GetOwningPlayer(), TabClass));
	}
	SelectTab(0);
}

void UAPSettingsWidget::SelectTab(int32 Index) { if (TabSwitcher && TabSwitcher->GetChildrenCount() > Index && Index >= 0) TabSwitcher->SetActiveWidgetIndex(Index); }
void UAPSettingsWidget::OpenGameTab() { SelectTab(0); }
void UAPSettingsWidget::OpenGraphicsTab() { SelectTab(1); }
void UAPSettingsWidget::OpenSoundTab() { SelectTab(2); }
void UAPSettingsWidget::OpenKeysTab() { SelectTab(3); }

float UAPGameSettingsTabWidget::GetCameraZoomSensitivity() const { const auto* P = Preferences(this); return P ? P->GetCameraZoomSensitivity() : 1.0f; }
bool UAPGameSettingsTabWidget::IsCameraZoomInverted() const { const auto* P = Preferences(this); return P && P->IsCameraZoomInverted(); }
void UAPGameSettingsTabWidget::SetCameraZoomSensitivity(float Value) { if (auto* P = Preferences(this)) P->SetCameraZoomSensitivity(Value); }
void UAPGameSettingsTabWidget::SetCameraZoomInverted(bool bInverted) { if (auto* P = Preferences(this)) P->SetCameraZoomInverted(bInverted); }
void UAPGameSettingsTabWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (ZoomSensitivitySlider) { ZoomSensitivitySlider->SetValue((GetCameraZoomSensitivity() - 0.2f) / 2.8f); ZoomSensitivitySlider->OnValueChanged.AddUniqueDynamic(this, &ThisClass::HandleZoomChanged); }
	if (InvertZoomCheckBox) { InvertZoomCheckBox->SetIsChecked(IsCameraZoomInverted()); InvertZoomCheckBox->OnCheckStateChanged.AddUniqueDynamic(this, &ThisClass::HandleInvertChanged); }
}
void UAPGameSettingsTabWidget::HandleZoomChanged(float Value) { SetCameraZoomSensitivity(0.2f + 2.8f * Value); }
void UAPGameSettingsTabWidget::HandleInvertChanged(bool bChecked) { SetCameraZoomInverted(bChecked); }

int32 UAPGraphicsSettingsTabWidget::GetWindowMode() const { const auto* S = GEngine ? GEngine->GetGameUserSettings() : nullptr; return S ? static_cast<int32>(S->GetFullscreenMode()) : 2; }
FIntPoint UAPGraphicsSettingsTabWidget::GetResolution() const { const auto* S = GEngine ? GEngine->GetGameUserSettings() : nullptr; return S ? S->GetScreenResolution() : FIntPoint(1920, 1080); }
float UAPGraphicsSettingsTabWidget::GetResolutionScale() const { const auto* S = GEngine ? GEngine->GetGameUserSettings() : nullptr; return S ? S->GetResolutionScaleNormalized() : 1.0f; }
int32 UAPGraphicsSettingsTabWidget::GetOverallQuality() const { const auto* S = GEngine ? GEngine->GetGameUserSettings() : nullptr; return S ? S->GetOverallScalabilityLevel() : 3; }
void UAPGraphicsSettingsTabWidget::ApplyGraphics(int32 WindowMode, FIntPoint Resolution, float ResolutionScale, int32 OverallQuality)
{
	UGameUserSettings* S = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!S) return;
	S->SetFullscreenMode(static_cast<EWindowMode::Type>(FMath::Clamp(WindowMode, 0, 2)));
	S->SetScreenResolution(FIntPoint(FMath::Clamp(Resolution.X, 800, 7680), FMath::Clamp(Resolution.Y, 600, 4320)));
	S->SetResolutionScaleNormalized(FMath::Clamp(ResolutionScale, 0.0f, 1.0f));
	S->SetOverallScalabilityLevel(FMath::Clamp(OverallQuality, 0, 4));
	S->ApplySettings(false);
	S->SaveSettings();
}
void UAPGraphicsSettingsTabWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (WindowModeComboBox)
	{
		WindowModeComboBox->ClearOptions();
		WindowModeComboBox->AddOption(TEXT("전체 화면")); WindowModeComboBox->AddOption(TEXT("테두리 없는 창")); WindowModeComboBox->AddOption(TEXT("창 모드"));
		WindowModeComboBox->SetSelectedIndex(FMath::Clamp(GetWindowMode(), 0, 2));
	}
	if (WidthSpinBox) WidthSpinBox->SetValue(GetResolution().X);
	if (HeightSpinBox) HeightSpinBox->SetValue(GetResolution().Y);
	if (ResolutionScaleSlider) ResolutionScaleSlider->SetValue(GetResolutionScale());
	if (QualityComboBox)
	{
		QualityComboBox->ClearOptions();
		QualityComboBox->AddOption(TEXT("낮음")); QualityComboBox->AddOption(TEXT("중간")); QualityComboBox->AddOption(TEXT("높음")); QualityComboBox->AddOption(TEXT("매우 높음")); QualityComboBox->AddOption(TEXT("최상"));
		QualityComboBox->SetSelectedIndex(FMath::Clamp(GetOverallQuality(), 0, 4));
	}
	if (ApplyButton) ApplyButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleApplyClicked);
}
void UAPGraphicsSettingsTabWidget::HandleApplyClicked()
{
	ApplyGraphics(WindowModeComboBox ? WindowModeComboBox->GetSelectedIndex() : GetWindowMode(),
		FIntPoint(WidthSpinBox ? FMath::RoundToInt(WidthSpinBox->GetValue()) : GetResolution().X,
			HeightSpinBox ? FMath::RoundToInt(HeightSpinBox->GetValue()) : GetResolution().Y),
		ResolutionScaleSlider ? ResolutionScaleSlider->GetValue() : GetResolutionScale(),
		QualityComboBox ? QualityComboBox->GetSelectedIndex() : GetOverallQuality());
}

void UAPSoundSettingsTabWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (MasterSlider) { MasterSlider->SetValue(GetMasterVolume()); MasterSlider->OnValueChanged.AddUniqueDynamic(this, &ThisClass::HandleSliderChanged); }
	if (MusicSlider) { MusicSlider->SetValue(GetMusicVolume()); MusicSlider->OnValueChanged.AddUniqueDynamic(this, &ThisClass::HandleSliderChanged); }
	if (EffectsSlider) { EffectsSlider->SetValue(GetEffectsVolume()); EffectsSlider->OnValueChanged.AddUniqueDynamic(this, &ThisClass::HandleSliderChanged); }
	if (VoiceSlider) { VoiceSlider->SetValue(GetVoiceVolume()); VoiceSlider->OnValueChanged.AddUniqueDynamic(this, &ThisClass::HandleSliderChanged); }
}
float UAPSoundSettingsTabWidget::GetMasterVolume() const { const auto* P = Preferences(this); return P ? P->GetMasterVolume() : 1.0f; }
float UAPSoundSettingsTabWidget::GetMusicVolume() const { const auto* P = Preferences(this); return P ? P->GetMusicVolume() : 1.0f; }
float UAPSoundSettingsTabWidget::GetEffectsVolume() const { const auto* P = Preferences(this); return P ? P->GetEffectsVolume() : 1.0f; }
float UAPSoundSettingsTabWidget::GetVoiceVolume() const { const auto* P = Preferences(this); return P ? P->GetVoiceVolume() : 1.0f; }
void UAPSoundSettingsTabWidget::ApplyVolumes(float Master, float Music, float Effects, float Voice)
{
	if (auto* P = Preferences(this)) P->SetVolumes(Master, Music, Effects, Voice);
	if (auto* PC = Cast<AAPPlayerController>(GetOwningPlayer())) PC->ApplySoundSettings();
}
void UAPSoundSettingsTabWidget::HandleSliderChanged(float)
{
	ApplyVolumes(MasterSlider ? MasterSlider->GetValue() : GetMasterVolume(), MusicSlider ? MusicSlider->GetValue() : GetMusicVolume(),
		EffectsSlider ? EffectsSlider->GetValue() : GetEffectsVolume(), VoiceSlider ? VoiceSlider->GetValue() : GetVoiceVolume());
}

void UAPKeyBindingRowWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (KeySelector) KeySelector->OnKeySelected.AddUniqueDynamic(this, &ThisClass::HandleKeySelected);
}
void UAPKeyBindingRowWidget::Setup(FName InActionName, FKey CurrentKey, UAPKeySettingsTabWidget* InOwner)
{
	ActionName = InActionName;
	OwnerTab = InOwner;
	if (ActionNameText) ActionNameText->SetText(FText::FromName(ActionName));
	if (KeySelector) KeySelector->SetSelectedKey(FInputChord(CurrentKey));
}
void UAPKeyBindingRowWidget::HandleKeySelected(FInputChord Chord)
{
	if (!OwnerTab.IsValid() || !OwnerTab->RebindAction(ActionName, Chord.Key))
	{
		if (KeySelector && OwnerTab.IsValid())
		{
			for (const FAPKeyBindingInfo& Binding : OwnerTab->GetBindings())
			{
				if (Binding.ActionName == ActionName) { KeySelector->SetSelectedKey(FInputChord(Binding.Key)); break; }
			}
		}
	}
}

void UAPKeySettingsTabWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (!BindingList || !RowWidgetClass) return;
	BindingList->ClearChildren();
	for (const FAPKeyBindingInfo& Binding : GetBindings())
	{
		if (UAPKeyBindingRowWidget* Row = CreateWidget<UAPKeyBindingRowWidget>(GetOwningPlayer(), RowWidgetClass))
		{
			BindingList->AddChildToVerticalBox(Row);
			Row->Setup(Binding.ActionName, Binding.Key, this);
		}
	}
}

TArray<FAPKeyBindingInfo> UAPKeySettingsTabWidget::GetBindings() const
{
	TArray<FAPKeyBindingInfo> Result;
	const auto* PC = Cast<AAPPlayerController>(GetOwningPlayer());
	const UInputMappingContext* Context = PC ? PC->GetPlayerMappingContext() : nullptr;
	if (!Context) return Result;
	for (const FEnhancedActionKeyMapping& Mapping : Context->GetMappings())
	{
		if (!Mapping.Action || !Mapping.Key.IsValid() || Mapping.Key.IsGamepadKey() || Mapping.Key.IsMouseButton()) continue;
		FAPKeyBindingInfo& Row = Result.AddDefaulted_GetRef();
		Row.ActionName = Mapping.Action->GetFName();
		Row.Key = Mapping.Key;
	}
	return Result;
}

bool UAPKeySettingsTabWidget::RebindAction(FName ActionName, FKey NewKey)
{
	auto* PC = Cast<AAPPlayerController>(GetOwningPlayer());
	auto* P = Preferences(this);
	if (!PC || !P || !P->RebindKey(PC->GetPlayerMappingContext(), ActionName, NewKey)) return false;
	if (auto* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer())) Input->RequestRebuildControlMappings();
	return true;
}
