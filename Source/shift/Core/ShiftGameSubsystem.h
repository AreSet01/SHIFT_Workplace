#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/ShiftTypes.h"
#include "ShiftGameSubsystem.generated.h"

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
	UPROPERTY(Transient)
	TObjectPtr<UShiftGameDataAsset> ActiveDataAsset;
	UPROPERTY()
	EShiftFlowState FlowState = EShiftFlowState::TitleScreen;

	UPROPERTY()
	FShiftUserSettings UserSettings;

	bool bIsGamePaused = false;

	int32 DayIndex = 0;

	int32 PhaseIndex = 0;
	UPROPERTY()
	FShiftStateAttribute PlayerAttributes;
	bool bSecondWindAvailable = true;

	bool bIsDarkFaceMode = false;

	bool bPhaseResolved = false;
	int32 NextCardInstanceId = 0;
	UPROPERTY()
	TMap<EShiftColleagueId, FShiftColleagueRunTime> ColleagueStates;
	UPROPERTY()
	TArray<FShiftHandCardInstance> HandCards;
	UPROPERTY()
	FShiftEventDefinition CurrentEvent;
	UPROPERTY()
	FShiftChoiceTimeInteraction ActiveInteraction;
	UPROPERTY()
	FShiftModalData ModalData;
	FText EventReactionText;
	// 缓存触发反馈时的发言人，避免自动推进阶段后丢失
	FText EventReactionSpeakerName;
	bool bEventReactionBad = false;
	// 每次写入新反馈自增，供 UI 区分新反问与普通刷新
	int32 EventReactionRevision = 0;
	bool bMismatchBeatActive = false;
	// 首次不切题无损退回容错（周一全程亦免罚）
	bool bUsedFirstMismatchGrace = false;
	bool bLastMismatchWasSoftGrace = false;
	FTimerHandle MismatchAdvanceTimerHandle;
	UPROPERTY()
	FShiftStateAttribute LastMismatchPunishAttr;
	int32 HandRefreshRevision = 0;
	EShiftHandRefreshKind LastHandRefreshKind = EShiftHandRefreshKind::None;
	// 进入时间戳，防连按误跳过结果页
	double ShiftResultEnteredRealTime = -100.0;
	bool bShiftChargingActive = false;
	float ShiftChargeAlpha = 0.0f;
	FText LastResolvedResultBanner;
	TArray<FString> LastResolvedCausalNotes;
	bool bLastResolvedWasShift = false;
	// 爆煲弹窗全部关闭后自动推进至下一阶段
	bool bPendingAutoAdvanceAfterModal = false;
	bool bWorkedOvertimeToday = false;
	bool bFullEnergyRecoverNextMorning = false;
	FText PendingMorningBriefEcho;
	// 末阶段摸鱼时预约次日开局整手重抽
	bool bPendingFullRedrawNextDay = false;
	// 同日不重复，昨日软冷却降权
	TSet<FName> UsedEventIdsToday;
	TSet<FName> UsedEventIdsYesterday;
	EShiftEventType LastRolledEventType = EShiftEventType::TypeA;
	int32 ConsecutiveSameEventTypeCount = 0;
	bool bHasLastRolledEventType = false;

	UPROPERTY()
	TArray<FShiftActivePerkRuntime> ActivePerks;
	UPROPERTY()
	TArray<FName> PendingDraftPerkIds;
	int32 PendingNextDayBonusKPI = 0;
	int32 DailyOverflowBlameReducedToday = 0;
	int32 DailyOverflowKPICarriedToday = 0;
	int32 LastKPIOverflowBlameReduced = 0;
	int32 LastKPIOverflowCarriedNextDay = 0;
	double DailyDraftEnteredRealTime = -100.0;

	// 同同事最多 1 层，触发一次或赔笑拆弹后移除
	UPROPERTY()
	TArray<FShiftActiveColleagueDebuff> ActiveColleagueDebuffs;

	UPROPERTY()
	FShiftRunStats RunStats;

	// 连续精准应对计数（摸鱼不断连）
	int32 CurrentComboStreak = 0;
	FText LastComboRewardText;
	int32 ComboRewardRevision = 0;
	// 每日限领 1 次，防止不翻面无限回血
	int32 DailyComboRewardsGranted = 0;
	// >=3 触发「软柿子惯性」，打出任意背面牌归零
	int32 ConsecutiveFrontPlays = 0;
	// 驱动正面二段压榨分支权重攀升
	int32 ConsecutiveNoBlamePassPlays = 0;
	bool bSoftTargetTipActive = false;

	UPROPERTY()
	EShiftTutorialStep TutorialStep = EShiftTutorialStep::None;

	double TutorialBeatEnteredRealTime = -100.0;
	FText LastTutorialNudgeText;
	int32 TutorialNudgeRevision = 0;

	UPROPERTY()
	TArray<FShiftMorningLineDefinition> ActiveMorningLines;

	FText ActiveMorningChapterSubtitle;
	int32 ActiveMorningLineIndex = 0;
	bool bMorningDarkThoughtActive = false;
	double MorningStoryEnteredRealTime = -100.0;

	bool bYesterdayWorkedOvertime = false;
	TArray<EShiftColleagueId> YesterdayCoveringColleagues;
	TArray<EShiftColleagueId> NewlyLeftColleaguesSinceLastMorning;

	// 语言切换重水合元数据
	enum class EShiftCausalNoteKind : uint8
	{
		WildcardMismatch,
		GrantDebuff,
		ClearDebuff,
		SlackShield,
		SlackExtraBlame,
		BackfireExtra,
		FreeBackShiftDefuse,
		ShiftBonusKPI,
		KeepBonusEnergy,
		DebuffLi,
		DebuffZhang,
		DebuffChen,
		BlameShield,
		KPIOverflowBlame,
		KPIOverflowCarry,
		ComboBonus,
		SoftTargetInertia
	};

	struct FShiftCausalNoteRecord
	{
		EShiftCausalNoteKind Kind = EShiftCausalNoteKind::ComboBonus;
		FName PerkId;
		EShiftColleagueId ColleagueId = EShiftColleagueId::None;
		FShiftStateAttribute Attr;
		int32 IntA = 0;
		int32 IntB = 0;
	};

	struct FShiftDaySummarySnapshot
	{
		bool bValid = false;
		int32 DayIndex = 0;
		int32 DailyKPITarget = 6;
		int32 EffectiveMaxEnergy = 8;
		int32 NextDayBaseEnergyRec = 4;
		int32 TodayOTEnergyPenalty = 2;
		int32 PreEndOfDayEnergy = 0;
		bool bIsLastWorkDay = false;
		bool bKPIMet = false;
		EShiftColleagueId LowKPIShieldId = EShiftColleagueId::None;
		bool bWorkedOvertime = false;
		FShiftStateAttribute AppliedOvertimePunish;
		TArray<EShiftColleagueId> BonusColleagueIds;
		TArray<FShiftStateAttribute> BonusColleagueBonuses;
		int32 CoveringColleagueCount = 0;
		int32 MultiCoverActualReduce = 0;
		bool bTriggeredScolding = false;
		int32 DailyScoldThreshold = 4;
		EShiftColleagueId HighBlameShieldId = EShiftColleagueId::None;
		FShiftStateAttribute AppliedScoldPunish;
		TArray<EShiftColleagueId> CoveringColleagues;
	};

	enum class EShiftTutorialNudgeKind : uint8
	{
		None = 0,
		P1_ToggleGlobal,
		P2_ToggleGlobal,
		P3_ToggleGlobal,
		P3_RightClickGlobal,
		P1_FlipSingle,
		P2_FlipSingleNeedShift,
		P2_FlipSingleStayDark,
		P3_FlipSingleNeedMismatch,
		P1_PlayWrongCard,
		P2_PlayNeedFlipDark,
		P2_PlayWrongCard,
		P3_PlayNeedMismatch,
		P3_PlayNeedRightClick,
		SlackBlocked,
		P1_ReplyNeedShift,
		P2_ReplyNeedShift
	};

	TArray<FShiftCausalNoteRecord> LastResolvedCausalNoteRecords;
	TArray<FShiftCausalNoteRecord> LastEndOfDayCausalNoteRecords;
	FShiftDaySummarySnapshot LastDaySummarySnapshot;
	EShiftColleagueId LastBoomColleagueId = EShiftColleagueId::None;
	EShiftTutorialNudgeKind LastTutorialNudgeKind = EShiftTutorialNudgeKind::None;
	int32 LastComboRewardKind = -1;
	bool bHasPendingMorningBriefMeta = false;
	int32 PendingMorningBriefDayIndex = 0;
	int32 PendingMorningBriefKPITarget = 6;
	int32 PendingMorningBriefBlameAdded = 0;
	int32 PendingMorningBriefBlameRequested = 0;
	int32 PendingMorningBriefDecay = 1;
	bool bLastMorningSnapOvertime = false;
	TArray<EShiftColleagueId> LastMorningSnapCoveringColleagues;
	TArray<EShiftColleagueId> LastMorningSnapNewlyLeft;
