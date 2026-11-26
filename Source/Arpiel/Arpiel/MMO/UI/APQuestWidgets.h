// Quest UI bases: the quest log (J/L key) and the NPC quest dialog (accept / turn in).

#pragma once

#include "CoreMinimal.h"
#include "Arpiel/UI/APUserWidget.h"
#include "Arpiel/MMO/APQuestTypes.h"
#include "APQuestWidgets.generated.h"

class UAPQuestComponent;
class APNPCBase;

UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPQuestLogWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Quest") UAPQuestComponent* GetQuestComponent() const;
	UFUNCTION(BlueprintCallable, Category = "Quest") void AbandonQuest(FName QuestId);
	/** "처치: 슬라임 (3/10)" lines for one quest. */
	UFUNCTION(BlueprintPure, Category = "Quest") TArray<FText> GetObjectiveLines(FName QuestId) const;

	UFUNCTION(BlueprintImplementableEvent, Category = "Quest") void OnQuestLogRefreshed(const TArray<FAPQuestProgress>& ActiveQuests);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	UFUNCTION() void HandleQuestLogChanged();
};

/** Opened from an NPC's dialogue Blueprint: shows what this NPC offers / accepts. */
UCLASS(Abstract, Blueprintable)
class ARPIEL_API UAPQuestDialogWidget : public UAPUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Quest") void SetNpc(APNPCBase* InNpc);
	UFUNCTION(BlueprintPure, Category = "Quest") APNPCBase* GetNpc() const { return Npc.Get(); }
	UFUNCTION(BlueprintPure, Category = "Quest") TArray<FName> GetAvailableQuests() const;
	UFUNCTION(BlueprintPure, Category = "Quest") TArray<FName> GetTurnInQuests() const;
	UFUNCTION(BlueprintCallable, Category = "Quest") void AcceptQuest(FName QuestId);
	UFUNCTION(BlueprintCallable, Category = "Quest") void TurnInQuest(FName QuestId);

	/** Rebuild the lists here (also fires when the quest log changes while open). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Quest") void OnQuestDialogRefreshed(const TArray<FName>& AvailableQuests, const TArray<FName>& TurnInQuests);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	UAPQuestComponent* GetQuestComponent() const;
	UFUNCTION() void Refresh();
	TWeakObjectPtr<APNPCBase> Npc;
};
