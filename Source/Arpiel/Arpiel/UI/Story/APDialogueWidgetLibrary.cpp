#include "Arpiel/UI/Story/APDialogueWidgetLibrary.h"

#include "Arpiel/UI/APUIManagerSubsystem.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"

UAPQuestDialogueWidget* UAPDialogueWidgetLibrary::StartQuestDialogue(
	UObject* WorldContextObject,
	const TSubclassOf<UAPQuestDialogueWidget> WidgetClass,
	const FAPQuestDialogueViewData& ViewData,
	const int32 ZOrder)
{
	if (!IsValid(WorldContextObject) || !WidgetClass || ViewData.DialogueText.IsEmptyOrWhitespace())
	{
		return nullptr;
	}

	UGameInstance* GameInstance = UGameplayStatics::GetGameInstance(WorldContextObject);
	UAPUIManagerSubsystem* UIManager = IsValid(GameInstance) ? GameInstance->GetSubsystem<UAPUIManagerSubsystem>() : nullptr;
	UAPQuestDialogueWidget* Widget = IsValid(UIManager)
		? Cast<UAPQuestDialogueWidget>(UIManager->PushWidget(WidgetClass, ZOrder))
		: nullptr;
	if (IsValid(Widget))
	{
		Widget->PresentDialogue(ViewData);
	}
	return Widget;
}

UAPMiniDialogueWidget* UAPDialogueWidgetLibrary::StartMiniDialogue(
	UObject* WorldContextObject,
	const TSubclassOf<UAPMiniDialogueWidget> WidgetClass,
	const FAPMiniDialogueViewData& ViewData,
	const int32 ZOrder)
{
	if (!IsValid(WorldContextObject) || !WidgetClass || ViewData.DialogueText.IsEmptyOrWhitespace())
	{
		return nullptr;
	}

	UGameInstance* GameInstance = UGameplayStatics::GetGameInstance(WorldContextObject);
	UAPUIManagerSubsystem* UIManager = IsValid(GameInstance) ? GameInstance->GetSubsystem<UAPUIManagerSubsystem>() : nullptr;
	UAPMiniDialogueWidget* Widget = IsValid(UIManager)
		? Cast<UAPMiniDialogueWidget>(UIManager->PushWidget(WidgetClass, ZOrder))
		: nullptr;
	if (IsValid(Widget))
	{
		Widget->PresentDialogue(ViewData);
	}
	return Widget;
}
