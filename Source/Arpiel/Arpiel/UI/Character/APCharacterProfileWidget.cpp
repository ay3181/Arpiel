#include "Arpiel/UI/Character/APCharacterProfileWidget.h"

#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Core/APGameInstance.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void UAPCharacterProfileWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (UAPGameInstance* GameInstance = GetGameInstance<UAPGameInstance>()) GameInstance->OnPlayerProfileChanged.AddUObject(this, &ThisClass::HandleProfileChanged);
	RefreshProfile();
}

void UAPCharacterProfileWidget::NativeDestruct()
{
	if (UAPGameInstance* GameInstance = GetGameInstance<UAPGameInstance>()) GameInstance->OnPlayerProfileChanged.RemoveAll(this);
	Super::NativeDestruct();
}

void UAPCharacterProfileWidget::RefreshProfile()
{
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
		CharacterClassText->SetText(bHasClass && ClassEnum ? ClassEnum->GetDisplayNameTextByValue(static_cast<int64>(PlayerState->GetCharacterClass())) : NSLOCTEXT("Character", "NoClass", "없음"));
	}
}

void UAPCharacterProfileWidget::HandleProfileChanged()
{
	RefreshProfile();
}
