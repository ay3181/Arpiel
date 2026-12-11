// Quest log of one player. Lives on AAPPlayerState (server authoritative, replicated to the owner).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Arpiel/MMO/Progression/APQuestTypes.h"
#include "APQuestComponent.generated.h"

class AAPPlayerState;
class AEnemyBase;
class APNPCBase;
class UDataTable;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FAPOnQuestLogChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAPOnQuestCompleted, FName, QuestId);

UCLASS(ClassGroup = (MMO), BlueprintType, meta = (BlueprintSpawnableComponent))
class ARPIEL_API UAPQuestComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAPQuestComponent();
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// ---- Queries (client & server) ----
	UFUNCTION(BlueprintPure, Category = "Quest") bool GetQuestData(FName QuestId, FAPQuestRow& OutQuest) const;
	UFUNCTION(BlueprintPure, Category = "Quest") TArray<FAPQuestProgress> GetActiveQuests() const { return ActiveQuests; }
	UFUNCTION(BlueprintPure, Category = "Quest") TArray<FName> GetCompletedQuests() const { return CompletedQuests; }
	UFUNCTION(BlueprintPure, Category = "Quest") bool IsQuestActive(FName QuestId) const;
	UFUNCTION(BlueprintPure, Category = "Quest") bool IsQuestCompleted(FName QuestId) const { return CompletedQuests.Contains(QuestId); }
	UFUNCTION(BlueprintPure, Category = "Quest") bool CanAcceptQuest(FName QuestId) const;
	UFUNCTION(BlueprintPure, Category = "Quest") bool IsReadyToTurnIn(FName QuestId) const;
	/** Quests this NPC (NpcId) offers that can be accepted right now. */
	UFUNCTION(BlueprintPure, Category = "Quest") TArray<FName> GetAvailableQuestsFromNpc(FName NpcId) const;
	/** Every quest of the table that can be accepted right now (any giver). Used by the quest log "진행 가능" tab. */
	UFUNCTION(BlueprintPure, Category = "Quest") TArray<FName> GetAllAvailableQuests() const;
	/** Active quests that are complete and can be handed in at this NPC. */
	UFUNCTION(BlueprintPure, Category = "Quest") TArray<FName> GetTurnInQuestsForNpc(FName NpcId) const;
	/**
	 * Main quest that continues from CompletedQuestId (its PrerequisiteQuest) and is given by NpcId.
	 * Ignores the prerequisite itself, so it can be called before the turn-in finishes. None = no such quest.
	 */
	UFUNCTION(BlueprintPure, Category = "Quest") FName FindNextMainQuestFromNpc(FName CompletedQuestId, FName NpcId) const;
	/** "3 / 10" style progress of one objective. */
	UFUNCTION(BlueprintPure, Category = "Quest") int32 GetObjectiveProgress(FName QuestId, int32 ObjectiveIndex) const;

	// ---- Actions (client calls are forwarded to the server) ----
	/** Npc may be null for quests without a giver. */
	UFUNCTION(BlueprintCallable, Category = "Quest") void AcceptQuest(FName QuestId, APNPCBase* Npc);
	UFUNCTION(BlueprintCallable, Category = "Quest") void AbandonQuest(FName QuestId);
	UFUNCTION(BlueprintCallable, Category = "Quest") void TurnInQuest(FName QuestId, APNPCBase* Npc);
	/** Talk objectives: call when a conversation with Npc starts (the controller does this automatically). */
	UFUNCTION(BlueprintCallable, Category = "Quest") void NotifyTalkedTo(APNPCBase* Npc);

	// ---- Server hooks ----
	void NotifyEnemyKilled(const AEnemyBase* Enemy);
	/** ClearDungeon objectives: called by the instance director for each participant when a dungeon is cleared. */
	void NotifyDungeonCleared(FName DungeonId, int32 DifficultyIndex);
	void ExportProgress(TArray<FAPQuestProgress>& OutActive, TArray<FName>& OutCompleted) const;
	void ImportProgress(const TArray<FAPQuestProgress>& InActive, const TArray<FName>& InCompleted);

	UPROPERTY(BlueprintAssignable, Category = "Quest") FAPOnQuestLogChanged OnQuestLogChanged;
	/** Fired on the owning client and the server when a quest is handed in. */
	UPROPERTY(BlueprintAssignable, Category = "Quest") FAPOnQuestCompleted OnQuestCompleted;

protected:
	UFUNCTION(Server, Reliable) void ServerAcceptQuest(FName QuestId, APNPCBase* Npc);
	UFUNCTION(Server, Reliable) void ServerAbandonQuest(FName QuestId);
	UFUNCTION(Server, Reliable) void ServerTurnInQuest(FName QuestId, APNPCBase* Npc);
	UFUNCTION(Server, Reliable) void ServerNotifyTalkedTo(APNPCBase* Npc);
	UFUNCTION(Client, Reliable) void ClientQuestCompleted(FName QuestId);

private:
	UFUNCTION() void OnRep_Quests();
	void HandleInventoryChanged();
	const FAPQuestRow* FindQuest(FName QuestId) const;
	UDataTable* GetQuestTable() const;
	AAPPlayerState* GetOwningPlayerState() const;
	bool HasOwnerAuthority() const;
	bool IsNpcInRange(const APNPCBase* Npc) const;
	bool MatchesNpc(const APNPCBase* Npc, FName NpcId) const;
	/** Recomputes Collect objectives from the inventory and ready flags. Returns true when anything changed. */
	bool RefreshQuest(FAPQuestProgress& Progress);
	void MarkChanged();

	UPROPERTY(ReplicatedUsing = OnRep_Quests) TArray<FAPQuestProgress> ActiveQuests;
	UPROPERTY(ReplicatedUsing = OnRep_Quests) TArray<FName> CompletedQuests;
};
