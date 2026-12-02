#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Arpiel/Character/Player/PlayerCharacterData.h"
#include "Arpiel/Item/APItemTypes.h"
#include "Arpiel/MMO/Dungeon/APDungeonTypes.h"
#include "APGameInstance.generated.h"

class AAPPlayerState;
class UAPItemDataAsset;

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
	UPROPERTY() EAPCharacterClass CharacterClass = EAPCharacterClass::None;

	UPROPERTY() TArray<FAPItemSlot> EquipmentInventory;
	/** Registered quickslot items (item references, not inventory slot indices). */
	UPROPERTY() TArray<TObjectPtr<UAPItemDataAsset>> QuickslotItems;
	UPROPERTY() TArray<FName> SkillQuickslotSkills;
	UPROPERTY() FName UltimateSkill;
	UPROPERTY() float UltimateGauge = 0.0f;
	UPROPERTY() FString DailyDayKey;
	UPROPERTY() TArray<FAPDailyEntryCount> DailyEntries;
	UPROPERTY() TArray<FAPItemSlot> ConsumableInventory;
	UPROPERTY() TArray<FAPItemSlot> MaterialInventory;
	UPROPERTY() TArray<FAPItemSlot> GrowthInventory;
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
	DECLARE_MULTICAST_DELEGATE(FOnPlayerProfileChanged);

	UAPGameInstance();

	virtual void Init() override;
	virtual void Shutdown() override;

	/** Stores the player name chosen during character creation. Empty values fall back to 타마데 치유. */
	UFUNCTION(BlueprintCallable, Category = "Player|Name") void SetPlayerName(const FString& InFamilyName, const FString& InGivenName);
	UFUNCTION(BlueprintPure, Category = "Player|Name") FText GetPlayerFamilyName() const;
	UFUNCTION(BlueprintPure, Category = "Player|Name") FText GetPlayerGivenName() const;
	UFUNCTION(BlueprintPure, Category = "Player|Name") FText GetPlayerFullName() const;

	/** Guild/club is session-persistent now and can later be replaced by replicated guild data. */
	UFUNCTION(BlueprintCallable, Category = "Player|Guild") void SetPlayerGuildName(const FString& InGuildName);
	UFUNCTION(BlueprintPure, Category = "Player|Guild") FText GetPlayerGuildName() const;

	/** Stores the row selected at character creation; its portrait is used by the character window. */
	UFUNCTION(BlueprintCallable, Category = "Player|Character") void SetSelectedPlayerCharacterData(FDataTableRowHandle InCharacterData);
	UFUNCTION(BlueprintPure, Category = "Player|Character") bool GetSelectedPlayerCharacterData(FPlayerCharacterDataRow& OutCharacterData) const;
	UFUNCTION(BlueprintPure, Category = "Player|Character") UTexture2D* GetPlayerPortrait() const;

	FOnPlayerProfileChanged OnPlayerProfileChanged;

	// ---- Online ----
	/** Login id sent to servers (save key). Defaults to "<machine>_<user>"; set it from a login screen. */
	UFUNCTION(BlueprintPure, Category = "Online") FString GetAccountId() const;
	UFUNCTION(BlueprintCallable, Category = "Online") void SetAccountId(const FString& InAccountId);
	/** A roster slot gets a separate server save while keeping the login account unchanged. */
	UFUNCTION(BlueprintPure, Category = "Online") FString GetActiveCharacterAccountId() const;
	UFUNCTION(BlueprintPure, Category = "Player|Character") int32 GetSelectedCharacterSlot() const { return SelectedCharacterSlot; }
	void SetSelectedCharacterSlot(int32 InSlot) { SelectedCharacterSlot = InSlot; }
	/** Row name of the selected character (sent to the server on join). */
	UFUNCTION(BlueprintPure, Category = "Online") FName GetSelectedCharacterRowName() const { return SelectedPlayerCharacterData.RowName; }
	/** Character DataTable the server resolves "Char=" options against. */
	UDataTable* GetCharacterTable() const;
	/** "?Account=..?Family=..?Given=..?Char=.." built from this profile. */
	UFUNCTION(BlueprintPure, Category = "Online") FString BuildLoginOptions() const;
	/** Opens MapName as a listen server (other players can join this PC). */
	UFUNCTION(BlueprintCallable, Category = "Online") void HostListenServer(FName MapName);
	/** Connects to "ip[:port]" (default port 7777) with this profile. */
	UFUNCTION(BlueprintCallable, Category = "Online") void JoinServer(const FString& Address);
	/** Leaves the current server and opens MapName offline (e.g. title screen). */
	UFUNCTION(BlueprintCallable, Category = "Online") void ReturnToOfflineMap(FName MapName);

	/** Replaces {PlayerFamilyName}, {PlayerGivenName}, {PlayerFullName}, and legacy {UserName} in dialogue text. */
	static FText FormatPlayerNameTokens(const UObject* WorldContextObject, const FText& TemplateText);

	/** Can also be called before any custom map transition initiated from Blueprint. */
	UFUNCTION(BlueprintCallable, Category = "RPG|Persistence") void CaptureActivePlayerState();
	UFUNCTION(BlueprintCallable, Category = "RPG|Persistence") void ClearPendingPlayerState();
	UFUNCTION(BlueprintPure, Category = "RPG|Persistence") bool HasPendingPlayerState() const { return bRestorePending; }

	void RestorePlayerStateIfPending(AAPPlayerState* PlayerState);

	/**
	 * Returns the single runtime item definition for a consumable/equipment DataTable row.
	 * Owned by the GameInstance so the same row keeps the same object across map transitions
	 * (items stack together, quickslots count them) and no item keeps an old world alive.
	 */
	UAPItemDataAsset* ResolveItemDataTableRow(const FDataTableRowHandle& ItemRow);

private:
	UPROPERTY(Transient) FString PlayerFamilyName = TEXT("타마데");
	UPROPERTY(Transient) FString PlayerGivenName = TEXT("치유");
	UPROPERTY(Transient) FString PlayerGuildName = TEXT("무소속");
	UPROPERTY(Transient) FString AccountId;
	UPROPERTY(Transient) int32 SelectedCharacterSlot = INDEX_NONE;
	/** Used until character creation selects a row at runtime. */
	UPROPERTY(EditDefaultsOnly, Category = "Player|Character") FDataTableRowHandle DefaultPlayerCharacterData;
	UPROPERTY(Transient) FDataTableRowHandle SelectedPlayerCharacterData;
	UPROPERTY(Transient) FAPPlayerRuntimeSnapshot PlayerSnapshot;
	bool bRestorePending = false;
	/** "TablePath|RowName" -> runtime item definition. Lives for the whole game session. */
	UPROPERTY(Transient) TMap<FString, TObjectPtr<UAPItemDataAsset>> RuntimeTableItems;
	FDelegateHandle PreLoadMapHandle;

	void HandlePreLoadMap(const FString& MapName);
	void CapturePlayerState(const AAPPlayerState* PlayerState);
};
