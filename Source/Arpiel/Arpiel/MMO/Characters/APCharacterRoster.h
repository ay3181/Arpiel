#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameFramework/SaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "APCharacterRoster.generated.h"

USTRUCT(BlueprintType)
struct ARPIEL_API FAPCharacterSlot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Character") bool bOccupied = false;
	UPROPERTY(BlueprintReadOnly, Category = "Character") FString FamilyName;
	UPROPERTY(BlueprintReadOnly, Category = "Character") FString GivenName;
	UPROPERTY(BlueprintReadOnly, Category = "Character") FDataTableRowHandle CharacterRow;
};

UCLASS()
class ARPIEL_API UAPCharacterRosterSaveGame : public USaveGame
{
	GENERATED_BODY()
public:
	UPROPERTY() TArray<FAPCharacterSlot> Slots;
	UPROPERTY() int32 RepresentativeSlot = INDEX_NONE;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FAPCharacterRosterChanged);

/** Local lobby roster. Online progression is saved separately by the server for each slot. */
UCLASS()
class ARPIEL_API UAPCharacterRoster : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static constexpr int32 SlotCount = 6;

	UPROPERTY(BlueprintAssignable, Category = "Character") FAPCharacterRosterChanged OnRosterChanged;

	UFUNCTION(BlueprintCallable, Category = "Character") TArray<FAPCharacterSlot> GetSlots();
	UFUNCTION(BlueprintCallable, Category = "Character") bool GetSlot(int32 Index, FAPCharacterSlot& OutSlot);
	UFUNCTION(BlueprintCallable, Category = "Character") bool CreateCharacter(int32 Index, FDataTableRowHandle CharacterRow, const FString& FamilyName, const FString& GivenName, FText& OutError);
	/** Checks both name parts together against this account's saved character slots. */
	UFUNCTION(BlueprintCallable, Category = "Character") bool CheckNameAvailable(const FString& FamilyName, const FString& GivenName, FText& OutMessage);
	UFUNCTION(BlueprintCallable, Category = "Character") bool SelectCharacter(int32 Index);
	UFUNCTION(BlueprintCallable, Category = "Character") bool DeleteCharacter(int32 Index);
	UFUNCTION(BlueprintPure, Category = "Character") int32 GetSelectedSlot() const { return SelectedSlot; }
	UFUNCTION(BlueprintCallable, Category = "Character") int32 GetRepresentativeSlot();
	UFUNCTION(BlueprintCallable, Category = "Character") bool SetRepresentativeSlot(int32 Index);

private:
	void LoadForCurrentAccount();
	FString MakeRosterSaveSlot(const FString& AccountId) const;

	UPROPERTY(Transient) TArray<FAPCharacterSlot> Slots;
	FString LoadedAccountId;
	int32 SelectedSlot = INDEX_NONE;
	int32 RepresentativeSlot = INDEX_NONE;
};
