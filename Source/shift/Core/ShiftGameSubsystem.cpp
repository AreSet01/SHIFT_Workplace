// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/ShiftGameSubsystem.h"
#include "Data/ShiftGameDataAsset.h"

namespace ShiftSubsystemInternal
{
	static FString FormatAttrDelta(const FShiftStateAttribute& Delta)
	{
		TArray<FString> Parts;
		if (Delta.KPI != 0)
		{
			Parts.Add(FString::Printf(TEXT("KPI%+d"), Delta.KPI));
		}
		if (Delta.Energy != 0)
		{
			Parts.Add(FString::Printf(TEXT("精力%+d"), Delta.Energy));
		}
		if (Delta.Blame != 0)
		{
			Parts.Add(FString::Printf(TEXT("黑锅%+d"), Delta.Blame));
		}
		return Parts.IsEmpty() ? TEXT("无变化") : FString::Join(Parts, TEXT("，"));
	}
}

void UShiftGameSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	UShiftGameDataAsset* DefaultAsset = NewObject<UShiftGameDataAsset>(this);
	SetGameDataAsset(DefaultAsset);
}

void UShiftGameSubsystem::SetGameDataAsset(UShiftGameDataAsset* InAsset)
{
	if (!InAsset)
	{
		return;
	}
	ActiveDataAsset = InAsset;
	ActiveDataAsset->LoadOrInitData();

	StartNewGame(true);
}

void UShiftGameSubsystem::ToggleGlobalFaceMode()
{
	if (FlowState != EShiftFlowState::HandReady)
		return;
	bIsDarkFaceMode = !bIsDarkFaceMode;
	for (FShiftHandCardInstance& Card : HandCards)
	{
		Card.bIsFlipped = bIsDarkFaceMode;
		
		
		
	}
	OnFaceModeChanged.Broadcast(bIsDarkFaceMode, false);
	OnFeedbackTriggered.Broadcast(true, FText::GetEmpty());
	OnStateChanged.Broadcast();
}

void UShiftGameSubsystem::FlipSingleHandCard(int32 HandIndex)
{
	if (FlowState != EShiftFlowState::HandReady || !HandCards.IsValidIndex(HandIndex))
		return;

	HandCards[HandIndex].bIsFlipped = !HandCards[HandIndex].bIsFlipped;
	OnStateChanged.Broadcast();


}

bool UShiftGameSubsystem::CanPlayCard(int32 HandIndex, FText& OutFailReason) const
{
	OutFailReason = FText::GetEmpty();

	if (!ActiveDataAsset || FlowState != EShiftFlowState::HandReady || !HandCards.IsValidIndex(HandIndex))
		return false;

	//const TArray<FShiftHandCardInstance> Temp = HandCards;
	const FShiftHandCardInstance& Card = HandCards[HandIndex];
	FShiftCardDefinition CardDef = FShiftCardDefinition();
	if (!ActiveDataAsset->GetCardDefinition(Card.CardId, CardDef))
	{
		return false;
	}
	const FShiftCardSide& ActiveSide = Card.bIsFlipped ? CardDef.BackSide : CardDef.FrontSide;

	if(ActiveSide.TargetColleagueId != EShiftColleagueId::None)
		if(const FShiftColleagueRunTime* Colleague = ColleagueStates.Find(ActiveSide.TargetColleagueId))
			if (Colleague->bIsLeaves)
			{
				OutFailReason = FText::FromString(TEXT("该同事已离职！你还想甩给谁呢？"));
				return false;
			}

	return true;
}

bool UShiftGameSubsystem::IsCardRelevantToCurrentEvent(int32 HandIndex) const
{
	if (!ActiveDataAsset || !HandCards.IsValidIndex(HandIndex))
	{
		return false;
	}

	FShiftCardDefinition CardDef;
	if (!ActiveDataAsset->GetCardDefinition(HandCards[HandIndex].CardId, CardDef))
	{
		return false;
	}

	// 适配事件类型留空表示通用牌，任何事件都切题
	if (CardDef.FitEventTypes.IsEmpty())
	{
		return true;
	}

	return CardDef.FitEventTypes.Contains(CurrentEvent.EventType);
}

