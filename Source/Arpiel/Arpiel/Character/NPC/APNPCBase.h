#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "APNPCBase.generated.h"

class UCapsuleComponent;
class USkeletalMeshComponent;
class UAPActorNameplateComponent;

/**
 * Shared base for non-hostile characters; Blueprint children supply UI and quest logic.
 * Conversations are local to each client (several players can talk to the same NPC at once);
 * server-relevant results (quest talk objectives, shop trades) go through RPCs on the player's controller/state.
 */
UCLASS()
class ARPIEL_API APNPCBase : public AActor
{
	GENERATED_BODY()

public:
	APNPCBase();
	virtual void OnConstruction(const FTransform& Transform) override;

	UFUNCTION(BlueprintPure, Category = "NPC|Components")
	USkeletalMeshComponent* GetMesh() const { return Mesh; }

	UFUNCTION(BlueprintPure, Category = "NPC|Components")
	UCapsuleComponent* GetCapsuleComponent() const { return CapsuleComponent; }

	/** Attempts to start a conversation with this NPC. Returns true on success. */
	UFUNCTION(BlueprintCallable, Category = "NPC|Interaction")
	bool Interact(APawn* Player);

	/** Ends the active conversation. Only the player who started it may end it. */
	UFUNCTION(BlueprintCallable, Category = "NPC|Interaction")
	void EndInteraction(APawn* Player);

	UFUNCTION(BlueprintPure, Category = "NPC|Interaction")
	bool CanInteract(const APawn* Player) const;

	UFUNCTION(BlueprintPure, Category = "NPC|Interaction")
	bool IsInConversation() const { return InteractingPlayer != nullptr; }

	UFUNCTION(BlueprintPure, Category = "NPC|Interaction")
	APawn* GetInteractingPlayer() const { return InteractingPlayer; }

	UFUNCTION(BlueprintPure, Category = "NPC|Dialogue")
	FText GetInteractionPrompt() const;

	/** Quest giver / talk-objective id (FAPQuestRow::GiverNpcId, TurnInNpcId, Talk TargetId). */
	UFUNCTION(BlueprintPure, Category = "NPC|Quest")
	FName GetNpcId() const { return NpcId.IsNone() ? DialogueId : NpcId; }

	UFUNCTION(BlueprintPure, Category = "NPC|Dialogue")
	FName GetDialogueId() const { return DialogueId.IsNone() ? NpcId : DialogueId; }

	/** Dialogue group played immediately when a conversation opens. */
	UFUNCTION(BlueprintPure, Category = "NPC|Dialogue")
	FName GetInitialDialogueId() const { return InitialDialogueId; }

	/** Picks one configured general dialogue group for the Talk menu. */
	FName ChooseRandomDialogueId() const
	{
		TArray<FName> ValidDialogueIds;
		for (const FName Candidate : DialogueIds)
		{
			if (!Candidate.IsNone()) ValidDialogueIds.Add(Candidate);
		}
		return ValidDialogueIds.IsEmpty()
			? GetDialogueId()
			: ValidDialogueIds[FMath::RandHelper(ValidDialogueIds.Num())];
	}

	UFUNCTION(BlueprintPure, Category = "NPC|Dialogue")
	FText GetDisplayName() const { return DisplayName; }

	/** Fired by Interact after validation; implement this to open the dialogue UI. */
	UFUNCTION(BlueprintImplementableEvent, Category = "NPC|Dialogue")
	void OnConversationStarted(APawn* Player);

	UFUNCTION(BlueprintImplementableEvent, Category = "NPC|Dialogue")
	void OnConversationEnded(APawn* Player);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Components")
	TObjectPtr<UCapsuleComponent> CapsuleComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Components")
	TObjectPtr<USkeletalMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NPC|Components")
	TObjectPtr<UAPActorNameplateComponent> NameplateComponent;

	/** Player-facing NPC name, used by dialogue UI. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Identity")
	FText DisplayName;

	/** Stable id used by quests. Empty = DialogueId. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Quest")
	FName NpcId;

	/** Dialogue-table/asset key consumed by the project's dialogue UI. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Dialogue")
	FName DialogueId;

	/** General dialogue groups randomly offered by the Talk choice. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Dialogue")
	TArray<FName> DialogueIds;

	/** Optional opening line group played before the interaction menu. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Dialogue")
	FName InitialDialogueId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Interaction")
	FText InteractionPrompt = NSLOCTEXT("NPC", "TalkPrompt", "Talk");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Interaction")
	bool bInteractionEnabled = true;

	/** Maximum 2D distance at which a player can start a conversation. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Interaction", meta = (ClampMin = "0.0"))
	float InteractionRange = 250.0f;

	/** Rotate toward the player when a conversation starts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Interaction")
	bool bFaceInteractingPlayer = true;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "NPC|Interaction")
	TObjectPtr<APawn> InteractingPlayer;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void FacePlayer(const APawn* Player);
};
