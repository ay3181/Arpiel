#include "Arpiel/MMO/Dungeon/APDungeonTypes.h"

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

const FAPDungeonRegionRow* UAPDungeonLibrary::FindDungeonRegionRow(FName RegionId)
{
	if (RegionId.IsNone()) return nullptr;
	const UDataTable* Table = GetDefault<UAPMMOSettings>()->DungeonRegionTable.LoadSynchronous();
	return Table ? Table->FindRow<FAPDungeonRegionRow>(RegionId, TEXT("DungeonRegion"), false) : nullptr;
}

bool UAPDungeonLibrary::GetDungeonRegionRow(FName RegionId, FAPDungeonRegionRow& OutRow)
{
	if (const FAPDungeonRegionRow* Row = FindDungeonRegionRow(RegionId))
	{
		OutRow = *Row;
		return true;
	}
	return false;
}

TArray<FName> UAPDungeonLibrary::GetDungeonsInRegion(FName RegionId)
{
	TArray<FName> Result;
	if (RegionId.IsNone()) return Result;
	for (const FName& DungeonId : GetAllDungeonIds())
	{
		if (const FAPDungeonRow* Row = FindDungeonRow(DungeonId); Row && Row->RegionId == RegionId) Result.Add(DungeonId);
	}
	return Result;
}
