#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Arpiel/UI/Story/APStoryDialogueWidget.h"
#include "APStoryDialogueData.generated.h"

class UTexture2D;

/** One character's body, face-expression assets, and face placement data. */
USTRUCT(BlueprintType)
struct FAPStoryCharacterRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Character")
	FText DisplayName;

	/** Authored facing direction: Left or Right. Right-facing characters are mirrored when placed in the NPC slot. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Character")
	FName DefaultSide;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Character")
	TSoftObjectPtr<UTexture2D> BodyTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Character|Face")
	float FaceOffsetX = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Character|Face")
	float FaceOffsetY = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Character|Face")
	float FaceScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Character|Face")
	FName DefaultExpressionId = TEXT("Normal");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Character|Face")
	TSoftObjectPtr<UTexture2D> FaceNormal;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Character|Face")
	TSoftObjectPtr<UTexture2D> FaceHappy;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Character|Face")
	TSoftObjectPtr<UTexture2D> FaceAngry;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Character|Face")
	TSoftObjectPtr<UTexture2D> FaceSad;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Character|Face")
	TSoftObjectPtr<UTexture2D> FaceJoy;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Character|Face")
	TSoftObjectPtr<UTexture2D> FaceSurprise;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Character|Face")
	TSoftObjectPtr<UTexture2D> FaceExtra;
};

/** A single imported dialogue row. Blank state columns intentionally mean "keep the prior value". */
USTRUCT(BlueprintType)
struct FAPStoryDialogueRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue")
	FName SceneId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue")
	int32 Order = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue|State")
	FText LocationLabel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue|State")
	FName NpcCharacterId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue|State")
	FName NpcExpressionId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue|State")
	FName PlayerExpressionId;

	/** Blank keeps the prior speaker. Use NPC or Player to select the current character on that side. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue|State")
	FName SpeakerId;

	/** Blank defaults to Default. Valid values: Default, Shout. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue|Presentation")
	FName BubbleType;

	/** Blank derives Left/Right from SpeakerId. Valid overrides: Left, Right, Both, None. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue|Presentation")
	FName TailMode;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue", meta = (MultiLine = "true"))
	FText DialogueText;

	/** Accepted after the player confirms this line by advancing the story. Leave blank on ordinary rows. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue|Quest")
	FName QuestIdToAcceptOnConfirm;

	/** Optional explicit destination after this line. Blank continues to the next Order. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue|Branching")
	FName NextRow;

	/** Up to three player choices. A choice is shown only when both its text and target row are set. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue|Branching")
	FText Choice1Text;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue|Branching")
	FName Choice1NextRow;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue|Branching")
	FText Choice2Text;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue|Branching")
	FName Choice2NextRow;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue|Branching")
	FText Choice3Text;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue|Branching")
	FName Choice3NextRow;
};

/** State retained by the story controller while it walks dialogue rows. */
USTRUCT(BlueprintType)
struct FAPStoryDialogueRuntimeState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Story Dialogue")
	FName PlayerCharacterId = TEXT("Player");

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Story Dialogue")
	FText CurrentLocationLabel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Story Dialogue")
	FName CurrentNpcCharacterId;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Story Dialogue")
	FName CurrentNpcExpressionId;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Story Dialogue")
	FName CurrentPlayerExpressionId;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Story Dialogue")
	FName CurrentSpeakerId;
};

/** Converts sparse Data Table rows into complete view data for UAPStoryDialogueWidget. */
UCLASS()
class ARPIEL_API UAPStoryDialogueDataLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Applies a sparse row to InOutState. Blank state values keep their previous values. */
	UFUNCTION(BlueprintCallable, Category = "Story Dialogue", meta = (DisplayName = "Resolve Story Dialogue Row", WorldContext = "WorldContextObject", DefaultToSelf = "WorldContextObject"))
	static bool ResolveDialogueRow(UObject* WorldContextObject, const FAPStoryDialogueRow& DialogueRow, const UDataTable* CharacterTable, UPARAM(ref) FAPStoryDialogueRuntimeState& InOutState, FAPStoryDialogueViewData& OutViewData);

	UFUNCTION(BlueprintCallable, Category = "Story Dialogue")
	static void ResetDialogueState(FName PlayerCharacterId, FAPStoryDialogueRuntimeState& OutState);

private:
	static const FAPStoryCharacterRow* FindCharacterRow(const UDataTable* CharacterTable, FName CharacterId);
	static UTexture2D* LoadFaceTexture(const FAPStoryCharacterRow& CharacterRow, FName ExpressionId);
	static EAPStoryBubbleType ResolveBubbleType(FName BubbleType);
	static EAPStoryTailMode ResolveTailMode(FName TailMode, FName SpeakerId, FName PlayerCharacterId);
};
