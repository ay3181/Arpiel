#include "Arpiel/UI/GameScreen/Damage/APDamageNumberComponent.h"

#include "Arpiel/UI/GameScreen/Damage/APDamageNumberWidget.h"
#include "Components/WidgetComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

UAPDamageNumberComponent::UAPDamageNumberComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetMobility(EComponentMobility::Movable);
}

void UAPDamageNumberComponent::ShowDamage(float Damage, bool bIsCritical)
{
	AActor* Owner = GetOwner();
	if (!IsValid(Owner) || Damage <= 0.0f || !DamageNumberWidgetClass)
	{
		return;
	}

	UWidgetComponent* WidgetComponent = NewObject<UWidgetComponent>(Owner);
	if (!IsValid(WidgetComponent))
	{
		return;
	}

	ActiveDamageWidgets.RemoveAll([](const TObjectPtr<UWidgetComponent>& ActiveWidget)
	{
		return !IsValid(ActiveWidget);
	});

	const int32 StackIndex = ActiveDamageWidgets.Num();
	const FVector StackOffset(
		FMath::FRandRange(-HorizontalRandomOffset, HorizontalRandomOffset),
		0.0f,
		VerticalStackSpacing * StackIndex);

	WidgetComponent->SetWidgetSpace(EWidgetSpace::Screen);
	WidgetComponent->SetDrawAtDesiredSize(true);
	WidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WidgetComponent->SetWidgetClass(DamageNumberWidgetClass);
	WidgetComponent->SetupAttachment(this);
	WidgetComponent->SetRelativeLocation(StackOffset);
	WidgetComponent->RegisterComponent();
	WidgetComponent->InitWidget();
	ActiveDamageWidgets.Add(WidgetComponent);

	if (UAPDamageNumberWidget* DamageWidget = Cast<UAPDamageNumberWidget>(WidgetComponent->GetUserWidgetObject()))
	{
		DamageWidget->SetDamageNumber(Damage, bIsCritical);
	}

	FTimerDelegate DestroyDelegate;
	DestroyDelegate.BindUObject(this, &ThisClass::DestroyDamageWidget, WidgetComponent);
	if (UWorld* World = GetWorld())
	{
		FTimerHandle LifetimeTimer;
		World->GetTimerManager().SetTimer(LifetimeTimer, DestroyDelegate, WidgetLifetime, false);
	}
}

void UAPDamageNumberComponent::DestroyDamageWidget(UWidgetComponent* WidgetComponent)
{
	ActiveDamageWidgets.RemoveSingleSwap(WidgetComponent);

	if (IsValid(WidgetComponent))
	{
		WidgetComponent->DestroyComponent();
	}
}
