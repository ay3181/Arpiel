#include "Arpiel/Core/APGameInstance.h"

#include "AbilitySystemComponent.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Gameplay/APAttributeSet.h"
#include "Arpiel/Item/APEquipmentComponent.h"
#include "Arpiel/Item/APInventoryComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CoreDelegates.h"

void UAPGameInstance::Init()
{
	Super::Init();
	PreLoadMapHandle = FCoreUObjectDelegates::PreLoadMap.AddUObject(this, &UAPGameInstance::HandlePreLoadMap);
}

void UAPGameInstance::Shutdown()
{
	if (PreLoadMapHandle.IsValid()) FCoreUObjectDelegates::PreLoadMap.Remove(PreLoadMapHandle);
	Super::Shutdown();
}

void UAPGameInstance::HandlePreLoadMap(const FString& MapName)
{
	CaptureActivePlayerState();
}

void UAPGameInstance::CaptureActivePlayerState()
{
	const UWorld* World = GetWorld();
	const APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
	CapturePlayerState(Controller ? Controller->GetPlayerState<AAPPlayerState>() : nullptr);
}

void UAPGameInstance::CapturePlayerState(const AAPPlayerState* PlayerState)
{
	if (!PlayerState || !PlayerState->GetAttributes()) return;

	const UAPAttributeSet* Attributes = PlayerState->GetAttributes();
	PlayerSnapshot.Health = Attributes->GetHealth(); PlayerSnapshot.MaxHealth = Attributes->GetMaxHealth(); PlayerSnapshot.HealthRegeneration = Attributes->GetHealthRegeneration();
	PlayerSnapshot.Mana = Attributes->GetMana(); PlayerSnapshot.MaxMana = Attributes->GetMaxMana(); PlayerSnapshot.ManaRegeneration = Attributes->GetManaRegeneration();
	PlayerSnapshot.Level = Attributes->GetLevel(); PlayerSnapshot.Experience = Attributes->GetExperience(); PlayerSnapshot.ExperienceToNextLevel = Attributes->GetExperienceToNextLevel();
	PlayerSnapshot.PhysicalAttack = Attributes->GetPhysicalAttack(); PlayerSnapshot.MagicAttack = Attributes->GetMagicAttack(); PlayerSnapshot.Defense = Attributes->GetDefense();
	PlayerSnapshot.AttackSpeed = Attributes->GetAttackSpeed(); PlayerSnapshot.CriticalChance = Attributes->GetCriticalChance(); PlayerSnapshot.CriticalDamage = Attributes->GetCriticalDamage();
	PlayerSnapshot.CooldownReduction = Attributes->GetCooldownReduction(); PlayerSnapshot.LifeSteal = Attributes->GetLifeSteal(); PlayerSnapshot.MoveSpeed = Attributes->GetMoveSpeed();
	PlayerSnapshot.DodgeChance = Attributes->GetDodgeChance(); PlayerSnapshot.ControlResistance = Attributes->GetControlResistance();
	PlayerSnapshot.Gold = PlayerState->GetGold(); PlayerSnapshot.UnspentStatPoints = PlayerState->GetUnspentStatPoints(); PlayerSnapshot.SkillPoints = PlayerState->GetSkillPoints();

	if (const UAPInventoryComponent* Inventory = PlayerState->GetInventory())
		Inventory->GetAllSlots(PlayerSnapshot.EquipmentInventory, PlayerSnapshot.ConsumableInventory, PlayerSnapshot.MaterialInventory, PlayerSnapshot.QuestInventory, PlayerSnapshot.MiscellaneousInventory);
	if (const UAPEquipmentComponent* Equipment = PlayerState->GetEquipment())
		Equipment->GetAllEquippedItems(PlayerSnapshot.Weapon, PlayerSnapshot.Head, PlayerSnapshot.UpperBody, PlayerSnapshot.LowerBody, PlayerSnapshot.Shoes, PlayerSnapshot.Accessories);

	bRestorePending = true;
}

