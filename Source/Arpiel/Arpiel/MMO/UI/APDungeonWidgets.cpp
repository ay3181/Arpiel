#include "Arpiel/MMO/UI/APDungeonWidgets.h"

#include "Arpiel/Character/NPC/APNPCBase.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/Controller/APPlayerController.h"
#include "Arpiel/MMO/APInstanceDirector.h"
#include "Arpiel/MMO/APMMOLibrary.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "GameFramework/Pawn.h"

// ------------------------------------------------------------------ entry window

void UAPDungeonEntryWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (EnterButton) EnterButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleEnterClicked);
	if (CloseButton) CloseButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleCloseClicked);
	if (PrevDifficultyButton) PrevDifficultyButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandlePrevClicked);
	if (NextDifficultyButton) NextDifficultyButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleNextClicked);
	if (AAPPlayerState* State = GetOwningPlayerState<AAPPlayerState>()) ProfileHandle = State->OnProfileChanged.AddUObject(this, &ThisClass::Refresh);
	Refresh();
}

void UAPDungeonEntryWidget::NativeDestruct()
{
	if (AAPPlayerState* State = GetOwningPlayerState<AAPPlayerState>()) State->OnProfileChanged.Remove(ProfileHandle);
	ProfileHandle.Reset();
	Super::NativeDestruct();
}

void UAPDungeonEntryWidget::SetDungeon(FName InDungeonId, AActor* InSource)
{
	DungeonId = InDungeonId;
	Source = InSource;
	SelectedDifficulty = 0;
	Refresh();
}

bool UAPDungeonEntryWidget::GetDungeonRow(FAPDungeonRow& OutRow) const
{
	return UAPDungeonLibrary::GetDungeonRow(DungeonId, OutRow);
}

int32 UAPDungeonEntryWidget::GetDifficultyCount() const
{
	const FAPDungeonRow* Row = UAPDungeonLibrary::FindDungeonRow(DungeonId);
	return Row ? Row->GetDifficultyCount() : 1;
}

FAPDungeonDifficulty UAPDungeonEntryWidget::GetDifficulty(int32 Index) const
{
	return UAPDungeonLibrary::GetDungeonDifficulty(DungeonId, Index);
}

int32 UAPDungeonEntryWidget::GetRemainingEntries() const
{
	const AAPPlayerState* State = GetOwningPlayerState<AAPPlayerState>();
	return State ? State->GetRemainingEntries(DungeonId) : 0;
}

int32 UAPDungeonEntryWidget::GetDailyLimit() const
{
	const AAPPlayerState* State = GetOwningPlayerState<AAPPlayerState>();
	return State ? State->GetDailyLimit(DungeonId) : 0;
}

TArray<FAPDungeonEntrantStatus> UAPDungeonEntryWidget::GetEntrantStatuses() const
{
	TArray<FAPDungeonEntrantStatus> Result;
	const AAPPlayerState* Self = GetOwningPlayerState<AAPPlayerState>();
	if (!Self) return Result;
	TArray<AAPPlayerState*> Members;
	if (Self->GetPartyId() != 0) Members = UAPMMOLibrary::GetPartyMembers(this, Self->GetPartyId());
	if (!Members.Contains(Self)) Members.Insert(const_cast<AAPPlayerState*>(Self), 0);

	const int32 RequiredLevel = GetDifficulty(SelectedDifficulty).RequiredLevel;
	for (const AAPPlayerState* Member : Members)
	{
		FAPDungeonEntrantStatus& Status = Result.AddDefaulted_GetRef();
		Status.Name = Member->GetCharacterName();
		Status.Level = Member->GetCharacterLevel();
		Status.bIsSelf = Member == Self;
		Status.bIsLeader = Member->IsPartyLeader() || Members.Num() == 1;
		if (Member->IsInDungeonInstance()) Status.Problem = TEXT("다른 던전에 있음");
		else if (Member->IsDead()) Status.Problem = TEXT("쓰러짐");
		else if (Status.Level < RequiredLevel) Status.Problem = FString::Printf(TEXT("Lv.%d 필요"), RequiredLevel);
		else if (Status.bIsSelf && GetRemainingEntries() == 0) Status.Problem = TEXT("오늘 입장 횟수 소진");
		Status.bReady = Status.Problem.IsEmpty();
	}
	return Result;
}

