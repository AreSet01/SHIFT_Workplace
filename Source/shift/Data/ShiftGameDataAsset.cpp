// Fill out your copyright notice in the Description page of Project Settings.

#include "Data/ShiftGameDataAsset.h"
#include "Core/ShiftLocalization.h"
#include "UI/ShiftPixelWidgetUtils.h"
#include "shift.h"

namespace ShiftDataAssetInternal
{
	static const UDataTable* ResolveTableOrLoadDefault(const TObjectPtr<UDataTable>& BoundSlot, const TCHAR* DefaultAssetPath, const TCHAR* TableLabel, bool bWarnIfMissing = true)
	{
		if (BoundSlot)
		{
			return BoundSlot.Get();
		}
		if (DefaultAssetPath && DefaultAssetPath[0] != TEXT('\0'))
		{
			if (const UDataTable* Loaded = LoadObject<UDataTable>(nullptr, DefaultAssetPath, nullptr, LOAD_NoWarn | LOAD_Quiet))
			{
				return Loaded;
			}
		}
		if (bWarnIfMissing)
		{
			UE_LOG(LogShift, Warning, TEXT("UShiftGameDataAsset::LoadOrInitData - 未找到配表 [%s]（默认路径：%s），对应数据缓存为空。"),
				TableLabel ? TableLabel : TEXT("Unknown"),
				DefaultAssetPath ? DefaultAssetPath : TEXT("None"));
		}
		return nullptr;
	}

	static const UDataTable* ResolveLocalizedTable(
		const TObjectPtr<UDataTable>& ZhSlot,
		const TCHAR* ZhDefaultPath,
		const TCHAR* ZhLabel,
		const TObjectPtr<UDataTable>& EnSlot,
		const TCHAR* EnDefaultPath,
		const TCHAR* EnLabel)
	{
		if (ShiftLoc::IsEN())
		{
			if (const UDataTable* EnTable = ResolveTableOrLoadDefault(EnSlot, EnDefaultPath, EnLabel, false))
			{
				return EnTable;
			}
			UE_LOG(LogShift, Warning, TEXT("UShiftGameDataAsset::LoadOrInitData - 未找到英文配表 [%s]（默认路径：%s），回退至中文配表 [%s]。"),
				EnLabel ? EnLabel : TEXT("Unknown_EN"),
				EnDefaultPath ? EnDefaultPath : TEXT("None"),
				ZhLabel ? ZhLabel : TEXT("Unknown"));
		}
		return ResolveTableOrLoadDefault(ZhSlot, ZhDefaultPath, ZhLabel, true);
	}
}

UShiftGameDataAsset::UShiftGameDataAsset()
{
	MaxAttributes = { 6, 8, 8 };
	ReplyTypeErrorPunish = { 0, -1, 1 };
	LowKPIOvertimePunish = { 0, 0, 0 };
	OvertimeEnergyRecoveryPenalty = 2;
	HighBlameScoldingThreshold = 4;
	HighBlameScoldingPunish = { 0, 0, 1 };

	// 周一~周五渐进难度曲线：一上手稳打到周三体验高压转折，熟练后 3~4 局即可通关
	DailyKPITargets = { 6, 7, 8, 9, 10 };
	DailyMorningBlamePressure = { 0, 0, 1, 2, 2 };
	DailyHighBlameScoldingThresholds = { 5, 4, 3, 3, 2 };
	DailyHighBlameScoldingPunishes = {
		{ 0, 0, 1 },
		{ 0, 0, 1 },
		{ 0, 0, 2 },
		{ 0, 0, 2 },
		{ 0, 0, 2 }
	};
	DailyLowKPIOvertimePunishes = {
		{ 0, 0, 0 },
		{ 0, 0, 1 },
		{ 0, 0, 1 },
		{ 0, 0, 2 },
		{ 0, 0, 2 }
	};
	DailyOvertimeEnergyRecoveryPenalties = { 2, 2, 2, 3, 3 };
	DailyMorningEnergyRecoveries = { 8, 4, 3, 2, 2 };
	DailyBackfireExtraPunishes = {
		{ 0, 0, 0 },
		{ 0, 0, 0 },
		{ 0, 0, 1 },
		{ 0, -1, 1 },
		{ 0, -1, 2 }
	};
	DailySlackExtraBlame = { 0, 0, 1, 1, 1 };
	DailyMismatchPunishes = {
		{ 0, 0, 1 },
		{ 0, -1, 1 },
		{ 0, -1, 2 },
		{ 0, -1, 2 },
		{ 0, -1, 2 }
	};
	DailyColleagueOvernightBlameDecay = { 1, 1, 1, 0 };
	DailyEventTypeWeights = {
		FVector(1.2f, 0.7f, 1.1f),
		FVector(1.0f, 1.0f, 1.0f),
		FVector(1.0f, 1.3f, 0.8f),
		FVector(0.9f, 1.5f, 0.7f),
		FVector(0.9f, 1.6f, 0.6f)
	};
	MaxDailyKPIOverflowBlameReduce = 1;
	MaxDailyKPIOverflowCarry = 1;
}

