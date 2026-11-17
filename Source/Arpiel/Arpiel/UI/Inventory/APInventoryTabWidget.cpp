#include "Arpiel/UI/Inventory/APInventoryTabWidget.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
namespace
{
	FText GetDefaultTabLabel(EAPItemCategory Category)
	{
		switch(Category)
		{
		case EAPItemCategory::Equipment: return FText::FromString(TEXT("장비"));
		case EAPItemCategory::Consumable: return FText::FromString(TEXT("소비"));
		case EAPItemCategory::Material: return FText::FromString(TEXT("재료"));
		case EAPItemCategory::Growth: return FText::FromString(TEXT("성장"));
		case EAPItemCategory::Quest: return FText::FromString(TEXT("퀘스트"));
		default: return FText::FromString(TEXT("기타"));
		}
	}
}
void UAPInventoryTabWidget::NativeConstruct(){ Super::NativeConstruct(); CategoryButton->OnClicked.AddUniqueDynamic(this,&ThisClass::HandleClicked); CategoryText->SetText(TabLabel.IsEmpty() ? GetDefaultTabLabel(Category) : TabLabel); SetSelected(bSelected); }
void UAPInventoryTabWidget::SetSelected(bool bInSelected){ bSelected=bInSelected; if(CategoryButton && bTintButtonBackgroundOnSelection) CategoryButton->SetBackgroundColor(bSelected?SelectedBackground:UnselectedBackground); if(CategoryText) CategoryText->SetColorAndOpacity(FSlateColor(bSelected?SelectedTextColor:UnselectedTextColor)); }
void UAPInventoryTabWidget::HandleClicked(){ OnTabSelected.Broadcast(Category); }
