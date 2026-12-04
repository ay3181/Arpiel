#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "APNPCDialogueData.generated.h"

/** Action performed when a player selects an NPC dialogue option. */
UENUM(BlueprintType)
enum class EAPNPCDialogueChoiceType : uint8
{
	/** Loads the quest offer dialogue identified by TargetId. */
	QuestOffer,
	/** Loads the quest report dialogue identified by TargetId. */
	QuestReport,
	/** Starts another general dialogue group identified by TargetId. */
	GeneralDialogue,
	/** Opens the interacted NPC's shop. */
	OpenShop,
	/** Opens the interacted NPC's dungeon entry. */
	OpenDungeon,
	/** Ends the current conversation. */
	EndConversation,
	/** Quest offer "수락" entry, added to the choice list when the WBP has no AcceptButton. */
	QuestAccept,
	/** Quest offer "거절" entry (sub quests only), added when the WBP has no DeclineButton. */
	QuestDecline
};

/** One selectable option on a general NPC dialogue node. */
USTRUCT(BlueprintType)
struct FAPNPCDialogueChoice
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC Dialogue")
	FText ChoiceText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC Dialogue")
	EAPNPCDialogueChoiceType ChoiceType = EAPNPCDialogueChoiceType::GeneralDialogue;

	/** Quest ID or dialogue group ID, depending on ChoiceType. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC Dialogue")
	FName TargetId;
};

/** One line in an NPC-specific general conversation. Use the Data Table row name as its node ID. */
USTRUCT(BlueprintType)
struct FAPNPCDialogueRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Group key assigned to the NPC's DialogueId. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC Dialogue|Identity")
	FName DialogueId;

	/** Sort order within DialogueId; the lowest order is the entry node. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC Dialogue|Identity")
	int32 Order = 0;

	/** Display name of the current area. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC Dialogue|Identity")
	FText RegionName;

	/** Key in the story-character table; that table supplies the NPC display name and portraits. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC Dialogue|Identity")
	FName NpcCharacterId;

	/** Optional expression override; blank uses the character row's default expression. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC Dialogue|Identity")
	FName NpcExpressionId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC Dialogue", meta = (MultiLine = "true"))
	FText DialogueText;
};
