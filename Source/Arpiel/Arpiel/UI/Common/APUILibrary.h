// Small Blueprint helpers shared by the UI (character table images, item icons, text formats).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Arpiel/Character/Player/PlayerCharacterData.h"
#include "Arpiel/MMO/Persistence/APSaveTypes.h"
#include "APUILibrary.generated.h"

class UTexture2D;
class UImage;
class UWidget;

UCLASS()
class ARPIEL_API UAPUILibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Read-only authoring helper: the Blueprint template tree, without instantiating gameplay widgets. */
	UFUNCTION(BlueprintCallable, Category = "UI|Authoring")
	static TArray<UWidget*> GetDesignerWidgets(UObject* BlueprintAsset);
	/** Updates a level actor tagged CharacterPreview; never changes the gameplay pawn. */
	UFUNCTION(BlueprintCallable, Category = "UI|Character", meta = (WorldContext = "WorldContextObject"))
	static bool ApplyCharacterPreview(const UObject* WorldContextObject, const FDataTableRowHandle& CharacterRow, FName ActorTag);
	/** Applies the row's title AnimBP and the montage for the current title screen. */
	UFUNCTION(BlueprintCallable, Category = "UI|Character", meta = (WorldContext = "WorldContextObject"))
	static bool ApplyCharacterTitlePreview(const UObject* WorldContextObject, const FDataTableRowHandle& CharacterRow, FName ActorTag, bool bCreationPreview);
	/** Stops the preview animation and clears the tagged actor's skeletal mesh. */
	UFUNCTION(BlueprintCallable, Category = "UI|Character", meta = (WorldContext = "WorldContextObject"))
	static bool ClearCharacterPreview(const UObject* WorldContextObject, FName ActorTag);
	UFUNCTION(BlueprintPure, Category = "UI|Character")
	static bool GetCharacterDataFromRow(const FDataTableRowHandle& CharacterRow, FPlayerCharacterDataRow& OutData);

	/** Class weapon icon (FPlayerCharacterDataRow::WeaponIcon). */
	UFUNCTION(BlueprintPure, Category = "UI|Character")
	static UTexture2D* GetWeaponIcon(const FDataTableRowHandle& CharacterRow);

	/** Head shot, falls back to Portrait. */
	UFUNCTION(BlueprintPure, Category = "UI|Character")
	static UTexture2D* GetHeadPortrait(const FDataTableRowHandle& CharacterRow);

	/** ID photo, falls back to Portrait. */
	UFUNCTION(BlueprintPure, Category = "UI|Character")
	static UTexture2D* GetCertificatePhoto(const FDataTableRowHandle& CharacterRow);

	UFUNCTION(BlueprintPure, Category = "UI|Character")
	static UTexture2D* GetUltimateGaugeImage(const FDataTableRowHandle& CharacterRow);

	UFUNCTION(BlueprintPure, Category = "UI|Character")
	static FText GetClassDisplayName(const FDataTableRowHandle& CharacterRow);

	/** Icon of a consumable / equipment DataTable row. */
	UFUNCTION(BlueprintPure, Category = "UI|Item", meta = (WorldContext = "WorldContextObject"))
	static UTexture2D* GetItemRowIcon(const UObject* WorldContextObject, const FDataTableRowHandle& ItemRow);

	UFUNCTION(BlueprintPure, Category = "UI|Item", meta = (WorldContext = "WorldContextObject"))
	static FText GetItemRowName(const UObject* WorldContextObject, const FDataTableRowHandle& ItemRow);

	/** "LV.12" */
	UFUNCTION(BlueprintPure, Category = "UI|Format")
	static FText FormatLevel(int32 Level);

	/** "길드 마스터" / "부길드장" / "길드원" */
	UFUNCTION(BlueprintPure, Category = "UI|Format")
	static FText GetGuildRankText(EAPGuildRank Rank);

	/** Sets the image (collapsed when Texture is null). */
	UFUNCTION(BlueprintCallable, Category = "UI")
	static void SetImageTexture(UImage* Image, UTexture2D* Texture, bool bCollapseWhenEmpty = true);
};
