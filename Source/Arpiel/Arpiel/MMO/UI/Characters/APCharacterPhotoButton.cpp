#include "Arpiel/MMO/UI/Characters/APCharacterPhotoButton.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/VerticalBox.h"
#include "Engine/Texture2D.h"

void UAPCharacterPhotoButton::InitializePhoto(int32 Index)
{
	PhotoIndex = Index;
	OnClicked.AddUniqueDynamic(this, &UAPCharacterPhotoButton::HandleClicked);
}

void UAPCharacterPhotoButton::HandleClicked()
{
	OnPhotoClicked.Broadcast(PhotoIndex);
}

UAPCharacterPhotoButton* APCharacterPhotoGrid::AddCell(UWidgetTree* Tree, UUniformGridPanel* Grid, int32 Index, UTexture2D* Photo, const FText& Caption)
{
	if (!Tree || !Grid || Index < 0 || Index >= 6) return nullptr;
	UAPCharacterPhotoButton* Button = Tree->ConstructWidget<UAPCharacterPhotoButton>();
	USizeBox* CardSize = Tree->ConstructWidget<USizeBox>();
	UVerticalBox* CardContent = Tree->ConstructWidget<UVerticalBox>();
	UImage* PhotoImage = Tree->ConstructWidget<UImage>();
	UTextBlock* CaptionText = Tree->ConstructWidget<UTextBlock>();
	if (!Button || !CardSize || !CardContent || !PhotoImage || !CaptionText) return nullptr;

	Button->InitializePhoto(Index);
	CardSize->SetWidthOverride(120.0f);
	CardSize->SetHeightOverride(160.0f);
	if (Photo) PhotoImage->SetBrushFromTexture(Photo, true);
	CaptionText->SetText(Caption);
	CaptionText->SetJustification(ETextJustify::Center);
	CardContent->AddChildToVerticalBox(PhotoImage);
	CardContent->AddChildToVerticalBox(CaptionText);
	CardSize->AddChild(CardContent);
	Button->AddChild(CardSize);
	if (UUniformGridSlot* GridCell = Grid->AddChildToUniformGrid(Button, Index / 3, Index % 3))
	{
		GridCell->SetHorizontalAlignment(HAlign_Center);
		GridCell->SetVerticalAlignment(VAlign_Center);
	}
	return Button;
}
