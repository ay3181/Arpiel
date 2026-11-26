#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "APSkillQuickslotComponent.generated.h"

class AAPPlayerState;

/** Player-owned skill registrations. Normal slots are deliberately ordered A,S,D,F,Q,W,E,R. */
UCLASS(ClassGroup = (RPG), BlueprintType, meta = (BlueprintSpawnableComponent))
class ARPIEL_API UAPSkillQuickslotComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	static constexpr int32 SlotCount = 8;
	UAPSkillQuickslotComponent();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	DECLARE_MULTICAST_DELEGATE(FOnSkillQuickslotsChanged);
	FOnSkillQuickslotsChanged OnSkillQuickslotsChanged;

	UFUNCTION(BlueprintPure, Category = "Skill Quickslot") FName GetSkill(int32 SlotIndex) const;
	UFUNCTION(BlueprintPure, Category = "Skill Quickslot") FName GetUltimateSkill() const { return UltimateSkill; }
	UFUNCTION(BlueprintCallable, Category = "Skill Quickslot") bool AssignFirstEmpty(FName SkillId);
	/** Puts SkillId into a specific slot (drag & drop from the skill book). If it is already in another slot, the two swap. */
	UFUNCTION(BlueprintCallable, Category = "Skill Quickslot") bool AssignToSlot(int32 SlotIndex, FName SkillId);
	UFUNCTION(BlueprintCallable, Category = "Skill Quickslot") bool ClearSlot(int32 SlotIndex);
	UFUNCTION(BlueprintCallable, Category = "Skill Quickslot") bool ClearUltimateSlot();
	/** Registers any skills newly available at the owner's current level. Existing registrations are preserved. */
	UFUNCTION(BlueprintCallable, Category = "Skill Quickslot") void AutoAssignUnlockedSkills();
	/** Clears slots holding skills the owner can no longer use (e.g. after a class change). */
	UFUNCTION(BlueprintCallable, Category = "Skill Quickslot") void RemoveUnavailableSkills();
	void GetAssignedSkills(TArray<FName>& OutSkills, FName& OutUltimateSkill) const { OutSkills = AssignedSkills; OutUltimateSkill = UltimateSkill; }
	void RestoreAssignedSkills(const TArray<FName>& InSkills, FName InUltimateSkill);

private:
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_Skills, Category = "Skill Quickslot", meta = (AllowPrivateAccess = "true")) TArray<FName> AssignedSkills;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_Skills, Category = "Skill Quickslot", meta = (AllowPrivateAccess = "true")) FName UltimateSkill;
	bool HasOwnerAuthority() const;
	UFUNCTION() void OnRep_Skills();
	UFUNCTION(Server, Reliable) void ServerAssignFirstEmpty(FName SkillId);
	UFUNCTION(Server, Reliable) void ServerAssignToSlot(int32 SlotIndex, FName SkillId);
	UFUNCTION(Server, Reliable) void ServerClearSlot(int32 SlotIndex);
	UFUNCTION(Server, Reliable) void ServerClearUltimateSlot();
	/** Prevents a deliberately cleared, already-unlocked skill from being re-added on a later level-up. */
	TSet<FName> SeenUnlockedSkills;
	AAPPlayerState* GetPlayerState() const;
	bool IsAssignable(FName SkillId, bool& bOutUltimate) const;
	void NotifyChanged();
};
