#include "Arpiel/Item/APItemDataAsset.h"

int32 UAPItemDataAsset::GetMaxStackSize() const
{
	switch (Category)
	{
	case EAPItemCategory::Consumable: return 50;
	case EAPItemCategory::Material:
	case EAPItemCategory::Miscellaneous: return 99;
	default: return 1; // Equipment and quest items never stack.
	}
}
