#include "Arpiel/Gameplay/APSkillQuickslotComponent.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Net/UnrealNetwork.h"

UAPSkillQuickslotComponent::UAPSkillQuickslotComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
	AssignedSkills.Init(NAME_None, SlotCount);
}
void UAPSkillQuickslotComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UAPSkillQuickslotComponent, AssignedSkills, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UAPSkillQuickslotComponent, UltimateSkill, COND_OwnerOnly);
}
bool UAPSkillQuickslotComponent::HasOwnerAuthority() const { const AActor* Owner = GetOwner(); return Owner && Owner->HasAuthority(); }
void UAPSkillQuickslotComponent::OnRep_Skills() { OnSkillQuickslotsChanged.Broadcast(); }
void UAPSkillQuickslotComponent::ServerAssignFirstEmpty_Implementation(FName SkillId) { AssignFirstEmpty(SkillId); }
void UAPSkillQuickslotComponent::ServerAssignToSlot_Implementation(int32 SlotIndex, FName SkillId) { AssignToSlot(SlotIndex, SkillId); }
void UAPSkillQuickslotComponent::ServerClearSlot_Implementation(int32 SlotIndex) { ClearSlot(SlotIndex); }
void UAPSkillQuickslotComponent::ServerClearUltimateSlot_Implementation() { ClearUltimateSlot(); }
bool UAPSkillQuickslotComponent::AssignToSlot(int32 SlotIndex, FName SkillId)
{
	bool bUltimate = false;
	if (!AssignedSkills.IsValidIndex(SlotIndex) || !IsAssignable(SkillId, bUltimate) || bUltimate) return false;
	if (!HasOwnerAuthority()) { ServerAssignToSlot(SlotIndex, SkillId); return true; }
	const int32 ExistingIndex = AssignedSkills.IndexOfByKey(SkillId);
	if (ExistingIndex == SlotIndex) return true;
	if (ExistingIndex != INDEX_NONE) AssignedSkills[ExistingIndex] = AssignedSkills[SlotIndex];
	AssignedSkills[SlotIndex] = SkillId;
	NotifyChanged();
	return true;
}