void UAPGameInstance::RestorePlayerStateIfPending(AAPPlayerState* PlayerState)
{
	if (!bRestorePending || !PlayerState || !PlayerState->GetAbilitySystemComponent()) return;

	UAbilitySystemComponent* AbilitySystem = PlayerState->GetAbilitySystemComponent();
	AbilitySystem->SetNumericAttributeBase(UAPAttributeSet::GetLevelAttribute(), PlayerSnapshot.Level);
	AbilitySystem->SetNumericAttributeBase(UAPAttributeSet::GetMaxHealthAttribute(), PlayerSnapshot.MaxHealth);
	AbilitySystem->SetNumericAttributeBase(UAPAttributeSet::GetHealthRegenerationAttribute(), PlayerSnapshot.HealthRegeneration);
	AbilitySystem->SetNumericAttributeBase(UAPAttributeSet::GetMaxManaAttribute(), PlayerSnapshot.MaxMana);
	AbilitySystem->SetNumericAttributeBase(UAPAttributeSet::GetManaRegenerationAttribute(), PlayerSnapshot.ManaRegeneration);
	AbilitySystem->SetNumericAttributeBase(UAPAttributeSet::GetExperienceAttribute(), PlayerSnapshot.Experience);
	AbilitySystem->SetNumericAttributeBase(UAPAttributeSet::GetExperienceToNextLevelAttribute(), PlayerSnapshot.ExperienceToNextLevel);
	AbilitySystem->SetNumericAttributeBase(UAPAttributeSet::GetPhysicalAttackAttribute(), PlayerSnapshot.PhysicalAttack);
	AbilitySystem->SetNumericAttributeBase(UAPAttributeSet::GetMagicAttackAttribute(), PlayerSnapshot.MagicAttack);
	AbilitySystem->SetNumericAttributeBase(UAPAttributeSet::GetDefenseAttribute(), PlayerSnapshot.Defense);
	AbilitySystem->SetNumericAttributeBase(UAPAttributeSet::GetAttackSpeedAttribute(), PlayerSnapshot.AttackSpeed);
	AbilitySystem->SetNumericAttributeBase(UAPAttributeSet::GetCriticalChanceAttribute(), PlayerSnapshot.CriticalChance);
	AbilitySystem->SetNumericAttributeBase(UAPAttributeSet::GetCriticalDamageAttribute(), PlayerSnapshot.CriticalDamage);
	AbilitySystem->SetNumericAttributeBase(UAPAttributeSet::GetCooldownReductionAttribute(), PlayerSnapshot.CooldownReduction);
	AbilitySystem->SetNumericAttributeBase(UAPAttributeSet::GetLifeStealAttribute(), PlayerSnapshot.LifeSteal);
	AbilitySystem->SetNumericAttributeBase(UAPAttributeSet::GetMoveSpeedAttribute(), PlayerSnapshot.MoveSpeed);
	AbilitySystem->SetNumericAttributeBase(UAPAttributeSet::GetDodgeChanceAttribute(), PlayerSnapshot.DodgeChance);
	AbilitySystem->SetNumericAttributeBase(UAPAttributeSet::GetControlResistanceAttribute(), PlayerSnapshot.ControlResistance);
	// Current values are applied last so AttributeSet clamps them against the restored maxima.
	AbilitySystem->SetNumericAttributeBase(UAPAttributeSet::GetHealthAttribute(), PlayerSnapshot.Health);
	AbilitySystem->SetNumericAttributeBase(UAPAttributeSet::GetManaAttribute(), PlayerSnapshot.Mana);
	PlayerState->SetPersistentProgress(PlayerSnapshot.Gold, PlayerSnapshot.UnspentStatPoints, PlayerSnapshot.SkillPoints);

	if (UAPInventoryComponent* Inventory = PlayerState->GetInventory())
		Inventory->RestoreAllSlots(PlayerSnapshot.EquipmentInventory, PlayerSnapshot.ConsumableInventory, PlayerSnapshot.MaterialInventory, PlayerSnapshot.QuestInventory, PlayerSnapshot.MiscellaneousInventory);
	if (UAPEquipmentComponent* Equipment = PlayerState->GetEquipment())
		Equipment->RestoreAllEquippedItems(PlayerSnapshot.Weapon, PlayerSnapshot.Head, PlayerSnapshot.UpperBody, PlayerSnapshot.LowerBody, PlayerSnapshot.Shoes, PlayerSnapshot.Accessories);

	bRestorePending = false;
}

void UAPGameInstance::ClearPendingPlayerState()
{
	PlayerSnapshot = FAPPlayerRuntimeSnapshot();
	bRestorePending = false;
}
