#include "Arpiel/UI/Settings/APClientSettingsSubsystem.h"

#include "EnhancedActionKeyMapping.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"

namespace { constexpr TCHAR SaveSlot[] = TEXT("APClientSettings"); }

void UAPClientSettingsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Data = Cast<UAPClientSettingsSaveGame>(UGameplayStatics::LoadGameFromSlot(SaveSlot, 0));
	if (!Data) Data = Cast<UAPClientSettingsSaveGame>(UGameplayStatics::CreateSaveGameObject(UAPClientSettingsSaveGame::StaticClass()));
}

bool UAPClientSettingsSubsystem::Save()
{
	return Data && UGameplayStatics::SaveGameToSlot(Data, SaveSlot, 0);
}

float UAPClientSettingsSubsystem::GetCameraZoomSensitivity() const { return Data ? Data->CameraZoomSensitivity : 1.0f; }
bool UAPClientSettingsSubsystem::IsCameraZoomInverted() const { return Data && Data->bInvertCameraZoom; }
void UAPClientSettingsSubsystem::SetCameraZoomSensitivity(float Value) { if (Data) { Data->CameraZoomSensitivity = FMath::Clamp(Value, 0.2f, 3.0f); Save(); } }
void UAPClientSettingsSubsystem::SetCameraZoomInverted(bool bValue) { if (Data) { Data->bInvertCameraZoom = bValue; Save(); } }
float UAPClientSettingsSubsystem::GetMasterVolume() const { return Data ? Data->MasterVolume : 1.0f; }
float UAPClientSettingsSubsystem::GetMusicVolume() const { return Data ? Data->MusicVolume : 1.0f; }
float UAPClientSettingsSubsystem::GetEffectsVolume() const { return Data ? Data->EffectsVolume : 1.0f; }
float UAPClientSettingsSubsystem::GetVoiceVolume() const { return Data ? Data->VoiceVolume : 1.0f; }
void UAPClientSettingsSubsystem::SetVolumes(float Master, float Music, float Effects, float Voice)
{
	if (!Data) return;
	Data->MasterVolume = FMath::Clamp(Master, 0.0f, 1.0f);
	Data->MusicVolume = FMath::Clamp(Music, 0.0f, 1.0f);
	Data->EffectsVolume = FMath::Clamp(Effects, 0.0f, 1.0f);
	Data->VoiceVolume = FMath::Clamp(Voice, 0.0f, 1.0f);
	Save();
}

void UAPClientSettingsSubsystem::ApplyKeyOverrides(UInputMappingContext* Context) const
{
	if (!Data || !Context) return;
	for (const TPair<FName, FKey>& Override : Data->KeyOverrides)
	{
		const TArray<FEnhancedActionKeyMapping> Mappings = Context->GetMappings();
		for (const FEnhancedActionKeyMapping& Mapping : Mappings)
		{
			if (Mapping.Action && Mapping.Action->GetFName() == Override.Key)
			{
				Context->UnmapKey(Mapping.Action, Mapping.Key);
				FEnhancedActionKeyMapping& NewMapping = Context->MapKey(Mapping.Action, Override.Value);
				NewMapping.Modifiers = Mapping.Modifiers;
				NewMapping.Triggers = Mapping.Triggers;
				break;
			}
		}
	}
}

bool UAPClientSettingsSubsystem::RebindKey(UInputMappingContext* Context, FName ActionName, FKey NewKey)
{
	if (!Data || !Context || ActionName.IsNone() || !NewKey.IsValid() || NewKey.IsGamepadKey() || NewKey.IsMouseButton() || NewKey == EKeys::Escape) return false;
	const TArray<FEnhancedActionKeyMapping> Mappings = Context->GetMappings();
	for (const FEnhancedActionKeyMapping& Mapping : Mappings)
	{
		if (Mapping.Action && Mapping.Action->GetFName() != ActionName && Mapping.Key == NewKey) return false;
	}
	for (const FEnhancedActionKeyMapping& Mapping : Mappings)
	{
		if (Mapping.Action && Mapping.Action->GetFName() == ActionName)
		{
			Context->UnmapKey(Mapping.Action, Mapping.Key);
			FEnhancedActionKeyMapping& NewMapping = Context->MapKey(Mapping.Action, NewKey);
			NewMapping.Modifiers = Mapping.Modifiers;
			NewMapping.Triggers = Mapping.Triggers;
			Data->KeyOverrides.Add(ActionName, NewKey);
			Save();
			return true;
		}
	}
	return false;
}
