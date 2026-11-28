// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Core/ShiftTypes.h"
#include "ShiftGameDataAsset.generated.h"

/**
 * 
 */
UCLASS(BlueprintType)
class SHIFT_API UShiftGameDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()
	
public:

	UShiftGameDataAsset();
	// 游戏属性设置 //

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules")
	FShiftStateAttribute MaxAttributes;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules", meta = (ClampMin = "1"))
	int32 MaxHandSize = 4;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules", meta = (ClampMin = "1"))
	int32 MaxColleagueBlame = 4;

	// 用的时候记得-1 Or 不等于
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules", meta = (ClampMin = "1"))
	int32 MaxPhaseOneDay = 6;
	// 用的时候记得-1 Or 不等于
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules", meta = (ClampMin = "1"))
	int32 WorkDaysInWeek = 5;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules")
	FShiftStateAttribute ReplyTypeErrorPunish;

	// 日终未满 KPI 时的强制加班额外即时惩罚（默认全 0，加班主要影响次日精力恢复）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules")
	FShiftStateAttribute LowKPIOvertimePunish;

	// 日终未满 KPI 被迫强制加班时，次日精力相比满精的扣减量（可被 ShieldLowKPIOvertime 顶班同事抵挡）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules", meta = (ClampMin = "0"))
	int32 OvertimeEnergyRecoveryPenalty = 2;

	// 日终触发高黑锅训话的阈值（默认 Blame >= 4）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules", meta = (ClampMin = "1"))
	int32 HighBlameScoldingThreshold = 4;

	// 日终高黑锅训话惩罚（可被 ShieldHighBlameScolding 顶班同事抵挡）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules")
	FShiftStateAttribute HighBlameScoldingPunish;

	// --- 每日递增难度曲线（周一~周五：KPI 与黑锅高压逐日升级；数组为空时自动回退上方标量默认值） ---

	// 每日 KPI 达标线（默认 周一6 -> 周二7 -> 周三8 -> 周四9 -> 周五10）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling")
	TArray<int32> DailyKPITargets;

	// 每日早会自带的职场追责/遗留黑锅增量（默认 0, 0, 1, 2, 2；安全钳制至 MaxBlame-1，绝不会起床猝死）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling")
	TArray<int32> DailyMorningBlamePressure;

	// 每日日终高黑锅训话阈值（默认 5 -> 4 -> 3 -> 3 -> 2，越临近周五容忍度越低）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling")
	TArray<int32> DailyHighBlameScoldingThresholds;

	// 每日日终高黑锅训话惩罚（默认 +1, +1, +2, +2, +2 锅；可被陈哥顶班全额抵挡）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling")
	TArray<FShiftStateAttribute> DailyHighBlameScoldingPunishes;

	// 每日未满 KPI 强制加班时的即时属性惩罚（默认 0, +1锅, +1锅, +2锅, +2锅；可被小李顶班全额抵挡）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling")
	TArray<FShiftStateAttribute> DailyLowKPIOvertimePunishes;

	// 每日未满 KPI 强制加班对次日精力恢复的额外扣减（默认 2, 2, 2, 3, 3；可被小李顶班全额抵挡）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling")
	TArray<int32> DailyOvertimeEnergyRecoveryPenalties;

	// 每日早会基础精力恢复量（索引为新一天 DayIndex：周一开局8，周二回+4，周三+3，周四+2，周五+2，体现周中疲劳累积）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling")
	TArray<int32> DailyMorningEnergyRecoveries;

	// 每日二段踩坑/反噬时的额外追责惩罚（当二段选项本身 Blame > 0 时追加：周三起 +1锅，周四+1锅-1精，周五+2锅-1精）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling")
	TArray<FShiftStateAttribute> DailyBackfireExtraPunishes;

	// 每日摸鱼跳过阶段时的额外黑锅压力（周三起高压冲刺摸鱼额外 +1 锅，仍可被防窥屏贴膜抵消）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling")
	TArray<int32> DailySlackExtraBlame;

	// 每日正式期答非所问的强扣惩罚（周一仍享无损软容错；周二 +1锅-1精，周三起 +2锅-1精）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling")
	TArray<FShiftStateAttribute> DailyMismatchPunishes;

	// 每日跨夜在岗同事自动消锅点数（按源日索引：周一->二/二->三/三->四各消 1，周四->五发版前夜全员紧绷不消锅）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling")
	TArray<int32> DailyColleagueOvernightBlameDecay;

	// 每日非末阶段事件类型权重（X=TypeA 推进，Y=TypeB 翻车，Z=TypeC 横事；周三起翻车事故占比递增）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling")
	TArray<FVector> DailyEventTypeWeights;

	// 单日 KPI 溢出最多转化消除自身黑锅点数（防后期无脑滚雪球）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling", meta = (ClampMin = "0"))
	int32 MaxDailyKPIOverflowBlameReduce = 1;

	// 单日 KPI 溢出最多结转至明日开局的 KPI 点数
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DailyScaling", meta = (ClampMin = "0"))
	int32 MaxDailyKPIOverflowCarry = 1;

	// --- 卡牌刷新动态权重（不设硬保底，纯权重调控） ---

	// 精准匹配当前事件类型的卡牌权重倍率
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DrawWeights", meta = (ClampMin = "0.0"))
	float CardWeightExactMatch = 3.0f;

	// 通用牌（FitEventTypes 为空）的权重倍率
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DrawWeights", meta = (ClampMin = "0.0"))
	float CardWeightUniversal = 1.8f;

	// 不匹配当前事件类型的卡牌权重倍率
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DrawWeights", meta = (ClampMin = "0.0"))
	float CardWeightMismatch = 0.4f;

	// 手牌中每已存在 1 张同 CardId 时的叠乘降权倍率（防满手撞脸）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DrawWeights", meta = (ClampMin = "0.0"))
	float CardWeightDuplicateMultiplier = 0.15f;

	// 卡面甩锅目标同事已爆煲离场时的降权倍率（减少半残卡）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|DrawWeights", meta = (ClampMin = "0.0"))
	float CardWeightLeftColleagueMultiplier = 0.35f;

	// --- 事件防重复与每日节奏 ---

	// 昨日出现过的事件在次日的权重倍率（跨天软冷却）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|EventPacing", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float YesterdayEventRepeatWeight = 0.2f;

	// 同一事件类型最多允许连续出现的次数（超过后自动优先切换其他类型）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules|EventPacing", meta = (ClampMin = "1", ClampMax = "6"))
	int32 MaxConsecutiveSameEventType = 2;

	// 配表 //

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

	/** 每日早会小剧场配表（五天主线 + 动态局势彩蛋，默认自动加载 /Game/Table/DT_ShiftMorningStory） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|DataTables")
	TObjectPtr<UDataTable> MorningStoryTable;

	/** 富文本关键词自动高亮词库配表（默认自动加载 /Game/Table/DT_ShiftRichKeywords） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|DataTables")
	TObjectPtr<UDataTable> RichKeywordTable;

	/** 单局结局/周报打法称号评定配表（默认自动加载 /Game/Table/DT_ShiftPlaystyleTitles） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|DataTables")
	TObjectPtr<UDataTable> PlaystyleTitleTable;

	// 英文配表槽位（当语言切换为 English 时优先使用；空时自动回退 /Game/Table/EN/DT_Shift*_EN） //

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

	// 运行时缓冲 //
	// 从表中读取出来然后游戏时存储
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

	// 对应的卡牌
	TMap<FName, TArray<FShiftReplyBranch>> ReplyGroups;

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Shift|Data")
	void LoadOrInitData();

	// 查询指定工作日（0~4）的早会固定主线台词（按 LineOrder 升序排列）
	void GetMorningStoryLinesForDay(int32 InDayIndex, TArray<FShiftMorningLineDefinition>& OutLines) const;

	// 查询早会动态局势彩蛋候选行（按 ReactivePriority 升序排列）
	void GetMorningReactiveLines(TArray<FShiftMorningLineDefinition>& OutLines) const;

	// 查询指定触发类型与日期的早会特殊替身行（如周五双人离职彩蛋）
	bool FindMorningOverrideLine(EShiftMorningTriggerType TriggerType, int32 InDayIndex, FShiftMorningLineDefinition& OutLine) const;

	// 查询卡牌的定义
	UFUNCTION(BlueprintPure, Category = "Shift|Data")
	bool GetCardDefinition(FName CardId, FShiftCardDefinition& OutDef) const;
	// 查询同事的定义
	UFUNCTION(BlueprintPure, Category = "Shift|Data")
	bool GetColleagueDefinition(EShiftColleagueId ColleagueId, FShiftColleagueDefinition& OutDef) const;
	// 按怨念负面枚举反查对应同事定义
	UFUNCTION(BlueprintPure, Category = "Shift|Data")
	bool GetColleagueDefinitionByDebuff(EShiftColleagueDebuffType DebuffType, FShiftColleagueDefinition& OutDef) const;
	// 查询锦囊的定义
	UFUNCTION(BlueprintPure, Category = "Shift|Data")
	bool GetPerkDefinition(FName PerkId, FShiftPerkDefinition& OutDef) const;
	// 查询事件类型
	void GetEventsByType(EShiftEventType Type, TArray<FShiftEventDefinition>& OutEvents) const;
	// 查询回复的分支池
	void GetReplyBranchesByGroup(FName ReplyGroupId, TArray<FShiftReplyBranch>& OutBranches) const;
	// 获取富文本高亮规则与结局称号规则缓存
	const TArray<FShiftRichKeywordRule>& GetRichKeywords() const { return RichKeywords; }
	const TArray<FShiftPlaystyleTitleDefinition>& GetPlaystyleTitles() const { return PlaystyleTitles; }

	// --- 按工作日索引（0=周一 .. 4=周五）查询动态难度参数 ---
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
