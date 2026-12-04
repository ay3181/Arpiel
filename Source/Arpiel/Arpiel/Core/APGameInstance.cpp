#include "Arpiel/Core/APGameInstance.h"

#include "AbilitySystemComponent.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Gameplay/APAttributeSet.h"
#include "Arpiel/Item/APEquipmentComponent.h"
#include "Arpiel/Item/APQuickslotComponent.h"
#include "Arpiel/Gameplay/APSkillQuickslotComponent.h"
#include "Arpiel/Item/APInventoryComponent.h"
#include "Arpiel/Item/APItemDataAsset.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CoreDelegates.h"
#include "UObject/ConstructorHelpers.h"
#include "Arpiel/MMO/Core/APMMOLibrary.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProcess.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/SecureHash.h"

namespace APPlayerName
{
	const FString DefaultFamilyName(TEXT("타마데"));
	const FString DefaultGivenName(TEXT("치요"));
}

UAPGameInstance::UAPGameInstance()
{
	// Used when a map is played directly (PIE) without going through character selection.
	static ConstructorHelpers::FObjectFinder<UDataTable> CharacterTable(TEXT("/Game/Arpiel/DataTable/Character/DT_PlayerCharacterDefaults"));
	if (CharacterTable.Succeeded())
	{
		DefaultPlayerCharacterData.DataTable = CharacterTable.Object;
		DefaultPlayerCharacterData.RowName = TEXT("Chiyo");
	}
}

void UAPGameInstance::Init()
{
	Super::Init();
	// If the default row was renamed or removed in the table, fall back to the first row
	// so directly-played maps still get a valid character (mesh, class, story table).
	if (const UDataTable* DefaultTable = DefaultPlayerCharacterData.DataTable.Get())
	{
		if (!DefaultTable->GetRowMap().Contains(DefaultPlayerCharacterData.RowName))
		{
			const TArray<FName> RowNames = DefaultTable->GetRowNames();
			if (!RowNames.IsEmpty())
			{
				UE_LOG(LogTemp, Warning, TEXT("Default character row '%s' is missing from %s. Using '%s' instead."),
					*DefaultPlayerCharacterData.RowName.ToString(), *DefaultTable->GetName(), *RowNames[0].ToString());
				DefaultPlayerCharacterData.RowName = RowNames[0];
			}
		}
	}
	if (!SelectedPlayerCharacterData.DataTable && DefaultPlayerCharacterData.DataTable)
	{
		SelectedPlayerCharacterData = DefaultPlayerCharacterData;
	}
	PreLoadMapHandle = FCoreUObjectDelegates::PreLoadMap.AddUObject(this, &UAPGameInstance::HandlePreLoadMap);
}

void UAPGameInstance::Shutdown()
{
	if (PreLoadMapHandle.IsValid()) FCoreUObjectDelegates::PreLoadMap.Remove(PreLoadMapHandle);
	Super::Shutdown();
}

void UAPGameInstance::SetPlayerName(const FString& InFamilyName, const FString& InGivenName)
{
	PlayerFamilyName = InFamilyName.TrimStartAndEnd();
	PlayerGivenName = InGivenName.TrimStartAndEnd();
	if (PlayerFamilyName.IsEmpty()) PlayerFamilyName = APPlayerName::DefaultFamilyName;
	if (PlayerGivenName.IsEmpty()) PlayerGivenName = APPlayerName::DefaultGivenName;
	OnPlayerProfileChanged.Broadcast();
}

FText UAPGameInstance::GetPlayerFamilyName() const
{
	return FText::FromString(PlayerFamilyName);
}

FText UAPGameInstance::GetPlayerGivenName() const
{
	return FText::FromString(PlayerGivenName);
}

FText UAPGameInstance::GetPlayerFullName() const
{
	FFormatNamedArguments Arguments;
	Arguments.Add(TEXT("FamilyName"), GetPlayerFamilyName());
	Arguments.Add(TEXT("GivenName"), GetPlayerGivenName());
	return FText::Format(NSLOCTEXT("PlayerName", "FullName", "{FamilyName} {GivenName}"), Arguments);
}

void UAPGameInstance::SetPlayerGuildName(const FString& InGuildName)
{
	PlayerGuildName = InGuildName.TrimStartAndEnd();
	if (PlayerGuildName.IsEmpty()) PlayerGuildName = TEXT("무소속");
	OnPlayerProfileChanged.Broadcast();
}

FText UAPGameInstance::GetPlayerGuildName() const
{
	return FText::FromString(PlayerGuildName);
}

void UAPGameInstance::SetSelectedPlayerCharacterData(FDataTableRowHandle InCharacterData)
{
	SelectedPlayerCharacterData = InCharacterData;
	OnPlayerProfileChanged.Broadcast();
}

