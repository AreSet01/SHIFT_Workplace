// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/ShiftTypes.h"
#include "ShiftGameSubsystem.generated.h"


/**
 * 
 */
class UShiftGameDataAsset;
UCLASS()
class SHIFT_API UShiftGameSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	

public:
	UPROPERTY(BlueprintAssignable)
	FOnShiftStateChanged OnStateChanged;

	UPROPERTY(BlueprintAssignable)
	FOnShiftFaceModeChanged OnFaceModeChanged;

	UPROPERTY(BlueprintAssignable)
	FOnShiftFeedbackTriggered OnFeedbackTriggered;

	UPROPERTY(BlueprintAssignable)
	FOnShiftFeedbackCueTriggered OnFeedbackCueTriggered;

	UPROPERTY(BlueprintAssignable)
	FOnShiftFeedbackCleared OnFeedbackCleared;

	UPROPERTY(BlueprintAssignable)
	FOnShiftColleagueUpdated OnColleagueUpdated;

	UPROPERTY(BlueprintAssignable)
	FOnShiftSettingsChanged OnSettingsChanged;

	UPROPERTY(BlueprintAssignable)
	FOnShiftPauseStateChanged OnPauseStateChanged;

	UPROPERTY(BlueprintAssignable)
	FOnShiftTutorialNudge OnTutorialNudge;