void UShiftGameDataAsset::LoadOrInitData()
{
	using namespace ShiftDataAssetInternal;

	Colleagues.Empty();
	Cards.Empty();
	Events.Empty();
	ReplyGroups.Empty();
	Perks.Empty();
	MorningStoryLines.Empty();
	RichKeywords.Empty();
	PlaystyleTitles.Empty();

	static const FString ContextStr(TEXT("UShiftGameDataAsset::LoadOrInitData"));

	// 1. 同事档案表（含发火、顶班与怨念负面配置）
	if (const UDataTable* EffectiveColleagueTable = ResolveLocalizedTable(
		ColleagueTable, TEXT("/Game/Table/DT_ShiftColleagues.DT_ShiftColleagues"), TEXT("DT_ShiftColleagues"),
		ColleagueTable_EN, TEXT("/Game/Table/EN/DT_ShiftColleagues_EN.DT_ShiftColleagues_EN"), TEXT("DT_ShiftColleagues_EN")))
	{
		TArray<FShiftColleagueDefinition*> Rows;
		EffectiveColleagueTable->GetAllRows<FShiftColleagueDefinition>(ContextStr, Rows);
		for (const FShiftColleagueDefinition* Row : Rows)
		{
			if (Row && Row->ColleagueId != EShiftColleagueId::None)
			{
				Colleagues.Add(*Row);
			}
		}
	}

	// 2. 双面卡牌表（含正反面精炼短句 ConciseDesc）
	if (const UDataTable* EffectiveCardTable = ResolveLocalizedTable(
		CardTable, TEXT("/Game/Table/DT_ShiftCards.DT_ShiftCards"), TEXT("DT_ShiftCards"),
		CardTable_EN, TEXT("/Game/Table/EN/DT_ShiftCards_EN.DT_ShiftCards_EN"), TEXT("DT_ShiftCards_EN")))
	{
		TArray<FShiftCardDefinition*> Rows;
		EffectiveCardTable->GetAllRows<FShiftCardDefinition>(ContextStr, Rows);
		for (const FShiftCardDefinition* Row : Rows)
		{
			if (Row && !Row->CardId.IsNone())
			{
				Cards.Add(*Row);
			}
		}
	}

	// 3. 阶段事件表（含折叠态精炼句 ConciseText）
	if (const UDataTable* EffectiveEventTable = ResolveLocalizedTable(
		EventTable, TEXT("/Game/Table/DT_ShiftEvents.DT_ShiftEvents"), TEXT("DT_ShiftEvents"),
		EventTable_EN, TEXT("/Game/Table/EN/DT_ShiftEvents_EN.DT_ShiftEvents_EN"), TEXT("DT_ShiftEvents_EN")))
	{
		TArray<FShiftEventDefinition*> Rows;
		EffectiveEventTable->GetAllRows<FShiftEventDefinition>(ContextStr, Rows);
		for (const FShiftEventDefinition* Row : Rows)
		{
			if (Row && !Row->EventId.IsNone())
			{
				Events.Add(*Row);
			}
		}
	}

	// 4. 二段交锋分支回复池（同时缓存每条分支的 DataTable RowName 供切换语言时重水合）
	if (const UDataTable* EffectiveReplyTable = ResolveLocalizedTable(
		ReplyTable, TEXT("/Game/Table/DT_ShiftReplies.DT_ShiftReplies"), TEXT("DT_ShiftReplies"),
		ReplyTable_EN, TEXT("/Game/Table/EN/DT_ShiftReplies_EN.DT_ShiftReplies_EN"), TEXT("DT_ShiftReplies_EN")))
	{
		EffectiveReplyTable->ForeachRow<FShiftReplyBranch>(ContextStr, [this](const FName& Key, const FShiftReplyBranch& Value)
		{
			if (!Value.ReplyGroupId.IsNone())
			{
				FShiftReplyBranch BranchCopy = Value;
				BranchCopy.BranchRowName = Key;
				ReplyGroups.FindOrAdd(Value.ReplyGroupId).Add(MoveTemp(BranchCopy));
			}
		});
		for (TPair<FName, TArray<FShiftReplyBranch>>& GroupPair : ReplyGroups)
		{
			GroupPair.Value.StableSort([](const FShiftReplyBranch& A, const FShiftReplyBranch& B)
			{
				return A.BranchRowName.LexicalLess(B.BranchRowName);
			});
		}
	}

	// 5. 每日下班锦囊池
	if (const UDataTable* EffectivePerkTable = ResolveLocalizedTable(
		PerkTable, TEXT("/Game/Table/DT_ShiftPerks.DT_ShiftPerks"), TEXT("DT_ShiftPerks"),
		PerkTable_EN, TEXT("/Game/Table/EN/DT_ShiftPerks_EN.DT_ShiftPerks_EN"), TEXT("DT_ShiftPerks_EN")))
	{
		TArray<FShiftPerkDefinition*> Rows;
		EffectivePerkTable->GetAllRows<FShiftPerkDefinition>(ContextStr, Rows);
		for (const FShiftPerkDefinition* Row : Rows)
		{
			if (Row && !Row->PerkId.IsNone())
			{
				Perks.Add(*Row);
			}
		}
	}

	// 6. 每日早会小剧场（五天主线 + 动态局势彩蛋合一）
	if (const UDataTable* EffectiveMorningTable = ResolveLocalizedTable(
		MorningStoryTable, TEXT("/Game/Table/DT_ShiftMorningStory.DT_ShiftMorningStory"), TEXT("DT_ShiftMorningStory"),
		MorningStoryTable_EN, TEXT("/Game/Table/EN/DT_ShiftMorningStory_EN.DT_ShiftMorningStory_EN"), TEXT("DT_ShiftMorningStory_EN")))
	{
		TArray<FShiftMorningLineDefinition*> Rows;
		EffectiveMorningTable->GetAllRows<FShiftMorningLineDefinition>(ContextStr, Rows);
		for (const FShiftMorningLineDefinition* Row : Rows)
		{
			if (Row && !Row->LineText.IsEmpty())
			{
				MorningStoryLines.Add(*Row);
			}
		}
	}

	// 7. 富文本高信号关键词自动高亮词库
	if (const UDataTable* EffectiveKeywordTable = ResolveLocalizedTable(
		RichKeywordTable, TEXT("/Game/Table/DT_ShiftRichKeywords.DT_ShiftRichKeywords"), TEXT("DT_ShiftRichKeywords"),
		RichKeywordTable_EN, TEXT("/Game/Table/EN/DT_ShiftRichKeywords_EN.DT_ShiftRichKeywords_EN"), TEXT("DT_ShiftRichKeywords_EN")))
	{
		TArray<FShiftRichKeywordRule*> Rows;
		EffectiveKeywordTable->GetAllRows<FShiftRichKeywordRule>(ContextStr, Rows);
		for (const FShiftRichKeywordRule* Row : Rows)
		{
			if (Row && !Row->Keyword.IsEmpty() && !Row->StyleTag.IsNone())
			{
				RichKeywords.Add(*Row);
			}
		}
		RichKeywords.StableSort([](const FShiftRichKeywordRule& A, const FShiftRichKeywordRule& B)
		{
			return A.SortOrder < B.SortOrder;
		});
	}
	ShiftPixelWidgetUtils::SetRichKeywordRules(RichKeywords);

	// 8. 周五结局/失败周报打法称号评定表
	if (const UDataTable* EffectiveTitleTable = ResolveLocalizedTable(
		PlaystyleTitleTable, TEXT("/Game/Table/DT_ShiftPlaystyleTitles.DT_ShiftPlaystyleTitles"), TEXT("DT_ShiftPlaystyleTitles"),
		PlaystyleTitleTable_EN, TEXT("/Game/Table/EN/DT_ShiftPlaystyleTitles_EN.DT_ShiftPlaystyleTitles_EN"), TEXT("DT_ShiftPlaystyleTitles_EN")))
	{
		TArray<FShiftPlaystyleTitleDefinition*> Rows;
		EffectiveTitleTable->GetAllRows<FShiftPlaystyleTitleDefinition>(ContextStr, Rows);
		for (const FShiftPlaystyleTitleDefinition* Row : Rows)
		{
			if (Row && !Row->TitleText.IsEmpty())
			{
				PlaystyleTitles.Add(*Row);
			}
		}
		PlaystyleTitles.StableSort([](const FShiftPlaystyleTitleDefinition& A, const FShiftPlaystyleTitleDefinition& B)
		{
			return A.Priority < B.Priority;
		});
	}
}

