#include "Arpiel/MMO/Progression/APQuestComponent.h"

#include "Arpiel/Character/Enemy/EnemyBase.h"
#include "Arpiel/Character/NPC/APNPCBase.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Core/APMMOSettings.h"
#include "Arpiel/Item/APInventoryComponent.h"
#include "Arpiel/Item/APItemDataAsset.h"
#include "Arpiel/MMO/Core/APMMOLibrary.h"
#include "Engine/DataTable.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"

UAPQuestComponent::UAPQuestComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UAPQuestComponent::BeginPlay()
{
	Super::BeginPlay();
	if (HasOwnerAuthority())
	{
		if (UAPInventoryComponent* Inventory = GetOwner()->FindComponentByClass<UAPInventoryComponent>())
		{
			Inventory->OnInventoryChanged.AddUObject(this, &ThisClass::HandleInventoryChanged);
		}
	}
}

void UAPQuestComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UAPQuestComponent, ActiveQuests, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UAPQuestComponent, CompletedQuests, COND_OwnerOnly);
}

bool UAPQuestComponent::HasOwnerAuthority() const { const AActor* Owner = GetOwner(); return Owner && Owner->HasAuthority(); }
AAPPlayerState* UAPQuestComponent::GetOwningPlayerState() const { return Cast<AAPPlayerState>(GetOwner()); }
void UAPQuestComponent::OnRep_Quests() { OnQuestLogChanged.Broadcast(); }
void UAPQuestComponent::MarkChanged() { OnQuestLogChanged.Broadcast(); }

UDataTable* UAPQuestComponent::GetQuestTable() const
{
	const TSoftObjectPtr<UDataTable>& Table = GetDefault<UAPMMOSettings>()->QuestTable;
	return Table.IsNull() ? nullptr : Table.LoadSynchronous();
}

const FAPQuestRow* UAPQuestComponent::FindQuest(FName QuestId) const
{
	const UDataTable* Table = GetQuestTable();
	return Table && !QuestId.IsNone() ? Table->FindRow<FAPQuestRow>(QuestId, TEXT("UAPQuestComponent::FindQuest"), false) : nullptr;
}

bool UAPQuestComponent::GetQuestData(FName QuestId, FAPQuestRow& OutQuest) const
{
	if (const FAPQuestRow* Quest = FindQuest(QuestId)) { OutQuest = *Quest; return true; }
	return false;
}

bool UAPQuestComponent::IsQuestActive(FName QuestId) const
{
	return ActiveQuests.ContainsByPredicate([QuestId](const FAPQuestProgress& Progress) { return Progress.QuestId == QuestId; });
}

bool UAPQuestComponent::IsReadyToTurnIn(FName QuestId) const
{
	const FAPQuestProgress* Progress = ActiveQuests.FindByPredicate([QuestId](const FAPQuestProgress& P) { return P.QuestId == QuestId; });
	return Progress && Progress->bReadyToTurnIn;
}

int32 UAPQuestComponent::GetObjectiveProgress(FName QuestId, int32 ObjectiveIndex) const
{
	const FAPQuestProgress* Progress = ActiveQuests.FindByPredicate([QuestId](const FAPQuestProgress& P) { return P.QuestId == QuestId; });
	return Progress && Progress->ObjectiveProgress.IsValidIndex(ObjectiveIndex) ? Progress->ObjectiveProgress[ObjectiveIndex] : 0;
}

bool UAPQuestComponent::CanAcceptQuest(FName QuestId) const
{
	const FAPQuestRow* Quest = FindQuest(QuestId);
	const AAPPlayerState* Player = GetOwningPlayerState();
	if (!Quest || !Player || IsQuestActive(QuestId)) return false;
	if (IsQuestCompleted(QuestId) && !Quest->bRepeatable) return false;
	if (Player->GetCharacterLevel() < Quest->RequiredLevel) return false;
	if (!Quest->PrerequisiteQuest.IsNone() && !IsQuestCompleted(Quest->PrerequisiteQuest)) return false;
	return ActiveQuests.Num() < GetDefault<UAPMMOSettings>()->MaxActiveQuests;
}

