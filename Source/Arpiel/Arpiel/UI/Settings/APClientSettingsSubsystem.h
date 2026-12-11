#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "InputCoreTypes.h"
#include "APClientSettingsSubsystem.generated.h"

class UInputMappingContext;

UCLASS()
class ARPIEL_API UAPClientSettingsSaveGame : public USaveGame
{
	GENERATED_BODY()
public:
	UPROPERTY() float CameraZoomSensitivity = 1.0f;
	UPROPERTY() bool bInvertCameraZoom = false;
	UPROPERTY() float MasterVolume = 1.0f;
	UPROPERTY() float MusicVolume = 1.0f;
	UPROPERTY() float EffectsVolume = 1.0f;
	UPROPERTY() float VoiceVolume = 1.0f;
	UPROPERTY() TMap<FName, FKey> KeyOverrides;
};

/** Local, per-machine preferences. Gameplay/character data remains on its existing save path. */
UCLASS()
class ARPIEL_API UAPClientSettingsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	UFUNCTION(BlueprintPure, Category = "Settings") float GetCameraZoomSensitivity() const;
	UFUNCTION(BlueprintPure, Category = "Settings") bool IsCameraZoomInverted() const;
	UFUNCTION(BlueprintCallable, Category = "Settings") void SetCameraZoomSensitivity(float Value);
	UFUNCTION(BlueprintCallable, Category = "Settings") void SetCameraZoomInverted(bool bValue);
	UFUNCTION(BlueprintPure, Category = "Settings") float GetMasterVolume() const;
	UFUNCTION(BlueprintPure, Category = "Settings") float GetMusicVolume() const;
	UFUNCTION(BlueprintPure, Category = "Settings") float GetEffectsVolume() const;
	UFUNCTION(BlueprintPure, Category = "Settings") float GetVoiceVolume() const;
	UFUNCTION(BlueprintCallable, Category = "Settings") void SetVolumes(float Master, float Music, float Effects, float Voice);
	UFUNCTION(BlueprintCallable, Category = "Settings") bool RebindKey(UInputMappingContext* Context, FName ActionName, FKey NewKey);
	void ApplyKeyOverrides(UInputMappingContext* Context) const;
	bool Save();
private:
	UPROPERTY(Transient) TObjectPtr<UAPClientSettingsSaveGame> Data;
};