void UShiftGameDataAsset::GetMorningStoryLinesForDay(int32 InDayIndex, TArray<FShiftMorningLineDefinition>& OutLines) const
{
	OutLines.Empty();
	for (const FShiftMorningLineDefinition& Line : MorningStoryLines)
	{
		if (Line.TriggerType == EShiftMorningTriggerType::ScheduledDay && Line.DayIndex == InDayIndex)
		{
			OutLines.Add(Line);
		}
	}
	OutLines.StableSort([](const FShiftMorningLineDefinition& A, const FShiftMorningLineDefinition& B)
	{
		return A.LineOrder < B.LineOrder;
	});
}

void UShiftGameDataAsset::GetMorningReactiveLines(TArray<FShiftMorningLineDefinition>& OutLines) const
{
	OutLines.Empty();
	for (const FShiftMorningLineDefinition& Line : MorningStoryLines)
	{
		if (Line.TriggerType != EShiftMorningTriggerType::ScheduledDay &&
			Line.TriggerType != EShiftMorningTriggerType::FridayBothColleaguesLeft)
		{
			OutLines.Add(Line);
		}
	}
	OutLines.StableSort([](const FShiftMorningLineDefinition& A, const FShiftMorningLineDefinition& B)
	{
		return A.ReactivePriority < B.ReactivePriority;
	});
}