TArray<FName> UAPQuestComponent::GetAvailableQuestsFromNpc(FName NpcId) const
{
	TArray<FName> Result;
	if (const UDataTable* Table = GetQuestTable())
	{
		for (const FName& RowName : Table->GetRowNames())
		{
			const FAPQuestRow* Quest = FindQuest(RowName);
			if (Quest && Quest->GiverNpcId == NpcId && CanAcceptQuest(RowName)) Result.Add(RowName);
		}
	}
	return Result;
}

TArray<FName> UAPQuestComponent::GetAllAvailableQuests() const
{
	TArray<FName> Result;
	if (const UDataTable* Table = GetQuestTable())
	{
		for (const FName& RowName : Table->GetRowNames())
		{
			if (CanAcceptQuest(RowName)) Result.Add(RowName);
		}
	}
	return Result;
}

FName UAPQuestComponent::FindNextMainQuestFromNpc(FName CompletedQuestId, FName NpcId) const
{
	const UDataTable* Table = GetQuestTable();
	const AAPPlayerState* Player = GetOwningPlayerState();
	if (!Table || !Player || CompletedQuestId.IsNone() || NpcId.IsNone()) return NAME_None;
	for (const FName& RowName : Table->GetRowNames())
	{
		const FAPQuestRow* Quest = FindQuest(RowName);
		if (!Quest || Quest->QuestType != EAPQuestType::Main || Quest->PrerequisiteQuest != CompletedQuestId || Quest->GiverNpcId != NpcId) continue;
		if (IsQuestActive(RowName) || (IsQuestCompleted(RowName) && !Quest->bRepeatable)) continue;
		if (Player->GetCharacterLevel() < Quest->RequiredLevel) continue;
		return RowName;
	}
	return NAME_None;
}

TArray<FName> UAPQuestComponent::GetTurnInQuestsForNpc(FName NpcId) const
{
	TArray<FName> Result;
	for (const FAPQuestProgress& Progress : ActiveQuests)
	{
		const FAPQuestRow* Quest = FindQuest(Progress.QuestId);
		if (Quest && Progress.bReadyToTurnIn && (Quest->TurnInNpcId.IsNone() || Quest->TurnInNpcId == NpcId)) Result.Add(Progress.QuestId);
	}
	return Result;
}

bool UAPQuestComponent::IsNpcInRange(const APNPCBase* Npc) const
{
	const AAPPlayerState* Player = GetOwningPlayerState();
	const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	return Npc && Pawn && FVector::Dist2D(Npc->GetActorLocation(), Pawn->GetActorLocation()) <= GetDefault<UAPMMOSettings>()->QuestNpcRange;
}

bool UAPQuestComponent::MatchesNpc(const APNPCBase* Npc, FName NpcId) const
{
	return NpcId.IsNone() || (Npc && Npc->GetNpcId() == NpcId && IsNpcInRange(Npc));
}

// ------------------------------------------------------------------ actions

void UAPQuestComponent::AcceptQuest(FName QuestId, APNPCBase* Npc) { ServerAcceptQuest(QuestId, Npc); }
void UAPQuestComponent::AbandonQuest(FName QuestId) { ServerAbandonQuest(QuestId); }
void UAPQuestComponent::TurnInQuest(FName QuestId, APNPCBase* Npc) { ServerTurnInQuest(QuestId, Npc); }
void UAPQuestComponent::NotifyTalkedTo(APNPCBase* Npc) { if (Npc) ServerNotifyTalkedTo(Npc); }

void UAPQuestComponent::ServerAcceptQuest_Implementation(FName QuestId, APNPCBase* Npc)
{
	const FAPQuestRow* Quest = FindQuest(QuestId);
	if (!Quest || !CanAcceptQuest(QuestId) || !MatchesNpc(Npc, Quest->GiverNpcId)) return;
	FAPQuestProgress& Progress = ActiveQuests.AddDefaulted_GetRef();
	Progress.QuestId = QuestId;
	Progress.ObjectiveProgress.Init(0, Quest->Objectives.Num());
	if (Quest->bRepeatable) CompletedQuests.Remove(QuestId);
	RefreshQuest(Progress);
	UAPMMOLibrary::Notify(GetOwningPlayerState(), FString::Printf(TEXT("퀘스트 수락: %s"), *Quest->Title.ToString()));
	MarkChanged();
}

void UAPQuestComponent::ServerAbandonQuest_Implementation(FName QuestId)
{
	if (ActiveQuests.RemoveAll([QuestId](const FAPQuestProgress& Progress) { return Progress.QuestId == QuestId; }) > 0) MarkChanged();
}