bool UShiftGameSubsystem::TryPlayCard(int32 HandIndex)
{
	if (!ActiveDataAsset)
	{
		return false;
	}
	if (FlowState != EShiftFlowState::HandReady)
	{
		OnFeedbackTriggered.Broadcast(true, FText::FromString(TEXT("这时候可不能插嘴！")));
		return false;
	}
	if (!HandCards.IsValidIndex(HandIndex))
	{
		OnFeedbackTriggered.Broadcast(true, FText::FromString(TEXT("卡牌失效了！")));
		return false;
	}

	// 检查这张牌能不能出（比如目标同事是否已离职）
	FText FailReason;
	if (!CanPlayCard(HandIndex, FailReason))
	{
		EventReactionText = FailReason.IsEmpty() ? FText::FromString(TEXT("当前无法打出该卡牌！")) : FailReason;
		bEventReactionBad = true;
		++EventReactionRevision;
		OnFeedbackTriggered.Broadcast(true, FText::GetEmpty());
		OnStateChanged.Broadcast();
		return false;
	}

	// 取出卡牌静态配置
	const FShiftHandCardInstance PlayedCard = HandCards[HandIndex];
	FShiftCardDefinition CardDef;
	if (!ActiveDataAsset->GetCardDefinition(PlayedCard.CardId, CardDef))
	{
		return false;
	}
	const bool bIsRelevant = IsCardRelevantToCurrentEvent(HandIndex);

	// 从手牌移除并标记本阶段已出牌；打出新牌前先立即清空上一条白板回显与旧反问
	OnFeedbackCleared.Broadcast();
	HandCards.RemoveAt(HandIndex);
	bPhaseResolved = true;

	// 分支处理：不切题 vs 切题
	if (!bIsRelevant)
	{
		// 不切题：作废卡牌本身效果，跳过二段交锋，直接强扣惩罚并检测是否扣死
		ApplyAttributes(ActiveDataAsset->ReplyTypeErrorPunish);
		EventReactionText = FText::FromString(TEXT("你究竟有没有听我说话啊？！"));
		bEventReactionBad = true;
		++EventReactionRevision;
		const FText PunishEcho = FText::FromString(FString::Printf(
			TEXT("答非所问，卡牌作废：%s"),
			*ShiftSubsystemInternal::FormatAttrDelta(ActiveDataAsset->ReplyTypeErrorPunish)));
		OnFeedbackTriggered.Broadcast(true, PunishEcho);
		CheckGameOver();
		OnStateChanged.Broadcast();
		return true;
	}

	// 切题：清掉之前的临时警告，立刻结算一段属性与甩锅值
	EventReactionText = FText::GetEmpty();
	bEventReactionBad = false;

	const FShiftCardSide& Side = PlayedCard.bIsFlipped ? CardDef.BackSide : CardDef.FrontSide;
	ApplyAttributes(Side.CardAttribute);

	if (Side.TargetColleagueId != EShiftColleagueId::None && Side.ColleagueBlame != 0)
	{
		if (FShiftColleagueRunTime* TGColleague = ColleagueStates.Find(Side.TargetColleagueId))
		{
			TGColleague->CurrentBlame = FMath::Clamp(
				TGColleague->CurrentBlame + Side.ColleagueBlame,
				0,
				ActiveDataAsset->MaxColleagueBlame
			);
			// 发火判定要在二段回复后结算，所以在那边再传是否离开
			OnColleagueUpdated.Broadcast(Side.TargetColleagueId, TGColleague->CurrentBlame, TGColleague->bIsLeaves);
		}
	}

	// 抽取二段回复分支
	TArray<FShiftReplyBranch> Branches;
	if (!Side.ReplyGroupId.IsNone())
	{
		ActiveDataAsset->GetReplyBranchesByGroup(Side.ReplyGroupId, Branches);
	}

	if (!Branches.IsEmpty())
	{
		ActiveInteraction = FShiftChoiceTimeInteraction();
		ActiveInteraction.PlayedCardId = PlayedCard.CardId;
		ActiveInteraction.bPlayedBackSide = PlayedCard.bIsFlipped;
		ActiveInteraction.CurrentBranch = Branches[FMath::RandRange(0, Branches.Num() - 1)];
		FlowState = EShiftFlowState::ShiftChoosing;
	}
	else
	{
		// 没有二段分支时直接走收尾检测（先看发火，未发火再看死亡）
		ActiveInteraction = FShiftChoiceTimeInteraction();
		if (!CheckColleagueBooms())
		{
			CheckGameOver();
		}
	}

	OnStateChanged.Broadcast();
	return true;
}