bool UAPGameInstance::GetSelectedPlayerCharacterData(FPlayerCharacterDataRow& OutCharacterData) const
{
	if (const FPlayerCharacterDataRow* CharacterData = SelectedPlayerCharacterData.GetRow<FPlayerCharacterDataRow>(TEXT("UAPGameInstance::GetSelectedPlayerCharacterData")))
	{
		OutCharacterData = *CharacterData;
		return true;
	}
	return false;
}

UTexture2D* UAPGameInstance::GetPlayerPortrait() const
{
	FPlayerCharacterDataRow CharacterData;
	return GetSelectedPlayerCharacterData(CharacterData) ? CharacterData.Portrait.LoadSynchronous() : nullptr;
}

FText UAPGameInstance::FormatPlayerNameTokens(const UObject* WorldContextObject, const FText& TemplateText)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	const UAPGameInstance* GameInstance = World ? World->GetGameInstance<UAPGameInstance>() : nullptr;
	const FText FamilyName = GameInstance ? GameInstance->GetPlayerFamilyName() : FText::FromString(APPlayerName::DefaultFamilyName);
	const FText GivenName = GameInstance ? GameInstance->GetPlayerGivenName() : FText::FromString(APPlayerName::DefaultGivenName);
	FFormatNamedArguments FullNameArguments;
	FullNameArguments.Add(TEXT("FamilyName"), FamilyName);
	FullNameArguments.Add(TEXT("GivenName"), GivenName);
	const FText FullName = GameInstance ? GameInstance->GetPlayerFullName() : FText::Format(NSLOCTEXT("PlayerName", "FallbackFullName", "{FamilyName} {GivenName}"), FullNameArguments);

	FFormatNamedArguments Arguments;
	Arguments.Add(TEXT("PlayerFamilyName"), FamilyName);
	Arguments.Add(TEXT("PlayerGivenName"), GivenName);
	Arguments.Add(TEXT("PlayerFullName"), FullName);
	Arguments.Add(TEXT("UserName"), FullName);
	return FText::Format(TemplateText, Arguments);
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
	PlayerSnapshot.CharacterClass = PlayerState->GetCharacterClass();

	if (const UAPInventoryComponent* Inventory = PlayerState->GetInventory())
		Inventory->GetAllSlots(PlayerSnapshot.EquipmentInventory, PlayerSnapshot.ConsumableInventory, PlayerSnapshot.MaterialInventory, PlayerSnapshot.GrowthInventory, PlayerSnapshot.QuestInventory, PlayerSnapshot.MiscellaneousInventory);
	if (const UAPEquipmentComponent* Equipment = PlayerState->GetEquipment())
		Equipment->GetAllEquippedItems(PlayerSnapshot.Weapon, PlayerSnapshot.Head, PlayerSnapshot.UpperBody, PlayerSnapshot.LowerBody, PlayerSnapshot.Shoes, PlayerSnapshot.Accessories);
	if (const UAPQuickslotComponent* Quickslots = PlayerState->GetQuickslots())
		Quickslots->GetAssignedItems(PlayerSnapshot.QuickslotItems);
	if (const UAPSkillQuickslotComponent* SkillQuickslots = PlayerState->GetSkillQuickslots())
		SkillQuickslots->GetAssignedSkills(PlayerSnapshot.SkillQuickslotSkills, PlayerSnapshot.UltimateSkill);
	PlayerSnapshot.UltimateGauge = PlayerState->GetUltimateGauge();
	PlayerState->GetDailyEntries(PlayerSnapshot.DailyDayKey, PlayerSnapshot.DailyEntries);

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
	PlayerState->SetCharacterClass(PlayerSnapshot.CharacterClass);

	if (UAPInventoryComponent* Inventory = PlayerState->GetInventory())
		Inventory->RestoreAllSlots(PlayerSnapshot.EquipmentInventory, PlayerSnapshot.ConsumableInventory, PlayerSnapshot.MaterialInventory, PlayerSnapshot.GrowthInventory, PlayerSnapshot.QuestInventory, PlayerSnapshot.MiscellaneousInventory);
	if (UAPEquipmentComponent* Equipment = PlayerState->GetEquipment())
		Equipment->RestoreAllEquippedItems(PlayerSnapshot.Weapon, PlayerSnapshot.Head, PlayerSnapshot.UpperBody, PlayerSnapshot.LowerBody, PlayerSnapshot.Shoes, PlayerSnapshot.Accessories);
	if (UAPQuickslotComponent* Quickslots = PlayerState->GetQuickslots())
		Quickslots->RestoreAssignedItems(PlayerSnapshot.QuickslotItems);
	if (UAPSkillQuickslotComponent* SkillQuickslots = PlayerState->GetSkillQuickslots())
		SkillQuickslots->RestoreAssignedSkills(PlayerSnapshot.SkillQuickslotSkills, PlayerSnapshot.UltimateSkill);
	PlayerState->AddUltimateGauge(PlayerSnapshot.UltimateGauge);
	PlayerState->SetDailyEntries(PlayerSnapshot.DailyDayKey, PlayerSnapshot.DailyEntries);

	bRestorePending = false;
}