private:
	// 当前的配置表资产
	UPROPERTY(Transient)
	TObjectPtr<UShiftGameDataAsset> ActiveDataAsset;
	// 当前交互阶段
	UPROPERTY()
	EShiftFlowState FlowState = EShiftFlowState::TitleScreen;

	// 玩家运行时工位配置
	UPROPERTY()
	FShiftUserSettings UserSettings;

	// 局内暂停菜单是否开启（不影响 TitleScreen）
	bool bIsGamePaused = false;

	int32 DayIndex = 0;

	int32 PhaseIndex = 0;
	UPROPERTY()
	FShiftStateAttribute PlayerAttributes;
	// 濒死保护
	bool bSecondWindAvailable = true;

	bool bIsDarkFaceMode = false;

	bool bPhaseResolved = false;
	// 卡牌自增器
	int32 NextCardInstanceId = 0;
	// 同事们的状态
	UPROPERTY()
	TMap<EShiftColleagueId, FShiftColleagueRunTime> ColleagueStates;
	// 手牌列表
	UPROPERTY()
	TArray<FShiftHandCardInstance> HandCards;
	// 当前事件
	UPROPERTY()
	FShiftEventDefinition CurrentEvent;
	// 正在进行的变脸阶段的上下文记录
	UPROPERTY()
	FShiftChoiceTimeInteraction ActiveInteraction;
	// 当前展示的弹窗数据
	UPROPERTY()
	FShiftModalData ModalData;
	// 事件临时反馈文字
	FText EventReactionText;
	// 触发 EventReactionText 时的发话人名称（答非所问自动推进阶段后仍可准确展示上一阶段是谁生气）
	FText EventReactionSpeakerName;
	// 反馈文字是否正面，EventReactionText的配套
	bool bEventReactionBad = false;
	// 每次写入新的 EventReactionText 时自增，供 UI 精确区分全新不匹配反问与无关刷新
	int32 EventReactionRevision = 0;
	// [V4.2] 不切题演出顿挫状态（期间锁定输入、保留当前事件气泡就地反馈，结束后退回或补抽不跳阶段）
	bool bMismatchBeatActive = false;
	// 本局是否已消耗“首次不切题无损退回”容错（周一全程也享软容错）
	bool bUsedFirstMismatchGrace = false;
	// 当前顿挫期是否为无损软容错（供 UI 区分读空气温和提示 vs 正式红警惩罚）
	bool bLastMismatchWasSoftGrace = false;
	FTimerHandle MismatchAdvanceTimerHandle;
	UPROPERTY()
	FShiftStateAttribute LastMismatchPunishAttr;
	// [V4.2] 每阶段手牌刷新序列号与类型（供 HandTray 区分常规补牌与整手重洗动效）
	int32 HandRefreshRevision = 0;
	EShiftHandRefreshKind LastHandRefreshKind = EShiftHandRefreshKind::None;
	// 进入 ShiftResult 的实时时间戳（防止连续按键误跳过反转台词与结算展示）
	double ShiftResultEnteredRealTime = -100.0;
	// 最近一次二段结算回显摘要（显示在 3D 白板）
	FText LastResolvedResultBanner;
	// 最近一次二段结算触发的因果明细（怨念 / 锦囊 / KPI溢出），供底部结果揭晓面板渲染紧凑明细条
	TArray<FString> LastResolvedCausalNotes;
	bool bLastResolvedWasShift = false;
	// 打牌结算若弹出同事爆煲弹窗，待所有爆煲弹窗关闭后自动推进至下一阶段
	bool bPendingAutoAdvanceAfterModal = false;
	// 当日是否被迫强制加班（KPI 未满且无顶班抵挡 -> 次日精力少回）
	bool bWorkedOvertimeToday = false;
	// 次日早会是否享有精力直接回满特权（小李顶班 / 三倍浓缩冰美式 / 外包代打救火）
	bool bFullEnergyRecoverNextMorning = false;
	// 跨天清晨推送至 3D 白板的高压提示文案（与锦囊拾取回显合并广播）
	FText PendingMorningBriefEcho;
	// 当日最后时段选择摸鱼时，次日开局顺带按新事件整手重抽 4 张
	bool bPendingFullRedrawNextDay = false;
	// 同日与昨日已出现过的事件 ID（同日严格不重复，次日软冷却降权）
	TSet<FName> UsedEventIdsToday;
	TSet<FName> UsedEventIdsYesterday;
	// 连续同事件类型追踪（防止单日节奏单调）
	EShiftEventType LastRolledEventType = EShiftEventType::TypeA;
	int32 ConsecutiveSameEventTypeCount = 0;
	bool bHasLastRolledEventType = false;

	// --- 每日下班 3 选 1 职场锦囊（轻度 Roguelike） ---
	// 本局已持有的常驻被动列表
	UPROPERTY()
	TArray<FShiftActivePerkRuntime> ActivePerks;
	// 当前 DailyDraft 展示的 3 个待选锦囊 ID
	UPROPERTY()
	TArray<FName> PendingDraftPerkIds;
	// 一次性锦囊或 KPI 溢出预约的次日开局 KPI 加成
	int32 PendingNextDayBonusKPI = 0;
	// 当日因 KPI 溢出已转化消除自身黑锅的点数（受 MaxDailyKPIOverflowBlameReduce 限流）
	int32 DailyOverflowBlameReducedToday = 0;
	// 当日因 KPI 溢出已结转到次日的点数（受 MaxDailyKPIOverflowCarry 限流）
	int32 DailyOverflowKPICarriedToday = 0;
	// 最近一次 ApplyAttributes 中 KPI 溢出转化的消锅点数 / 结转明日 KPI 点数（供 UI 飘字提示）
	int32 LastKPIOverflowBlameReduced = 0;
	int32 LastKPIOverflowCarriedNextDay = 0;
	// 进入 DailyDraft 的实时时间戳（防止从日终结算连按导致误选）
	double DailyDraftEnteredRealTime = -100.0;

	// --- 被甩锅同事附加的怨念负面（触发一次或赔笑拆弹后移除，同同事最多叠加 1 层防数值失控） ---
	UPROPERTY()
	TArray<FShiftActiveColleagueDebuff> ActiveColleagueDebuffs;

	// --- 本局职场周报体检单统计 ---
	UPROPERTY()
	FShiftRunStats RunStats;

	// --- 周一前 3 阶段「HR 姐姐入职培新」新手引导状态 ---
	UPROPERTY()
	EShiftTutorialStep TutorialStep = EShiftTutorialStep::None;

	double TutorialBeatEnteredRealTime = -100.0;
	FText LastTutorialNudgeText;
	int32 TutorialNudgeRevision = 0;

	// --- 每日早会小剧场状态与昨日战况快照（用于动态彩蛋与离职防穿帮） ---
	UPROPERTY()
	TArray<FShiftMorningLineDefinition> ActiveMorningLines;

	FText ActiveMorningChapterSubtitle;
	int32 ActiveMorningLineIndex = 0;
	bool bMorningDarkThoughtActive = false;
	double MorningStoryEnteredRealTime = -100.0;

	bool bYesterdayWorkedOvertime = false;
	TArray<EShiftColleagueId> YesterdayCoveringColleagues;
	TArray<EShiftColleagueId> NewlyLeftColleaguesSinceLastMorning;