void UShiftGameSubsystem::EndCurrentPhase()
{
	if (!ActiveDataAsset || FlowState != EShiftFlowState::HandReady)
	{
		return;
	}

	// 推进下一阶段前先立即清空上一条白板回显（若本阶段未出牌将由下方硬扛回显重新写入）
	OnFeedbackCleared.Broadcast();
	LastResolvedResultBanner = FText::GetEmpty();

	// 本阶段未出牌：直接按事件表 RawPunish 硬扛结算，并额外补 1 张牌作为摸鱼补偿
	if (!bPhaseResolved)
	{
		const bool bHadSecondWind = bSecondWindAvailable;
		ApplyAttributes(CurrentEvent.RawPunish);
		const bool bTriggeredSecondWind = bHadSecondWind && !bSecondWindAvailable;

		if (CheckGameOver())
		{
			OnStateChanged.Broadcast();
			return;
		}

		DrawCard(1);
		if (!bTriggeredSecondWind)
		{
			const FText EchoText = CurrentEvent.RawReplyText.IsEmpty()
				? FText::FromString(TEXT("摸鱼喘息：硬扛过关，额外补 1 张牌"))
				: CurrentEvent.RawReplyText;
			OnFeedbackTriggered.Broadcast(false, EchoText);
		}
	}

	// 当日最后一个阶段结束后进入日终顶班结算；否则推进至下一阶段并常规补 1 张牌
	if (PhaseIndex >= ActiveDataAsset->MaxPhaseOneDay - 1)
	{
		EvaluateEndOfDayCoverShift();
	}
	else
	{
		PhaseIndex++;
		DrawCard(1);
		RollNextEvent();
	}

	OnStateChanged.Broadcast();
}

void UShiftGameSubsystem::ResolveDialogueChoice(bool bIsShift)
{
	if (!ActiveDataAsset || FlowState != EShiftFlowState::ShiftChoosing)
		return;
	ActiveInteraction.ChosenResult = bIsShift ? ActiveInteraction.CurrentBranch.ShiftOption : ActiveInteraction.CurrentBranch.KeepOption;

	ActiveInteraction.bChoseShiftFace = bIsShift;
	
	const FShiftReplyChoice& Choice = ActiveInteraction.ChosenResult;
	ApplyAttributes(Choice.ChoiceAttribute);

	if (Choice.ColleagueId != EShiftColleagueId::None && Choice.ColleagueBlameChange != 0)
	{
		if(FShiftColleagueRunTime* TGColleague = ColleagueStates.Find(Choice.ColleagueId))
		{
			if (!TGColleague->bIsLeaves)
			{
				TGColleague->CurrentBlame = FMath::Clamp(TGColleague->CurrentBlame + Choice.ColleagueBlameChange, 0, ActiveDataAsset->MaxColleagueBlame);
				OnColleagueUpdated.Broadcast(Choice.ColleagueId, TGColleague->CurrentBlame, TGColleague->bIsLeaves);
			}
		}
	}

	FString SummaryStr = Choice.ResultSummary.ToString().TrimStartAndEnd();
	if (SummaryStr.IsEmpty())
	{
		SummaryStr = ShiftSubsystemInternal::FormatAttrDelta(Choice.ChoiceAttribute);
	}
	LastResolvedResultBanner = FText::FromString(bIsShift
		? FString::Printf(TEXT("当场变脸！%s"), *SummaryStr)
		: SummaryStr);
	bLastResolvedWasShift = bIsShift;

	if (bIsShift)
	{
		OnFaceModeChanged.Broadcast(true, true);
	}
	OnFeedbackTriggered.Broadcast(bIsShift, LastResolvedResultBanner);

	ShiftResultEnteredRealTime = FPlatformTime::Seconds();
	FlowState = EShiftFlowState::ShiftResult;
	OnStateChanged.Broadcast();
	
}

void UShiftGameSubsystem::ConfirmDialogueResult()
{
	if (FlowState != EShiftFlowState::ShiftResult)
		return;
	OnFaceModeChanged.Broadcast(bIsDarkFaceMode, false);
	CheckColleagueBooms();
	if (FlowState != EShiftFlowState::ModalPopup)
	{
		CheckGameOver();
	}
	if (FlowState != EShiftFlowState::ModalPopup)
	{
		FlowState = EShiftFlowState::HandReady;
		if (!LastResolvedResultBanner.IsEmpty())
		{
			// 确认返回后刷新白板回显倒计时，让结算反馈持续更久且清晰可见
			OnFeedbackTriggered.Broadcast(false, LastResolvedResultBanner);
		}
	}
	OnStateChanged.Broadcast();
}