void UAPGameInstance::ClearPendingPlayerState()
{
	PlayerSnapshot = FAPPlayerRuntimeSnapshot();
	bRestorePending = false;
}

UAPItemDataAsset* UAPGameInstance::ResolveItemDataTableRow(const FDataTableRowHandle& ItemRow)
{
	const UDataTable* Table = ItemRow.DataTable;
	if (!Table || ItemRow.RowName.IsNone()) return nullptr;

	const FString CacheKey = FString::Printf(TEXT("%s|%s"), *Table->GetPathName(), *ItemRow.RowName.ToString());
	if (const TObjectPtr<UAPItemDataAsset>* Existing = RuntimeTableItems.Find(CacheKey)) return Existing->Get();

	EAPItemCategory Category = EAPItemCategory::Miscellaneous;
	if (Table->GetRowStruct() == FAPConsumableItemRow::StaticStruct())
	{
		if (!Table->FindRow<FAPConsumableItemRow>(ItemRow.RowName, TEXT("UAPGameInstance::ResolveItemDataTableRow"), false)) return nullptr;
		Category = EAPItemCategory::Consumable;
	}
	else if (Table->GetRowStruct() == FAPEquipmentItemRow::StaticStruct())
	{
		if (!Table->FindRow<FAPEquipmentItemRow>(ItemRow.RowName, TEXT("UAPGameInstance::ResolveItemDataTableRow"), false)) return nullptr;
		Category = EAPItemCategory::Equipment;
	}
	else
	{
		return nullptr;
	}

	UAPItemDataAsset* RuntimeItem = NewObject<UAPItemDataAsset>(this, NAME_None, RF_Transient);
	RuntimeItem->Category = Category;
	if (Category == EAPItemCategory::Consumable) RuntimeItem->ConsumableRow = ItemRow; else RuntimeItem->EquipmentRow = ItemRow;
	RuntimeTableItems.Add(CacheKey, RuntimeItem);
	return RuntimeItem;
}

// ------------------------------------------------------------------ online

FString UAPGameInstance::GetAccountId() const
{
	if (!AccountId.IsEmpty()) return AccountId;
	// Stable per machine/user until a real login exists. Several PIE clients on one PC get different ids from PlayerName instead.
	FString Fallback = FString::Printf(TEXT("%s_%s"), FPlatformProcess::ComputerName(), FPlatformProcess::UserName());
	if (const UWorld* World = GetWorld(); World && World->WorldType == EWorldType::PIE)
	{
		Fallback += FString::Printf(TEXT("_PIE%d"), GetWorldContext() ? GetWorldContext()->PIEInstance : 0);
	}
	return Fallback;
}

void UAPGameInstance::SetAccountId(const FString& InAccountId)
{
	AccountId = InAccountId.TrimStartAndEnd().Left(64);
	SelectedCharacterSlot = INDEX_NONE;
}

FString UAPGameInstance::GetActiveCharacterAccountId() const
{
	const FString BaseId = GetAccountId();
	if (SelectedCharacterSlot == INDEX_NONE) return BaseId;
	const FString SlotBaseId = BaseId.Len() <= 60
		? BaseId
		: BaseId.Left(50) + TEXT("_") + FMD5::HashAnsiString(*BaseId).Left(8);
	return FString::Printf(TEXT("%s_C%d"), *SlotBaseId, SelectedCharacterSlot);
}

UDataTable* UAPGameInstance::GetCharacterTable() const
{
	return SelectedPlayerCharacterData.DataTable ? const_cast<UDataTable*>(SelectedPlayerCharacterData.DataTable.Get()) : const_cast<UDataTable*>(DefaultPlayerCharacterData.DataTable.Get());
}

FString UAPGameInstance::BuildLoginOptions() const
{
	return FString::Printf(TEXT("?Account=%s?Family=%s?Given=%s?Char=%s"),
		*UAPMMOLibrary::EncodeOption(GetActiveCharacterAccountId()),
		*UAPMMOLibrary::EncodeOption(PlayerFamilyName),
		*UAPMMOLibrary::EncodeOption(PlayerGivenName),
		*SelectedPlayerCharacterData.RowName.ToString());
}

void UAPGameInstance::HostListenServer(FName MapName)
{
	if (MapName.IsNone()) return;
	ClearPendingPlayerState();
	UGameplayStatics::OpenLevel(this, MapName, true, TEXT("listen") + BuildLoginOptions());
}

void UAPGameInstance::JoinServer(const FString& Address)
{
	APlayerController* Controller = GetFirstLocalPlayerController();
	const FString Trimmed = Address.TrimStartAndEnd();
	if (!Controller || Trimmed.IsEmpty()) return;
	ClearPendingPlayerState();
	Controller->ClientTravel(Trimmed + BuildLoginOptions(), TRAVEL_Absolute);
}

void UAPGameInstance::ReturnToOfflineMap(FName MapName)
{
	if (MapName.IsNone()) return;
	ClearPendingPlayerState();
	UGameplayStatics::OpenLevel(this, MapName, true);
}
