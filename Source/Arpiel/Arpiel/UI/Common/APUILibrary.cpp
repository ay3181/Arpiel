#include "Arpiel/UI/Common/APUILibrary.h"

#include "Arpiel/Item/APItemDataAsset.h"
#include "Arpiel/Item/APItemTypes.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "Kismet/GameplayStatics.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Blueprint/WidgetTree.h"

TArray<UWidget*> UAPUILibrary::GetDesignerWidgets(UObject* BlueprintAsset)
{
	TArray<UWidget*> Widgets;
	if (BlueprintAsset)
	{
		if (UWidgetTree* Tree = FindObject<UWidgetTree>(BlueprintAsset, TEXT("WidgetTree"))) Tree->GetAllWidgets(Widgets);
	}
	return Widgets;
}

bool UAPUILibrary::ApplyCharacterPreview(const UObject* WorldContextObject, const FDataTableRowHandle& CharacterRow, FName ActorTag)
{
	if (ActorTag.IsNone() || CharacterRow.IsNull()) return false;
	const auto* Data = CharacterRow.GetRow<FPlayerCharacterDataRow>(TEXT("CharacterPreview"));
	if (!Data || !Data->SkeletalMesh) return false;
	TArray<AActor*> Actors;
	UGameplayStatics::GetAllActorsWithTag(WorldContextObject, ActorTag, Actors);
	for (AActor* Actor : Actors)
	{
		if (USkeletalMeshComponent* Mesh = Actor->FindComponentByClass<USkeletalMeshComponent>())
		{
			Mesh->SetSkeletalMeshAsset(Data->SkeletalMesh);
			Mesh->SetAnimInstanceClass(Data->AnimationBlueprint);
			return true;
		}
	}
	return false;
}

bool UAPUILibrary::ApplyCharacterTitlePreview(const UObject* WorldContextObject, const FDataTableRowHandle& CharacterRow, FName ActorTag, bool bCreationPreview)
{
	if (ActorTag.IsNone() || CharacterRow.IsNull()) return false;
	const FPlayerCharacterDataRow* Data = CharacterRow.GetRow<FPlayerCharacterDataRow>(TEXT("TitleCharacterPreview"));
	if (!Data || !Data->SkeletalMesh) return false;

	TArray<AActor*> Actors;
	UGameplayStatics::GetAllActorsWithTag(WorldContextObject, ActorTag, Actors);
	for (AActor* Actor : Actors)
	{
		if (USkeletalMeshComponent* Mesh = Actor->FindComponentByClass<USkeletalMeshComponent>())
		{
			Mesh->SetSkeletalMeshAsset(Data->SkeletalMesh);
			const TSubclassOf<UAnimInstance> PreviewAnimBP = Data->TitleAnimationBlueprint
				? Data->TitleAnimationBlueprint : Data->AnimationBlueprint;
			if (PreviewAnimBP)
			{
				Mesh->SetAnimInstanceClass(PreviewAnimBP);
			}

			UAnimInstance* AnimInstance = Mesh->GetAnimInstance();
			if (!AnimInstance) return false;
			AnimInstance->Montage_Stop(0.25f);
			UAnimMontage* Montage = bCreationPreview ? Data->TitleCreateMontage : Data->TitleSelectMontage;
			if (Montage)
			{
				AnimInstance->Montage_Play(Montage, 1.0f, EMontagePlayReturnType::MontageLength, 0.25f, true);
			}
			return true;
		}
	}
	return false;
}

bool UAPUILibrary::ClearCharacterPreview(const UObject* WorldContextObject, FName ActorTag)
{
	if (ActorTag.IsNone()) return false;
	TArray<AActor*> Actors;
	UGameplayStatics::GetAllActorsWithTag(WorldContextObject, ActorTag, Actors);
	for (AActor* Actor : Actors)
	{
		if (USkeletalMeshComponent* Mesh = Actor->FindComponentByClass<USkeletalMeshComponent>())
		{
			if (UAnimInstance* AnimInstance = Mesh->GetAnimInstance())
			{
				AnimInstance->Montage_Stop(0.2f);
			}
			Mesh->SetSkeletalMeshAsset(nullptr);
			return true;
		}
	}
	return false;
}

bool UAPUILibrary::GetCharacterDataFromRow(const FDataTableRowHandle& CharacterRow, FPlayerCharacterDataRow& OutData)
{
	if (const FPlayerCharacterDataRow* Row = CharacterRow.GetRow<FPlayerCharacterDataRow>(TEXT("UAPUILibrary")))
	{
		OutData = *Row;
		return true;
	}
	return false;
}