void UShiftGameSubsystem::ConfirmModal()
{
	if (FlowState != EShiftFlowState::ModalPopup)
	{
		return;
	}

	// 先备份当前弹窗类型再清空 ModalData，防止分支内产生新弹窗时被后清空覆盖
	const EShiftModalType CurrentModalType = ModalData.ModalType;
	ModalData = FShiftModalData();

	switch (CurrentModalType)
	{
	case EShiftModalType::GameIntro:
		OnFeedbackCleared.Broadcast();
		FlowState = EShiftFlowState::HandReady;
		break;

	case EShiftModalType::ColleagueBoom:
		// 若有后续发火或被反噬扣死，则无缝衔接到下一个弹窗；都安全才退回出牌态
		if (!CheckColleagueBooms() && !CheckGameOver())
		{
			FlowState = EShiftFlowState::HandReady;
		}
		break;

	case EShiftModalType::DaySummary:
		AdvanceToNextDay();
		FlowState = EShiftFlowState::HandReady;
		break;

	case EShiftModalType::Victory:
	case EShiftModalType::GameOver_Dismissal:
	case EShiftModalType::GameOver_Overwork:
		// StartNewGame(false) 内部会自行广播 OnFeedbackCleared / OnFaceModeChanged / OnStateChanged，直接返回避免重复刷新 UI
		StartNewGame(false);
		return;

	default:
		FlowState = EShiftFlowState::HandReady;
		break;
	}

	OnStateChanged.Broadcast();
}

void UShiftGameSubsystem::HandleSmartShiftInput()
{
	constexpr double ResultConfirmGuardSec = 0.55;
	switch (FlowState)
	{
	case EShiftFlowState::ModalPopup:
		ConfirmModal();
		break;

	case EShiftFlowState::ShiftChoosing:
		ResolveDialogueChoice(true);
		break;

	case EShiftFlowState::ShiftResult:
		if ((FPlatformTime::Seconds() - ShiftResultEnteredRealTime) >= ResultConfirmGuardSec)
		{
			ConfirmDialogueResult();
		}
		break;

	case EShiftFlowState::HandReady:
		ToggleGlobalFaceMode();
		break;

	default:
		break;
	}
}

void UShiftGameSubsystem::HandleSmartConfirmInput()
{
	constexpr double ResultConfirmGuardSec = 0.55;
	switch (FlowState)
	{
	case EShiftFlowState::ModalPopup:
		ConfirmModal();
		break;

	case EShiftFlowState::ShiftChoosing:
		ResolveDialogueChoice(false);
		break;

	case EShiftFlowState::ShiftResult:
		if ((FPlatformTime::Seconds() - ShiftResultEnteredRealTime) >= ResultConfirmGuardSec)
		{
			ConfirmDialogueResult();
		}
		break;

	case EShiftFlowState::HandReady:
		EndCurrentPhase();
		break;

	default:
		break;
	}
}

FShiftColleagueRunTime UShiftGameSubsystem::GetColleagueState(EShiftColleagueId Id) const
{
	if (const FShiftColleagueRunTime* Found = ColleagueStates.Find(Id))
	{
		return *Found;
	}

	FShiftColleagueRunTime DefaultState;
	DefaultState.ColleagueId = Id;
	return DefaultState;
}

FText UShiftGameSubsystem::GetDayNameText() const
{
	static const TCHAR* DayNames[] = {
		TEXT("周一"),
		TEXT("周二"),
		TEXT("周三"),
		TEXT("周四"),
		TEXT("周五"),
		TEXT("周六"),
		TEXT("周日")
	};

	if (DayIndex >= 0 && DayIndex < UE_ARRAY_COUNT(DayNames))
	{
		return FText::FromString(DayNames[DayIndex]);
	}

	return FText::Format(FText::FromString(TEXT("第 {0} 天")), FText::AsNumber(DayIndex + 1));
}

FText UShiftGameSubsystem::GetPhaseTimeText() const
{
	const int32 MaxPhases = ActiveDataAsset ? ActiveDataAsset->MaxPhaseOneDay : 4;

	if (MaxPhases == 4)
	{
		static const TCHAR* FourPhaseTimes[] = {
			TEXT("10:00 早会"),
			TEXT("14:00 午后"),
			TEXT("16:30 下午茶"),
			TEXT("18:30 下班前")
		};
		if (PhaseIndex >= 0 && PhaseIndex < UE_ARRAY_COUNT(FourPhaseTimes))
		{
			return FText::FromString(FourPhaseTimes[PhaseIndex]);
		}
	}
	else if (MaxPhases == 6)
	{
		static const TCHAR* SixPhaseTimes[] = {
			TEXT("09:30 打卡"),
			TEXT("11:00 午间前"),
			TEXT("14:00 午后"),
			TEXT("15:30 下午茶"),
			TEXT("17:00 赶进度"),
			TEXT("18:30 下班前")
		};
		if (PhaseIndex >= 0 && PhaseIndex < UE_ARRAY_COUNT(SixPhaseTimes))
		{
			return FText::FromString(SixPhaseTimes[PhaseIndex]);
		}
	}

	return FText::Format(
		FText::FromString(TEXT("阶段 {0}/{1}")),
		FText::AsNumber(PhaseIndex + 1),
		FText::AsNumber(MaxPhases)
	);
}