bool UShiftGameDataAsset::FindMorningOverrideLine(EShiftMorningTriggerType TriggerType, int32 InDayIndex, FShiftMorningLineDefinition& OutLine) const
{
	for (const FShiftMorningLineDefinition& Line : MorningStoryLines)
	{
		if (Line.TriggerType == TriggerType && (Line.DayIndex < 0 || Line.DayIndex == InDayIndex))
		{
			OutLine = Line;
			return true;
		}
	}
	return false;
}

bool UShiftGameDataAsset::GetPerkDefinition(FName PerkId, FShiftPerkDefinition& OutDef) const
{
	for (const FShiftPerkDefinition& Perk : Perks)
	{
		if (Perk.PerkId == PerkId)
		{
			OutDef = Perk;
			return true;
		}
	}
	return false;
}

bool UShiftGameDataAsset::GetCardDefinition(FName CardId, FShiftCardDefinition& OutDef) const
{
	for (const FShiftCardDefinition& Card : Cards)
	{
		if (CardId == Card.CardId)
		{
			OutDef = Card;
			return true;
		}
	}
	return false;
}

bool UShiftGameDataAsset::GetColleagueDefinition(EShiftColleagueId ColleagueId, FShiftColleagueDefinition& OutDef) const
{
	for (const FShiftColleagueDefinition& Colleague : Colleagues)
	{
		if (ColleagueId == Colleague.ColleagueId)
		{
			OutDef = Colleague;
			return true;
		}
	}
	return false;
}

bool UShiftGameDataAsset::GetColleagueDefinitionByDebuff(EShiftColleagueDebuffType DebuffType, FShiftColleagueDefinition& OutDef) const
{
	if (DebuffType == EShiftColleagueDebuffType::None)
	{
		return false;
	}
	for (const FShiftColleagueDefinition& Colleague : Colleagues)
	{
		if (Colleague.DebuffType == DebuffType)
		{
			OutDef = Colleague;
			return true;
		}
	}
	return false;
}

void UShiftGameDataAsset::GetEventsByType(EShiftEventType Type, TArray<FShiftEventDefinition>& OutEvents) const
{
	OutEvents.Empty();
	for (const FShiftEventDefinition& Event : Events)
	{
		if (Type == Event.EventType)
		{
			OutEvents.Add(Event);
		}
	}
}

