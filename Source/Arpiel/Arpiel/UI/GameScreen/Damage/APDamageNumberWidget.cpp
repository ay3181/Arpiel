#include "Arpiel/UI/GameScreen/Damage/APDamageNumberWidget.h"

#include "Components/TextBlock.h"

void UAPDamageNumberWidget::SetDamageNumber(float InDamage, bool bInIsCritical)
{
	Damage = FMath::Max(0, FMath::RoundToInt(InDamage));
	bIsCritical = bInIsCritical;

	if (TXT_Damage)
	{
		TXT_Damage->SetText(GetDamageText());
	}

	OnDamageNumberChanged(Damage, bIsCritical);
}

FText UAPDamageNumberWidget::GetDamageText() const
{
	return FText::AsNumber(Damage);
}