void UShiftGameSubsystem::DrawCard(int32 Count)
{
	if (!ActiveDataAsset || ActiveDataAsset->Cards.IsEmpty())
	{
		return;
	}
	for (int32 i = 0; i < Count && HandCards.Num() < ActiveDataAsset->MaxHandSize; i++)
	{
		int32 RandNum = FMath::RandRange(0, ActiveDataAsset->Cards.Num() - 1);
		FName CardId = ActiveDataAsset->Cards[RandNum].CardId;
		FShiftHandCardInstance NewCardInstance{ NextCardInstanceId, CardId, bIsDarkFaceMode};
		HandCards.Add(NewCardInstance);
		NextCardInstanceId++;
	}
}

void UShiftGameSubsystem::RollNextEvent()
{
	EShiftEventType Temp = EShiftEventType::TypeA;
	if(!ActiveDataAsset || PhaseIndex >= ActiveDataAsset->MaxPhaseOneDay)
		return;
	if (PhaseIndex != ActiveDataAsset->MaxPhaseOneDay - 1)
	{
		int32 i = FMath::RandRange(0, StaticEnum<EShiftEventType>()->NumEnums() - 2);
		Temp = static_cast<EShiftEventType>(i);
	}
	TArray<FShiftEventDefinition> Events;
	ActiveDataAsset->GetEventsByType(Temp, Events);
	if (Events.IsEmpty())
		return;
	CurrentEvent = Events[FMath::RandRange(0, Events.Num() - 1)];

	bPhaseResolved = false;
	bEventReactionBad = false;
	EventReactionText = FText::GetEmpty();
}

void UShiftGameSubsystem::ApplyAttributes(const FShiftStateAttribute& Delta)
{
	if (!ActiveDataAsset)
		return;
	int32 TempEnergy = PlayerAttributes.Energy;
	int32 TempBlame = PlayerAttributes.Blame;

	PlayerAttributes.Blame = FMath::Clamp((PlayerAttributes.Blame + Delta.Blame), 0, ActiveDataAsset->MaxAttributes.Blame);

	PlayerAttributes.KPI = FMath::Clamp((PlayerAttributes.KPI + Delta.KPI), 0, ActiveDataAsset->MaxAttributes.KPI);

	PlayerAttributes.Energy = FMath::Clamp((PlayerAttributes.Energy + Delta.Energy), 0, ActiveDataAsset->MaxAttributes.Energy);

	if (PlayerAttributes.Energy <= 0 && bSecondWindAvailable)
	{
		PlayerAttributes.Energy = 2;
		OnFeedbackTriggered.Broadcast(true, FText::FromString(TEXT("濒死喘息锁血")));
		bSecondWindAvailable = false;
	}

	if (TempEnergy > PlayerAttributes.Energy || TempBlame < PlayerAttributes.Blame)
	{
		OnFeedbackTriggered.Broadcast(true, FText::GetEmpty());
	}
}

