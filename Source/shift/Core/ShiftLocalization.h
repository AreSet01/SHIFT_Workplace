#pragma once

#include "CoreMinimal.h"
#include "Core/ShiftTypes.h"

namespace ShiftLoc
{
	SHIFT_API EShiftLanguage Get();
	SHIFT_API void Set(EShiftLanguage InLanguage);
	SHIFT_API bool IsEN();

	inline const TCHAR* Pick(const TCHAR* En, const TCHAR* Zh)
	{
		return IsEN() ? (En ? En : TEXT("")) : (Zh ? Zh : TEXT(""));
	}

	inline FString Str(const TCHAR* En, const TCHAR* Zh)
	{
		return FString(Pick(En, Zh));
	}

	inline FText Text(const TCHAR* En, const TCHAR* Zh)
	{
		return FText::FromStringView(Pick(En, Zh));
	}
}