UTexture2D* UAPUILibrary::GetWeaponIcon(const FDataTableRowHandle& CharacterRow)
{
	const FPlayerCharacterDataRow* Row = CharacterRow.GetRow<FPlayerCharacterDataRow>(TEXT("UAPUILibrary"));
	return Row ? Row->WeaponIcon.LoadSynchronous() : nullptr;
}

UTexture2D* UAPUILibrary::GetHeadPortrait(const FDataTableRowHandle& CharacterRow)
{
	const FPlayerCharacterDataRow* Row = CharacterRow.GetRow<FPlayerCharacterDataRow>(TEXT("UAPUILibrary"));
	if (!Row) return nullptr;
	return !Row->HeadPortrait.IsNull() ? Row->HeadPortrait.LoadSynchronous() : Row->Portrait.LoadSynchronous();
}

UTexture2D* UAPUILibrary::GetCertificatePhoto(const FDataTableRowHandle& CharacterRow)
{
	const FPlayerCharacterDataRow* Row = CharacterRow.GetRow<FPlayerCharacterDataRow>(TEXT("UAPUILibrary"));
	if (!Row) return nullptr;
	return !Row->CertificatePortrait.IsNull() ? Row->CertificatePortrait.LoadSynchronous() : Row->Portrait.LoadSynchronous();
}

UTexture2D* UAPUILibrary::GetUltimateGaugeImage(const FDataTableRowHandle& CharacterRow)
{
	const FPlayerCharacterDataRow* Row = CharacterRow.GetRow<FPlayerCharacterDataRow>(TEXT("UAPUILibrary"));
	return Row ? Row->UltimateGaugeImage.LoadSynchronous() : nullptr;
}

FText UAPUILibrary::GetClassDisplayName(const FDataTableRowHandle& CharacterRow)
{
	const FPlayerCharacterDataRow* Row = CharacterRow.GetRow<FPlayerCharacterDataRow>(TEXT("UAPUILibrary"));
	if (!Row) return FText::GetEmpty();
	if (!Row->ClassDisplayName.IsEmpty()) return Row->ClassDisplayName;
	const UEnum* ClassEnum = StaticEnum<EAPCharacterClass>();
	return ClassEnum ? ClassEnum->GetDisplayNameTextByValue(static_cast<int64>(Row->CharacterClass)) : FText::GetEmpty();
}

static UAPItemDataAsset* APResolveItemRow(const UObject* WorldContextObject, const FDataTableRowHandle& ItemRow)
{
	if (!ItemRow.DataTable || ItemRow.RowName.IsNone()) return nullptr;
	FAPItemRef Ref;
	Ref.Row = ItemRow;
	return Ref.Resolve(WorldContextObject);
}

UTexture2D* UAPUILibrary::GetItemRowIcon(const UObject* WorldContextObject, const FDataTableRowHandle& ItemRow)
{
	const UAPItemDataAsset* Item = APResolveItemRow(WorldContextObject, ItemRow);
	return Item ? Item->GetItemIcon() : nullptr;
}

FText UAPUILibrary::GetItemRowName(const UObject* WorldContextObject, const FDataTableRowHandle& ItemRow)
{
	const UAPItemDataAsset* Item = APResolveItemRow(WorldContextObject, ItemRow);
	return Item ? Item->GetItemDisplayName() : FText::FromName(ItemRow.RowName);
}

FText UAPUILibrary::FormatLevel(int32 Level)
{
	return FText::FromString(FString::Printf(TEXT("LV.%d"), Level));
}

FText UAPUILibrary::GetGuildRankText(EAPGuildRank Rank)
{
	switch (Rank)
	{
	case EAPGuildRank::Master: return NSLOCTEXT("Guild", "RankMasterShort", "길드장");
	case EAPGuildRank::Officer: return NSLOCTEXT("Guild", "RankOfficerShort", "부길드장");
	case EAPGuildRank::Member: return NSLOCTEXT("Guild", "RankMemberShort", "길드원");
	default: return FText::GetEmpty();
	}
}

void UAPUILibrary::SetImageTexture(UImage* Image, UTexture2D* Texture, bool bCollapseWhenEmpty)
{
	if (!Image) return;
	if (Texture)
	{
		Image->SetBrushFromTexture(Texture);
		Image->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	else if (bCollapseWhenEmpty)
	{
		Image->SetVisibility(ESlateVisibility::Collapsed);
	}
}
