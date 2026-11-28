#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Core/ShiftTypes.h"
#include "ShiftGameDataAsset.generated.h"

UCLASS(BlueprintType)
class SHIFT_API UShiftGameDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()
	
public:

	UShiftGameDataAsset();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules")
	FShiftStateAttribute MaxAttributes;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules", meta = (ClampMin = "1"))
	int32 MaxHandSize = 4;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules", meta = (ClampMin = "1"))
	int32 MaxColleagueBlame = 4;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules", meta = (ClampMin = "1"))
	int32 MaxPhaseOneDay = 6;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules", meta = (ClampMin = "1"))
	int32 WorkDaysInWeek = 5;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules")
	FShiftStateAttribute ReplyTypeErrorPunish;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules")
	FShiftStateAttribute LowKPIOvertimePunish;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules", meta = (ClampMin = "0"))
	int32 OvertimeEnergyRecoveryPenalty = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules", meta = (ClampMin = "1"))
	int32 HighBlameScoldingThreshold = 4;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules")
	FShiftStateAttribute HighBlameScoldingPunish;

	// 每日难度曲线（索引 0~4 对应周一~周五，数组为空时回退上方标量默认值）

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling")
	TArray<int32> DailyKPITargets;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling")
	TArray<int32> DailyMorningBlamePressure;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling")
	TArray<int32> DailyHighBlameScoldingThresholds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling")
	TArray<FShiftStateAttribute> DailyHighBlameScoldingPunishes;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling")
	TArray<FShiftStateAttribute> DailyLowKPIOvertimePunishes;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling")
	TArray<int32> DailyOvertimeEnergyRecoveryPenalties;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling")
	TArray<int32> DailyMorningEnergyRecoveries;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling")
	TArray<FShiftStateAttribute> DailyBackfireExtraPunishes;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling")
	TArray<int32> DailySlackExtraBlame;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling")
	TArray<FShiftStateAttribute> DailyMismatchPunishes;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling")
	TArray<int32> DailyColleagueOvernightBlameDecay;

	// X=TypeA, Y=TypeB, Z=TypeC
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling")
	TArray<FVector> DailyEventTypeWeights;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling", meta = (ClampMin = "0"))
	int32 MaxDailyKPIOverflowBlameReduce = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling", meta = (ClampMin = "0"))
	int32 MaxDailyKPIOverflowCarry = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DrawWeights", meta = (ClampMin = "0.0"))
	float CardWeightExactMatch = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DrawWeights", meta = (ClampMin = "0.0"))
	float CardWeightUniversal = 1.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DrawWeights", meta = (ClampMin = "0.0"))
	float CardWeightMismatch = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DrawWeights", meta = (ClampMin = "0.0"))
	float CardWeightDuplicateMultiplier = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DrawWeights", meta = (ClampMin = "0.0"))
	float CardWeightLeftColleagueMultiplier = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|EventPacing", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float YesterdayEventRepeatWeight = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|EventPacing", meta = (ClampMin = "1", ClampMax = "6"))
	int32 MaxConsecutiveSameEventType = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|DataTables")
	TObjectPtr<UDataTable> ColleagueTable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|DataTables")
	TObjectPtr<UDataTable> ReplyTable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|DataTables")
	TObjectPtr<UDataTable> CardTable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|DataTables")
	TObjectPtr<UDataTable> EventTable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|DataTables")
	TObjectPtr<UDataTable> PerkTable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|DataTables")
	TObjectPtr<UDataTable> MorningStoryTable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|DataTables")
	TObjectPtr<UDataTable> RichKeywordTable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|DataTables")
	TObjectPtr<UDataTable> PlaystyleTitleTable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|DataTables|EN")
	TObjectPtr<UDataTable> ColleagueTable_EN;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|DataTables|EN")
	TObjectPtr<UDataTable> ReplyTable_EN;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|DataTables|EN")
	TObjectPtr<UDataTable> CardTable_EN;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|DataTables|EN")
	TObjectPtr<UDataTable> EventTable_EN;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|DataTables|EN")
	TObjectPtr<UDataTable> PerkTable_EN;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|DataTables|EN")
	TObjectPtr<UDataTable> MorningStoryTable_EN;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|DataTables|EN")
	TObjectPtr<UDataTable> RichKeywordTable_EN;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|DataTables|EN")
	TObjectPtr<UDataTable> PlaystyleTitleTable_EN;

	UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category = "Shift|RunTimeCache")
	TArray<FShiftColleagueDefinition> Colleagues;

	UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category = "Shift|RunTimeCache")
	TArray<FShiftCardDefinition> Cards;

	UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category = "Shift|RunTimeCache")
	TArray<FShiftEventDefinition> Events;

	UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category = "Shift|RunTimeCache")
	TArray<FShiftPerkDefinition> Perks;

	UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category = "Shift|RunTimeCache")
	TArray<FShiftMorningLineDefinition> MorningStoryLines;

	UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category = "Shift|RunTimeCache")
	TArray<FShiftRichKeywordRule> RichKeywords;

	UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category = "Shift|RunTimeCache")
	TArray<FShiftPlaystyleTitleDefinition> PlaystyleTitles;

	TMap<FName, TArray<FShiftReplyBranch>> ReplyGroups;

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Shift|Data")
	void LoadOrInitData();

	void GetMorningStoryLinesForDay(int32 InDayIndex, TArray<FShiftMorningLineDefinition>& OutLines) const;

	void GetMorningReactiveLines(TArray<FShiftMorningLineDefinition>& OutLines) const;

	bool FindMorningOverrideLine(EShiftMorningTriggerType TriggerType, int32 InDayIndex, FShiftMorningLineDefinition& OutLine) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Data")
	bool GetCardDefinition(FName CardId, FShiftCardDefinition& OutDef) const;
	UFUNCTION(BlueprintPure, Category = "Shift|Data")
	bool GetColleagueDefinition(EShiftColleagueId ColleagueId, FShiftColleagueDefinition& OutDef) const;
	UFUNCTION(BlueprintPure, Category = "Shift|Data")
	bool GetColleagueDefinitionByDebuff(EShiftColleagueDebuffType DebuffType, FShiftColleagueDefinition& OutDef) const;
	UFUNCTION(BlueprintPure, Category = "Shift|Data")
	bool GetPerkDefinition(FName PerkId, FShiftPerkDefinition& OutDef) const;
	void GetEventsByType(EShiftEventType Type, TArray<FShiftEventDefinition>& OutEvents) const;
	void GetReplyBranchesByGroup(FName ReplyGroupId, TArray<FShiftReplyBranch>& OutBranches) const;
	const TArray<FShiftRichKeywordRule>& GetRichKeywords() const { return RichKeywords; }
	const TArray<FShiftPlaystyleTitleDefinition>& GetPlaystyleTitles() const { return PlaystyleTitles; }

	UFUNCTION(BlueprintPure, Category = "Shift|Rules|DailyScaling")
	int32 GetKPITargetForDay(int32 InDayIndex) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Rules|DailyScaling")
	int32 GetMorningBlamePressureForDay(int32 InDayIndex) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Rules|DailyScaling")
	int32 GetHighBlameScoldingThresholdForDay(int32 InDayIndex) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Rules|DailyScaling")
	FShiftStateAttribute GetHighBlameScoldingPunishForDay(int32 InDayIndex) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Rules|DailyScaling")
	FShiftStateAttribute GetLowKPIOvertimePunishForDay(int32 InDayIndex) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Rules|DailyScaling")
	int32 GetOvertimeEnergyPenaltyForDay(int32 InDayIndex) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Rules|DailyScaling")
	int32 GetMorningEnergyRecoveryForDay(int32 InDayIndex) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Rules|DailyScaling")
	FShiftStateAttribute GetBackfireExtraPunishForDay(int32 InDayIndex) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Rules|DailyScaling")
	int32 GetSlackExtraBlameForDay(int32 InDayIndex) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Rules|DailyScaling")
	FShiftStateAttribute GetMismatchPunishForDay(int32 InDayIndex) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Rules|DailyScaling")
	int32 GetColleagueOvernightDecayForDay(int32 InDayIndex) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Rules|DailyScaling")
	FVector GetEventTypeWeightsForDay(int32 InDayIndex) const;
};
