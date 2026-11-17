#include "Arpiel/UI/Inventory/APGoldWidget.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"
void UAPGoldWidget::NativeConstruct(){ Super::NativeConstruct(); BindPlayerState(); RefreshGold(); }
void UAPGoldWidget::NativeDestruct(){ if(PlayerState.IsValid()) PlayerState->OnGoldChanged.RemoveAll(this); PlayerState.Reset(); Super::NativeDestruct(); }
void UAPGoldWidget::RefreshGold(){ BindPlayerState(); if(GoldText) GoldText->SetText(FText::Format(FText::FromString(TEXT("{0}  {1}")),CurrencyLabel,FText::AsNumber(PlayerState.IsValid()?PlayerState->GetGold():0))); }
void UAPGoldWidget::BindPlayerState(){ AAPPlayerState* NewState=GetOwningPlayer()?GetOwningPlayer()->GetPlayerState<AAPPlayerState>():nullptr; if(PlayerState.Get()==NewState) return; if(PlayerState.IsValid()) PlayerState->OnGoldChanged.RemoveAll(this); PlayerState=NewState; if(PlayerState.IsValid()) PlayerState->OnGoldChanged.AddUObject(this,&ThisClass::HandleGoldChanged); }
void UAPGoldWidget::HandleGoldChanged(int32){ RefreshGold(); }
