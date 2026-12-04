#include "Arpiel/UI/Character/APCharacterProfileWidget.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Core/APGameInstance.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void UAPCharacterProfileWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (UAPGameInstance* GameInstance = GetGameInstance<UAPGameInstance>()) GameInstance->OnPlayerProfileChanged.AddUObject(this, &ThisClass::HandleProfileChanged);
	BindPlayerStateProfile(GetOwningPlayerState<AAPPlayerState>());
	RefreshProfile();
}

void UAPCharacterProfileWidget::NativeDestruct()
{
	if (UAPGameInstance* GameInstance = GetGameInstance<UAPGameInstance>()) GameInstance->OnPlayerProfileChanged.RemoveAll(this);
	BindPlayerStateProfile(nullptr);
	Super::NativeDestruct();
}

void UAPCharacterProfileWidget::SetViewedPlayer(AAPPlayerState* InPlayer)
{
	ViewedPlayer = InPlayer;
	BindPlayerStateProfile(InPlayer ? InPlayer : GetOwningPlayerState<AAPPlayerState>());
	RefreshProfile();
}

void UAPCharacterProfileWidget::RefreshProfile()
{
	AAPPlayerState* ProfilePlayer = ViewedPlayer.Get();
	if (!ProfilePlayer) ProfilePlayer = GetOwningPlayerState<AAPPlayerState>();
	BindPlayerStateProfile(ProfilePlayer);
	if (const AAPPlayerState* Viewed = ProfilePlayer)
	{
		FPlayerCharacterDataRow ViewedData;
		const bool bHasData = Viewed->GetCharacterData(ViewedData);
		if (CharacterPortrait) CharacterPortrait->SetBrushFromTexture(Viewed->GetPortrait());
		if (CharacterNameText) CharacterNameText->SetText(Viewed->GetCharacterNameText());
		if (GuildText) GuildText->SetText(Viewed->GetGuildNameText());
		if (CharacterGradeText) CharacterGradeText->SetText(bHasData && ViewedData.CharacterGrade > 0 ? FText::Format(NSLOCTEXT("Character", "GradeFormat", "{0}학년"), FText::AsNumber(ViewedData.CharacterGrade)) : FText::GetEmpty());
		if (CharacterClassText)
		{
			const UEnum* ClassEnum = StaticEnum<EAPCharacterClass>();
			const FText ClassName = Viewed->GetCharacterClass() != EAPCharacterClass::None && ClassEnum
				? ClassEnum->GetDisplayNameTextByValue(static_cast<int64>(Viewed->GetCharacterClass()))
				: NSLOCTEXT("Character", "NoClass", "없음");
			CharacterClassText->SetText(!ViewedData.ClassSpecialtyDisplayName.IsEmpty() ? ViewedData.ClassSpecialtyDisplayName : ClassName);
		}
		return;
	}
	UAPGameInstance* GameInstance = GetGameInstance<UAPGameInstance>();
	if (CharacterPortrait) CharacterPortrait->SetBrushFromTexture(GameInstance ? GameInstance->GetPlayerPortrait() : nullptr);
	if (CharacterNameText) CharacterNameText->SetText(GameInstance ? GameInstance->GetPlayerFullName() : FText::GetEmpty());
	if (GuildText) GuildText->SetText(GameInstance ? GameInstance->GetPlayerGuildName() : NSLOCTEXT("Character", "NoGuild", "무소속"));
	if (CharacterGradeText)
	{
		FPlayerCharacterDataRow CharacterData;
		const bool bHasGrade = GameInstance && GameInstance->GetSelectedPlayerCharacterData(CharacterData) && CharacterData.CharacterGrade > 0;
		CharacterGradeText->SetText(bHasGrade
			? FText::Format(NSLOCTEXT("Character", "GradeFormat", "{0}학년"), FText::AsNumber(CharacterData.CharacterGrade))
			: FText::GetEmpty());
	}
	if (CharacterClassText)
	{
		const AAPPlayerState* PlayerState = GetOwningPlayerState<AAPPlayerState>();
		const UEnum* ClassEnum = StaticEnum<EAPCharacterClass>();
		const bool bHasClass = PlayerState && PlayerState->GetCharacterClass() != EAPCharacterClass::None;
		FPlayerCharacterDataRow CharacterData;
		const bool bHasSpecialty = GameInstance && GameInstance->GetSelectedPlayerCharacterData(CharacterData)
			&& !CharacterData.ClassSpecialtyDisplayName.IsEmpty();
		const FText ClassName = bHasClass && ClassEnum
			? ClassEnum->GetDisplayNameTextByValue(static_cast<int64>(PlayerState->GetCharacterClass()))
			: NSLOCTEXT("Character", "NoClass", "없음");
		CharacterClassText->SetText(bHasSpecialty ? CharacterData.ClassSpecialtyDisplayName : ClassName);
	}
}

void UAPCharacterProfileWidget::HandleProfileChanged()
{
	RefreshProfile();
}

void UAPCharacterProfileWidget::BindPlayerStateProfile(AAPPlayerState* PlayerState)
{
	if (BoundPlayerState.Get() == PlayerState) return;
	if (AAPPlayerState* Previous = BoundPlayerState.Get()) Previous->OnProfileChanged.RemoveAll(this);
	BoundPlayerState = PlayerState;
	if (PlayerState) PlayerState->OnProfileChanged.AddUObject(this, &ThisClass::HandleProfileChanged);
}
