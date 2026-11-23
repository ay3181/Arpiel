#include "Arpiel/UI/Inventory/APInventoryWidget.h"
#include "Arpiel/Character/Player/APPlayerState.h"
#include "Arpiel/UI/Inventory/APInventoryGridWidget.h"
#include "Arpiel/UI/Inventory/APInventoryTabWidget.h"
#include "GameFramework/PlayerController.h"
void UAPInventoryWidget::NativeConstruct(){ Super::NativeConstruct(); BindInventory(); for(UAPInventoryTabWidget* Tab : {EquipmentTab.Get(),ConsumableTab.Get(),MaterialTab.Get(),GrowthTab.Get(),QuestTab.Get(),MiscellaneousTab.Get()}) if(Tab) Tab->OnTabSelected.AddUObject(this,&ThisClass::HandleTabSelected); SetActiveCategory(ActiveCategory); }
void UAPInventoryWidget::OnPushed_Implementation(){ BindInventory(); SetActiveCategory(ActiveCategory); }
void UAPInventoryWidget::SetActiveCategory(EAPItemCategory NewCategory){ ActiveCategory=NewCategory; if(WBP_InventoryGrid) WBP_InventoryGrid->SetActiveCategory(NewCategory); UpdateTabs(); }
void UAPInventoryWidget::BindInventory(){ if(WBP_InventoryGrid && GetOwningPlayer()) if(AAPPlayerState* State=GetOwningPlayer()->GetPlayerState<AAPPlayerState>()) WBP_InventoryGrid->SetInventoryComponent(State->GetInventory()); }
void UAPInventoryWidget::UpdateTabs(){ for(UAPInventoryTabWidget* Tab : {EquipmentTab.Get(),ConsumableTab.Get(),MaterialTab.Get(),GrowthTab.Get(),QuestTab.Get(),MiscellaneousTab.Get()}) if(Tab) Tab->SetSelected(Tab->GetCategory()==ActiveCategory); }
void UAPInventoryWidget::HandleTabSelected(EAPItemCategory Category){ SetActiveCategory(Category); }