bool UShiftGameSubsystem::CheckColleagueBooms()
{
	if (!ActiveDataAsset)
	{
		return false;
	}


	for (const FShiftColleagueDefinition& ColleagueDef : ActiveDataAsset->Colleagues)
	{
		FShiftColleagueRunTime* RuntimeState = ColleagueStates.Find(ColleagueDef.ColleagueId);
		if (!RuntimeState || RuntimeState->bIsLeaves)
		{
			continue;
		}

		if (RuntimeState->CurrentBlame < ActiveDataAsset->MaxColleagueBlame)
		{
			continue;
		}

		// 结算发火反噬属性
		ApplyAttributes(ColleagueDef.BoomPunish);

		// 按同事档案的 bLeavesOnBoom 决定离场还是留场清锅
		if (ColleagueDef.bLeavesOnBoom)
		{
			RuntimeState->bIsLeaves = true;
		}
		else
		{
			RuntimeState->CurrentBlame = 0;
		}

		// 修改完成后再广播最新状态与震屏回显
		OnColleagueUpdated.Broadcast(ColleagueDef.ColleagueId, RuntimeState->CurrentBlame, RuntimeState->bIsLeaves);
		const FText EchoText = FText::Format(
			FText::FromString(TEXT("{0} 发火：{1}！")),
			ColleagueDef.ShortName,
			ColleagueDef.BoomTitle
		);
		OnFeedbackTriggered.Broadcast(true, EchoText);

		// 填充模态弹窗并切换为 ModalPopup，单次只处理第一个发火的同事
		ModalData = FShiftModalData();
		ModalData.ModalType = EShiftModalType::ColleagueBoom;
		ModalData.Title = FText::Format(
			FText::FromString(TEXT("{0} · {1}")),
			ColleagueDef.FullName,
			ColleagueDef.BoomTitle
		);
		ModalData.BodyText.Add(ColleagueDef.BoomDesc);
		ModalData.BodyText.Add(
			ColleagueDef.bLeavesOnBoom
				? FText::FromString(TEXT("该同事已离场，本局无法再向其甩锅，也无法下班帮你顶班。"))
				: FText::FromString(TEXT("该同事未离场，但锅槽已清零。"))
		);
		ModalData.FooterPrompt = FText::FromString(TEXT("按 SHIFT 或点击继续"));
		FlowState = EShiftFlowState::ModalPopup;
		return true;
	}

	return false;
}

bool UShiftGameSubsystem::CheckGameOver()
{
	if (!ActiveDataAsset)
	{
		return false;
	}

	if (PlayerAttributes.Energy <= 0)
	{
		ModalData = FShiftModalData();
		ModalData.ModalType = EShiftModalType::GameOver_Overwork;
		ModalData.Title = FText::FromString(TEXT("你过劳倒下了！"));
		ModalData.BodyText.Add(FText::FromString(TEXT("这一世的你辛苦劳作，精力彻底耗尽。")));
		ModalData.BodyText.Add(FText::FromString(TEXT("下一世请注意摸鱼保命。")));
		ModalData.FooterPrompt = FText::FromString(TEXT("按 SHIFT 或点击重新开始"));
		FlowState = EShiftFlowState::ModalPopup;
		return true;
	}

	if (PlayerAttributes.Blame >= ActiveDataAsset->MaxAttributes.Blame)
	{
		ModalData = FShiftModalData();
		ModalData.ModalType = EShiftModalType::GameOver_Dismissal;
		ModalData.Title = FText::FromString(TEXT("你被优化了！"));
		ModalData.BodyText.Add(FText::FromString(TEXT("自身黑锅已经堆到顶，HR 连夜请你收拾工位。")));
		ModalData.BodyText.Add(FText::FromString(TEXT("下回记得提前甩锅给同事。")));
		ModalData.FooterPrompt = FText::FromString(TEXT("按 SHIFT 或点击重新开始"));
		FlowState = EShiftFlowState::ModalPopup;
		return true;
	}

	return false;
}

