#include "Arpiel/MMO/APDungeonTypes.h"

#include "Arpiel/Core/APMMOSettings.h"
#include "Engine/DataTable.h"

FAPDungeonDifficulty FAPDungeonRow::GetDifficulty(int32 Index) const
{
	if (Difficulties.IsValidIndex(Index)) return Difficulties[Index];
	if (Difficulties.Num() > 0) return Difficulties[0];
	FAPDungeonDifficulty Default;
	Default.Name = NSLOCTEXT("Dungeon", "NormalDifficulty", "보통");
	return Default;
}

const FAPDungeonRow* UAPDungeonLibrary::FindDungeonRow(FName DungeonId)
{
	if (DungeonId.IsNone()) return nullptr;
	const UDataTable* Table = GetDefault<UAPMMOSettings>()->DungeonTable.LoadSynchronous();
	return Table ? Table->FindRow<FAPDungeonRow>(DungeonId, TEXT("Dungeon"), false) : nullptr;
}

bool UAPDungeonLibrary::GetDungeonRow(FName DungeonId, FAPDungeonRow& OutRow)
{
	if (const FAPDungeonRow* Row = FindDungeonRow(DungeonId))
	{
		OutRow = *Row;
		return true;
	}
	return false;
}

TArray<FName> UAPDungeonLibrary::GetAllDungeonIds()
{
	const UDataTable* Table = GetDefault<UAPMMOSettings>()->DungeonTable.LoadSynchronous();
	return Table ? Table->GetRowNames() : TArray<FName>();
}

FAPDungeonDifficulty UAPDungeonLibrary::GetDungeonDifficulty(FName DungeonId, int32 DifficultyIndex)
{
	const FAPDungeonRow* Row = FindDungeonRow(DungeonId);
	return Row ? Row->GetDifficulty(DifficultyIndex) : FAPDungeonRow().GetDifficulty(0);
}
