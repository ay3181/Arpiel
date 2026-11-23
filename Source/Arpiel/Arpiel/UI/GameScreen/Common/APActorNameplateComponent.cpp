#include "Arpiel/UI/GameScreen/Common/APActorNameplateComponent.h"

#include "Arpiel/UI/GameScreen/Common/APActorNameplateWidget.h"

UAPActorNameplateComponent::UAPActorNameplateComponent()
{
	SetWidgetSpace(EWidgetSpace::Screen);
	SetDrawAtDesiredSize(true);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void UAPActorNameplateComponent::OnRegister()
{
	Super::OnRegister();
	RefreshNameWidget();
}

void UAPActorNameplateComponent::BeginPlay()
{
	Super::BeginPlay();
	RefreshNameWidget();
}

void UAPActorNameplateComponent::SetDisplayName(const FText& InDisplayName)
{
	DisplayName = InDisplayName;
	RefreshNameWidget();
}

#if WITH_EDITOR
void UAPActorNameplateComponent::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	RefreshNameWidget();
}
#endif

void UAPActorNameplateComponent::RefreshNameWidget()
{
	InitWidget();
	if (UAPActorNameplateWidget* NameplateWidget = Cast<UAPActorNameplateWidget>(GetUserWidgetObject()))
	{
		NameplateWidget->SetDisplayName(DisplayName);
	}
}