bool UAPDungeonEntryWidget::CanEnter(FString& OutReason) const
{
	const AAPPlayerState* Self = GetOwningPlayerState<AAPPlayerState>();
	if (!Self || !UAPDungeonLibrary::FindDungeonRow(DungeonId)) { OutReason = TEXT("던전 정보를 찾을 수 없습니다."); return false; }
	if (Self->GetPartyId() != 0 && !Self->IsPartyLeader()) { OutReason = TEXT("파티 입장은 파티장이 신청합니다."); return false; }
	for (const FAPDungeonEntrantStatus& Status : GetEntrantStatuses())
	{
		if (!Status.bReady) { OutReason = FString::Printf(TEXT("%s: %s"), *Status.Name, *Status.Problem); return false; }
	}
	OutReason.Reset();
	return true;
}

void UAPDungeonEntryWidget::SelectDifficulty(int32 Index)
{
	const int32 Count = GetDifficultyCount();
	SelectedDifficulty = Count > 0 ? (Index % Count + Count) % Count : 0;
	Refresh();
}

void UAPDungeonEntryWidget::Refresh()
{
	FAPDungeonRow Row;
	const bool bHasRow = GetDungeonRow(Row);
	const FAPDungeonDifficulty Difficulty = GetDifficulty(SelectedDifficulty);
	if (DungeonNameText) DungeonNameText->SetText(bHasRow ? Row.DisplayName : FText::FromName(DungeonId));
	if (DescriptionText) DescriptionText->SetText(bHasRow ? Row.Description : FText::GetEmpty());
	if (DifficultyText) DifficultyText->SetText(Difficulty.Name);
	if (RequirementText)
	{
		FString Text = FString::Printf(TEXT("요구 레벨 %d"), Difficulty.RequiredLevel);
		if (bHasRow && Row.MaxPlayers > 0) Text += FString::Printf(TEXT(" · 최대 %d명"), Row.MaxPlayers);
		const float Limit = Difficulty.TimeLimit;
		if (Limit > 0.0f) Text += FString::Printf(TEXT(" · 제한 시간 %d분"), FMath::CeilToInt(Limit / 60.0f));
		RequirementText->SetText(FText::FromString(Text));
	}
	if (RemainingText)
	{
		const int32 Remaining = GetRemainingEntries();
		RemainingText->SetText(FText::FromString(Remaining < 0 ? TEXT("입장 제한 없음") : FString::Printf(TEXT("오늘 남은 입장 %d / %d"), Remaining, GetDailyLimit())));
	}
	if (PartyStatusText)
	{
		TArray<FString> Lines;
		for (const FAPDungeonEntrantStatus& Status : GetEntrantStatuses())
		{
			Lines.Add(FString::Printf(TEXT("%s%s Lv.%d  %s"), Status.bIsLeader ? TEXT("★") : TEXT(""), *Status.Name, Status.Level, Status.bReady ? TEXT("준비") : *Status.Problem));
		}
		PartyStatusText->SetText(FText::FromString(FString::Join(Lines, TEXT("\n"))));
	}
	FString Reason;
	if (EnterButton) EnterButton->SetIsEnabled(CanEnter(Reason));
	OnDungeonEntryRefreshed();
}

void UAPDungeonEntryWidget::Enter()
{
	FString Reason;
	AAPPlayerController* PC = Cast<AAPPlayerController>(GetOwningPlayer());
	if (!PC) return;
	if (!CanEnter(Reason))
	{
		UAPMMOLibrary::Notify(PC, Reason);
		return;
	}
	PC->ServerRequestDungeon(DungeonId, SelectedDifficulty, Source.Get());
	Close();
}

void UAPDungeonEntryWidget::Close()
{
	if (APNPCBase* Npc = Cast<APNPCBase>(Source.Get())) Npc->EndInteraction(GetOwningPlayerPawn());
	RemoveFromParent();
}

void UAPDungeonEntryWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	// Walking away closes the window.
	const APawn* Pawn = GetOwningPlayerPawn();
	if (!Source.IsValid() || (Pawn && FVector::Dist2D(Pawn->GetActorLocation(), Source->GetActorLocation()) > 650.0f))
	{
		Close();
		return;
	}
	// Party members' levels / states change without a local event.
	RefreshElapsed += InDeltaTime;
	if (RefreshElapsed >= 0.5f) { RefreshElapsed = 0.0f; Refresh(); }
}

// ------------------------------------------------------------------ ready check popup

void UAPDungeonReadyCheckWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (AcceptButton) AcceptButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleAccept);
	if (DeclineButton) DeclineButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleDecline);
}

void UAPDungeonReadyCheckWidget::ShowCheck(int32 InCheckId, FName InDungeonId, int32 InDifficulty, const FString& InLeaderName, float Seconds)
{
	CheckId = InCheckId;
	DungeonId = InDungeonId;
	Difficulty = InDifficulty;
	LeaderName = InLeaderName;
	RemainingSeconds = Seconds;
	if (MessageText)
	{
		MessageText->SetText(FText::FromString(FString::Printf(TEXT("%s 님이 [%s - %s] 입장을 신청했습니다. 함께 입장할까요?"),
			*LeaderName, *GetDungeonName().ToString(), *GetDifficultyName().ToString())));
	}
	OnReadyCheckShown(GetDungeonName(), GetDifficultyName(), LeaderName);
}

FText UAPDungeonReadyCheckWidget::GetDungeonName() const
{
	const FAPDungeonRow* Row = UAPDungeonLibrary::FindDungeonRow(DungeonId);
	return Row ? Row->DisplayName : FText::FromName(DungeonId);
}

FText UAPDungeonReadyCheckWidget::GetDifficultyName() const
{
	return UAPDungeonLibrary::GetDungeonDifficulty(DungeonId, Difficulty).Name;
}

void UAPDungeonReadyCheckWidget::Respond(bool bAccept)
{
	if (AAPPlayerController* PC = Cast<AAPPlayerController>(GetOwningPlayer())) PC->ServerRespondDungeonReadyCheck(CheckId, bAccept);
	RemoveFromParent();
}

void UAPDungeonReadyCheckWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	RemainingSeconds = FMath::Max(0.0f, RemainingSeconds - InDeltaTime);
	if (TimerText) TimerText->SetText(FText::AsNumber(FMath::CeilToInt(RemainingSeconds)));
	if (RemainingSeconds <= 0.0f) RemoveFromParent(); // the server cancels the entry
}

// ------------------------------------------------------------------ in-dungeon HUD

AAPInstanceDirector* UAPInstanceHUDWidget::GetDirector() const
{
	return AAPInstanceDirector::GetInstanceDirector(this);
}

void UAPInstanceHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (LeaveButton) LeaveButton->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleLeaveClicked);
}

void UAPInstanceHUDWidget::LeaveInstance()
{
	if (AAPPlayerController* PC = Cast<AAPPlayerController>(GetOwningPlayer())) PC->ServerLeaveInstance();
}

void UAPInstanceHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	const AAPInstanceDirector* Director = GetDirector();
	if (!Director) return;

	if (DungeonNameText) DungeonNameText->SetText(Director->GetDungeonName());
	if (DifficultyText) DifficultyText->SetText(Director->GetDifficultyName());
	if (ObjectiveText) ObjectiveText->SetText(Director->GetObjectiveText());
	if (TimerText)
	{
		const float Time = Director->GetTimeRemaining();
		TimerText->SetVisibility(Time >= 0.0f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
		if (Time >= 0.0f) TimerText->SetText(FText::FromString(FString::Printf(TEXT("%d:%02d"), FMath::CeilToInt(Time) / 60, FMath::CeilToInt(Time) % 60)));
	}
	const EAPInstanceState State = Director->GetInstanceState();
	if (!bHasState || State != LastState)
	{
		bHasState = true;
		LastState = State;
		OnInstanceHUDStateChanged(State);
	}
}