void UShiftGameSubsystem::EvaluateEndOfDayCoverShift()
{
	if (!ActiveDataAsset)
	{
		return;
	}

	// 扫描所有在岗且处于顶班安全区的同事，按表内配置的效果类型归类
	const FShiftColleagueDefinition* LowKPIShieldColleague = nullptr;
	const FShiftColleagueDefinition* HighBlameShieldColleague = nullptr;
	TArray<const FShiftColleagueDefinition*> BonusColleagues;

	for (const FShiftColleagueDefinition& ColleagueDef : ActiveDataAsset->Colleagues)
	{
		const FShiftColleagueRunTime* RuntimeState = ColleagueStates.Find(ColleagueDef.ColleagueId);
		if (!RuntimeState || RuntimeState->bIsLeaves)
		{
			continue;
		}

		const bool bInCoverRange =
			RuntimeState->CurrentBlame >= ColleagueDef.CoverShiftMinBlame &&
			RuntimeState->CurrentBlame < ActiveDataAsset->MaxColleagueBlame;
		if (!bInCoverRange)
		{
			continue;
		}

		switch (ColleagueDef.CoverShiftEffectType)
		{
		case EShiftCoverShiftEffectType::ShieldLowKPIOvertime:
			if (!LowKPIShieldColleague)
			{
				LowKPIShieldColleague = &ColleagueDef;
			}
			break;

		case EShiftCoverShiftEffectType::ModifyPlayerAttributes:
			BonusColleagues.Add(&ColleagueDef);
			break;

		case EShiftCoverShiftEffectType::ShieldHighBlameScolding:
			if (!HighBlameShieldColleague)
			{
				HighBlameShieldColleague = &ColleagueDef;
			}
			break;

		default:
			break;
		}
	}

	// 汇总本日下班结算明细与净属性变化
	FShiftStateAttribute EndOfDayDelta;
	TArray<FText> SummaryLines;

	// KPI 达标考核
	if (PlayerAttributes.KPI < ActiveDataAsset->MaxAttributes.KPI)
	{
		if (LowKPIShieldColleague)
		{
			SummaryLines.Add(
				LowKPIShieldColleague->CoverShiftDesc.IsEmpty()
					? FText::Format(FText::FromString(TEXT("{0} 留下来帮你顶班，免除了未满 KPI 的加班惩罚！")), LowKPIShieldColleague->ShortName)
					: LowKPIShieldColleague->CoverShiftDesc
			);
		}
		else
		{
			EndOfDayDelta += ActiveDataAsset->LowKPIOvertimePunish;
			SummaryLines.Add(FText::FromString(FString::Printf(
				TEXT("今日 KPI 未达标（%d/%d），被迫强制加班：%s。"),
				PlayerAttributes.KPI,
				ActiveDataAsset->MaxAttributes.KPI,
				*ShiftSubsystemInternal::FormatAttrDelta(ActiveDataAsset->LowKPIOvertimePunish)
			)));
		}
	}
	else
	{
		SummaryLines.Add(FText::FromString(TEXT("今日 KPI 已达标，准点打卡下班！")));
	}

	// 在岗顶班同事的直接属性增益
	for (const FShiftColleagueDefinition* BonusColleague : BonusColleagues)
	{
		const FShiftStateAttribute& Bonus = BonusColleague->CoverShiftBonus;
		if (Bonus.IsZero())
		{
			continue;
		}

		const int32 ProjectedBlame = FMath::Max(0, PlayerAttributes.Blame + EndOfDayDelta.Blame);
		const bool bOnlyReducesBlame = (Bonus.KPI == 0 && Bonus.Energy == 0 && Bonus.Blame < 0);
		if (bOnlyReducesBlame && ProjectedBlame <= 0)
		{
			continue;
		}

		EndOfDayDelta += Bonus;
		SummaryLines.Add(
			BonusColleague->CoverShiftDesc.IsEmpty()
				? FText::Format(
					FText::FromString(TEXT("{0} 顶班生效：{1}。")),
					BonusColleague->ShortName,
					FText::FromString(ShiftSubsystemInternal::FormatAttrDelta(Bonus))
				)
				: BonusColleague->CoverShiftDesc
		);
	}

	// 高黑锅训话考核（按消锅后的预计黑锅值判定）
	const int32 FinalProjectedBlame = FMath::Clamp(
		PlayerAttributes.Blame + EndOfDayDelta.Blame,
		0,
		ActiveDataAsset->MaxAttributes.Blame
	);
	if (FinalProjectedBlame >= ActiveDataAsset->HighBlameScoldingThreshold)
	{
		if (HighBlameShieldColleague)
		{
			SummaryLines.Add(
				HighBlameShieldColleague->CoverShiftDesc.IsEmpty()
					? FText::Format(FText::FromString(TEXT("{0} 替你挡下了下班前的老板训话！")), HighBlameShieldColleague->ShortName)
					: HighBlameShieldColleague->CoverShiftDesc
			);
		}
		else
		{
			EndOfDayDelta += ActiveDataAsset->HighBlameScoldingPunish;
			SummaryLines.Add(FText::FromString(FString::Printf(
				TEXT("自身黑锅过高（>= %d），下班前被老板叫去训话：%s。"),
				ActiveDataAsset->HighBlameScoldingThreshold,
				*ShiftSubsystemInternal::FormatAttrDelta(ActiveDataAsset->HighBlameScoldingPunish)
			)));
		}
	}

	// 统一结算日终属性变化，并立即拦截过劳/开除结局
	if (!EndOfDayDelta.IsZero())
	{
		ApplyAttributes(EndOfDayDelta);
	}

	if (CheckGameOver())
	{
		return;
	}

	// 存活：若是本周最后一个工作日则弹出胜利，否则弹出单日结算
	ModalData = FShiftModalData();
	const bool bIsLastWorkDay = (DayIndex >= ActiveDataAsset->WorkDaysInWeek - 1);
	if (bIsLastWorkDay)
	{
		ModalData.ModalType = EShiftModalType::Victory;
		ModalData.Title = FText::FromString(TEXT("周五打卡下班！平安渡劫！"));
		ModalData.BodyText = SummaryLines;
		ModalData.BodyText.Add(FText::FromString(TEXT("恭喜你靠两面派话术与科学分锅，顺利熬过了整整一周！")));
		ModalData.FooterPrompt = FText::FromString(TEXT("按 SHIFT 或点击重新开始"));
	}
	else
	{
		ModalData.ModalType = EShiftModalType::DaySummary;
		ModalData.Title = FText::Format(
			FText::FromString(TEXT("第 {0} 天下班结算")),
			FText::AsNumber(DayIndex + 1)
		);
		ModalData.BodyText = SummaryLines;
		if (ModalData.BodyText.IsEmpty())
		{
			ModalData.BodyText.Add(FText::FromString(TEXT("今天风平浪静，准点下班！")));
		}
		ModalData.FooterPrompt = FText::FromString(TEXT("按 SHIFT 或点击进入下一天"));
	}

	FlowState = EShiftFlowState::ModalPopup;
}