protected:

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

public:
	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	void StartNewGame(bool bShowIntroModal = true);

	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	void EnterTitleScreen();

	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	void StartGameFromTitle();

	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	void SetGamePaused(bool bPaused);

	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	void ToggleGamePaused();

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	bool IsGamePaused() const { return bIsGamePaused; }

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

	UFUNCTION(BlueprintCallable, Category = "Shift|Settings")
	void SetOnboardingCompleted(bool bCompleted);

	UFUNCTION(BlueprintPure, Category = "Shift|Settings")
	bool IsOnboardingCompleted() const { return UserSettings.bOnboardingCompleted; }

	UFUNCTION(BlueprintPure, Category = "Shift|Settings")
	EShiftLanguage GetLanguage() const { return UserSettings.Language; }

	UFUNCTION(BlueprintPure, Category = "Shift|Settings")
	bool IsEnglishLanguage() const { return UserSettings.Language == EShiftLanguage::English; }

	UFUNCTION(BlueprintCallable, Category = "Shift|Settings")
	void SetLanguage(EShiftLanguage InLanguage);

	UFUNCTION(BlueprintCallable, Category = "Shift|Settings")
	void ToggleLanguage();

	UFUNCTION(BlueprintPure, Category = "Shift|Tutorial")
	EShiftTutorialStep GetTutorialStep() const { return TutorialStep; }

	UFUNCTION(BlueprintPure, Category = "Shift|Tutorial")
	bool IsTutorialActive() const { return TutorialStep != EShiftTutorialStep::None; }

	UFUNCTION(BlueprintPure, Category = "Shift|Tutorial")
	bool IsTutorialSpotlightActive() const;

	UFUNCTION(BlueprintPure, Category = "Shift|Tutorial")
	bool IsTutorialCognitiveBeatActive() const;

	UFUNCTION(BlueprintPure, Category = "Shift|Tutorial")
	bool IsTutorialDailyDraftTipActive() const;

	UFUNCTION(BlueprintPure, Category = "Shift|Tutorial")
	bool IsSlackingBlockedByTutorial() const;

	UFUNCTION(BlueprintPure, Category = "Shift|Tutorial")
	FName GetTutorialTargetCardId() const;

	UFUNCTION(BlueprintPure, Category = "Shift|Tutorial")
	const FText& GetLastTutorialNudgeText() const { return LastTutorialNudgeText; }

	UFUNCTION(BlueprintPure, Category = "Shift|Tutorial")
	int32 GetTutorialNudgeRevision() const { return TutorialNudgeRevision; }

	UFUNCTION(BlueprintCallable, Category = "Shift|Tutorial")
	void AdvanceTutorialBeat();

	UFUNCTION(BlueprintCallable, Category = "Shift|Tutorial")
	void SkipTutorial();

	UFUNCTION(BlueprintPure, Category = "Shift|Tutorial")
	bool IsSoftTargetTipActive() const { return bSoftTargetTipActive; }

	UFUNCTION(BlueprintCallable, Category = "Shift|Tutorial")
	void DismissSoftTargetTip();

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	int32 GetConsecutiveFrontPlays() const { return ConsecutiveFrontPlays; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	bool IsSoftTargetInertiaActive() const { return ConsecutiveFrontPlays >= 3; }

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

	void ApplyDisplaySettings(EWindowMode::Type WindowMode, const FIntPoint& Resolution);

	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	void SetGameDataAsset(UShiftGameDataAsset* InAsset);

	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	void ToggleGlobalFaceMode();
	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	void FlipSingleHandCard(int32 HandIndex);
	UFUNCTION(BlueprintPure, Category = "Shift|Gameplay")
	bool CanPlayCard(int32 HandIndex, FText& OutFailReason) const;
	UFUNCTION(BlueprintPure, Category = "Shift|Gameplay") 
	bool IsCardRelevantToCurrentEvent(int32 HandIndex) const;
	
	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	bool TryPlayCard(int32 HandIndex);
	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	void EndCurrentPhase();
	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	void ResolveDialogueChoice(bool bIsShift);
	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	void ResolveDialogueChoiceWithCharge(bool bIsShift, float InChargeAlpha);
	UFUNCTION(BlueprintCallable, Category = "Shift|Input")
	void SetShiftChargeState(bool bActive, float InChargeAlpha);
	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	bool IsShiftCharging() const { return bShiftChargingActive; }
	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	float GetShiftChargeAlpha() const { return ShiftChargeAlpha; }
	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	void ConfirmDialogueResult();
	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	void ConfirmModal();

	UFUNCTION(BlueprintCallable, Category = "Shift|Roguelike")
	bool SelectDailyPerk(int32 ChoiceIndex);

	UFUNCTION(BlueprintCallable, Category = "Shift|Input")
	void HandleDraftKeyInput(int32 ChoiceIndex);

	UFUNCTION(BlueprintCallable, Category = "Shift|Input")
	void HandleSmartShiftInput();
	UFUNCTION(BlueprintCallable, Category = "Shift|Input")
	void HandleSmartConfirmInput();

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

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	bool IsMismatchBeatActive() const { return bMismatchBeatActive; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	bool IsSoftGraceMismatchActive() const { return bMismatchBeatActive && bLastMismatchWasSoftGrace; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	const FShiftStateAttribute& GetLastMismatchPunishAttr() const { return LastMismatchPunishAttr; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	const TArray<FString>& GetLastResolvedCausalNotes() const { return LastResolvedCausalNotes; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	int32 GetLastKPIOverflowBlameReduced() const { return LastKPIOverflowBlameReduced; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	int32 GetLastKPIOverflowCarriedNextDay() const { return LastKPIOverflowCarriedNextDay; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	int32 GetPendingNextDayBonusKPI() const { return PendingNextDayBonusKPI; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	const FShiftRunStats& GetRunStats() const { return RunStats; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	int32 GetCurrentComboStreak() const { return CurrentComboStreak; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	const FText& GetLastComboRewardText() const { return LastComboRewardText; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	int32 GetComboRewardRevision() const { return ComboRewardRevision; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	int32 GetHandRefreshRevision() const { return HandRefreshRevision; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	EShiftHandRefreshKind GetLastHandRefreshKind() const { return LastHandRefreshKind; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	FText GetDayNameText() const;

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	FText GetPhaseTimeText() const;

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

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	int32 GetCurrentDailyKPITarget() const;

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	int32 GetCurrentScoldingThreshold() const;

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	int32 GetCurrentSlackExtraBlame() const;

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	FText GetDailyPressureSummaryText(int32 InDayIndex) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Debuff")
	const TArray<FShiftActiveColleagueDebuff>& GetActiveColleagueDebuffs() const { return ActiveColleagueDebuffs; }

	UFUNCTION(BlueprintPure, Category = "Shift|Debuff")
	bool HasColleagueDebuff(EShiftColleagueId SourceColleague) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Debuff")
	EShiftColleagueDebuffType ResolveDebuffTypeForColleague(EShiftColleagueId ColleagueId) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Debuff")
	FText ResolveColleagueDebuffTitle(EShiftColleagueDebuffType DebuffType) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Debuff")
	FText ResolveColleagueDebuffShortRule(EShiftColleagueDebuffType DebuffType) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Debuff")
	FText ResolveColleagueDebuffDesc(EShiftColleagueDebuffType DebuffType) const;

	UFUNCTION(BlueprintPure, Category = "Shift|Debuff")
	FText ResolveColleagueDebuffCardHint(EShiftColleagueDebuffType DebuffType) const;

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

	FShiftStateAttribute ApplyAttributes(const FShiftStateAttribute& Delta, TArray<FShiftCausalNoteRecord>* OutNoteRecords = nullptr, bool bTriggerColleagueDebuffs = true);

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
	FString RecordCleanComboAndGrantBonus(int32* OutRewardKind = nullptr);
	void ResetComboStreak();

	void TriggerTutorialNudge(EShiftTutorialNudgeKind NudgeKind);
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
	static EShiftColleagueId ResolveSpeakerColleagueIdFromText(const FString& SpeakerName, const FString& SpeakerRole = FString());
	bool IsColleagueLeft(EShiftColleagueId ColleagueId) const;

	FString GetCardTitleOrFallback(FName CardId, const TCHAR* EnFallback, const TCHAR* ZhFallback) const;
	FString GetPerkTitleOrFallback(FName PerkId, const TCHAR* EnFallback, const TCHAR* ZhFallback) const;
	FString GetPerkTitleByEffectOrFallback(EShiftPerkEffectType EffectType, const TCHAR* EnFallback, const TCHAR* ZhFallback) const;
	FString FormatCausalNoteRecord(const FShiftCausalNoteRecord& Rec) const;
	void RebuildCausalNoteStrings(const TArray<FShiftCausalNoteRecord>& Records, TArray<FString>& OutStrings) const;
	FText BuildResolvedResultBanner(bool bIsShift, const FShiftReplyChoice& Choice, const TArray<FString>& NoteStrings) const;
	FString FormatComboRewardText(int32 Streak, int32 RewardKind) const;
	FString FormatTutorialNudgeText(EShiftTutorialNudgeKind Kind) const;
	FText BuildDayLabelText(int32 InDayIndex) const;
	FText BuildMismatchHintText(EShiftEventType EventType) const;
	FText BuildMismatchGraceEchoText() const;
	FText BuildMorningBriefEchoText(int32 InDayIndex, int32 NewDayKPITarget, int32 ActualMorningBlameAdded, int32 MorningBlameRequested, int32 ColleagueDecay) const;
	void BuildEndOfDaySummaryLinesAndRows(
		const FShiftDaySummarySnapshot& Snap,
		TArray<FText>& OutSummaryLines,
		TArray<FShiftDaySummaryRow>& OutStructuredRows,
		FText& OutPlayerBadge,
		EShiftSummaryTone& OutPlayerTone,
		TMap<EShiftColleagueId, FString>& OutActiveBonusBadges) const;
	void PopulateGameIntroModal();
	void PopulateColleagueBoomModal(const FShiftColleagueDefinition& ColleagueDef);
	void PopulateDaySummaryModalFromSnapshot();
	void PopulateVictoryModal();
	void PopulateGameOverModal(EShiftModalType InModalType);
	void RehydrateLocalizedStateAfterLanguageSwitch();
};
