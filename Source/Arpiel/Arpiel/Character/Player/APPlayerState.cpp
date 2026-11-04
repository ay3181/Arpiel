#include "Arpiel/Character/Player/APPlayerState.h"

#include "AbilitySystemComponent.h"
#include "Arpiel/Core/APGameState.h"
#include "Arpiel/Gameplay/APAttributeSet.h"

AAPPlayerState::AAPPlayerState()
{
	PrimaryActorTick.bCanEverTick = true;
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);
	Attributes = CreateDefaultSubobject<UAPAttributeSet>(TEXT("Attributes"));
}
void AAPPlayerState::BeginPlay() { Super::BeginPlay(); InitializeAbilitySystem(GetPawn()); }
void AAPPlayerState::Tick(float DeltaTime) { Super::Tick(DeltaTime); UpdateCombatState(); UpdateTownRegeneration(DeltaTime); }
UAbilitySystemComponent* AAPPlayerState::GetAbilitySystemComponent() const { return AbilitySystemComponent; }
void AAPPlayerState::InitializeAbilitySystem(AActor* AvatarActor)
{
	if (!AbilitySystemComponent) return;
	AbilitySystemComponent->InitAbilityActorInfo(this, AvatarActor ? AvatarActor : this);
	BindAttributeDelegates(); GrantDefaultAbilities();
	OnHealthChanged(GetHealth(), GetMaxHealth()); OnManaChanged(GetMana(), GetMaxMana());
	OnExperienceChanged(FMath::RoundToInt(Attributes->GetExperience()), FMath::RoundToInt(Attributes->GetExperienceToNextLevel()));
}
void AAPPlayerState::EnterCombat(AActor* Source) { if (Source) CombatSources.Add(Source); UpdateCombatState(); }
void AAPPlayerState::ExitCombat(AActor* Source) { if (Source) CombatSources.Remove(Source); UpdateCombatState(); }
float AAPPlayerState::ReceiveDamage(float RawDamage) { return ApplyDamageWithDefense(RawDamage); }
void AAPPlayerState::RestoreHealth(float Amount) { if (Amount > 0.0f && !IsDead()) AbilitySystemComponent->ApplyModToAttribute(UAPAttributeSet::GetHealthAttribute(), EGameplayModOp::Additive, Amount); }
bool AAPPlayerState::SpendMana(float Amount)
{
	if (Amount < 0.0f || IsDead() || Attributes->GetMana() < Amount) return false;
	AbilitySystemComponent->ApplyModToAttribute(UAPAttributeSet::GetManaAttribute(), EGameplayModOp::Additive, -Amount); return true;
}
void AAPPlayerState::RestoreMana(float Amount) { if (Amount > 0.0f && !IsDead()) AbilitySystemComponent->ApplyModToAttribute(UAPAttributeSet::GetManaAttribute(), EGameplayModOp::Additive, Amount); }
void AAPPlayerState::GainExperience(int32 Amount)
{
	if (Amount <= 0 || IsDead()) return;
	float NewExperience = Attributes->GetExperience() + Amount;
	while (NewExperience >= Attributes->GetExperienceToNextLevel()) { NewExperience -= Attributes->GetExperienceToNextLevel(); LevelUp(); }
	AbilitySystemComponent->SetNumericAttributeBase(UAPAttributeSet::GetExperienceAttribute(), NewExperience);
}
bool AAPPlayerState::IsDead() const { return Attributes && Attributes->GetHealth() <= 0.0f; }
float AAPPlayerState::GetHealth() const { return Attributes ? Attributes->GetHealth() : 0.0f; }
float AAPPlayerState::GetMaxHealth() const { return Attributes ? Attributes->GetMaxHealth() : 0.0f; }
float AAPPlayerState::GetMana() const { return Attributes ? Attributes->GetMana() : 0.0f; }
float AAPPlayerState::GetMaxMana() const { return Attributes ? Attributes->GetMaxMana() : 0.0f; }
float AAPPlayerState::ApplyDamageWithDefense(float RawDamage)
{
	if (RawDamage <= 0.0f || IsDead()) return 0.0f;
	const float FinalDamage = RawDamage * (100.0f / (100.0f + FMath::Max(0.0f, Attributes->GetDefense())));
	AbilitySystemComponent->ApplyModToAttribute(UAPAttributeSet::GetHealthAttribute(), EGameplayModOp::Additive, -FinalDamage); return FinalDamage;
}
void AAPPlayerState::LevelUp()
{
	AbilitySystemComponent->SetNumericAttributeBase(UAPAttributeSet::GetLevelAttribute(), Attributes->GetLevel() + 1.0f);
	AbilitySystemComponent->SetNumericAttributeBase(UAPAttributeSet::GetExperienceToNextLevelAttribute(), FMath::Max(1.0f, FMath::RoundToFloat(Attributes->GetExperienceToNextLevel() * 1.2f)));
	AbilitySystemComponent->SetNumericAttributeBase(UAPAttributeSet::GetHealthAttribute(), Attributes->GetMaxHealth());
	AbilitySystemComponent->SetNumericAttributeBase(UAPAttributeSet::GetManaAttribute(), Attributes->GetMaxMana());
	OnLevelUp(FMath::RoundToInt(Attributes->GetLevel()));
}
void AAPPlayerState::UpdateTownRegeneration(float DeltaTime)
{
	const AAPGameState* State = GetWorld() ? GetWorld()->GetGameState<AAPGameState>() : nullptr;
	if (!State || State->IsInDungeon() || IsDead() || (GetHealth() >= GetMaxHealth() && GetMana() >= GetMaxMana())) { TownRegenerationElapsed = 0.0f; return; }
	TownRegenerationElapsed += DeltaTime;
	while (TownRegenerationElapsed >= 1.0f) { TownRegenerationElapsed -= 1.0f; RestoreHealth(GetMaxHealth() * TownRegenerationPercentPerSecond); RestoreMana(GetMaxMana() * TownRegenerationPercentPerSecond); }
}
void AAPPlayerState::UpdateCombatState()
{
	for (auto It = CombatSources.CreateIterator(); It; ++It) if (!It->IsValid()) It.RemoveCurrent();
	bIsInCombat = CombatSources.Num() > 0;
}
void AAPPlayerState::GrantDefaultAbilities()
{
	if (!HasAuthority() || bDefaultAbilitiesGranted || !AbilitySystemComponent) return;
	for (const TSubclassOf<UGameplayAbility>& Class : DefaultAbilities) if (Class) AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(Class, 1));
	bDefaultAbilitiesGranted = true;
}
void AAPPlayerState::BindAttributeDelegates()
{
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAPAttributeSet::GetHealthAttribute()).RemoveAll(this);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAPAttributeSet::GetManaAttribute()).RemoveAll(this);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAPAttributeSet::GetExperienceAttribute()).RemoveAll(this);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAPAttributeSet::GetHealthAttribute()).AddUObject(this, &ThisClass::HandleHealthChanged);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAPAttributeSet::GetManaAttribute()).AddUObject(this, &ThisClass::HandleManaChanged);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAPAttributeSet::GetExperienceAttribute()).AddUObject(this, &ThisClass::HandleExperienceChanged);
}
void AAPPlayerState::HandleHealthChanged(const FOnAttributeChangeData&) { OnHealthChanged(GetHealth(), GetMaxHealth()); if (!bWasDead && IsDead()) { bWasDead = true; OnPlayerDied(); } else if (!IsDead()) bWasDead = false; }
void AAPPlayerState::HandleManaChanged(const FOnAttributeChangeData&) { OnManaChanged(GetMana(), GetMaxMana()); }
void AAPPlayerState::HandleExperienceChanged(const FOnAttributeChangeData&) { OnExperienceChanged(FMath::RoundToInt(Attributes->GetExperience()), FMath::RoundToInt(Attributes->GetExperienceToNextLevel())); }