void UShiftGameSubsystem::AdvanceToNextDay()
{
	if (!ActiveDataAsset)
	{
		return;
	}

	// 进入新一天前先彻底清空前一天的白板残留提示（如日终濒死锁血/结算文案）
	OnFeedbackCleared.Broadcast();
	LastResolvedResultBanner = FText::GetEmpty();

	DayIndex++;
	PhaseIndex = 0;
	PlayerAttributes.KPI = 0;
	ApplyAttributes({ 0, 2, 0 });

	// 对在岗同事消减 1 格黑锅并广播状态刷新
	for (TPair<EShiftColleagueId, FShiftColleagueRunTime>& Pair : ColleagueStates)
	{
		FShiftColleagueRunTime& Colleague = Pair.Value;
		if (Colleague.bIsLeaves)
		{
			continue;
		}

		Colleague.CurrentBlame = FMath::Max(0, Colleague.CurrentBlame - 1);
		OnColleagueUpdated.Broadcast(Colleague.ColleagueId, Colleague.CurrentBlame, Colleague.bIsLeaves);
	}

	// 跨天抽牌与抽新事件
	DrawCard(ActiveDataAsset->MaxHandSize);
	RollNextEvent();
}

void UShiftGameSubsystem::StartNewGame(bool bShowIntroModal)
{
	if (!ActiveDataAsset)
	{
		return;
	}

	DayIndex = 0;
	PhaseIndex = 0;
	const FShiftStateAttribute initAttribute{ 0, ActiveDataAsset->MaxAttributes.Energy, 0};
	PlayerAttributes = initAttribute;
	bSecondWindAvailable = true;
	bIsDarkFaceMode = false;
	bPhaseResolved = false;
	ShiftResultEnteredRealTime = -100.0;
	LastResolvedResultBanner = FText::GetEmpty();
	bLastResolvedWasShift = false;
	NextCardInstanceId = 1;

	ColleagueStates.Empty();
	for (int32 i = 1; i < StaticEnum<EShiftColleagueId>()->NumEnums() - 1; ++i)
	{
		FShiftColleagueRunTime TempRunTime{ static_cast<EShiftColleagueId>(i), 0, false};
		ColleagueStates.Add(TempRunTime.ColleagueId, TempRunTime);
	}
	HandCards.Empty();
	DrawCard(ActiveDataAsset->MaxHandSize);
	RollNextEvent();
	if (bShowIntroModal)
	{
		ModalData = FShiftModalData();
		ModalData.ModalType = EShiftModalType::GameIntro;
		ModalData.Title = FText::FromString(TEXT("新来的！学着点！"));
		ModalData.BodyText.Add(FText::FromString(TEXT("1. 把合适事件类型的手牌拖进上方事件区即可应对（不切题会直接扣状态）。")));
		ModalData.BodyText.Add(FText::FromString(TEXT("2. 按 SHIFT 可全局翻面；出牌后的交锋阶段按 SHIFT 还能当场变脸！")));
		ModalData.BodyText.Add(FText::FromString(TEXT("3. 适当给同事分摊黑锅能让他们下班帮你顶班，但锅槽放满会当场发火反噬！")));
		ModalData.FooterPrompt = FText::FromString(TEXT("按 SHIFT 或点击开始进入工作！"));
		FlowState = EShiftFlowState::ModalPopup;
	}
	else 
	{
		ModalData = FShiftModalData();
		FlowState = EShiftFlowState::HandReady;
	}

	OnFeedbackCleared.Broadcast();
	OnFaceModeChanged.Broadcast(bIsDarkFaceMode, false);
	OnStateChanged.Broadcast();
}