void UAPQuestComponent::ServerTurnInQuest_Implementation(FName QuestId, APNPCBase* Npc)
{
	AAPPlayerState* Player = GetOwningPlayerState();
	const FAPQuestRow* Quest = FindQuest(QuestId);
	const int32 Index = ActiveQuests.IndexOfByPredicate([QuestId](const FAPQuestProgress& Progress) { return Progress.QuestId == QuestId; });
	if (!Player || !Quest || Index == INDEX_NONE) return;
	RefreshQuest(ActiveQuests[Index]);
	if (!ActiveQuests[Index].bReadyToTurnIn || !MatchesNpc(Npc, Quest->TurnInNpcId)) return;

	UAPInventoryComponent* Inventory = Player->GetInventory();
	// Reward items must fit before anything is taken.
	TArray<UAPItemDataAsset*> RewardItems;
	for (const FAPQuestRewardItem& Reward : Quest->RewardItems)
	{
		UAPItemDataAsset* Item = Player->ResolveItemDataTableRow(Reward.ItemRow);
		for (int32 Count = 0; Item && Count < Reward.Count; ++Count) RewardItems.Add(Item);
	}
	if (Inventory && !RewardItems.IsEmpty() && !Inventory->CanAddItems(RewardItems))
	{
		UAPMMOLibrary::Notify(Player, TEXT("인벤토리 공간이 부족합니다."));
		return;
	}
	// Collect objectives consume their items.
	for (const FAPQuestObjective& Objective : Quest->Objectives)
	{
		if (Objective.Type != EAPQuestObjectiveType::Collect || !Inventory) continue;
		if (UAPItemDataAsset* Item = Player->ResolveItemDataTableRow(Objective.ItemRow)) Inventory->RemoveItemByDefinition(Item, Objective.Count);
	}

	ActiveQuests.RemoveAt(Index);
	CompletedQuests.AddUnique(QuestId);
	if (Quest->RewardExperience > 0) Player->GainExperience(Quest->RewardExperience);
	if (Quest->RewardGold > 0) Player->AddGold(Quest->RewardGold);
	if (Inventory && !RewardItems.IsEmpty()) Inventory->AddItems(RewardItems);
	UAPMMOLibrary::Notify(Player, FString::Printf(TEXT("퀘스트 완료: %s"), *Quest->Title.ToString()));
	OnQuestCompleted.Broadcast(QuestId);
	ClientQuestCompleted(QuestId);
	MarkChanged();
}

void UAPQuestComponent::ClientQuestCompleted_Implementation(FName QuestId)
{
	if (!HasOwnerAuthority()) OnQuestCompleted.Broadcast(QuestId);
}

void UAPQuestComponent::ServerNotifyTalkedTo_Implementation(APNPCBase* Npc)
{
	if (!Npc || !IsNpcInRange(Npc)) return;
	bool bChanged = false;
	for (FAPQuestProgress& Progress : ActiveQuests)
	{
		const FAPQuestRow* Quest = FindQuest(Progress.QuestId);
		if (!Quest) continue;
		for (int32 Index = 0; Index < Quest->Objectives.Num() && Index < Progress.ObjectiveProgress.Num(); ++Index)
		{
			const FAPQuestObjective& Objective = Quest->Objectives[Index];
			if (Objective.Type == EAPQuestObjectiveType::Talk && Objective.TargetId == Npc->GetNpcId() && Progress.ObjectiveProgress[Index] < Objective.Count)
			{
				Progress.ObjectiveProgress[Index] = Objective.Count;
				bChanged = true;
			}
		}
		bChanged |= RefreshQuest(Progress);
	}
	if (bChanged) MarkChanged();
}

// ------------------------------------------------------------------ server hooks

