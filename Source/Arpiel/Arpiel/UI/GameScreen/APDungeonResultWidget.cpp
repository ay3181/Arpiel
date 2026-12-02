#include "Arpiel/UI/GameScreen/APDungeonResultWidget.h"

#include "Arpiel/Core/APGameInstance.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Controller/APPlayerController.h"
#include "Arpiel/UI/Common/APItemIconWidget.h"
#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

void UAPDungeonResultWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (TownButton) TownButton->OnClicked.AddDynamic(this, &ThisClass::HandleTownButtonClicked);
}

void UAPDungeonResultWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (Result.bFinished) RefreshResult();
}

void UAPDungeonResultWidget::SetResult(const FAPDungeonResult& InResult)
{
	Result = InResult;
	bReturningToTown = false;
	if (IsConstructed()) RefreshResult();
}

void UAPDungeonResultWidget::HandleTownButtonClicked()
{
	ReturnToTown();
}

bool UAPDungeonResultWidget::ReturnToTown()
{
	if (bReturningToTown || !Result.bFinished) return false;
	APlayerController* Player = GetOwningPlayer();
	if (!IsValid(Player) || !Player->IsLocalController()) return false;
	// Instanced dungeon: just leave it (the server sends us back to where we entered).
	const AAPPlayerState* APState = Player->GetPlayerState<AAPPlayerState>();
	if (APState && APState->IsInDungeonInstance())
	{
		if (AAPPlayerController* APController = Cast<AAPPlayerController>(Player))
		{
			APController->ServerLeaveInstance();
			bReturningToTown = true;
			RemoveFromParent();
			return true;
		}
		return false;
	}
	if (TownLevelName.IsNone()) return false;
	// Online: the server moves the group (host / party leader, or when everyone agreed).
	if (Player->GetNetMode() != NM_Standalone)
	{
		if (AAPPlayerController* APController = Cast<AAPPlayerController>(Player))
		{
			APController->ServerRequestReturnToTown(TownLevelName);
			bReturningToTown = true;
			return true;
		}
		return false;
	}
	if (UAPGameInstance* GameInstance = GetGameInstance<UAPGameInstance>())
	{
		GameInstance->CaptureActivePlayerState();
	}
	bReturningToTown = true;
	UGameplayStatics::OpenLevel(this, TownLevelName);
	return true;
}

void UAPDungeonResultWidget::RefreshResult()
{
	if (!Result.bFinished) return;
	if (ClearTimeText)
	{
		const int32 Minutes = Result.ClearTimeSeconds / 60;
		const int32 Seconds = Result.ClearTimeSeconds % 60;
		ClearTimeText->SetText(FText::FromString(FString::Printf(TEXT("%d:%02d"), Minutes, Seconds)));
	}
	if (MonsterCountText) MonsterCountText->SetText(FText::AsNumber(Result.DefeatedMonsterCount));
	if (DestroyedObjectCountText) DestroyedObjectCountText->SetText(FText::AsNumber(Result.DestroyedObjectCount));
	if (HitCountText) HitCountText->SetText(FText::AsNumber(Result.HitCount));
	if (IncapacitationCountText) IncapacitationCountText->SetText(FText::AsNumber(Result.IncapacitationCount));
	if (GoldEarnedText) GoldEarnedText->SetText(FText::AsNumber(Result.GoldEarned));
	if (ExperienceEarnedText) ExperienceEarnedText->SetText(FText::AsNumber(Result.ExperienceEarned));
	if (GradeText)
	{
		static const TCHAR* GradeNames[] = { TEXT("S"), TEXT("A"), TEXT("B"), TEXT("C"), TEXT("F") };
		GradeText->SetText(FText::FromString(GradeNames[static_cast<uint8>(Result.Grade)]));
	}
	if (DungeonNameText) DungeonNameText->SetText(Result.DungeonName);
	if (DifficultyText) DifficultyText->SetText(Result.DifficultyName);
	if (OutcomeText) OutcomeText->SetText(FText::FromString(Result.bCleared ? TEXT("CLEAR") : TEXT("FAILED")));
	if (ClearRewardText)
	{
		ClearRewardText->SetText(FText::FromString(Result.bCleared
			? FString::Printf(TEXT("클리어 보상  EXP +%d  골드 +%d  아이템 %d개"), Result.ClearExperience, Result.ClearGold, Result.RewardItems.Num())
			: FString()));
	}
	if (RewardItemPanel)
	{
		RewardItemPanel->ClearChildren();
		UUniformGridPanel* Grid = Cast<UUniformGridPanel>(RewardItemPanel);
		const int32 Columns = FMath::Max(1, RewardItemColumns);
		int32 Index = 0;
		for (const FAPItemSlot& Reward : Result.RewardItems)
		{
			if (Reward.IsEmpty() && !Reward.ItemRef.IsSet()) continue;
			UAPItemIconWidget* Icon = RewardItemWidgetClass ? CreateWidget<UAPItemIconWidget>(this, RewardItemWidgetClass) : nullptr;
			if (!Icon) break;
			Icon->SetItemSlot(Reward);
			if (Grid) Grid->AddChildToUniformGrid(Icon, Index / Columns, Index % Columns);
			else RewardItemPanel->AddChild(Icon);
			++Index;
		}
	}
	OnResultDisplayed(Result);
}