AAPPlayerState* UAPSkillQuickslotComponent::GetPlayerState() const { return Cast<AAPPlayerState>(GetOwner()); }
FName UAPSkillQuickslotComponent::GetSkill(int32 SlotIndex) const { return AssignedSkills.IsValidIndex(SlotIndex) ? AssignedSkills[SlotIndex] : NAME_None; }
bool UAPSkillQuickslotComponent::IsAssignable(FName SkillId, bool& bOutUltimate) const
{
	bOutUltimate = false;
	const AAPPlayerState* State = GetPlayerState();
	FAPSkillDataRow Skill;
	if (!State || !State->GetSkillData(SkillId, Skill) || !State->IsSkillUnlocked(SkillId)) return false;
	bOutUltimate = Skill.bIsUltimate;
	return true;
}
bool UAPSkillQuickslotComponent::AssignFirstEmpty(FName SkillId)
{
	bool bUltimate = false;
	if (!IsAssignable(SkillId, bUltimate)) return false;
	if (!HasOwnerAuthority()) { ServerAssignFirstEmpty(SkillId); return true; }
	if (bUltimate)
	{
		if (UltimateSkill == SkillId) return true;
		if (!UltimateSkill.IsNone()) return false;
		UltimateSkill = SkillId; NotifyChanged(); return true;
	}
	if (AssignedSkills.Contains(SkillId)) return true;
	const int32 EmptyIndex = AssignedSkills.IndexOfByKey(NAME_None);
	if (EmptyIndex == INDEX_NONE) return false;
	AssignedSkills[EmptyIndex] = SkillId; NotifyChanged(); return true;
}
bool UAPSkillQuickslotComponent::ClearSlot(int32 SlotIndex)
{
	if (!AssignedSkills.IsValidIndex(SlotIndex) || AssignedSkills[SlotIndex].IsNone()) return false;
	if (!HasOwnerAuthority()) { ServerClearSlot(SlotIndex); return true; }
	AssignedSkills[SlotIndex] = NAME_None; NotifyChanged(); return true;
}
bool UAPSkillQuickslotComponent::ClearUltimateSlot()
{
	if (UltimateSkill.IsNone()) return false;
	if (!HasOwnerAuthority()) { ServerClearUltimateSlot(); return true; }
	UltimateSkill = NAME_None; NotifyChanged(); return true;
}
void UAPSkillQuickslotComponent::AutoAssignUnlockedSkills()
{
	AAPPlayerState* State = GetPlayerState();
	if (!State || !HasOwnerAuthority()) return;
	bool bChanged = false;
	for (const FName& SkillId : State->GetAllSkillIds())
	{
		bool bUltimate = false;
		if (!IsAssignable(SkillId, bUltimate)) continue;
		if (SeenUnlockedSkills.Contains(SkillId)) continue;
		SeenUnlockedSkills.Add(SkillId);
		if (bUltimate)
		{
			if (UltimateSkill.IsNone()) { UltimateSkill = SkillId; bChanged = true; }
		}
		else if (!AssignedSkills.Contains(SkillId))
		{
			const int32 EmptyIndex = AssignedSkills.IndexOfByKey(NAME_None);
			if (EmptyIndex != INDEX_NONE) { AssignedSkills[EmptyIndex] = SkillId; bChanged = true; }
		}
	}
	if (bChanged) NotifyChanged();
}
void UAPSkillQuickslotComponent::RestoreAssignedSkills(const TArray<FName>& InSkills, FName InUltimateSkill)
{
	if (!HasOwnerAuthority()) return;
	AssignedSkills.Init(NAME_None, SlotCount);
	// Drop IDs that no longer exist / are locked, ultimates in normal slots and duplicates, so stale data never blocks a slot.
	for (int32 Index = 0; Index < FMath::Min(SlotCount, InSkills.Num()); ++Index)
	{
		bool bUltimate = false;
		const FName SkillId = InSkills[Index];
		if (IsAssignable(SkillId, bUltimate) && !bUltimate && !AssignedSkills.Contains(SkillId)) AssignedSkills[Index] = SkillId;
	}
	bool bUltimate = false;
	UltimateSkill = IsAssignable(InUltimateSkill, bUltimate) && bUltimate ? InUltimateSkill : NAME_None;
	// Existing unlocked skills have already had their one automatic-registration chance.
	// Exception: with the ultimate slot empty, ultimates stay "unseen" so AutoAssignUnlockedSkills fills the slot
	// (otherwise a snapshot saved before the ultimate existed/unlocked would keep the G slot empty forever).
	if (AAPPlayerState* State = GetPlayerState())
	{
		for (const FName& SkillId : State->GetAllSkillIds())
		{
			FAPSkillDataRow Skill;
			if (!State->IsSkillUnlocked(SkillId) || !State->GetSkillData(SkillId, Skill)) continue;
			if (Skill.bIsUltimate && UltimateSkill.IsNone()) continue;
			SeenUnlockedSkills.Add(SkillId);
		}
	}
	NotifyChanged();
}
void UAPSkillQuickslotComponent::RemoveUnavailableSkills()
{
	if (!HasOwnerAuthority()) return;
	bool bChanged = false;
	bool bUltimate = false;
	for (FName& SkillId : AssignedSkills)
	{
		if (!SkillId.IsNone() && !IsAssignable(SkillId, bUltimate)) { SkillId = NAME_None; bChanged = true; }
	}
	if (!UltimateSkill.IsNone() && !IsAssignable(UltimateSkill, bUltimate)) { UltimateSkill = NAME_None; bChanged = true; }
	if (bChanged) NotifyChanged();
}
void UAPSkillQuickslotComponent::NotifyChanged() { OnSkillQuickslotsChanged.Broadcast(); }