void UAPQuestComponent::NotifyEnemyKilled(const AEnemyBase* Enemy)
{
	if (!HasOwnerAuthority() || !Enemy) return;
	bool bChanged = false;
	for (FAPQuestProgress& Progress : ActiveQuests)
	{
		const FAPQuestRow* Quest = FindQuest(Progress.QuestId);
		if (!Quest) continue;
		for (int32 Index = 0; Index < Quest->Objectives.Num() && Index < Progress.ObjectiveProgress.Num(); ++Index)
		{
			const FAPQuestObjective& Objective = Quest->Objectives[Index];
			if (Objective.Type != EAPQuestObjectiveType::Kill || Progress.ObjectiveProgress[Index] >= Objective.Count) continue;
			const bool bMatches = Objective.TargetId.IsNone() || Enemy->GetEnemyId() == Objective.TargetId || Enemy->ActorHasTag(Objective.TargetId);
			if (!bMatches) continue;
			++Progress.ObjectiveProgress[Index];
			bChanged = true;
		}
		bChanged |= RefreshQuest(Progress);
	}
	if (bChanged) MarkChanged();
}

void UAPQuestComponent::NotifyDungeonCleared(const FName DungeonId, const int32 DifficultyIndex)
{
	if (!HasOwnerAuthority() || DungeonId.IsNone()) return;
	bool bChanged = false;
	for (FAPQuestProgress& Progress : ActiveQuests)
	{
		const FAPQuestRow* Quest = FindQuest(Progress.QuestId);
		if (!Quest) continue;
		for (int32 Index = 0; Index < Quest->Objectives.Num() && Index < Progress.ObjectiveProgress.Num(); ++Index)
		{
			const FAPQuestObjective& Objective = Quest->Objectives[Index];
			if (Objective.Type != EAPQuestObjectiveType::ClearDungeon || Progress.ObjectiveProgress[Index] >= Objective.Count) continue;
			if (!Objective.TargetId.IsNone() && Objective.TargetId != DungeonId) continue;
			if (DifficultyIndex < Objective.MinDifficulty) continue;
			++Progress.ObjectiveProgress[Index];
			bChanged = true;
		}
		bChanged |= RefreshQuest(Progress);
	}
	if (bChanged) MarkChanged();
}

void UAPQuestComponent::HandleInventoryChanged()
{
	bool bChanged = false;
	for (FAPQuestProgress& Progress : ActiveQuests) bChanged |= RefreshQuest(Progress);
	if (bChanged) MarkChanged();
}

bool UAPQuestComponent::RefreshQuest(FAPQuestProgress& Progress)
{
	const FAPQuestRow* Quest = FindQuest(Progress.QuestId);
	const AAPPlayerState* Player = GetOwningPlayerState();
	if (!Quest || !Player) return false;
	bool bChanged = false;
	if (Progress.ObjectiveProgress.Num() != Quest->Objectives.Num()) { Progress.ObjectiveProgress.SetNum(Quest->Objectives.Num()); bChanged = true; }

	bool bAllDone = true;
	for (int32 Index = 0; Index < Quest->Objectives.Num(); ++Index)
	{
		const FAPQuestObjective& Objective = Quest->Objectives[Index];
		if (Objective.Type == EAPQuestObjectiveType::Collect)
		{
			const UAPInventoryComponent* Inventory = Player->GetInventory();
			UAPItemDataAsset* Item = const_cast<AAPPlayerState*>(Player)->ResolveItemDataTableRow(Objective.ItemRow);
			const int32 Count = Inventory && Item ? FMath::Min(Inventory->CountItem(Item), Objective.Count) : 0;
			if (Progress.ObjectiveProgress[Index] != Count) { Progress.ObjectiveProgress[Index] = Count; bChanged = true; }
		}
		bAllDone &= Progress.ObjectiveProgress[Index] >= Objective.Count;
	}
	if (Progress.bReadyToTurnIn != bAllDone) { Progress.bReadyToTurnIn = bAllDone; bChanged = true; }
	return bChanged;
}

void UAPQuestComponent::ExportProgress(TArray<FAPQuestProgress>& OutActive, TArray<FName>& OutCompleted) const
{
	OutActive = ActiveQuests;
	OutCompleted = CompletedQuests;
}

void UAPQuestComponent::ImportProgress(const TArray<FAPQuestProgress>& InActive, const TArray<FName>& InCompleted)
{
	if (!HasOwnerAuthority()) return;
	ActiveQuests.Reset();
	for (const FAPQuestProgress& Progress : InActive)
	{
		if (!FindQuest(Progress.QuestId)) continue; // quest removed from the table since the save
		FAPQuestProgress& Copy = ActiveQuests.Add_GetRef(Progress);
		RefreshQuest(Copy);
	}
	CompletedQuests = InCompleted;
	MarkChanged();
}
