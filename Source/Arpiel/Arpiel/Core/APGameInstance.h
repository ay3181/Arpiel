#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Arpiel/Item/APItemTypes.h"
#include "APGameInstance.generated.h"

class AAPPlayerState;

/**
 * Runtime player data that must survive a non-seamless OpenLevel transition.
 * This intentionally lives only for the current game session; disk save/load
 * can later reuse this as the source data for a SaveGame object.
 */
USTRUCT()
struct FAPPlayerRuntimeSnapshot
{
	GENERATED_BODY()

	UPROPERTY() float Health = 0.0f;
	UPROPERTY() float MaxHealth = 0.0f;
	UPROPERTY() float HealthRegeneration = 0.0f;
	UPROPERTY() float Mana = 0.0f;
	UPROPERTY() float MaxMana = 0.0f;
	UPROPERTY() float ManaRegeneration = 0.0f;
	UPROPERTY() float Level = 1.0f;
	UPROPERTY() float Experience = 0.0f;
	UPROPERTY() float ExperienceToNextLevel = 0.0f;
	UPROPERTY() float PhysicalAttack = 0.0f;
	UPROPERTY() float MagicAttack = 0.0f;
	UPROPERTY() float Defense = 0.0f;
	UPROPERTY() float AttackSpeed = 0.0f;
	UPROPERTY() float CriticalChance = 0.0f;
	UPROPERTY() float CriticalDamage = 0.0f;
	UPROPERTY() float CooldownReduction = 0.0f;
	UPROPERTY() float LifeSteal = 0.0f;
	UPROPERTY() float MoveSpeed = 0.0f;
	UPROPERTY() float DodgeChance = 0.0f;
	UPROPERTY() float ControlResistance = 0.0f;
	UPROPERTY() int32 Gold = 0;
	UPROPERTY() int32 UnspentStatPoints = 0;
	UPROPERTY() int32 SkillPoints = 0;

	UPROPERTY() TArray<FAPItemSlot> EquipmentInventory;
	UPROPERTY() TArray<FAPItemSlot> ConsumableInventory;
	UPROPERTY() TArray<FAPItemSlot> MaterialInventory;
	UPROPERTY() TArray<FAPItemSlot> QuestInventory;
	UPROPERTY() TArray<FAPItemSlot> MiscellaneousInventory;
	UPROPERTY() FAPItemSlot Weapon;
	UPROPERTY() FAPItemSlot Head;
	UPROPERTY() FAPItemSlot UpperBody;
	UPROPERTY() FAPItemSlot LowerBody;
	UPROPERTY() FAPItemSlot Shoes;
	UPROPERTY() TArray<FAPItemSlot> Accessories;
};

/** Preserves player state between maps that recreate PlayerState (for example OpenLevel). */
UCLASS()
class ARPIEL_API UAPGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;
	virtual void Shutdown() override;

	/** Can also be called before any custom map transition initiated from Blueprint. */
	UFUNCTION(BlueprintCallable, Category = "RPG|Persistence") void CaptureActivePlayerState();
	UFUNCTION(BlueprintCallable, Category = "RPG|Persistence") void ClearPendingPlayerState();
	UFUNCTION(BlueprintPure, Category = "RPG|Persistence") bool HasPendingPlayerState() const { return bRestorePending; }

	void RestorePlayerStateIfPending(AAPPlayerState* PlayerState);

private:
	UPROPERTY(Transient) FAPPlayerRuntimeSnapshot PlayerSnapshot;
	bool bRestorePending = false;
	FDelegateHandle PreLoadMapHandle;

	void HandlePreLoadMap(const FString& MapName);
	void CapturePlayerState(const AAPPlayerState* PlayerState);
};
