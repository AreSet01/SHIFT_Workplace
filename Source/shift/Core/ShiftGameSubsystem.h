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
	FOnShiftFeedbackCleared OnFeedbackCleared;

	UPROPERTY(BlueprintAssignable)
	FOnShiftColleagueUpdated OnColleagueUpdated;
private:
	// 当前的配置表资产
	UPROPERTY(Transient)
	TObjectPtr<UShiftGameDataAsset> ActiveDataAsset;
	// 当前交互阶段
	UPROPERTY()
	EShiftFlowState FlowState = EShiftFlowState::HandReady;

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
	// 反馈文字是否正面，EventReactionText的配套
	bool bEventReactionBad = false;
	// 每次写入新的 EventReactionText 时自增，供 UI 精确区分全新不匹配反问与无关刷新
	int32 EventReactionRevision = 0;
	// 进入 ShiftResult 的实时时间戳（防止连续按键误跳过反转台词与结算展示）
	double ShiftResultEnteredRealTime = -100.0;
	// 最近一次二段结算回显摘要（确认继续后延续在 3D 白板保留显示）
	FText LastResolvedResultBanner;
	bool bLastResolvedWasShift = false;
protected:

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

public:
	UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay")
	void StartNewGame(bool bShowIntroModal = true);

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
	bool IsEventReactionBad() const { return bEventReactionBad; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	int32 GetEventReactionRevision() const { return EventReactionRevision; }

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	FText GetDayNameText() const;

	UFUNCTION(BlueprintPure, Category = "Shift|Query")
	FText GetPhaseTimeText() const;

private:
	void DrawCard(int32 Count);
	
	void RollNextEvent();

	void ApplyAttributes(const FShiftStateAttribute& Delta);

	bool CheckColleagueBooms();

	bool CheckGameOver();

	void EvaluateEndOfDayCoverShift();

	void AdvanceToNextDay();

};
