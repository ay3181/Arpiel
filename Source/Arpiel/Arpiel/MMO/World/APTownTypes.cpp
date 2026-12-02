#include "Arpiel/MMO/World/APTownTypes.h"

#include "Arpiel/Core/APMMOSettings.h"
#include "Engine/DataTable.h"

static UDataTable* APGetTownStopTable()
{
	const UAPMMOSettings* Settings = GetDefault<UAPMMOSettings>();
	return Settings && !Settings->TownStopTable.IsNull() ? Settings->TownStopTable.LoadSynchronous() : nullptr;
}

const FAPTownStopRow* UAPTownLibrary::FindTownStopRow(FName StopId)
{
	const UDataTable* Table = APGetTownStopTable();
	return Table && !StopId.IsNone() ? Table->FindRow<FAPTownStopRow>(StopId, TEXT("UAPTownLibrary::FindTownStopRow"), false) : nullptr;
}

bool UAPTownLibrary::GetTownStopRow(FName StopId, FAPTownStopRow& OutRow)
{
	if (const FAPTownStopRow* Row = FindTownStopRow(StopId))
	{
		OutRow = *Row;
		return true;
	}
	return false;
}

TArray<FName> UAPTownLibrary::GetAllTownStopIds()
{
	TArray<FName> Result;
	const UDataTable* Table = APGetTownStopTable();
	if (!Table) return Result;
	Result = Table->GetRowNames();
	Result.StableSort([Table](const FName& A, const FName& B)
	{
		const FAPTownStopRow* RowA = Table->FindRow<FAPTownStopRow>(A, TEXT("Sort"), false);
		const FAPTownStopRow* RowB = Table->FindRow<FAPTownStopRow>(B, TEXT("Sort"), false);
		return (RowA ? RowA->SortOrder : 0) < (RowB ? RowB->SortOrder : 0);
	});
	return Result;
}