protected:

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

public:
	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	void StartNewGame(bool bShowIntroModal = true);

	/** 进入无缝 3D 实时大厅标题界面（重置 3D 办公室至全员在岗清爽态） */
	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	void EnterTitleScreen();

	/** 从标题界面平滑推进镜头并直接进入周一早会（不弹旧版阻塞新手框） */
	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	void StartGameFromTitle();

	/** 局内暂停菜单开关（标题界面下自动忽略） */
	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	void SetGamePaused(bool bPaused);

	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	void ToggleGamePaused();

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	bool IsGamePaused() const { return bIsGamePaused; }

	// --- 工位设置 API（持久化至 GameUserSettings.ini） ---
	UFUNCTION(BlueprintPure, Category = "Shift|Settings")
	const FShiftUserSettings& GetUserSettings() const { return UserSettings; }

	UFUNCTION(BlueprintCallable, Category = "Shift|Settings")
	void SetLockMouseToViewport(bool bEnabled);

	UFUNCTION(BlueprintCallable, Category = "Shift|Settings")
	void SetEdgePanHoverDelaySetting(float DelaySeconds);

	UFUNCTION(BlueprintCallable, Category = "Shift|Settings")
	void SetSFXVolume(float Volume01);

	UFUNCTION(BlueprintPure, Category = "Shift|Settings")
	float GetSFXVolume() const { return FMath::Clamp(UserSettings.SFXVolume, 0.0f, 1.0f); }

	/** 设置是否已完成/跳过周一入职培新引导并持久化至 GameUserSettings.ini */
	UFUNCTION(BlueprintCallable, Category = "Shift|Settings")
	void SetOnboardingCompleted(bool bCompleted);

	UFUNCTION(BlueprintPure, Category = "Shift|Settings")
	bool IsOnboardingCompleted() const { return UserSettings.bOnboardingCompleted; }

	// --- 周一入职培新新手引导控制与查询 ---
	UFUNCTION(BlueprintPure, Category = "Shift|Tutorial")
	EShiftTutorialStep GetTutorialStep() const { return TutorialStep; }

	UFUNCTION(BlueprintPure, Category = "Shift|Tutorial")
	bool IsTutorialActive() const { return TutorialStep != EShiftTutorialStep::None; }

	/** 当前是否处于需要展示全屏聚光灯的引导步（含操作步与 3 拍认知聚光） */
	UFUNCTION(BlueprintPure, Category = "Shift|Tutorial")
	bool IsTutorialSpotlightActive() const;

	/** 当前是否处于“看一眼→点任意处继续”的纯认知聚光拍 */
	UFUNCTION(BlueprintPure, Category = "Shift|Tutorial")
	bool IsTutorialCognitiveBeatActive() const;

	/** 当前是否处于周一首次下班锦囊顶部轻提示态 */
	UFUNCTION(BlueprintPure, Category = "Shift|Tutorial")
	bool IsTutorialDailyDraftTipActive() const;

	/** 当前教学步是否锁定右侧「摸鱼」行动 */
	UFUNCTION(BlueprintPure, Category = "Shift|Tutorial")
	bool IsSlackingBlockedByTutorial() const;

	/** 当前步骤指定高亮/要求打出的手牌 CardId（未锁定单张时返回 NAME_None） */
	UFUNCTION(BlueprintPure, Category = "Shift|Tutorial")
	FName GetTutorialTargetCardId() const;

	UFUNCTION(BlueprintPure, Category = "Shift|Tutorial")
	const FText& GetLastTutorialNudgeText() const { return LastTutorialNudgeText; }

	UFUNCTION(BlueprintPure, Category = "Shift|Tutorial")
	int32 GetTutorialNudgeRevision() const { return TutorialNudgeRevision; }

	/** 推进一拍纯认知聚光（带防连点保护） */
	UFUNCTION(BlueprintCallable, Category = "Shift|Tutorial")
	void AdvanceTutorialBeat();

	/** 中途一键跳过入职培新并持久化记录完成，立刻放开全部交互 */
	UFUNCTION(BlueprintCallable, Category = "Shift|Tutorial")
	void SkipTutorial();

	// --- 每日早会小剧场控制与查询 ---
	UFUNCTION(BlueprintCallable, Category = "Shift|Settings")
	void SetEnableMorningStory(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "Shift|Settings")
	bool IsMorningStoryEnabled() const { return UserSettings.bEnableMorningStory; }

	UFUNCTION(BlueprintCallable, Category = "Shift|Story")
	void AdvanceMorningStoryLine();

	UFUNCTION(BlueprintCallable, Category = "Shift|Story")
	void ToggleMorningDarkThought();

	UFUNCTION(BlueprintCallable, Category = "Shift|Story")
	void SkipMorningStory();

	UFUNCTION(BlueprintPure, Category = "Shift|Story")
	bool GetCurrentMorningLine(FShiftMorningLineDefinition& OutLine) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Story")
	int32 GetMorningStoryLineIndex() const { return ActiveMorningLineIndex; }

	UFUNCTION(BlueprintPure, Category = "Shift|Story")
	int32 GetMorningStoryLineCount() const { return ActiveMorningLines.Num(); }

	UFUNCTION(BlueprintPure, Category = "Shift|Story")
	const FText& GetMorningChapterSubtitle() const { return ActiveMorningChapterSubtitle; }

	UFUNCTION(BlueprintPure, Category = "Shift|Story")
	bool IsMorningDarkThoughtActive() const { return bMorningDarkThoughtActive; }

	UFUNCTION(BlueprintPure, Category = "Shift|Story")
	bool CanToggleMorningDarkThought() const;

	/** 应用窗口模式与分辨率（封装 UGameUserSettings 并持久化） */
	void ApplyDisplaySettings(EWindowMode::Type WindowMode, const FIntPoint& Resolution);

	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	void SetGameDataAsset(UShiftGameDataAsset* InAsset);
	// 出牌阶段准备 //

	// 触发全局反转
	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	void ToggleGlobalFaceMode();
	// 触发单张反转
	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	void FlipSingleHandCard(int32 HandIndex);
	// 判断能否甩锅（同事已离场）
	UFUNCTION(BlueprintPure, Category = "Shift|Gameplay")
	bool CanPlayCard(int32 HandIndex, FText& OutFailReason) const;
	// 判断卡牌是否为该事件合适的回答类型
	UFUNCTION(BlueprintPure, Category = "Shift|Gameplay") 
	bool IsCardRelevantToCurrentEvent(int32 HandIndex) const;
	
	// 核心 //
	// 打出卡牌
	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	bool TryPlayCard(int32 HandIndex);
	// 硬抗
	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	void EndCurrentPhase();
	// 是否变脸（选边）
	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	void ResolveDialogueChoice(bool bIsShift);
	// 确认揭晓的结果
	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	void ConfirmDialogueResult();
	// 确认弹出的模态弹窗
	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	void ConfirmModal();

	// 在每日下班 3 选 1（DailyDraft）中选择指定索引的锦囊并推进至下一天
	UFUNCTION(BlueprintCallable, Category = "Shift|Roguelike")
	bool SelectDailyPerk(int32 ChoiceIndex);

	// 键盘数字键 1/2/3 快捷选择每日锦囊（仅 DailyDraft 下生效，防误触）
	UFUNCTION(BlueprintCallable, Category = "Shift|Input")
	void HandleDraftKeyInput(int32 ChoiceIndex);

	// 智能快捷键路由 //
	// 按当前 FlowState 分发 Shift 键（弹窗确认 / 当场变脸 / 确认揭晓 / 全局翻面）
	UFUNCTION(BlueprintCallable, Category = "Shift|Input")
	void HandleSmartShiftInput();
	// 按当前 FlowState 分发 Space/Enter 键（弹窗确认 / 顺着说 / 确认揭晓 / 结束阶段）
	UFUNCTION(BlueprintCallable, Category = "Shift|Input")
	void HandleSmartConfirmInput();

	// 只读查询 API (供 UI 与 3D 表现层读取) //
	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	EShiftFlowState GetFlowState() const { return FlowState; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	int32 GetDayIndex() const { return DayIndex; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	int32 GetPhaseIndex() const { return PhaseIndex; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	const FShiftStateAttribute& GetPlayerAttributes() const { return PlayerAttributes; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	int32 GetKPI() const { return PlayerAttributes.KPI; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	int32 GetEnergy() const { return PlayerAttributes.Energy; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	int32 GetBlame() const { return PlayerAttributes.Blame; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	bool IsDarkFaceMode() const { return bIsDarkFaceMode; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	bool IsPhaseResolved() const { return bPhaseResolved; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	const TArray<FShiftHandCardInstance>& GetHandCards() const { return HandCards; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	const FShiftEventDefinition& GetCurrentEvent() const { return CurrentEvent; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	const FShiftChoiceTimeInteraction& GetActiveInteraction() const { return ActiveInteraction; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	const FShiftModalData& GetModalData() const { return ModalData; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	FShiftColleagueRunTime GetColleagueState(EShiftColleagueId Id) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	UShiftGameDataAsset* GetGameData() const { return ActiveDataAsset.Get(); }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	const FText& GetEventReactionText() const { return EventReactionText; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	const FText& GetEventReactionSpeakerName() const { return EventReactionSpeakerName; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	bool IsEventReactionBad() const { return bEventReactionBad; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	int32 GetEventReactionRevision() const { return EventReactionRevision; }

	/** [V4.2] 是否正处于不切题演出顿挫期（原事件气泡就地吐槽或变红怒怼） */
	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	bool IsMismatchBeatActive() const { return bMismatchBeatActive; }

	/** 当前不切题顿挫期是否为周一/首错无损退回软容错 */
	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	bool IsSoftGraceMismatchActive() const { return bMismatchBeatActive && bLastMismatchWasSoftGrace; }

	/** [V4.2] 最近一次不切题实际扣除的属性惩罚（供 UI 飘出红底惩罚胶囊） */
	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	const FShiftStateAttribute& GetLastMismatchPunishAttr() const { return LastMismatchPunishAttr; }

	/** 最近一次二段结算触发的因果明细条目（怨念 / 锦囊 / KPI溢出） */
	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	const TArray<FString>& GetLastResolvedCausalNotes() const { return LastResolvedCausalNotes; }

	/** 最近一次属性结算中由 KPI 溢出转化的自身消锅点数 */
	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	int32 GetLastKPIOverflowBlameReduced() const { return LastKPIOverflowBlameReduced; }

	/** 最近一次属性结算中由 KPI 溢出结转至明日开局的 KPI 点数 */
	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	int32 GetLastKPIOverflowCarriedNextDay() const { return LastKPIOverflowCarriedNextDay; }

	/** 当前已累计预约至明日开局的 KPI 点数 */
	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	int32 GetPendingNextDayBonusKPI() const { return PendingNextDayBonusKPI; }

	/** 本局职场周报体检单统计数据 */
	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	const FShiftRunStats& GetRunStats() const { return RunStats; }

	/** [V4.2] 手牌刷新版本号（每次补牌或整手重洗自增） */
	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	int32 GetHandRefreshRevision() const { return HandRefreshRevision; }

	/** [V4.2] 最近一次手牌刷新方式（常规补牌 vs 整手重洗） */
	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	EShiftHandRefreshKind GetLastHandRefreshKind() const { return LastHandRefreshKind; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	FText GetDayNameText() const;

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	FText GetPhaseTimeText() const;

	// --- 每日锦囊与动态属性上限查询 ---
	UFUNCTION(BlueprintPure, Category = "Shift|Roguelike")
	const TArray<FShiftActivePerkRuntime>& GetActivePerks() const { return ActivePerks; }

	UFUNCTION(BlueprintPure, Category = "Shift|Roguelike")
	const TArray<FName>& GetPendingDraftPerkIds() const { return PendingDraftPerkIds; }

	UFUNCTION(BlueprintPure, Category = "Shift|Roguelike")
	bool HasActivePerkEffect(EShiftPerkEffectType EffectType) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	int32 GetEffectiveMaxEnergy() const;

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	int32 GetEffectiveMaxHandSize() const;

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	int32 GetEffectiveMaxColleagueBlame() const;

	// --- 每日递进难度实时查询（供 3D 白板 / 电脑状态栏 / 摸鱼票 / 日终预警使用） ---
	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	int32 GetCurrentDailyKPITarget() const;

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	int32 GetCurrentScoldingThreshold() const;

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	int32 GetCurrentSlackExtraBlame() const;

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	FText GetDailyPressureSummaryText(int32 InDayIndex) const;

	// --- 同事被甩锅怨念负面查询 ---
	UFUNCTION(BlueprintPure, Category = "Shift|Debuff")
	const TArray<FShiftActiveColleagueDebuff>& GetActiveColleagueDebuffs() const { return ActiveColleagueDebuffs; }

	UFUNCTION(BlueprintPure, Category = "Shift|Debuff")
	bool HasColleagueDebuff(EShiftColleagueId SourceColleague) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Debuff")
	static EShiftColleagueDebuffType GetDebuffTypeForColleague(EShiftColleagueId ColleagueId);

	UFUNCTION(BlueprintPure, Category = "Shift|Debuff")
	static FText GetColleagueDebuffTitle(EShiftColleagueDebuffType DebuffType);

	UFUNCTION(BlueprintPure, Category = "Shift|Debuff")
	static FText GetColleagueDebuffDesc(EShiftColleagueDebuffType DebuffType);

private:
	void DrawCard(int32 Count);
	
	void RollNextEvent(bool bClearReaction = true);

	void AdvancePhaseOrEndDay(bool bPreserveFeedback, bool bDrawRegularCard, bool bRedrawFullHand = false);

	void FinishMismatchBeat();
	void CancelMismatchBeat();
	void MarkHandRefreshed(EShiftHandRefreshKind Kind);

	FShiftStateAttribute ApplyAttributes(const FShiftStateAttribute& Delta, TArray<FString>* OutPerkNotes = nullptr, bool bTriggerColleagueDebuffs = true);

	bool CheckColleagueBooms();

	bool CheckGameOver();

	void EvaluateEndOfDayCoverShift();

	void AdvanceToNextDay();

	int32 GetPassiveMagnitudeSum(EShiftPerkEffectType EffectType) const;
	bool TryConsumeDailyPerkCharge(EShiftPerkEffectType EffectType, FShiftPerkDefinition* OutDef = nullptr);
	void ResetDailyPerkCharges();
	bool IsInstantPerkEligible(const FShiftPerkDefinition& Def) const;
	bool RollDailyDraftChoices();
	FText ApplySelectedPerk(const FShiftPerkDefinition& Def);

	void LoadShiftUserSettings();
	void SaveShiftUserSettings() const;

	FString GrantColleagueDebuff(EShiftColleagueId ColleagueId);
	FString ClearColleagueDebuff(EShiftColleagueId ColleagueId);
	bool ConsumeColleagueDebuff(EShiftColleagueDebuffType DebuffType);

	FString ResolveWeeklyPlaystyleTitle(bool bVictory) const;
	void AppendWeeklyReportToModal(bool bVictory);

	void TriggerTutorialNudge(const FString& NudgeStr);
	void ClearTutorialNudge();
	bool TryFindEventById(FName EventId, FShiftEventDefinition& OutEvent) const;
	bool TryAddFixedCardToHand(FName CardId);
	void SetupTutorialOpeningP1();
	bool TryRollTutorialEventForCurrentPhase(bool bClearReaction);
	bool TryDrawTutorialCardForCurrentPhase();

	bool TryStartMorningStoryForCurrentDay();
	bool BuildDynamicReactiveMorningLine(FShiftMorningLineDefinition& OutLine);
	void ClearMorningStoryRuntime(bool bClearCrossDaySnapshots);
	bool IsMorningSpeakerLeft(EShiftMorningSpeaker Speaker) const;
};
