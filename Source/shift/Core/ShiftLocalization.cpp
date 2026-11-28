#include "Core/ShiftLocalization.h"

namespace ShiftLoc
{
	static EShiftLanguage GActiveLanguage = EShiftLanguage::English;

	EShiftLanguage Get()
	{
		return GActiveLanguage;
	}

	void Set(EShiftLanguage InLanguage)
	{
		GActiveLanguage = InLanguage;
	}

	bool IsEN()
	{
		return GActiveLanguage == EShiftLanguage::English;
	}
}
