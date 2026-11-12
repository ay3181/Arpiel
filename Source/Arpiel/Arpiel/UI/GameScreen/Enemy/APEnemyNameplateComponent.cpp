#include "Arpiel/UI/GameScreen/Enemy/APEnemyNameplateComponent.h"

#include "Arpiel/Character/Enemy/EnemyBase.h"
#include "Arpiel/UI/GameScreen/Enemy/APEnemyNameplateWidget.h"

UAPEnemyNameplateComponent::UAPEnemyNameplateComponent()
{
	SetWidgetSpace(EWidgetSpace::World);
	SetDrawAtDesiredSize(true);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetTwoSided(true);
}

void UAPEnemyNameplateComponent::BeginPlay()
{
	Super::BeginPlay();

	InitWidget();
	if (UAPEnemyNameplateWidget* NameplateWidget = Cast<UAPEnemyNameplateWidget>(GetUserWidgetObject()))
	{
		NameplateWidget->SetEnemy(Cast<AEnemyBase>(GetOwner()));
	}
}