void UShiftGameDataAsset::GetReplyBranchesByGroup(FName ReplyGroupId, TArray<FShiftReplyBranch>& OutBranches) const
{
	OutBranches.Empty();
	if (const TArray<FShiftReplyBranch>* Found = ReplyGroups.Find(ReplyGroupId))
	{
		OutBranches = *Found;
	}
}

namespace ShiftDailyScalingInternal
{
	template <typename T>
	static T GetClampedDailyValue(const TArray<T>& Arr, int32 DayIndex, const T& Fallback)
	{
		if (Arr.IsEmpty())
		{
			return Fallback;
		}
		const int32 Idx = FMath::Clamp(DayIndex, 0, Arr.Num() - 1);
		return Arr[Idx];
	}
}

int32 UShiftGameDataAsset::GetKPITargetForDay(int32 InDayIndex) const
{
	return FMath::Max(1, ShiftDailyScalingInternal::GetClampedDailyValue(DailyKPITargets, InDayIndex, FMath::Max(1, MaxAttributes.KPI)));
}

int32 UShiftGameDataAsset::GetMorningBlamePressureForDay(int32 InDayIndex) const
{
	return FMath::Max(0, ShiftDailyScalingInternal::GetClampedDailyValue(DailyMorningBlamePressure, InDayIndex, 0));
}

int32 UShiftGameDataAsset::GetHighBlameScoldingThresholdForDay(int32 InDayIndex) const
{
	return FMath::Max(1, ShiftDailyScalingInternal::GetClampedDailyValue(DailyHighBlameScoldingThresholds, InDayIndex, FMath::Max(1, HighBlameScoldingThreshold)));
}

FShiftStateAttribute UShiftGameDataAsset::GetHighBlameScoldingPunishForDay(int32 InDayIndex) const
{
	return ShiftDailyScalingInternal::GetClampedDailyValue(DailyHighBlameScoldingPunishes, InDayIndex, HighBlameScoldingPunish);
}

FShiftStateAttribute UShiftGameDataAsset::GetLowKPIOvertimePunishForDay(int32 InDayIndex) const
{
	return ShiftDailyScalingInternal::GetClampedDailyValue(DailyLowKPIOvertimePunishes, InDayIndex, LowKPIOvertimePunish);
}

int32 UShiftGameDataAsset::GetOvertimeEnergyPenaltyForDay(int32 InDayIndex) const
{
	return FMath::Max(0, ShiftDailyScalingInternal::GetClampedDailyValue(DailyOvertimeEnergyRecoveryPenalties, InDayIndex, FMath::Max(0, OvertimeEnergyRecoveryPenalty)));
}

int32 UShiftGameDataAsset::GetMorningEnergyRecoveryForDay(int32 InDayIndex) const
{
	return FMath::Max(1, ShiftDailyScalingInternal::GetClampedDailyValue(DailyMorningEnergyRecoveries, InDayIndex, FMath::Max(1, MaxAttributes.Energy)));
}

FShiftStateAttribute UShiftGameDataAsset::GetBackfireExtraPunishForDay(int32 InDayIndex) const
{
	return ShiftDailyScalingInternal::GetClampedDailyValue(DailyBackfireExtraPunishes, InDayIndex, FShiftStateAttribute());
}

int32 UShiftGameDataAsset::GetSlackExtraBlameForDay(int32 InDayIndex) const
{
	return FMath::Max(0, ShiftDailyScalingInternal::GetClampedDailyValue(DailySlackExtraBlame, InDayIndex, 0));
}

FShiftStateAttribute UShiftGameDataAsset::GetMismatchPunishForDay(int32 InDayIndex) const
{
	return ShiftDailyScalingInternal::GetClampedDailyValue(DailyMismatchPunishes, InDayIndex, ReplyTypeErrorPunish);
}

int32 UShiftGameDataAsset::GetColleagueOvernightDecayForDay(int32 InDayIndex) const
{
	return FMath::Max(0, ShiftDailyScalingInternal::GetClampedDailyValue(DailyColleagueOvernightBlameDecay, InDayIndex, 1));
}

FVector UShiftGameDataAsset::GetEventTypeWeightsForDay(int32 InDayIndex) const
{
	return ShiftDailyScalingInternal::GetClampedDailyValue(DailyEventTypeWeights, InDayIndex, FVector(1.0f, 1.0f, 1.0f));
}
