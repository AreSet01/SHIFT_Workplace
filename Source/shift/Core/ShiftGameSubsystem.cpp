// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/ShiftGameSubsystem.h"
#include "Data/ShiftGameDataAsset.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "Misc/ConfigCacheIni.h"
#include "TimerManager.h"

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

	LoadShiftUserSettings();

	UShiftGameDataAsset* DefaultAsset = NewObject<UShiftGameDataAsset>(this);
	SetGameDataAsset(DefaultAsset);
}

void UShiftGameSubsystem::Deinitialize()
{
	CancelMismatchBeat();
	Super::Deinitialize();
}

void UShiftGameSubsystem::SetGameDataAsset(UShiftGameDataAsset* InAsset)
{
	if (!InAsset)
	{
		return;
	}
	ActiveDataAsset = InAsset;
	ActiveDataAsset->LoadOrInitData();

	EnterTitleScreen();
}

void UShiftGameSubsystem::ToggleGlobalFaceMode()
{
	if (bIsGamePaused || bMismatchBeatActive || IsTutorialCognitiveBeatActive())
		return;

	const bool bInTitleScreen = (FlowState == EShiftFlowState::TitleScreen);
	if (!bInTitleScreen && FlowState != EShiftFlowState::HandReady)
		return;

	if (!bInTitleScreen)
	{
		if (TutorialStep == EShiftTutorialStep::P1_DragCard)
		{
			TriggerTutorialNudge(TEXT("全栈大佬先别急着花活！先把正面的【排查线上故障】拖上去交给王总监~"));
			return;
		}
		if (TutorialStep == EShiftTutorialStep::P2_DragBlameCard)
		{
			TriggerTutorialNudge(TEXT("别又翻回去了！保持腹黑背面，把【需求理解偏差】拖上去甩给陈哥！"));
			return;
		}
	}

	bIsDarkFaceMode = !bIsDarkFaceMode;
	if (!bInTitleScreen)
	{
		for (FShiftHandCardInstance& Card : HandCards)
		{
			Card.bIsFlipped = bIsDarkFaceMode;
		}
		if (TutorialStep == EShiftTutorialStep::P2_FlipDark && bIsDarkFaceMode)
		{
			TutorialStep = EShiftTutorialStep::P2_DragBlameCard;
			ClearTutorialNudge();
		}
	}
	OnFaceModeChanged.Broadcast(bIsDarkFaceMode, bInTitleScreen);
	{
		FShiftFeedbackCueData FlipCue;
		FlipCue.Cue = EShiftFeedbackCue::GlobalFaceFlip;
		FlipCue.bIsDarkTarget = bIsDarkFaceMode;
		OnFeedbackCueTriggered.Broadcast(FlipCue);
	}
	OnStateChanged.Broadcast();
}

void UShiftGameSubsystem::FlipSingleHandCard(int32 HandIndex)
{
	if (bIsGamePaused || FlowState != EShiftFlowState::HandReady || bMismatchBeatActive || IsTutorialCognitiveBeatActive() || !HandCards.IsValidIndex(HandIndex))
		return;

	if (TutorialStep == EShiftTutorialStep::P1_DragCard)
	{
		TriggerTutorialNudge(TEXT("第一单先老实走流程，直接把正面的【排查线上故障】拖进上方职聊区吧~"));
		return;
	}
	if (TutorialStep == EShiftTutorialStep::P2_FlipDark)
	{
		TriggerTutorialNudge(TEXT("按键盘 [SHIFT] 或点上方亮起的 SHIFT 键帽，整手一起翻面更顺手！"));
		return;
	}
	if (TutorialStep == EShiftTutorialStep::P2_DragBlameCard)
	{
		TriggerTutorialNudge(TEXT("保持背面甩锅姿态，把亮起的【需求理解偏差】拖给陈哥试试！"));
		return;
	}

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
	if (bIsGamePaused || FlowState != EShiftFlowState::HandReady || bMismatchBeatActive || IsTutorialCognitiveBeatActive())
	{
		if (!bMismatchBeatActive && !IsTutorialCognitiveBeatActive() && !bIsGamePaused)
		{
			OnFeedbackTriggered.Broadcast(true, FText::FromString(TEXT("这时候可不能插嘴！")));
		}
		return false;
	}
	if (!HandCards.IsValidIndex(HandIndex))
	{
		OnFeedbackTriggered.Broadcast(true, FText::FromString(TEXT("卡牌失效了！")));
		return false;
	}

	// 周一入职培新前两阶段「前紧后松」约束：拦截未翻面或非指定演示牌，并用 HR 吐槽拉回
	if (TutorialStep == EShiftTutorialStep::P1_DragCard)
	{
		const FName TargetCardId = GetTutorialTargetCardId();
		if ((!TargetCardId.IsNone() && HandCards[HandIndex].CardId != TargetCardId) || HandCards[HandIndex].bIsFlipped)
		{
			TriggerTutorialNudge(TEXT("这一步先演示把亮起的【排查线上故障】（正面）拖上去应对王总监的发版任务~"));
			OnStateChanged.Broadcast();
			return false;
		}
	}
	else if (TutorialStep == EShiftTutorialStep::P2_FlipDark)
	{
		TriggerTutorialNudge(TEXT("先别急着老实接锅！按 [SHIFT] 或点亮起的 SHIFT 键帽，把牌翻到腹黑背面再出！"));
		OnStateChanged.Broadcast();
		return false;
	}
	else if (TutorialStep == EShiftTutorialStep::P2_DragBlameCard)
	{
		const FName TargetCardId = GetTutorialTargetCardId();
		if ((!TargetCardId.IsNone() && HandCards[HandIndex].CardId != TargetCardId) || !HandCards[HandIndex].bIsFlipped)
		{
			TriggerTutorialNudge(TEXT("把亮起的背面【需求理解偏差】拖上去，把需求变更锅甩回给陈哥试试！"));
			OnStateChanged.Broadcast();
			return false;
		}
	}

	// 检查这张牌能不能出（比如目标同事是否已离职）
	FText FailReason;
	if (!CanPlayCard(HandIndex, FailReason))
	{
		EventReactionSpeakerName = FText::GetEmpty();
		EventReactionText = FailReason.IsEmpty() ? FText::FromString(TEXT("当前无法打出该卡牌！")) : FailReason;
		bEventReactionBad = true;
		++EventReactionRevision;
		{
			FShiftFeedbackCueData RejectCue;
			RejectCue.Cue = EShiftFeedbackCue::MismatchReject;
			OnFeedbackCueTriggered.Broadcast(RejectCue);
		}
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
	bool bIsRelevant = IsCardRelevantToCurrentEvent(HandIndex);
	FString WildcardPerkNote;
	if (!bIsRelevant)
	{
		FShiftPerkDefinition WildcardDef;
		if (TryConsumeDailyPerkCharge(EShiftPerkEffectType::DailyFirstMismatchAsRelevant, &WildcardDef))
		{
			bIsRelevant = true;
			WildcardPerkNote = FString::Printf(TEXT("【%s】强行拉齐颗粒度，按切题生效！"), *WildcardDef.Title.ToString());
		}
	}

	// 打出新牌前先立即清空上一条白板回显与旧反问
	OnFeedbackCleared.Broadcast();

	// 分支处理：不切题 vs 切题（【万能话术模板】已在上方优先判为切题）
	if (!bIsRelevant)
	{
		const FText AngrySpeaker = CurrentEvent.SpeakerName;
		const bool bSoftGrace = (DayIndex == 0) || !bUsedFirstMismatchGrace;
		if (bSoftGrace)
		{
			// [1B-1] 周一或本局首次不切题：无损退回原手牌、不扣黑锅、不跳阶段，发话人气泡就地吐槽带场景线索
			bUsedFirstMismatchGrace = true;
			bLastMismatchWasSoftGrace = true;
			LastMismatchPunishAttr = FShiftStateAttribute();

			FString HintStr;
			switch (CurrentEvent.EventType)
			{
			case EShiftEventType::TypeA:
				HintStr = TEXT("别跑偏！现在在催正事进度，换张推进/交付或万能牌吧！");
				break;
			case EShiftEventType::TypeB:
				HintStr = TEXT("线上都翻车着火了，快换张排雷/修补或万能牌救场！");
				break;
			case EShiftEventType::TypeC:
			default:
				HintStr = TEXT("这是突发人事/杂事，换张应对人事抽查或太极糊弄牌再回我！");
				break;
			}

			EventReactionSpeakerName = AngrySpeaker;
			EventReactionText = FText::FromString(HintStr);
			bEventReactionBad = true;
			++EventReactionRevision;
			bMismatchBeatActive = true;

			const FText GraceEcho = FText::FromString(
				DayIndex == 0
					? TEXT("周一新手容错：卡牌无损退回，读准对方诉求再出牌！")
					: TEXT("首错容错：卡牌无损退回，读准对方潜台词再出牌！"));

			{
				FShiftFeedbackCueData GraceCue;
				GraceCue.Cue = EShiftFeedbackCue::MismatchReject;
				GraceCue.StampLabel = FText::FromString(TEXT("没读懂空气！"));
				GraceCue.bIsBackfire = false;
				GraceCue.bIsDarkTarget = true; // 标记为软容错就地吐槽，区别于离场顶栏拦截
				OnFeedbackCueTriggered.Broadcast(GraceCue);
			}
			OnFeedbackTriggered.Broadcast(false, GraceEcho);
			OnStateChanged.Broadcast();

			if (UWorld* World = GetWorld())
			{
				World->GetTimerManager().ClearTimer(MismatchAdvanceTimerHandle);
				World->GetTimerManager().SetTimer(
					MismatchAdvanceTimerHandle,
					this,
					&UShiftGameSubsystem::FinishMismatchBeat,
					1.35f,
					false);
			}
			else
			{
				FinishMismatchBeat();
			}
			return true;
		}

		// [1B-1] 正式期不切题：按当前工作日递增惩罚扣锅/精力、作废该卡并在顿挫后补抽 1 张，不再跳过当前事件阶段
		bLastMismatchWasSoftGrace = false;
		HandCards.RemoveAt(HandIndex);

		TArray<FString> MismatchPerkNotes;
		const FShiftStateAttribute MismatchPunish = ActiveDataAsset->GetMismatchPunishForDay(DayIndex);
		const FShiftStateAttribute AppliedPunish = ApplyAttributes(MismatchPunish, &MismatchPerkNotes);
		LastMismatchPunishAttr = AppliedPunish;
		EventReactionSpeakerName = AngrySpeaker;
		EventReactionText = FText::FromString(TEXT("你究竟有没有听我说话啊？！重来！"));
		bEventReactionBad = true;
		++EventReactionRevision;
		bMismatchBeatActive = true;

		FString PunishEchoStr = FString::Printf(
			TEXT("答非所问，卡牌作废并补抽1张：%s"),
			*ShiftSubsystemInternal::FormatAttrDelta(AppliedPunish));
		if (!MismatchPerkNotes.IsEmpty())
		{
			PunishEchoStr += TEXT(" ｜ ") + FString::Join(MismatchPerkNotes, TEXT("、"));
		}
		const FText PunishEcho = FText::FromString(PunishEchoStr);

		{
			FShiftFeedbackCueData MismatchCue;
			MismatchCue.Cue = EShiftFeedbackCue::MismatchReject;
			MismatchCue.StampLabel = FText::FromString(TEXT("答非所问！"));
			MismatchCue.bIsBackfire = true; // 区分真实不切题强反馈 vs 离场拦截/软容错轻提示
			OnFeedbackCueTriggered.Broadcast(MismatchCue);
		}
		OnFeedbackTriggered.Broadcast(true, PunishEcho);
		OnStateChanged.Broadcast();

		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(MismatchAdvanceTimerHandle);
			World->GetTimerManager().SetTimer(
				MismatchAdvanceTimerHandle,
				this,
				&UShiftGameSubsystem::FinishMismatchBeat,
				0.84f,
				false);
		}
		else
		{
			FinishMismatchBeat();
		}
		return true;
	}

	// 切题：移除该牌并标记本阶段已出牌，清掉之前的临时警告，立刻结算一段属性与甩锅值
	HandCards.RemoveAt(HandIndex);
	bPhaseResolved = true;
	EventReactionSpeakerName = FText::GetEmpty();
	EventReactionText = FText::GetEmpty();
	bEventReactionBad = false;

	const FShiftCardSide& Side = PlayedCard.bIsFlipped ? CardDef.BackSide : CardDef.FrontSide;
	TArray<FString> Stage1PerkNotes;
	if (!WildcardPerkNote.IsEmpty())
	{
		Stage1PerkNotes.Add(WildcardPerkNote);
	}
	const FShiftStateAttribute AppliedStage1Attr = ApplyAttributes(Side.CardAttribute, &Stage1PerkNotes);

	bool bTriggeredBlameSpike = false;
	if (Side.TargetColleagueId != EShiftColleagueId::None && Side.ColleagueBlame != 0)
	{
		if (FShiftColleagueRunTime* TGColleague = ColleagueStates.Find(Side.TargetColleagueId))
		{
			TGColleague->CurrentBlame = FMath::Clamp(
				TGColleague->CurrentBlame + Side.ColleagueBlame,
				0,
				GetEffectiveMaxColleagueBlame()
			);
			// 发火判定要在二段回复后结算，所以在那边再传是否离开
			OnColleagueUpdated.Broadcast(Side.TargetColleagueId, TGColleague->CurrentBlame, TGColleague->bIsLeaves);
			bTriggeredBlameSpike = (Side.ColleagueBlame > 0);
			if (Side.ColleagueBlame > 0)
			{
				++RunStats.BlamePassCount;
				const FString DebuffNote = GrantColleagueDebuff(Side.TargetColleagueId);
				if (!DebuffNote.IsEmpty())
				{
					Stage1PerkNotes.Add(DebuffNote);
				}
			}
			else if (Side.ColleagueBlame < 0)
			{
				const FString ClearNote = ClearColleagueDebuff(Side.TargetColleagueId);
				if (!ClearNote.IsEmpty())
				{
					Stage1PerkNotes.Add(ClearNote);
				}
			}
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

		int32 PickedBranchIdx = FMath::RandRange(0, Branches.Num() - 1);
		if (TutorialStep == EShiftTutorialStep::P1_DragCard)
		{
			// P1 固定抽 _01（对方得寸进尺 -> 教玩家按 SHIFT 当场变脸反杀甩锅）
			PickedBranchIdx = 0;
			TutorialStep = EShiftTutorialStep::P1_ShiftReverse;
			ClearTutorialNudge();
		}
		else if (TutorialStep == EShiftTutorialStep::P2_DragBlameCard)
		{
			// P2 固定抽 _01（陈哥抓把柄暴怒 -> 教玩家按 SHIFT 赔笑拆弹消锅）
			PickedBranchIdx = 0;
			TutorialStep = EShiftTutorialStep::P2_ShiftDefuse;
			ClearTutorialNudge();
		}
		else if (TutorialStep == EShiftTutorialStep::P3_FreeRelevant)
		{
			// P3 固定抽 _02（对方受用/心虚顺风 -> 教玩家读空气选 Space 顺着说，打破无脑按 SHIFT）
			PickedBranchIdx = FMath::Min(1, Branches.Num() - 1);
			TutorialStep = EShiftTutorialStep::P3_ReadToneKeep;
			ClearTutorialNudge();
		}

		ActiveInteraction.CurrentBranch = Branches[PickedBranchIdx];
		FlowState = EShiftFlowState::ShiftChoosing;
	}
	else
	{
		// 没有二段分支时直接走收尾检测，安全则自动推进至下一阶段
		ActiveInteraction = FShiftChoiceTimeInteraction();
		if (CheckColleagueBooms())
		{
			bPendingAutoAdvanceAfterModal = true;
		}
		else if (!CheckGameOver())
		{
			AdvancePhaseOrEndDay(/*bPreserveFeedback=*/!Stage1PerkNotes.IsEmpty(), /*bDrawRegularCard=*/true);
		}
	}

	if (!Stage1PerkNotes.IsEmpty())
	{
		OnFeedbackTriggered.Broadcast(false, FText::FromString(FString::Join(Stage1PerkNotes, TEXT(" ｜ "))));
	}

	{
		FShiftFeedbackCueData PlayCue;
		PlayCue.Cue = EShiftFeedbackCue::CardPlaySnap;
		PlayCue.bIsDarkTarget = PlayedCard.bIsFlipped;
		PlayCue.TargetColleague = Side.TargetColleagueId;
		OnFeedbackCueTriggered.Broadcast(PlayCue);
	}
	// 无二段分支的一次性切题牌直接结算时，也触发对应的成功庆贺印章与光效，避免一笔带过缺乏爽感
	if (Branches.IsEmpty() && FlowState == EShiftFlowState::HandReady)
	{
		const bool bStage1Backfire = (AppliedStage1Attr.Blame > 0) || (AppliedStage1Attr.KPI < 0);
		if (!bStage1Backfire)
		{
			FShiftFeedbackCueData DirectWinCue;
			DirectWinCue.Cue = EShiftFeedbackCue::KeepReplyCommit;
			DirectWinCue.TargetColleague = Side.TargetColleagueId;
			DirectWinCue.bIsBackfire = false;
			DirectWinCue.bIsDarkTarget = (AppliedStage1Attr.KPI >= 2);
			DirectWinCue.StampLabel = FText::FromString(
				AppliedStage1Attr.KPI > 0 ? TEXT("稳健得分！")
				: (AppliedStage1Attr.Blame < 0 ? TEXT("化险为夷！")
					: (AppliedStage1Attr.Energy > 0 ? TEXT("带薪回血！") : TEXT("干脆利落！"))));
			OnFeedbackCueTriggered.Broadcast(DirectWinCue);
		}
	}
	if (bTriggeredBlameSpike)
	{
		FShiftFeedbackCueData BlameCue;
		BlameCue.Cue = EShiftFeedbackCue::BlameSpike;
		BlameCue.TargetColleague = Side.TargetColleagueId;
		OnFeedbackCueTriggered.Broadcast(BlameCue);
	}

	OnStateChanged.Broadcast();
	return true;
}

void UShiftGameSubsystem::EndCurrentPhase()
{
	if (!ActiveDataAsset || bIsGamePaused || FlowState != EShiftFlowState::HandReady || bMismatchBeatActive || IsTutorialCognitiveBeatActive())
	{
		return;
	}
	if (IsSlackingBlockedByTutorial())
	{
		TriggerTutorialNudge(TEXT("入职培新还没结业呢，先别急着摸鱼溜号呀！等会儿我会专门教你摸鱼大法~"));
		return;
	}

	// 摸鱼前先立即清空上一条白板回显与旧反问
	OnFeedbackCleared.Broadcast();
	LastResolvedResultBanner = FText::GetEmpty();
	LastResolvedCausalNotes.Reset();
	EventReactionSpeakerName = FText::GetEmpty();
	EventReactionText = FText::GetEmpty();
	bEventReactionBad = false;
	++RunStats.SlackCount;

	// 单卡单阶段下，右侧行动卡固定为「摸鱼」：回精力并承受事件摸鱼代价（周三起高压冲刺额外加锅），同时整手重抽新牌解卡手
	const bool bHadSecondWind = bSecondWindAvailable;
	FShiftStateAttribute EffectiveRawPunish = CurrentEvent.RawPunish;
	TArray<FString> SlackPerkNotes;
	const int32 ExtraSlackBlame = ActiveDataAsset->GetSlackExtraBlameForDay(DayIndex);
	if (ExtraSlackBlame > 0)
	{
		EffectiveRawPunish.Blame += ExtraSlackBlame;
	}
	bool bShieldedSlackBlame = false;
	if (EffectiveRawPunish.Blame > 0)
	{
		FShiftPerkDefinition SlackDef;
		if (TryConsumeDailyPerkCharge(EShiftPerkEffectType::DailyFirstSlackNoBlame, &SlackDef))
		{
			EffectiveRawPunish.Blame = 0;
			bShieldedSlackBlame = true;
			SlackPerkNotes.Add(FString::Printf(TEXT("【%s】免除摸鱼黑锅"), *SlackDef.Title.ToString()));
		}
	}
	if (ExtraSlackBlame > 0 && !bShieldedSlackBlame)
	{
		SlackPerkNotes.Add(FString::Printf(TEXT("【高压冲刺摸鱼】黑锅+%d"), ExtraSlackBlame));
	}
	ApplyAttributes(EffectiveRawPunish, &SlackPerkNotes);
	const bool bTriggeredSecondWind = bHadSecondWind && !bSecondWindAvailable;

	if (CheckGameOver())
	{
		OnStateChanged.Broadcast();
		return;
	}

	FString EchoStr = CurrentEvent.RawReplyText.IsEmpty()
		? FString(TEXT("带薪摸鱼喘口气：精力恢复，手牌已重洗"))
		: CurrentEvent.RawReplyText.ToString();
	if (!SlackPerkNotes.IsEmpty())
	{
		EchoStr += TEXT(" ｜ ") + FString::Join(SlackPerkNotes, TEXT("、"));
	}
	const FText EchoText = FText::FromString(EchoStr);

	// 先推进到下一阶段并刷出新事件，再按新事件权重整手重抽满上限新牌（若为当日最后阶段则在次日开局重洗）
	AdvancePhaseOrEndDay(/*bPreserveFeedback=*/true, /*bDrawRegularCard=*/false, /*bRedrawFullHand=*/true);

	if (!bTriggeredSecondWind && FlowState == EShiftFlowState::HandReady)
	{
		OnFeedbackTriggered.Broadcast(false, EchoText);
	}

	OnStateChanged.Broadcast();
}

void UShiftGameSubsystem::ResolveDialogueChoice(bool bIsShift)
{
	if (!ActiveDataAsset || bIsGamePaused || FlowState != EShiftFlowState::ShiftChoosing)
		return;

	if (TutorialStep == EShiftTutorialStep::P1_ShiftReverse && !bIsShift)
	{
		TriggerTutorialNudge(TEXT("傻孩子，总监都明着扣绩效了还顺着认罚呀？按 [SHIFT] 当场变脸反杀他！"));
		return;
	}
	if (TutorialStep == EShiftTutorialStep::P2_ShiftDefuse && !bIsShift)
	{
		TriggerTutorialNudge(TEXT("陈哥手里有把柄真要拉总监对峙啦！赶紧按 [SHIFT] 赔笑给台阶拆弹！"));
		return;
	}

	ActiveInteraction.ChosenResult = bIsShift ? ActiveInteraction.CurrentBranch.ShiftOption : ActiveInteraction.CurrentBranch.KeepOption;

	ActiveInteraction.bChoseShiftFace = bIsShift;
	LastResolvedCausalNotes.Reset();
	if (bIsShift)
	{
		++RunStats.ShiftCount;
	}
	
	FShiftReplyChoice& Choice = ActiveInteraction.ChosenResult;
	const bool bRawBackfire = (Choice.ChoiceAttribute.Blame > 0);
	const bool bRawPenalized = (Choice.ChoiceAttribute.Blame > 0 || Choice.ChoiceAttribute.Energy < 0 || Choice.ChoiceAttribute.KPI < 0);

	FShiftStateAttribute EffectiveAttr = Choice.ChoiceAttribute;
	TArray<FString> PerkNotes;

	// 周三起高压追责：二段读错空气 / 撞枪口反噬（原选项 Blame > 0）额外加码追责
	if (bRawBackfire)
	{
		const FShiftStateAttribute BackfireExtra = ActiveDataAsset->GetBackfireExtraPunishForDay(DayIndex);
		if (!BackfireExtra.IsZero())
		{
			EffectiveAttr += BackfireExtra;
			PerkNotes.Add(FString::Printf(
				TEXT("【高压追责】反噬加码(%s)"),
				*ShiftSubsystemInternal::FormatAttrDelta(BackfireExtra)));
		}
	}

	// 被动【打一巴掌给颗糖】：背面起手后按 SHIFT 赔笑拆弹时，免除此次精力消耗
	if (bIsShift && ActiveInteraction.bPlayedBackSide && Choice.ColleagueBlameChange < 0 && EffectiveAttr.Energy < 0 &&
		HasActivePerkEffect(EShiftPerkEffectType::FreeBackShiftDefuse))
	{
		EffectiveAttr.Energy = 0;
		PerkNotes.Add(TEXT("【打一巴掌给颗糖】拆弹免耗精力"));
	}

	// 被动【影帝的自我修养】：每天首次按 SHIFT 当场变脸且未加黑锅时，额外 KPI+N（满 KPI 时亦可顺延触发溢出转化）
	if (bIsShift && !bRawBackfire)
	{
		FShiftPerkDefinition ShiftKpiDef;
		if (TryConsumeDailyPerkCharge(EShiftPerkEffectType::DailyFirstCleanShiftBonusKPI, &ShiftKpiDef))
		{
			const int32 BonusKPI = FMath::Max(1, ShiftKpiDef.Magnitude);
			EffectiveAttr.KPI += BonusKPI;
			PerkNotes.Add(FString::Printf(TEXT("【%s】KPI+%d"), *ShiftKpiDef.Title.ToString(), BonusKPI));
		}
	}

	// 被动【老实人红利】：每天首次正面牌维持原态度且未受罚时，额外精力+N
	if (!bIsShift && !ActiveInteraction.bPlayedBackSide && !bRawPenalized)
	{
		const int32 ProjectedEnergy = PlayerAttributes.Energy + EffectiveAttr.Energy;
		if (ProjectedEnergy < GetEffectiveMaxEnergy())
		{
			FShiftPerkDefinition KeepEnergyDef;
			if (TryConsumeDailyPerkCharge(EShiftPerkEffectType::DailyFirstCleanFrontKeepBonusEnergy, &KeepEnergyDef))
			{
				const int32 BonusEnergy = FMath::Max(1, KeepEnergyDef.Magnitude);
				EffectiveAttr.Energy += BonusEnergy;
				PerkNotes.Add(FString::Printf(TEXT("【%s】精力+%d"), *KeepEnergyDef.Title.ToString(), BonusEnergy));
			}
		}
	}

	// 统一应用属性并回写实际生效值（使揭晓条的数值胶囊与真实扣加完全一致）
	Choice.ChoiceAttribute = ApplyAttributes(EffectiveAttr, &PerkNotes);

	if (Choice.ColleagueId != EShiftColleagueId::None && Choice.ColleagueBlameChange != 0)
	{
		if(FShiftColleagueRunTime* TGColleague = ColleagueStates.Find(Choice.ColleagueId))
		{
			if (!TGColleague->bIsLeaves)
			{
				TGColleague->CurrentBlame = FMath::Clamp(
					TGColleague->CurrentBlame + Choice.ColleagueBlameChange,
					0,
					GetEffectiveMaxColleagueBlame());
				OnColleagueUpdated.Broadcast(Choice.ColleagueId, TGColleague->CurrentBlame, TGColleague->bIsLeaves);

				if (Choice.ColleagueBlameChange > 0)
				{
					++RunStats.BlamePassCount;
					const FString DebuffNote = GrantColleagueDebuff(Choice.ColleagueId);
					if (!DebuffNote.IsEmpty())
					{
						PerkNotes.Add(DebuffNote);
					}
				}
				else if (Choice.ColleagueBlameChange < 0)
				{
					const FString ClearNote = ClearColleagueDebuff(Choice.ColleagueId);
					if (!ClearNote.IsEmpty())
					{
						PerkNotes.Add(ClearNote);
					}
				}
			}
		}
	}

	LastResolvedCausalNotes = PerkNotes;

	FString SummaryStr = Choice.ResultSummary.ToString().TrimStartAndEnd();
	if (SummaryStr.IsEmpty())
	{
		SummaryStr = ShiftSubsystemInternal::FormatAttrDelta(Choice.ChoiceAttribute);
	}
	if (!PerkNotes.IsEmpty())
	{
		SummaryStr += TEXT(" ｜ ") + FString::Join(PerkNotes, TEXT("、"));
	}
	LastResolvedResultBanner = FText::FromString(bIsShift
		? FString::Printf(TEXT("当场变脸！%s"), *SummaryStr)
		: SummaryStr);
	bLastResolvedWasShift = bIsShift;

	if (bIsShift)
	{
		OnFaceModeChanged.Broadcast(true, true);
	}

	// [V3.6] 广播分级语义反馈：二段 SHIFT 与顺着说成功均触发专属漫画印章、光效、镜头冲击与庆贺粒子
	{
		FShiftFeedbackCueData ChoiceCue;
		ChoiceCue.TargetColleague = Choice.ColleagueId;
		ChoiceCue.bIsDarkTarget = bIsShift;
		if (bIsShift)
		{
			ChoiceCue.Cue = EShiftFeedbackCue::ConfrontationShift;
			if (Choice.ColleagueId != EShiftColleagueId::None && Choice.ColleagueBlameChange > 0)
			{
				ChoiceCue.StampLabel = FText::FromString(TEXT("甩锅反转！"));
			}
			else if (Choice.ChoiceAttribute.KPI > 0 || Choice.ChoiceAttribute.Blame < 0)
			{
				ChoiceCue.StampLabel = FText::FromString(TEXT("我反对！"));
			}
			else
			{
				ChoiceCue.StampLabel = FText::FromString(TEXT("当场变脸！"));
			}
			ChoiceCue.bIsBackfire = bRawBackfire || (Choice.ChoiceAttribute.KPI < 0);
		}
		else
		{
			ChoiceCue.Cue = EShiftFeedbackCue::KeepReplyCommit;
			const bool bGainedKPI = (Choice.ChoiceAttribute.KPI > 0);
			const bool bClearedBlame = (Choice.ChoiceAttribute.Blame < 0);
			const bool bGainedEnergy = (Choice.ChoiceAttribute.Energy > 0);
			const bool bSoothedColleague = (Choice.ColleagueId != EShiftColleagueId::None && Choice.ColleagueBlameChange < 0);
			const bool bKeepBackfire = bRawBackfire || (Choice.ChoiceAttribute.KPI < 0);
			const bool bBigSuccess = !bKeepBackfire && (Choice.ChoiceAttribute.KPI >= 2 || (bGainedKPI && (bClearedBlame || bGainedEnergy || bSoothedColleague)));

			ChoiceCue.bIsBackfire = bKeepBackfire;
			ChoiceCue.bIsDarkTarget = bBigSuccess; // 复用标记位表达“大成功”规格（更强推镜与礼花）
			if (bKeepBackfire)
			{
				ChoiceCue.StampLabel = FText::FromString(
					Choice.ChoiceAttribute.Blame > 0 ? TEXT("当场背锅！") : TEXT("惨遭背刺！"));
			}
			else if (bBigSuccess)
			{
				ChoiceCue.StampLabel = FText::FromString(TEXT("大获全胜！"));
			}
			else if (bGainedKPI && ActiveInteraction.bPlayedBackSide)
			{
				ChoiceCue.StampLabel = FText::FromString(TEXT("乘胜追击！"));
			}
			else if (bGainedKPI)
			{
				ChoiceCue.StampLabel = FText::FromString(TEXT("稳健得分！"));
			}
			else if (bClearedBlame)
			{
				ChoiceCue.StampLabel = FText::FromString(TEXT("化险为夷！"));
			}
			else if (bSoothedColleague)
			{
				ChoiceCue.StampLabel = FText::FromString(TEXT("职场高情商！"));
			}
			else if (bGainedEnergy)
			{
				ChoiceCue.StampLabel = FText::FromString(TEXT("带薪回血！"));
			}
			else
			{
				ChoiceCue.StampLabel = FText::FromString(TEXT("漂亮过关！"));
			}
		}
		OnFeedbackCueTriggered.Broadcast(ChoiceCue);
	}
	if (Choice.ColleagueId != EShiftColleagueId::None && Choice.ColleagueBlameChange > 0)
	{
		FShiftFeedbackCueData BlameCue;
		BlameCue.Cue = EShiftFeedbackCue::BlameSpike;
		BlameCue.TargetColleague = Choice.ColleagueId;
		OnFeedbackCueTriggered.Broadcast(BlameCue);
	}

	// 先切换至 ShiftResult 再广播回显，确保 3D 白板识别当前处于揭晓态并保持旁白常亮不提前消失
	if (TutorialStep == EShiftTutorialStep::P1_ShiftReverse)
	{
		TutorialStep = EShiftTutorialStep::P1_WaitResult;
		ClearTutorialNudge();
	}
	else if (TutorialStep == EShiftTutorialStep::P2_ShiftDefuse)
	{
		TutorialStep = EShiftTutorialStep::P2_WaitResult;
		ClearTutorialNudge();
	}
	else if (TutorialStep == EShiftTutorialStep::P3_ReadToneKeep)
	{
		TutorialStep = EShiftTutorialStep::P3_WaitResult;
		ClearTutorialNudge();
	}

	ShiftResultEnteredRealTime = FPlatformTime::Seconds();
	FlowState = EShiftFlowState::ShiftResult;

	OnFeedbackTriggered.Broadcast(bIsShift, LastResolvedResultBanner);
	OnStateChanged.Broadcast();
	
}

void UShiftGameSubsystem::ConfirmDialogueResult()
{
	if (FlowState != EShiftFlowState::ShiftResult)
		return;
	OnFaceModeChanged.Broadcast(bIsDarkFaceMode, false);

	if (CheckColleagueBooms())
	{
		// 待同事爆煲弹窗全部确认完毕后再自动推进下一阶段
		bPendingAutoAdvanceAfterModal = true;
		OnStateChanged.Broadcast();
		return;
	}

	if (CheckGameOver())
	{
		bPendingAutoAdvanceAfterModal = false;
		OnStateChanged.Broadcast();
		return;
	}

	// 每打一张牌结算确认后自动推进至下一阶段并补 1 张牌（或进入日终结算）
	const EShiftTutorialStep StepBeforeAdvance = TutorialStep;
	AdvancePhaseOrEndDay(/*bPreserveFeedback=*/false, /*bDrawRegularCard=*/true);

	if (FlowState == EShiftFlowState::HandReady)
	{
		if (StepBeforeAdvance == EShiftTutorialStep::P1_WaitResult)
		{
			TutorialStep = EShiftTutorialStep::P1_Beat_Colleague;
			TutorialBeatEnteredRealTime = FPlatformTime::Seconds();
			ClearTutorialNudge();
		}
		else if (StepBeforeAdvance == EShiftTutorialStep::P2_WaitResult)
		{
			TutorialStep = EShiftTutorialStep::P3_FreeRelevant;
			ClearTutorialNudge();
		}
		else if (StepBeforeAdvance == EShiftTutorialStep::P3_WaitResult)
		{
			TutorialStep = EShiftTutorialStep::P4_Beat_Slacking;
			TutorialBeatEnteredRealTime = FPlatformTime::Seconds();
			ClearTutorialNudge();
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
		// 若有后续发火或被反噬扣死，则无缝衔接到下一个弹窗；都安全则按需自动推进到下一阶段
		if (!CheckColleagueBooms() && !CheckGameOver())
		{
			if (bPendingAutoAdvanceAfterModal)
			{
				bPendingAutoAdvanceAfterModal = false;
				AdvancePhaseOrEndDay(/*bPreserveFeedback=*/false, /*bDrawRegularCard=*/true);
			}
			else
			{
				FlowState = EShiftFlowState::HandReady;
			}
		}
		break;

	case EShiftModalType::DaySummary:
		if (RollDailyDraftChoices())
		{
			DailyDraftEnteredRealTime = FPlatformTime::Seconds();
			FlowState = EShiftFlowState::DailyDraft;
		}
		else
		{
			AdvanceToNextDay();
			if (!TryStartMorningStoryForCurrentDay())
			{
				FlowState = EShiftFlowState::HandReady;
				if (!PendingMorningBriefEcho.IsEmpty())
				{
					const FText MorningEcho = PendingMorningBriefEcho;
					PendingMorningBriefEcho = FText::GetEmpty();
					OnFeedbackTriggered.Broadcast(false, MorningEcho);
				}
			}
		}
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

bool UShiftGameSubsystem::SelectDailyPerk(int32 ChoiceIndex)
{
	if (!ActiveDataAsset || FlowState != EShiftFlowState::DailyDraft || !PendingDraftPerkIds.IsValidIndex(ChoiceIndex))
	{
		return false;
	}

	// 防止从 DaySummary 连按误触选到锦囊
	if ((FPlatformTime::Seconds() - DailyDraftEnteredRealTime) < 0.22)
	{
		return false;
	}

	const FName ChosenPerkId = PendingDraftPerkIds[ChoiceIndex];
	FShiftPerkDefinition ChosenDef;
	if (!ActiveDataAsset->GetPerkDefinition(ChosenPerkId, ChosenDef))
	{
		PendingDraftPerkIds.Empty();
		AdvanceToNextDay();
		if (!TryStartMorningStoryForCurrentDay())
		{
			FlowState = EShiftFlowState::HandReady;
		}
		OnStateChanged.Broadcast();
		return false;
	}

	const FText PickEcho = ApplySelectedPerk(ChosenDef);
	PendingDraftPerkIds.Empty();

	if (TutorialStep == EShiftTutorialStep::WaitDailyDraftTip)
	{
		TutorialStep = EShiftTutorialStep::None;
		ClearTutorialNudge();
		if (!UserSettings.bOnboardingCompleted)
		{
			UserSettings.bOnboardingCompleted = true;
			SaveShiftUserSettings();
			OnSettingsChanged.Broadcast();
		}
	}

	AdvanceToNextDay();

	FText CombinedMorningEcho = PickEcho;
	if (!PendingMorningBriefEcho.IsEmpty())
	{
		if (CombinedMorningEcho.IsEmpty())
		{
			CombinedMorningEcho = PendingMorningBriefEcho;
		}
		else
		{
			CombinedMorningEcho = FText::FromString(FString::Printf(
				TEXT("%s ｜ %s"),
				*CombinedMorningEcho.ToString(),
				*PendingMorningBriefEcho.ToString()));
		}
		PendingMorningBriefEcho = FText::GetEmpty();
	}

	if (TryStartMorningStoryForCurrentDay())
	{
		// 延后到早会小剧场结束进入 HandReady 时再推送至 3D 白板，避免早会期间被计时器过早清掉
		PendingMorningBriefEcho = CombinedMorningEcho;
	}
	else
	{
		FlowState = EShiftFlowState::HandReady;
		if (!CombinedMorningEcho.IsEmpty())
		{
			OnFeedbackTriggered.Broadcast(false, CombinedMorningEcho);
		}
	}
	OnStateChanged.Broadcast();
	return true;
}

void UShiftGameSubsystem::HandleDraftKeyInput(int32 ChoiceIndex)
{
	if (!bIsGamePaused && FlowState == EShiftFlowState::DailyDraft)
	{
		SelectDailyPerk(ChoiceIndex);
	}
}

void UShiftGameSubsystem::HandleSmartShiftInput()
{
	if (bIsGamePaused || bMismatchBeatActive)
	{
		return;
	}
	if (IsTutorialCognitiveBeatActive())
	{
		AdvanceTutorialBeat();
		return;
	}
	const double ResultConfirmGuardSec = bLastResolvedWasShift ? 0.62 : 0.45;
	switch (FlowState)
	{
	case EShiftFlowState::TitleScreen:
		ToggleGlobalFaceMode();
		break;

	case EShiftFlowState::MorningStory:
		ToggleMorningDarkThought();
		break;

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
	if (bIsGamePaused || bMismatchBeatActive)
	{
		return;
	}
	if (IsTutorialCognitiveBeatActive())
	{
		AdvanceTutorialBeat();
		return;
	}
	const double ResultConfirmGuardSec = bLastResolvedWasShift ? 0.62 : 0.45;
	switch (FlowState)
	{
	case EShiftFlowState::MorningStory:
		AdvanceMorningStoryLine();
		break;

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

	const bool bHasValidEvent = !CurrentEvent.EventId.IsNone();
	const int32 CardPoolNum = ActiveDataAsset->Cards.Num();

	auto IsColleagueLeft = [this](EShiftColleagueId ColId) -> bool
	{
		if (ColId == EShiftColleagueId::None)
		{
			return false;
		}
		const FShiftColleagueRunTime* State = ColleagueStates.Find(ColId);
		return State && State->bIsLeaves;
	};

	const int32 EffectiveMaxHand = GetEffectiveMaxHandSize();
	for (int32 i = 0; i < Count && HandCards.Num() < EffectiveMaxHand; i++)
	{
		TArray<float> Weights;
		Weights.SetNum(CardPoolNum);
		float TotalWeight = 0.0f;
		int32 LastPositiveIndex = 0;

		for (int32 CardIdx = 0; CardIdx < CardPoolNum; ++CardIdx)
		{
			const FShiftCardDefinition& CardDef = ActiveDataAsset->Cards[CardIdx];
			float W = FMath::Max(0.01f, CardDef.DrawWeight);

			// 1. 事件切题权重（精准匹配 > 通用牌 > 不切题牌；不设硬保底，纯动态权重调控）
			if (bHasValidEvent)
			{
				if (CardDef.FitEventTypes.IsEmpty())
				{
					W *= FMath::Max(0.0f, ActiveDataAsset->CardWeightUniversal);
				}
				else if (CardDef.FitEventTypes.Contains(CurrentEvent.EventType))
				{
					W *= FMath::Max(0.0f, ActiveDataAsset->CardWeightExactMatch);
				}
				else
				{
					W *= FMath::Max(0.0f, ActiveDataAsset->CardWeightMismatch);
				}
			}

			// 2. 手牌重复降权（逐张实时计算，整手连抽 4 张同样有效避免重复撞脸）
			int32 ExistingCount = 0;
			for (const FShiftHandCardInstance& HandInst : HandCards)
			{
				if (HandInst.CardId == CardDef.CardId)
				{
					++ExistingCount;
				}
			}
			if (ExistingCount > 0)
			{
				const float DupMul = FMath::Max(0.0f, ActiveDataAsset->CardWeightDuplicateMultiplier);
				W *= FMath::Pow(DupMul, static_cast<float>(ExistingCount));
			}

			// 3. 目标同事已爆煲离场降权（降低半残甩锅卡出现频率）
			if (IsColleagueLeft(CardDef.FrontSide.TargetColleagueId) ||
				IsColleagueLeft(CardDef.BackSide.TargetColleagueId))
			{
				W *= FMath::Max(0.0f, ActiveDataAsset->CardWeightLeftColleagueMultiplier);
			}

			W = FMath::Max(0.0f, W);
			Weights[CardIdx] = W;
			TotalWeight += W;
			if (W > 0.0f)
			{
				LastPositiveIndex = CardIdx;
			}
		}

		int32 PickedIndex = FMath::RandRange(0, CardPoolNum - 1);
		if (TotalWeight > KINDA_SMALL_NUMBER)
		{
			float Roll = FMath::FRandRange(0.0f, TotalWeight);
			PickedIndex = LastPositiveIndex;
			for (int32 CardIdx = 0; CardIdx < CardPoolNum; ++CardIdx)
			{
				Roll -= Weights[CardIdx];
				if (Roll <= 0.0f)
				{
					PickedIndex = CardIdx;
					break;
				}
			}
		}

		const FName CardId = ActiveDataAsset->Cards[PickedIndex].CardId;
		FShiftHandCardInstance NewCardInstance{ NextCardInstanceId, CardId, bIsDarkFaceMode };
		HandCards.Add(NewCardInstance);
		NextCardInstanceId++;
	}
}

void UShiftGameSubsystem::RollNextEvent(bool bClearReaction)
{
	if (!ActiveDataAsset || PhaseIndex >= ActiveDataAsset->MaxPhaseOneDay)
	{
		return;
	}

	if (TryRollTutorialEventForCurrentPhase(bClearReaction))
	{
		return;
	}

	// 1. 选择事件类型：当日最后阶段固定 TypeA；其余阶段防同一类型连续超过 MaxConsecutiveSameEventType 次，且优先选择尚有未用事件的类型
	EShiftEventType ChosenType = EShiftEventType::TypeA;
	if (PhaseIndex != ActiveDataAsset->MaxPhaseOneDay - 1)
	{
		static const EShiftEventType AllTypes[] = {
			EShiftEventType::TypeA,
			EShiftEventType::TypeB,
			EShiftEventType::TypeC
		};
		const int32 MaxConsec = FMath::Max(1, ActiveDataAsset->MaxConsecutiveSameEventType);
		const bool bShouldAvoidLastType = bHasLastRolledEventType && (ConsecutiveSameEventTypeCount >= MaxConsec);

		TArray<EShiftEventType> PreferredTypes;
		TArray<EShiftEventType> FallbackTypes;
		for (EShiftEventType Type : AllTypes)
		{
			TArray<FShiftEventDefinition> TypeEvents;
			ActiveDataAsset->GetEventsByType(Type, TypeEvents);
			if (TypeEvents.IsEmpty())
			{
				continue;
			}

			bool bHasUnused = false;
			for (const FShiftEventDefinition& Ev : TypeEvents)
			{
				if (!UsedEventIdsToday.Contains(Ev.EventId))
				{
					bHasUnused = true;
					break;
				}
			}

			const bool bBlockedByStreak = (bShouldAvoidLastType && Type == LastRolledEventType);
			if (!bBlockedByStreak && bHasUnused)
			{
				PreferredTypes.Add(Type);
			}
			else if (!bBlockedByStreak)
			{
				FallbackTypes.Add(Type);
			}
		}

		const FVector TypeWeightsVec = ActiveDataAsset->GetEventTypeWeightsForDay(DayIndex);
		auto PickWeightedType = [&TypeWeightsVec](const TArray<EShiftEventType>& Pool) -> EShiftEventType
		{
			float TotalW = 0.0f;
			TArray<float, TInlineAllocator<3>> Weights;
			Weights.Reserve(Pool.Num());
			for (EShiftEventType T : Pool)
			{
				float W = 1.0f;
				switch (T)
				{
				case EShiftEventType::TypeA: W = FMath::Max(0.05f, TypeWeightsVec.X); break;
				case EShiftEventType::TypeB: W = FMath::Max(0.05f, TypeWeightsVec.Y); break;
				case EShiftEventType::TypeC: W = FMath::Max(0.05f, TypeWeightsVec.Z); break;
				default: break;
				}
				Weights.Add(W);
				TotalW += W;
			}
			float Roll = FMath::FRandRange(0.0f, TotalW);
			for (int32 i = 0; i < Pool.Num(); ++i)
			{
				Roll -= Weights[i];
				if (Roll <= 0.0f)
				{
					return Pool[i];
				}
			}
			return Pool.Last();
		};

		if (!PreferredTypes.IsEmpty())
		{
			ChosenType = PickWeightedType(PreferredTypes);
		}
		else if (!FallbackTypes.IsEmpty())
		{
			ChosenType = PickWeightedType(FallbackTypes);
		}
		else
		{
			TArray<EShiftEventType> AllTypePool(AllTypes, UE_ARRAY_COUNT(AllTypes));
			ChosenType = PickWeightedType(AllTypePool);
		}
	}

	// 2. 从选定类型中抽取事件：同日严格不重复（耗尽时安全兜底全池），昨日刚出过的事件按软冷却降权
	TArray<FShiftEventDefinition> AllTypeEvents;
	ActiveDataAsset->GetEventsByType(ChosenType, AllTypeEvents);
	if (AllTypeEvents.IsEmpty())
	{
		return;
	}

	TArray<const FShiftEventDefinition*> CandidatePool;
	CandidatePool.Reserve(AllTypeEvents.Num());
	for (const FShiftEventDefinition& Ev : AllTypeEvents)
	{
		if (!UsedEventIdsToday.Contains(Ev.EventId))
		{
			CandidatePool.Add(&Ev);
		}
	}
	if (CandidatePool.IsEmpty())
	{
		for (const FShiftEventDefinition& Ev : AllTypeEvents)
		{
			CandidatePool.Add(&Ev);
		}
	}

	const float YesterdayWeight = FMath::Clamp(ActiveDataAsset->YesterdayEventRepeatWeight, 0.0f, 1.0f);
	TArray<float> EventWeights;
	EventWeights.SetNum(CandidatePool.Num());
	float TotalWeight = 0.0f;
	int32 LastPositiveIdx = 0;
	for (int32 Idx = 0; Idx < CandidatePool.Num(); ++Idx)
	{
		const float W = UsedEventIdsYesterday.Contains(CandidatePool[Idx]->EventId) ? YesterdayWeight : 1.0f;
		EventWeights[Idx] = W;
		TotalWeight += W;
		if (W > 0.0f)
		{
			LastPositiveIdx = Idx;
		}
	}

	int32 PickedIdx = FMath::RandRange(0, CandidatePool.Num() - 1);
	if (TotalWeight > KINDA_SMALL_NUMBER)
	{
		float Roll = FMath::FRandRange(0.0f, TotalWeight);
		PickedIdx = LastPositiveIdx;
		for (int32 Idx = 0; Idx < CandidatePool.Num(); ++Idx)
		{
			Roll -= EventWeights[Idx];
			if (Roll <= 0.0f)
			{
				PickedIdx = Idx;
				break;
			}
		}
	}

	CurrentEvent = *CandidatePool[PickedIdx];
	if (!CurrentEvent.EventId.IsNone())
	{
		UsedEventIdsToday.Add(CurrentEvent.EventId);
	}

	if (bHasLastRolledEventType && CurrentEvent.EventType == LastRolledEventType)
	{
		++ConsecutiveSameEventTypeCount;
	}
	else
	{
		LastRolledEventType = CurrentEvent.EventType;
		ConsecutiveSameEventTypeCount = 1;
		bHasLastRolledEventType = true;
	}

	bPhaseResolved = false;
	if (bClearReaction)
	{
		bEventReactionBad = false;
		EventReactionSpeakerName = FText::GetEmpty();
		EventReactionText = FText::GetEmpty();
	}
}

void UShiftGameSubsystem::AdvancePhaseOrEndDay(bool bPreserveFeedback, bool bDrawRegularCard, bool bRedrawFullHand)
{
	if (!ActiveDataAsset)
	{
		return;
	}

	if (!bPreserveFeedback)
	{
		OnFeedbackCleared.Broadcast();
		LastResolvedResultBanner = FText::GetEmpty();
		LastResolvedCausalNotes.Reset();
	}

	if (PhaseIndex >= ActiveDataAsset->MaxPhaseOneDay - 1)
	{
		if (bRedrawFullHand)
		{
			bPendingFullRedrawNextDay = true;
		}
		EvaluateEndOfDayCoverShift();
	}
	else
	{
		PhaseIndex++;
		// 先刷新下一阶段事件，再按新事件动态权重补牌/整手重洗
		RollNextEvent(/*bClearReaction=*/!bPreserveFeedback);
		if (bRedrawFullHand)
		{
			HandCards.Empty();
			DrawCard(GetEffectiveMaxHandSize());
			MarkHandRefreshed(EShiftHandRefreshKind::FullRedraw);
		}
		else if (bDrawRegularCard)
		{
			if (!TryDrawTutorialCardForCurrentPhase())
			{
				DrawCard(1);
			}
			MarkHandRefreshed(EShiftHandRefreshKind::SingleDraw);
		}
		FlowState = EShiftFlowState::HandReady;
	}
}

void UShiftGameSubsystem::FinishMismatchBeat()
{
	if (!bMismatchBeatActive)
	{
		return;
	}
	const bool bWasSoftGrace = bLastMismatchWasSoftGrace;
	CancelMismatchBeat();

	// 清空原气泡临时吐槽/怒怼文案，恢复当前事件对白
	EventReactionSpeakerName = FText::GetEmpty();
	EventReactionText = FText::GetEmpty();
	bEventReactionBad = false;

	if (bWasSoftGrace)
	{
		// 周一/首次软容错：卡牌已在手牌保留，留在当前事件阶段重新挑选
		FlowState = EShiftFlowState::HandReady;
	}
	else if (!CheckGameOver())
	{
		// [1B-1] 正式期不切题：作废卡已扣锅移除，补抽 1 张新牌但不跳过当前事件阶段
		DrawCard(1);
		MarkHandRefreshed(EShiftHandRefreshKind::SingleDraw);
		FlowState = EShiftFlowState::HandReady;
	}

	OnStateChanged.Broadcast();
}

void UShiftGameSubsystem::CancelMismatchBeat()
{
	bMismatchBeatActive = false;
	bLastMismatchWasSoftGrace = false;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MismatchAdvanceTimerHandle);
	}
}

void UShiftGameSubsystem::MarkHandRefreshed(EShiftHandRefreshKind Kind)
{
	LastHandRefreshKind = Kind;
	++HandRefreshRevision;
}

FShiftStateAttribute UShiftGameSubsystem::ApplyAttributes(const FShiftStateAttribute& Delta, TArray<FString>* OutPerkNotes, bool bTriggerColleagueDebuffs)
{
	LastKPIOverflowBlameReduced = 0;
	LastKPIOverflowCarriedNextDay = 0;

	if (!ActiveDataAsset)
		return Delta;

	FShiftStateAttribute EffectiveDelta = Delta;
	TArray<FString> InternalNotes;

	// 1. 触发已挂在玩家身上的被甩锅同事怨念负面（仅在玩家出牌/选择/摸鱼等主动行动结算时触发，单次消耗）
	if (bTriggerColleagueDebuffs)
	{
		if (EffectiveDelta.Energy < 0 && ConsumeColleagueDebuff(EShiftColleagueDebuffType::Li_DoubleEnergyLoss))
		{
			const int32 OldEnergy = EffectiveDelta.Energy;
			EffectiveDelta.Energy *= 2;
			InternalNotes.Add(FString::Printf(TEXT("【小李怨念】耗精翻倍(%d->%d)"), OldEnergy, EffectiveDelta.Energy));
		}

		if (EffectiveDelta.KPI > 0 && ConsumeColleagueDebuff(EShiftColleagueDebuffType::Zhang_ReduceKPIGain))
		{
			const int32 OldKPI = EffectiveDelta.KPI;
			EffectiveDelta.KPI = FMath::Max(0, EffectiveDelta.KPI - 1);
			InternalNotes.Add(FString::Printf(TEXT("【老张摆烂】得KPI-1(+%d->+%d)"), OldKPI, EffectiveDelta.KPI));
		}

		if (EffectiveDelta.Blame > 0 && ConsumeColleagueDebuff(EShiftColleagueDebuffType::Chen_ExtraBlameGain))
		{
			const int32 OldBlame = EffectiveDelta.Blame;
			EffectiveDelta.Blame += 1;
			InternalNotes.Add(FString::Printf(TEXT("【陈哥小报告】背锅加码(+%d->+%d)"), OldBlame, EffectiveDelta.Blame));
		}
	}

	// 2. 被动【厚黑锅底漆】：每日首次自身黑锅增加时抵消 N 点
	if (EffectiveDelta.Blame > 0)
	{
		FShiftPerkDefinition ShieldDef;
		if (TryConsumeDailyPerkCharge(EShiftPerkEffectType::DailyFirstBlameShield, &ShieldDef))
		{
			const int32 Blocked = FMath::Min(EffectiveDelta.Blame, FMath::Max(1, ShieldDef.Magnitude));
			EffectiveDelta.Blame -= Blocked;
			InternalNotes.Add(FString::Printf(TEXT("【%s】抵消黑锅-%d"), *ShieldDef.Title.ToString(), Blocked));
		}
	}

	const int32 EffectiveMaxEnergy = GetEffectiveMaxEnergy();
	int32 TempEnergy = PlayerAttributes.Energy;
	int32 TempBlame = PlayerAttributes.Blame;

	PlayerAttributes.Blame = FMath::Clamp((PlayerAttributes.Blame + EffectiveDelta.Blame), 0, ActiveDataAsset->MaxAttributes.Blame);

	// 3. [3B-1] KPI 结算与溢出转化：超出当日 KPI 目标后优先转自身黑锅-1（受单日上限限制）；自身0锅则结转为明日开局 KPI+1
	const int32 MaxKPI = GetCurrentDailyKPITarget();
	if (EffectiveDelta.KPI > 0)
	{
		RunStats.TotalKPIGained += EffectiveDelta.KPI;
		const int32 RawNewKPI = PlayerAttributes.KPI + EffectiveDelta.KPI;
		const int32 OverflowKPI = FMath::Max(0, RawNewKPI - MaxKPI);
		PlayerAttributes.KPI = FMath::Clamp(RawNewKPI, 0, MaxKPI);

		if (OverflowKPI > 0)
		{
			int32 RemainingOverflow = OverflowKPI;
			const int32 MaxDailyBlameReduce = FMath::Max(0, ActiveDataAsset->MaxDailyKPIOverflowBlameReduce);
			const int32 RemainingBlameCap = FMath::Max(0, MaxDailyBlameReduce - DailyOverflowBlameReducedToday);
			const int32 BlameReduced = FMath::Min3(RemainingOverflow, PlayerAttributes.Blame, RemainingBlameCap);
			if (BlameReduced > 0)
			{
				PlayerAttributes.Blame -= BlameReduced;
				RemainingOverflow -= BlameReduced;
				DailyOverflowBlameReducedToday += BlameReduced;
				LastKPIOverflowBlameReduced = BlameReduced;
				InternalNotes.Add(FString::Printf(TEXT("【KPI溢出】转化自身黑锅-%d"), BlameReduced));
			}

			if (RemainingOverflow > 0 && PlayerAttributes.Blame == 0)
			{
				const int32 MaxDailyOverflowCarry = FMath::Max(0, ActiveDataAsset->MaxDailyKPIOverflowCarry);
				const int32 RemainingCarryCap = FMath::Max(0, MaxDailyOverflowCarry - DailyOverflowKPICarriedToday);
				const int32 CarriedNextDay = FMath::Min(RemainingOverflow, RemainingCarryCap);
				if (CarriedNextDay > 0)
				{
					DailyOverflowKPICarriedToday += CarriedNextDay;
					PendingNextDayBonusKPI += CarriedNextDay;
					LastKPIOverflowCarriedNextDay = CarriedNextDay;
					InternalNotes.Add(FString::Printf(TEXT("【KPI溢出】结转明日KPI+%d"), CarriedNextDay));
				}
			}
		}
	}
	else
	{
		PlayerAttributes.KPI = FMath::Clamp((PlayerAttributes.KPI + EffectiveDelta.KPI), 0, MaxKPI);
	}

	PlayerAttributes.Energy = FMath::Clamp((PlayerAttributes.Energy + EffectiveDelta.Energy), 0, EffectiveMaxEnergy);

	if (!InternalNotes.IsEmpty())
	{
		if (OutPerkNotes)
		{
			OutPerkNotes->Append(InternalNotes);
		}
		else
		{
			OnFeedbackTriggered.Broadcast(false, FText::FromString(FString::Join(InternalNotes, TEXT("、"))));
		}
	}

	if (PlayerAttributes.Energy <= 0 && bSecondWindAvailable)
	{
		PlayerAttributes.Energy = FMath::Min(2, EffectiveMaxEnergy);
		OnFeedbackTriggered.Broadcast(true, FText::FromString(TEXT("濒死喘息锁血")));
		bSecondWindAvailable = false;
	}

	if (TempEnergy > PlayerAttributes.Energy || TempBlame < PlayerAttributes.Blame)
	{
		OnFeedbackTriggered.Broadcast(true, FText::GetEmpty());
	}

	return EffectiveDelta;
}

bool UShiftGameSubsystem::CheckColleagueBooms()
{
	if (!ActiveDataAsset)
	{
		return false;
	}

	const int32 EffectiveMaxColBlame = GetEffectiveMaxColleagueBlame();
	for (const FShiftColleagueDefinition& ColleagueDef : ActiveDataAsset->Colleagues)
	{
		FShiftColleagueRunTime* RuntimeState = ColleagueStates.Find(ColleagueDef.ColleagueId);
		if (!RuntimeState || RuntimeState->bIsLeaves)
		{
			continue;
		}

		if (RuntimeState->CurrentBlame < EffectiveMaxColBlame)
		{
			continue;
		}

		// 结算发火反噬属性（不消耗玩家的“下一次选择”怨念负面）
		ApplyAttributes(ColleagueDef.BoomPunish, nullptr, false);

		// 按同事档案的 bLeavesOnBoom 决定离场还是留场清锅
		if (ColleagueDef.bLeavesOnBoom)
		{
			RuntimeState->bIsLeaves = true;
			++RunStats.ColleaguesLeftCount;
			NewlyLeftColleaguesSinceLastMorning.AddUnique(ColleagueDef.ColleagueId);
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
		{
			FShiftFeedbackCueData BoomCue;
			BoomCue.Cue = EShiftFeedbackCue::ColleagueBoom;
			BoomCue.TargetColleague = ColleagueDef.ColleagueId;
			BoomCue.StampLabel = FText::FromString(TEXT("同事破防！"));
			OnFeedbackCueTriggered.Broadcast(BoomCue);
		}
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
		ModalData.BodyText.Add(FText::FromString(TEXT("这一世的你辛苦劳作，精力彻底耗尽。下一世请注意摸鱼保命。")));
		AppendWeeklyReportToModal(false);
		ModalData.FooterPrompt = FText::FromString(TEXT("按 SHIFT 或点击重新开始"));
		FlowState = EShiftFlowState::ModalPopup;
		return true;
	}

	if (PlayerAttributes.Blame >= ActiveDataAsset->MaxAttributes.Blame)
	{
		ModalData = FShiftModalData();
		ModalData.ModalType = EShiftModalType::GameOver_Dismissal;
		ModalData.Title = FText::FromString(TEXT("你被优化了！"));
		ModalData.BodyText.Add(FText::FromString(TEXT("自身黑锅已经堆到顶，HR 连夜请你收拾工位。下回记得提前甩锅。")));
		AppendWeeklyReportToModal(false);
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

	YesterdayCoveringColleagues.Reset();

	// 扫描所有在岗且处于顶班安全区的同事，按表内配置的效果类型归类
	const int32 EffectiveMaxColBlame = GetEffectiveMaxColleagueBlame();
	const int32 EffectiveMaxEnergy = GetEffectiveMaxEnergy();
	const FShiftColleagueDefinition* LowKPIShieldColleague = nullptr;
	const FShiftColleagueDefinition* HighBlameShieldColleague = nullptr;
	TArray<const FShiftColleagueDefinition*> BonusColleagues;
	int32 CoveringColleagueCount = 0;

	for (const FShiftColleagueDefinition& ColleagueDef : ActiveDataAsset->Colleagues)
	{
		const FShiftColleagueRunTime* RuntimeState = ColleagueStates.Find(ColleagueDef.ColleagueId);
		if (!RuntimeState || RuntimeState->bIsLeaves)
		{
			continue;
		}

		const bool bInCoverRange =
			RuntimeState->CurrentBlame >= ColleagueDef.CoverShiftMinBlame &&
			RuntimeState->CurrentBlame < EffectiveMaxColBlame;
		if (!bInCoverRange)
		{
			continue;
		}

		++CoveringColleagueCount;
		YesterdayCoveringColleagues.AddUnique(ColleagueDef.ColleagueId);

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

	RunStats.CoverShiftCount += CoveringColleagueCount;

	// 汇总本日下班结算明细与净属性变化
	FShiftStateAttribute EndOfDayDelta;
	TArray<FText> SummaryLines;
	bWorkedOvertimeToday = false;
	bFullEnergyRecoverNextMorning = false;

	const int32 DailyKPITarget = GetCurrentDailyKPITarget();
	const bool bIsLastWorkDay = (DayIndex >= ActiveDataAsset->WorkDaysInWeek - 1);
	const int32 NextDayBaseEnergyRec = bIsLastWorkDay ? EffectiveMaxEnergy : ActiveDataAsset->GetMorningEnergyRecoveryForDay(DayIndex + 1);
	const int32 TodayOTEnergyPenalty = ActiveDataAsset->GetOvertimeEnergyPenaltyForDay(DayIndex);

	// KPI 达标考核（正常下班按当日疲劳节奏回血；被迫加班不仅少回精力，周二起还追加黑锅追责，均可被小李顶班免除）
	if (PlayerAttributes.KPI < DailyKPITarget)
	{
		if (LowKPIShieldColleague)
		{
			bFullEnergyRecoverNextMorning = true;
			SummaryLines.Add(
				LowKPIShieldColleague->CoverShiftDesc.IsEmpty()
					? FText::Format(FText::FromString(TEXT("{0} 留下来帮你顶班，免除了未满 KPI 的强制加班与追责，明早精力照常回满！")), LowKPIShieldColleague->ShortName)
					: LowKPIShieldColleague->CoverShiftDesc
			);
		}
		else
		{
			bWorkedOvertimeToday = true;
			const FShiftStateAttribute OvertimePunish = ActiveDataAsset->GetLowKPIOvertimePunishForDay(DayIndex);
			if (!OvertimePunish.IsZero())
			{
				EndOfDayDelta += OvertimePunish;
			}
			const FString PunishSuffix = OvertimePunish.IsZero()
				? FString()
				: FString::Printf(TEXT("并遭老板追责（%s）"), *ShiftSubsystemInternal::FormatAttrDelta(OvertimePunish));

			if (bIsLastWorkDay)
			{
				SummaryLines.Add(FText::FromString(FString::Printf(
					TEXT("今日终极发版 KPI 未达标（%d/%d），%s！"),
					PlayerAttributes.KPI,
					DailyKPITarget,
					OvertimePunish.IsZero() ? TEXT("惊险卡点交差") : *FString::Printf(TEXT("老板震怒追责：%s"), *ShiftSubsystemInternal::FormatAttrDelta(OvertimePunish))
				)));
			}
			else
			{
				const int32 ActualRec = FMath::Max(1, NextDayBaseEnergyRec - TodayOTEnergyPenalty);
				const int32 ProjectedEnergy = FMath::Min(EffectiveMaxEnergy, PlayerAttributes.Energy + ActualRec);
				SummaryLines.Add(FText::FromString(FString::Printf(
					TEXT("今日 KPI 未达标（%d/%d），被迫强制加班%s：明早精力仅恢复 +%d（预计 %d/%d）。"),
					PlayerAttributes.KPI,
					DailyKPITarget,
					*PunishSuffix,
					ActualRec,
					ProjectedEnergy,
					EffectiveMaxEnergy
				)));
			}
		}
	}
	else
	{
		if (bIsLastWorkDay)
		{
			SummaryLines.Add(FText::FromString(FString::Printf(
				TEXT("今日终极发版 KPI 已达标（%d/%d），完美收官准点下班！"),
				PlayerAttributes.KPI,
				DailyKPITarget
			)));
		}
		else
		{
			const int32 ProjectedEnergy = FMath::Min(EffectiveMaxEnergy, PlayerAttributes.Energy + NextDayBaseEnergyRec);
			SummaryLines.Add(FText::FromString(FString::Printf(
				TEXT("今日 KPI 已达标（%d/%d），准点打卡下班！明早精力恢复 +%d（预计 %d/%d）。"),
				PlayerAttributes.KPI,
				DailyKPITarget,
				NextDayBaseEnergyRec,
				ProjectedEnergy,
				EffectiveMaxEnergy
			)));
		}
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

	// 被动【团建画饼券】：2 位及以上同事同时顶班时额外消除自身黑锅
	const int32 MultiCoverReduce = GetPassiveMagnitudeSum(EShiftPerkEffectType::EndOfDayMultiCoverReduceBlame);
	if (MultiCoverReduce > 0 && CoveringColleagueCount >= 2)
	{
		const int32 ProjectedBlame = FMath::Max(0, PlayerAttributes.Blame + EndOfDayDelta.Blame);
		if (ProjectedBlame > 0)
		{
			const int32 ActualReduce = FMath::Min(ProjectedBlame, MultiCoverReduce);
			EndOfDayDelta.Blame -= ActualReduce;
			SummaryLines.Add(FText::FromString(FString::Printf(
				TEXT("【团建画饼券】%d 位同事同时留守顶班，额外消除自身黑锅 -%d！"),
				CoveringColleagueCount,
				ActualReduce
			)));
		}
	}

	// 高黑锅训话考核（按消锅后的预计黑锅值与当日动态训话线判定）
	const int32 FinalProjectedBlame = FMath::Clamp(
		PlayerAttributes.Blame + EndOfDayDelta.Blame,
		0,
		ActiveDataAsset->MaxAttributes.Blame
	);
	const int32 DailyScoldThreshold = ActiveDataAsset->GetHighBlameScoldingThresholdForDay(DayIndex);
	const FShiftStateAttribute DailyScoldPunish = ActiveDataAsset->GetHighBlameScoldingPunishForDay(DayIndex);
	if (FinalProjectedBlame >= DailyScoldThreshold)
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
			EndOfDayDelta += DailyScoldPunish;
			SummaryLines.Add(FText::FromString(FString::Printf(
				TEXT("自身黑锅触及今日红线（>= %d），下班前被老板叫去训话：%s。"),
				DailyScoldThreshold,
				*ShiftSubsystemInternal::FormatAttrDelta(DailyScoldPunish)
			)));
		}
	}

	// 统一结算日终属性变化（日终自动考核不消耗玩家的“下一次选择”怨念负面），并立即拦截过劳/开除结局
	if (!EndOfDayDelta.IsZero())
	{
		TArray<FString> EndOfDayPerkNotes;
		ApplyAttributes(EndOfDayDelta, &EndOfDayPerkNotes, false);
		for (const FString& Note : EndOfDayPerkNotes)
		{
			SummaryLines.Add(FText::FromString(Note));
		}
	}

	if (CheckGameOver())
	{
		return;
	}

	// 存活：若是本周最后一个工作日则弹出胜利，否则弹出单日结算并预告明日难度升级（便于锦囊三选一针对性构筑）
	ModalData = FShiftModalData();
	if (bIsLastWorkDay)
	{
		ModalData.ModalType = EShiftModalType::Victory;
		ModalData.Title = FText::FromString(TEXT("周五打卡下班！平安渡劫！"));
		ModalData.BodyText = SummaryLines;
		ModalData.BodyText.Add(FText::FromString(TEXT("恭喜你靠两面派话术与科学分锅，顺利熬过了整整一周！")));
		AppendWeeklyReportToModal(true);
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
		if (PendingNextDayBonusKPI > 0)
		{
			ModalData.BodyText.Add(FText::FromString(FString::Printf(
				TEXT("今日超额绩效结转：明日开局自带 KPI+%d！"),
				PendingNextDayBonusKPI
			)));
		}
		const FText NextDayPreview = GetDailyPressureSummaryText(DayIndex + 1);
		if (!NextDayPreview.IsEmpty())
		{
			ModalData.BodyText.Add(NextDayPreview);
		}
		if (ModalData.BodyText.IsEmpty())
		{
			ModalData.BodyText.Add(FText::FromString(TEXT("今天风平浪静，准点下班！")));
		}
		ModalData.FooterPrompt = FText::FromString(TEXT("按 SHIFT 或点击领取下班锦囊"));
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
	LastResolvedCausalNotes.Reset();

	const int32 PrevDayIndex = DayIndex;
	DayIndex++;
	PhaseIndex = 0;
	DailyOverflowBlameReducedToday = 0;
	DailyOverflowKPICarriedToday = 0;
	LastKPIOverflowBlameReduced = 0;
	LastKPIOverflowCarriedNextDay = 0;
	ResetDailyPerkCharges();

	const int32 NewDayKPITarget = GetCurrentDailyKPITarget();
	PlayerAttributes.KPI = FMath::Clamp(PendingNextDayBonusKPI, 0, NewDayKPITarget);
	PendingNextDayBonusKPI = 0;

	const int32 MaxEnergy = GetEffectiveMaxEnergy();
	if (bFullEnergyRecoverNextMorning)
	{
		PlayerAttributes.Energy = MaxEnergy;
		bFullEnergyRecoverNextMorning = false;
	}
	else
	{
		const int32 BaseRecovery = ActiveDataAsset->GetMorningEnergyRecoveryForDay(DayIndex);
		const int32 OTPenalty = ActiveDataAsset->GetOvertimeEnergyPenaltyForDay(PrevDayIndex);
		const int32 ActualRecovery = bWorkedOvertimeToday ? FMath::Max(1, BaseRecovery - OTPenalty) : BaseRecovery;
		PlayerAttributes.Energy = FMath::Clamp(PlayerAttributes.Energy + ActualRecovery, 1, MaxEnergy);
	}
	bYesterdayWorkedOvertime = bWorkedOvertimeToday;
	bWorkedOvertimeToday = false;

	// 按源工作日节奏对在岗同事消锅（周四->周五发版前夜全员紧绷，锅槽不自动消减）
	const int32 ColleagueDecay = ActiveDataAsset->GetColleagueOvernightDecayForDay(PrevDayIndex);
	if (ColleagueDecay > 0)
	{
		for (TPair<EShiftColleagueId, FShiftColleagueRunTime>& Pair : ColleagueStates)
		{
			FShiftColleagueRunTime& Colleague = Pair.Value;
			if (Colleague.bIsLeaves)
			{
				continue;
			}

			Colleague.CurrentBlame = FMath::Max(0, Colleague.CurrentBlame - ColleagueDecay);
			OnColleagueUpdated.Broadcast(Colleague.ColleagueId, Colleague.CurrentBlame, Colleague.bIsLeaves);
		}
	}

	// 周三起早会高压追责/遗留黑锅（安全钳制至 MaxBlame-1，绝不直接起床致死，也不提前消耗厚黑锅底漆）
	const int32 MorningBlame = ActiveDataAsset->GetMorningBlamePressureForDay(DayIndex);
	int32 ActualMorningBlameAdded = 0;
	if (MorningBlame > 0)
	{
		const int32 SafeBlameCap = FMath::Max(0, ActiveDataAsset->MaxAttributes.Blame - 1);
		if (PlayerAttributes.Blame < SafeBlameCap)
		{
			ActualMorningBlameAdded = FMath::Min(MorningBlame, SafeBlameCap - PlayerAttributes.Blame);
			PlayerAttributes.Blame += ActualMorningBlameAdded;
		}
	}

	// 组装今日清晨 3D 白板高压提示（供 SelectDailyPerk / ConfirmModal 合并播报）
	TArray<FString> MorningNotes;
	MorningNotes.Add(FString::Printf(TEXT("今日KPI目标%d"), NewDayKPITarget));
	if (ActualMorningBlameAdded > 0)
	{
		MorningNotes.Add(FString::Printf(TEXT("早会高压遗留黑锅+%d"), ActualMorningBlameAdded));
	}
	else if (MorningBlame > 0)
	{
		MorningNotes.Add(TEXT("黑锅已达临界警告"));
	}
	if (ColleagueDecay == 0)
	{
		MorningNotes.Add(TEXT("发版前夜同事怨气未消"));
	}
	PendingMorningBriefEcho = FText::FromString(FString::Printf(
		TEXT("%s开工：%s"),
		*GetDayNameText().ToString(),
		*FString::Join(MorningNotes, TEXT("，"))));

	// 跨天滚存已用事件集合（今日 -> 昨日软冷却），重置同类型连出计数，先刷首事件再按权重补牌/重洗
	UsedEventIdsYesterday = MoveTemp(UsedEventIdsToday);
	UsedEventIdsToday.Reset();
	ConsecutiveSameEventTypeCount = 0;
	bHasLastRolledEventType = false;

	RollNextEvent(true);
	const bool bClearedHand = bPendingFullRedrawNextDay || HandCards.IsEmpty();
	if (bPendingFullRedrawNextDay)
	{
		bPendingFullRedrawNextDay = false;
		HandCards.Empty();
	}
	DrawCard(GetEffectiveMaxHandSize());
	MarkHandRefreshed(bClearedHand ? EShiftHandRefreshKind::FullRedraw : EShiftHandRefreshKind::SingleDraw);
}

void UShiftGameSubsystem::StartNewGame(bool bShowIntroModal)
{
	if (!ActiveDataAsset)
	{
		return;
	}

	CancelMismatchBeat();
	bUsedFirstMismatchGrace = false;
	bLastMismatchWasSoftGrace = false;
	LastMismatchPunishAttr = FShiftStateAttribute();
	bIsGamePaused = false;
	TutorialStep = EShiftTutorialStep::None;
	TutorialBeatEnteredRealTime = -100.0;
	ClearTutorialNudge();
	ClearMorningStoryRuntime(true);

	ActivePerks.Empty();
	ActiveColleagueDebuffs.Empty();
	PendingDraftPerkIds.Empty();
	PendingNextDayBonusKPI = 0;
	DailyOverflowBlameReducedToday = 0;
	DailyOverflowKPICarriedToday = 0;
	LastKPIOverflowBlameReduced = 0;
	LastKPIOverflowCarriedNextDay = 0;
	DailyDraftEnteredRealTime = -100.0;
	RunStats = FShiftRunStats();

	DayIndex = 0;
	PhaseIndex = 0;
	const FShiftStateAttribute initAttribute{ 0, GetEffectiveMaxEnergy(), 0};
	PlayerAttributes = initAttribute;
	bSecondWindAvailable = true;
	bIsDarkFaceMode = false;
	bPhaseResolved = false;
	ShiftResultEnteredRealTime = -100.0;
	LastResolvedResultBanner = FText::GetEmpty();
	LastResolvedCausalNotes.Reset();
	EventReactionSpeakerName = FText::GetEmpty();
	EventReactionText = FText::GetEmpty();
	bEventReactionBad = false;
	bLastResolvedWasShift = false;
	bPendingAutoAdvanceAfterModal = false;
	bWorkedOvertimeToday = false;
	bFullEnergyRecoverNextMorning = false;
	PendingMorningBriefEcho = FText::GetEmpty();
	bPendingFullRedrawNextDay = false;
	UsedEventIdsToday.Reset();
	UsedEventIdsYesterday.Reset();
	LastRolledEventType = EShiftEventType::TypeA;
	ConsecutiveSameEventTypeCount = 0;
	bHasLastRolledEventType = false;
	NextCardInstanceId = 1;

	ColleagueStates.Empty();
	for (int32 i = 1; i < StaticEnum<EShiftColleagueId>()->NumEnums() - 1; ++i)
	{
		FShiftColleagueRunTime TempRunTime{ static_cast<EShiftColleagueId>(i), 0, false};
		ColleagueStates.Add(TempRunTime.ColleagueId, TempRunTime);
	}
	// 首局未完成入职培新时，启用周一前 3 阶段半脚本化教学（固定事件与演示起手牌）；否则正常随机开局
	const bool bRunOnboardingTutorial =
		!bShowIntroModal &&
		!UserSettings.bOnboardingCompleted &&
		!ActiveDataAsset->Events.IsEmpty() &&
		!ActiveDataAsset->Cards.IsEmpty();

	if (bRunOnboardingTutorial)
	{
		SetupTutorialOpeningP1();
	}
	else
	{
		// 先刷首日首时段事件，再按权重发满起手牌
		RollNextEvent(true);
		HandCards.Empty();
		DrawCard(GetEffectiveMaxHandSize());
	}
	MarkHandRefreshed(EShiftHandRefreshKind::FullRedraw);
	if (bShowIntroModal)
	{
		ModalData = FShiftModalData();
		ModalData.ModalType = EShiftModalType::GameIntro;
		ModalData.Title = FText::FromString(TEXT("新来的！学着点！"));
		ModalData.BodyText.Add(FText::FromString(TEXT("1. 把切题手牌拖进上方事件区应对（周一与首次答偏无损退回并给提示，之后扣1锅补抽重选）。")));
		ModalData.BodyText.Add(FText::FromString(TEXT("2. 按 SHIFT 可全局翻面；出牌后的交锋阶段按 SHIFT 还能当场变脸！")));
		ModalData.BodyText.Add(FText::FromString(TEXT("3. 适当给同事分摊黑锅能让他们下班帮你顶班，但锅槽放满会当场发火反噬！")));
		ModalData.FooterPrompt = FText::FromString(TEXT("按 SHIFT 或点击开始进入工作！"));
		FlowState = EShiftFlowState::ModalPopup;
	}
	else 
	{
		ModalData = FShiftModalData();
		if (!TryStartMorningStoryForCurrentDay())
		{
			FlowState = EShiftFlowState::HandReady;
		}
	}

	OnFeedbackCleared.Broadcast();
	OnFaceModeChanged.Broadcast(bIsDarkFaceMode, false);
	OnPauseStateChanged.Broadcast(false);
	OnStateChanged.Broadcast();
}

void UShiftGameSubsystem::EnterTitleScreen()
{
	CancelMismatchBeat();
	bUsedFirstMismatchGrace = false;
	bLastMismatchWasSoftGrace = false;
	LastMismatchPunishAttr = FShiftStateAttribute();
	bIsGamePaused = false;
	TutorialStep = EShiftTutorialStep::None;
	TutorialBeatEnteredRealTime = -100.0;
	ClearTutorialNudge();
	ClearMorningStoryRuntime(true);

	ActivePerks.Empty();
	ActiveColleagueDebuffs.Empty();
	PendingDraftPerkIds.Empty();
	PendingNextDayBonusKPI = 0;
	DailyOverflowBlameReducedToday = 0;
	DailyOverflowKPICarriedToday = 0;
	LastKPIOverflowBlameReduced = 0;
	LastKPIOverflowCarriedNextDay = 0;
	DailyDraftEnteredRealTime = -100.0;
	RunStats = FShiftRunStats();
	LastResolvedCausalNotes.Reset();

	DayIndex = 0;
	PhaseIndex = 0;
	const FShiftStateAttribute InitAttribute{ 0, GetEffectiveMaxEnergy(), 0 };
	PlayerAttributes = InitAttribute;
	bSecondWindAvailable = true;
	bIsDarkFaceMode = false;
	bPhaseResolved = false;
	ShiftResultEnteredRealTime = -100.0;
	LastResolvedResultBanner = FText::GetEmpty();
	EventReactionSpeakerName = FText::GetEmpty();
	EventReactionText = FText::GetEmpty();
	bEventReactionBad = false;
	bLastResolvedWasShift = false;
	bPendingAutoAdvanceAfterModal = false;
	bWorkedOvertimeToday = false;
	bFullEnergyRecoverNextMorning = false;
	PendingMorningBriefEcho = FText::GetEmpty();
	bPendingFullRedrawNextDay = false;
	UsedEventIdsToday.Reset();
	UsedEventIdsYesterday.Reset();
	LastRolledEventType = EShiftEventType::TypeA;
	ConsecutiveSameEventTypeCount = 0;
	bHasLastRolledEventType = false;
	NextCardInstanceId = 1;
	HandCards.Empty();
	CurrentEvent = FShiftEventDefinition();
	ActiveInteraction = FShiftChoiceTimeInteraction();
	ModalData = FShiftModalData();

	ColleagueStates.Empty();
	for (int32 i = 1; i < StaticEnum<EShiftColleagueId>()->NumEnums() - 1; ++i)
	{
		const EShiftColleagueId ColId = static_cast<EShiftColleagueId>(i);
		FShiftColleagueRunTime TempRunTime{ ColId, 0, false };
		ColleagueStates.Add(ColId, TempRunTime);
		OnColleagueUpdated.Broadcast(ColId, 0, false);
	}

	FlowState = EShiftFlowState::TitleScreen;

	OnFeedbackCleared.Broadcast();
	OnFaceModeChanged.Broadcast(false, false);
	OnPauseStateChanged.Broadcast(false);
	OnStateChanged.Broadcast();
}

void UShiftGameSubsystem::StartGameFromTitle()
{
	StartNewGame(false);
}

void UShiftGameSubsystem::SetGamePaused(bool bPaused)
{
	const bool bEffectivePaused = (FlowState != EShiftFlowState::TitleScreen) && bPaused;
	if (bIsGamePaused == bEffectivePaused)
	{
		return;
	}
	bIsGamePaused = bEffectivePaused;
	OnPauseStateChanged.Broadcast(bIsGamePaused);
	OnStateChanged.Broadcast();
}

void UShiftGameSubsystem::ToggleGamePaused()
{
	if (FlowState == EShiftFlowState::TitleScreen)
	{
		return;
	}
	SetGamePaused(!bIsGamePaused);
}

void UShiftGameSubsystem::SetLockMouseToViewport(bool bEnabled)
{
	if (UserSettings.bLockMouseToViewport == bEnabled)
	{
		return;
	}
	UserSettings.bLockMouseToViewport = bEnabled;
	SaveShiftUserSettings();
	OnSettingsChanged.Broadcast();
}

void UShiftGameSubsystem::SetEdgePanHoverDelaySetting(float DelaySeconds)
{
	const float Clamped = (DelaySeconds < 0.0f) ? -1.0f : FMath::Clamp(DelaySeconds, 0.0f, 2.0f);
	if (FMath::IsNearlyEqual(UserSettings.EdgePanHoverDelay, Clamped, 0.001f))
	{
		return;
	}
	UserSettings.EdgePanHoverDelay = Clamped;
	SaveShiftUserSettings();
	OnSettingsChanged.Broadcast();
}

void UShiftGameSubsystem::SetSFXVolume(float Volume01)
{
	const float Clamped = FMath::Clamp(Volume01, 0.0f, 1.0f);
	if (FMath::IsNearlyEqual(UserSettings.SFXVolume, Clamped, 0.001f))
	{
		return;
	}
	UserSettings.SFXVolume = Clamped;
	SaveShiftUserSettings();
	OnSettingsChanged.Broadcast();
}

void UShiftGameSubsystem::ApplyDisplaySettings(EWindowMode::Type WindowMode, const FIntPoint& Resolution)
{
	if (UGameUserSettings* GUS = UGameUserSettings::GetGameUserSettings())
	{
		GUS->SetFullscreenMode(WindowMode);
		if (Resolution.X >= 800 && Resolution.Y >= 600)
		{
			GUS->SetScreenResolution(Resolution);
		}
		// 编辑器 PIE 下仅保存配置不强行改动编辑器视口；独立/打包运行下立即应用分辨率与全屏模式
		const UWorld* World = GetWorld();
		const bool bIsPIE = World && World->IsPlayInEditor();
		if (bIsPIE)
		{
			GUS->SaveSettings();
		}
		else
		{
			GUS->ApplySettings(false);
		}
	}
	OnSettingsChanged.Broadcast();
}

void UShiftGameSubsystem::LoadShiftUserSettings()
{
	UserSettings = FShiftUserSettings();
	if (GConfig)
	{
		const TCHAR* Section = TEXT("ShiftUserSettings");
		bool bLock = UserSettings.bLockMouseToViewport;
		if (GConfig->GetBool(Section, TEXT("bLockMouseToViewport"), bLock, GGameUserSettingsIni))
		{
			UserSettings.bLockMouseToViewport = bLock;
		}
		float Delay = UserSettings.EdgePanHoverDelay;
		if (GConfig->GetFloat(Section, TEXT("EdgePanHoverDelay"), Delay, GGameUserSettingsIni))
		{
			UserSettings.EdgePanHoverDelay = (Delay < 0.0f) ? -1.0f : FMath::Clamp(Delay, 0.0f, 2.0f);
		}
		float Vol = UserSettings.SFXVolume;
		if (GConfig->GetFloat(Section, TEXT("SFXVolume"), Vol, GGameUserSettingsIni))
		{
			UserSettings.SFXVolume = FMath::Clamp(Vol, 0.0f, 1.0f);
		}
		bool bOnboardingDone = UserSettings.bOnboardingCompleted;
		if (GConfig->GetBool(Section, TEXT("bOnboardingCompleted"), bOnboardingDone, GGameUserSettingsIni))
		{
			UserSettings.bOnboardingCompleted = bOnboardingDone;
		}
		bool bMorningStoryOn = UserSettings.bEnableMorningStory;
		if (GConfig->GetBool(Section, TEXT("bEnableMorningStory"), bMorningStoryOn, GGameUserSettingsIni))
		{
			UserSettings.bEnableMorningStory = bMorningStoryOn;
		}
	}
}

void UShiftGameSubsystem::SaveShiftUserSettings() const
{
	if (GConfig)
	{
		const TCHAR* Section = TEXT("ShiftUserSettings");
		GConfig->SetBool(Section, TEXT("bLockMouseToViewport"), UserSettings.bLockMouseToViewport, GGameUserSettingsIni);
		GConfig->SetFloat(Section, TEXT("EdgePanHoverDelay"), UserSettings.EdgePanHoverDelay, GGameUserSettingsIni);
		GConfig->SetFloat(Section, TEXT("SFXVolume"), UserSettings.SFXVolume, GGameUserSettingsIni);
		GConfig->SetBool(Section, TEXT("bOnboardingCompleted"), UserSettings.bOnboardingCompleted, GGameUserSettingsIni);
		GConfig->SetBool(Section, TEXT("bEnableMorningStory"), UserSettings.bEnableMorningStory, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

void UShiftGameSubsystem::SetEnableMorningStory(bool bEnabled)
{
	const bool bChanged = (UserSettings.bEnableMorningStory != bEnabled);
	UserSettings.bEnableMorningStory = bEnabled;
	if (bChanged)
	{
		SaveShiftUserSettings();
		OnSettingsChanged.Broadcast();
	}

	if (!bEnabled && FlowState == EShiftFlowState::MorningStory)
	{
		SkipMorningStory();
	}
}

bool UShiftGameSubsystem::GetCurrentMorningLine(FShiftMorningLineDefinition& OutLine) const
{
	if (FlowState != EShiftFlowState::MorningStory || !ActiveMorningLines.IsValidIndex(ActiveMorningLineIndex))
	{
		return false;
	}
	OutLine = ActiveMorningLines[ActiveMorningLineIndex];
	return true;
}

bool UShiftGameSubsystem::CanToggleMorningDarkThought() const
{
	return FlowState == EShiftFlowState::MorningStory
		&& ActiveMorningLines.IsValidIndex(ActiveMorningLineIndex)
		&& !ActiveMorningLines[ActiveMorningLineIndex].DarkThoughtText.IsEmpty();
}

void UShiftGameSubsystem::ToggleMorningDarkThought()
{
	if (bIsGamePaused || !CanToggleMorningDarkThought())
	{
		return;
	}

	bMorningDarkThoughtActive = !bMorningDarkThoughtActive;
	OnFaceModeChanged.Broadcast(bMorningDarkThoughtActive, true);
	{
		FShiftFeedbackCueData FlipCue;
		FlipCue.Cue = EShiftFeedbackCue::GlobalFaceFlip;
		FlipCue.bIsDarkTarget = bMorningDarkThoughtActive;
		OnFeedbackCueTriggered.Broadcast(FlipCue);
	}
	OnStateChanged.Broadcast();
}

void UShiftGameSubsystem::AdvanceMorningStoryLine()
{
	if (bIsGamePaused || FlowState != EShiftFlowState::MorningStory)
	{
		return;
	}
	if ((FPlatformTime::Seconds() - MorningStoryEnteredRealTime) < 0.16)
	{
		return;
	}

	if (bMorningDarkThoughtActive)
	{
		bMorningDarkThoughtActive = false;
		OnFaceModeChanged.Broadcast(bIsDarkFaceMode, false);
	}

	++ActiveMorningLineIndex;
	MorningStoryEnteredRealTime = FPlatformTime::Seconds();

	if (!ActiveMorningLines.IsValidIndex(ActiveMorningLineIndex))
	{
		ClearMorningStoryRuntime(false);
		FlowState = EShiftFlowState::HandReady;
		OnFaceModeChanged.Broadcast(bIsDarkFaceMode, false);
		if (!PendingMorningBriefEcho.IsEmpty())
		{
			const FText MorningEcho = PendingMorningBriefEcho;
			PendingMorningBriefEcho = FText::GetEmpty();
			OnFeedbackTriggered.Broadcast(false, MorningEcho);
		}
	}

	OnStateChanged.Broadcast();
}

void UShiftGameSubsystem::SkipMorningStory()
{
	if (FlowState != EShiftFlowState::MorningStory)
	{
		return;
	}

	ClearMorningStoryRuntime(false);
	FlowState = EShiftFlowState::HandReady;
	OnFaceModeChanged.Broadcast(bIsDarkFaceMode, false);
	if (!PendingMorningBriefEcho.IsEmpty())
	{
		const FText MorningEcho = PendingMorningBriefEcho;
		PendingMorningBriefEcho = FText::GetEmpty();
		OnFeedbackTriggered.Broadcast(false, MorningEcho);
	}
	OnStateChanged.Broadcast();
}

void UShiftGameSubsystem::ClearMorningStoryRuntime(bool bClearCrossDaySnapshots)
{
	ActiveMorningLines.Empty();
	ActiveMorningChapterSubtitle = FText::GetEmpty();
	ActiveMorningLineIndex = 0;
	bMorningDarkThoughtActive = false;
	MorningStoryEnteredRealTime = -100.0;

	if (bClearCrossDaySnapshots)
	{
		bYesterdayWorkedOvertime = false;
		YesterdayCoveringColleagues.Reset();
		NewlyLeftColleaguesSinceLastMorning.Reset();
	}
}

bool UShiftGameSubsystem::IsMorningSpeakerLeft(EShiftMorningSpeaker Speaker) const
{
	EShiftColleagueId ColId = EShiftColleagueId::None;
	switch (Speaker)
	{
	case EShiftMorningSpeaker::Li:    ColId = EShiftColleagueId::Li; break;
	case EShiftMorningSpeaker::Zhang: ColId = EShiftColleagueId::Zhang; break;
	case EShiftMorningSpeaker::Chen:  ColId = EShiftColleagueId::Chen; break;
	default:                          return false;
	}

	const FShiftColleagueRunTime* State = ColleagueStates.Find(ColId);
	return State && State->bIsLeaves;
}

bool UShiftGameSubsystem::BuildDynamicReactiveMorningLine(FShiftMorningLineDefinition& OutLine)
{
	if (DayIndex < 1)
	{
		return false;
	}

	OutLine = FShiftMorningLineDefinition();
	OutLine.DayIndex = DayIndex;
	OutLine.LineOrder = 35;

	// 优先级 1：昨日刚有同事爆煲提桶跑路（空工位强冲击彩蛋）
	TArray<EShiftColleagueId> ActiveNewlyLeft;
	for (EShiftColleagueId ColId : NewlyLeftColleaguesSinceLastMorning)
	{
		if (const FShiftColleagueRunTime* State = ColleagueStates.Find(ColId); State && State->bIsLeaves)
		{
			ActiveNewlyLeft.AddUnique(ColId);
		}
	}
	if (!ActiveNewlyLeft.IsEmpty())
	{
		if (ActiveNewlyLeft.Num() >= 2)
		{
			OutLine.Speaker = EShiftMorningSpeaker::HR;
			OutLine.SpeakerName = FText::FromString(TEXT("HR姐姐"));
			OutLine.SpeakerRole = FText::FromString(TEXT("人事专员"));
			OutLine.bAngryExpression = true;
			OutLine.LineText = FText::FromString(TEXT("早会点名……工位一下子空了一大片，小李和老张都连夜办完离职了！今天剩下的活儿可得靠你们死撑住啊！"));
			return true;
		}

		const EShiftColleagueId LeftId = ActiveNewlyLeft[0];
		if (LeftId == EShiftColleagueId::Li)
		{
			OutLine.Speaker = EShiftMorningSpeaker::Chen;
			OutLine.SpeakerName = FText::FromString(TEXT("陈哥"));
			OutLine.SpeakerRole = FText::FromString(TEXT("产品经理"));
			OutLine.bAngryExpression = false;
			OutLine.LineText = FText::FromString(TEXT("诶，小李那边工位怎么搬空了？昨晚他把工作群退得干干净净……行吧，以后跑腿兜底的活儿只能大家自己扛咯~"));
			return true;
		}
		if (LeftId == EShiftColleagueId::Zhang)
		{
			OutLine.Speaker = EShiftMorningSpeaker::Boss;
			OutLine.SpeakerName = FText::FromString(TEXT("王总监"));
			OutLine.SpeakerRole = FText::FromString(TEXT("部门总监"));
			OutLine.bAngryExpression = true;
			OutLine.LineText = FText::FromString(TEXT("老张昨晚直接提桶跑路了！他的核心接口文档一句没留，你是全栈赶紧顶上把窟窿补好！"));
			return true;
		}
		OutLine.Speaker = EShiftMorningSpeaker::HR;
		OutLine.SpeakerName = FText::FromString(TEXT("HR姐姐"));
		OutLine.SpeakerRole = FText::FromString(TEXT("人事专员"));
		OutLine.bAngryExpression = false;
		OutLine.LineText = FText::FromString(TEXT("昨天刚走了一位同事，旁边工位还空着呢。大家平时协作可得注意情绪控温呀~"));
		return true;
	}

	// 优先级 2：昨晚 KPI 未达标被迫加班
	if (bYesterdayWorkedOvertime)
	{
		if (!IsMorningSpeakerLeft(EShiftMorningSpeaker::Li))
		{
			OutLine.Speaker = EShiftMorningSpeaker::Li;
			OutLine.SpeakerName = FText::FromString(TEXT("小李"));
			OutLine.SpeakerRole = FText::FromString(TEXT("校招新人"));
			OutLine.bAngryExpression = false;
			OutLine.LineText = FText::FromString(TEXT("哥你眼圈好黑！昨晚 KPI 没攒满留下来通宵加班了吧？今天千万盯紧精力条，撑不住就早点摸会儿鱼回血！"));
		}
		else
		{
			OutLine.Speaker = EShiftMorningSpeaker::HR;
			OutLine.SpeakerName = FText::FromString(TEXT("HR姐姐"));
			OutLine.SpeakerRole = FText::FromString(TEXT("人事专员"));
			OutLine.bAngryExpression = false;
			OutLine.LineText = FText::FromString(TEXT("后台看到你昨晚打卡到半夜，今天开局精力偏低哦。记得盯紧白板 KPI 目标，别把自己熬过劳啦~"));
		}
		return true;
	}

	// 优先级 3：自身黑锅逼近开除红线（>= 5）
	if (PlayerAttributes.Blame >= 5)
	{
		OutLine.Speaker = EShiftMorningSpeaker::HR;
		OutLine.SpeakerName = FText::FromString(TEXT("HR姐姐"));
		OutLine.SpeakerRole = FText::FromString(TEXT("人事专员"));
		OutLine.bAngryExpression = true;
		OutLine.LineText = FText::FromString(FString::Printf(
			TEXT("私下提醒一句：你现在的自身黑锅已经堆到 %d 格啦！再往上涨就真要触发毕业大礼包了，今天务必想办法消锅或甩出去！"),
			PlayerAttributes.Blame));
		return true;
	}

	// 优先级 4：昨晚有同事留下来被迫帮你顶班
	for (EShiftColleagueId CoverId : YesterdayCoveringColleagues)
	{
		if (const FShiftColleagueRunTime* State = ColleagueStates.Find(CoverId); !State || State->bIsLeaves)
		{
			continue;
		}

		if (CoverId == EShiftColleagueId::Li)
		{
			OutLine.Speaker = EShiftMorningSpeaker::Li;
			OutLine.SpeakerName = FText::FromString(TEXT("小李"));
			OutLine.SpeakerRole = FText::FromString(TEXT("校招新人"));
			OutLine.bAngryExpression = true;
			OutLine.LineText = FText::FromString(TEXT("哥……昨晚我留下来帮你把尾活全兜完了，困得今早差点坐过站。今天能稍微少往我这边推点锅吗呜呜……"));
			return true;
		}
		if (CoverId == EShiftColleagueId::Zhang)
		{
			OutLine.Speaker = EShiftMorningSpeaker::Zhang;
			OutLine.SpeakerName = FText::FromString(TEXT("老张"));
			OutLine.SpeakerRole = FText::FromString(TEXT("驻场开发"));
			OutLine.bAngryExpression = true;
			OutLine.LineText = FText::FromString(TEXT("昨晚老子替你擦屁股到后半夜，你小子倒准点溜得飞快！今天再敢把黑锅往我头上扣，你看我掀不掀桌子！"));
			return true;
		}
		if (CoverId == EShiftColleagueId::Chen)
		{
			OutLine.Speaker = EShiftMorningSpeaker::Chen;
			OutLine.SpeakerName = FText::FromString(TEXT("陈哥"));
			OutLine.SpeakerRole = FText::FromString(TEXT("产品经理"));
			OutLine.bAngryExpression = false;
			OutLine.LineText = FText::FromString(TEXT("兄弟，昨晚我可是替你在总监面前挡了一波枪哦！这份人情先记账上，今天需求微调可不许跟我顶嘴哈~"));
			return true;
		}
	}

	return false;
}

bool UShiftGameSubsystem::TryStartMorningStoryForCurrentDay()
{
	if (!ActiveDataAsset || !UserSettings.bEnableMorningStory)
	{
		bYesterdayWorkedOvertime = false;
		YesterdayCoveringColleagues.Reset();
		NewlyLeftColleaguesSinceLastMorning.Reset();
		return false;
	}

	TArray<FShiftMorningLineDefinition> RawLines;
	ActiveDataAsset->GetMorningStoryLinesForDay(DayIndex, RawLines);
	if (RawLines.IsEmpty())
	{
		bYesterdayWorkedOvertime = false;
		YesterdayCoveringColleagues.Reset();
		NewlyLeftColleaguesSinceLastMorning.Reset();
		return false;
	}

	auto FillDefaultIdentity = [](FShiftMorningLineDefinition& Target)
	{
		switch (Target.Speaker)
		{
		case EShiftMorningSpeaker::Player:
			if (Target.SpeakerName.IsEmpty()) { Target.SpeakerName = FText::FromString(TEXT("我")); }
			if (Target.SpeakerRole.IsEmpty()) { Target.SpeakerRole = FText::FromString(TEXT("超级全栈")); }
			break;
		case EShiftMorningSpeaker::Li:
			if (Target.SpeakerName.IsEmpty()) { Target.SpeakerName = FText::FromString(TEXT("小李")); }
			if (Target.SpeakerRole.IsEmpty()) { Target.SpeakerRole = FText::FromString(TEXT("校招新人")); }
			break;
		case EShiftMorningSpeaker::Zhang:
			if (Target.SpeakerName.IsEmpty()) { Target.SpeakerName = FText::FromString(TEXT("老张")); }
			if (Target.SpeakerRole.IsEmpty()) { Target.SpeakerRole = FText::FromString(TEXT("驻场开发")); }
			break;
		case EShiftMorningSpeaker::Chen:
			if (Target.SpeakerName.IsEmpty()) { Target.SpeakerName = FText::FromString(TEXT("陈哥")); }
			if (Target.SpeakerRole.IsEmpty()) { Target.SpeakerRole = FText::FromString(TEXT("产品经理")); }
			break;
		case EShiftMorningSpeaker::Boss:
			if (Target.SpeakerName.IsEmpty()) { Target.SpeakerName = FText::FromString(TEXT("王总监")); }
			if (Target.SpeakerRole.IsEmpty()) { Target.SpeakerRole = FText::FromString(TEXT("部门总监")); }
			break;
		case EShiftMorningSpeaker::HR:
			if (Target.SpeakerName.IsEmpty()) { Target.SpeakerName = FText::FromString(TEXT("HR姐姐")); }
			if (Target.SpeakerRole.IsEmpty()) { Target.SpeakerRole = FText::FromString(TEXT("人事专员")); }
			break;
		default:
			break;
		}
	};

	const bool bLiLeft = IsMorningSpeakerLeft(EShiftMorningSpeaker::Li);
	const bool bZhangLeft = IsMorningSpeakerLeft(EShiftMorningSpeaker::Zhang);
	FText ResolvedSubtitle;
	TArray<FShiftMorningLineDefinition> ResolvedLines;
	ResolvedLines.Reserve(RawLines.Num() + 1);

	for (const FShiftMorningLineDefinition& Raw : RawLines)
	{
		if (ResolvedSubtitle.IsEmpty() && !Raw.ChapterSubtitle.IsEmpty())
		{
			ResolvedSubtitle = Raw.ChapterSubtitle;
		}

		FShiftMorningLineDefinition Line = Raw;
		if (IsMorningSpeakerLeft(Line.Speaker))
		{
			// 周五彩蛋：小李与老张双双离职后的空荡办公室专属台词
			if (DayIndex == 4 && bLiLeft && bZhangLeft && Line.Speaker == EShiftMorningSpeaker::Li)
			{
				Line.Speaker = EShiftMorningSpeaker::Chen;
				Line.SpeakerName = FText::FromString(TEXT("陈哥"));
				Line.SpeakerRole = FText::FromString(TEXT("产品经理"));
				Line.bAngryExpression = true;
				Line.LineText = FText::FromString(TEXT("小李和老张全都提桶跑路了，整排工位就剩咱俩大眼瞪小眼……今天终审求你稳着点，别把我逼急了找总监告状！"));
				Line.DarkThoughtText = FText::GetEmpty();
			}
			else if (!Line.FallbackLineIfLeft.IsEmpty() && !IsMorningSpeakerLeft(Line.FallbackSpeakerIfLeft))
			{
				Line.Speaker = Line.FallbackSpeakerIfLeft;
				Line.SpeakerName = FText::GetEmpty();
				Line.SpeakerRole = FText::GetEmpty();
				Line.LineText = Line.FallbackLineIfLeft;
				Line.DarkThoughtText = FText::GetEmpty();
				FillDefaultIdentity(Line);
			}
			else
			{
				continue;
			}
		}
		else
		{
			FillDefaultIdentity(Line);
		}

		ResolvedLines.Add(MoveTemp(Line));
	}

	// 周二~周五自动按昨日局势插入 1 句动态反应彩蛋，置于主角收尾（可按 SHIFT 偷看内心 OS）之前
	FShiftMorningLineDefinition DynamicLine;
	if (BuildDynamicReactiveMorningLine(DynamicLine))
	{
		DynamicLine.ChapterSubtitle = ResolvedSubtitle;
		FillDefaultIdentity(DynamicLine);

		int32 InsertIndex = ResolvedLines.Num();
		for (int32 i = ResolvedLines.Num() - 1; i >= 0; --i)
		{
			if (ResolvedLines[i].Speaker == EShiftMorningSpeaker::Player)
			{
				InsertIndex = i;
				break;
			}
		}
		ResolvedLines.Insert(MoveTemp(DynamicLine), InsertIndex);
	}

	// 当日早会已消费昨日快照，立即清零避免次日重复播报
	bYesterdayWorkedOvertime = false;
	YesterdayCoveringColleagues.Reset();
	NewlyLeftColleaguesSinceLastMorning.Reset();

	if (ResolvedLines.IsEmpty())
	{
		return false;
	}

	ActiveMorningLines = MoveTemp(ResolvedLines);
	ActiveMorningChapterSubtitle = ResolvedSubtitle;
	ActiveMorningLineIndex = 0;
	bMorningDarkThoughtActive = false;
	MorningStoryEnteredRealTime = FPlatformTime::Seconds();
	FlowState = EShiftFlowState::MorningStory;
	return true;
}

void UShiftGameSubsystem::SetOnboardingCompleted(bool bCompleted)
{
	const bool bChanged = (UserSettings.bOnboardingCompleted != bCompleted);
	UserSettings.bOnboardingCompleted = bCompleted;
	if (bChanged)
	{
		SaveShiftUserSettings();
	}

	bool bClearedActiveTutorial = false;
	if (bCompleted && TutorialStep != EShiftTutorialStep::None)
	{
		TutorialStep = EShiftTutorialStep::None;
		ClearTutorialNudge();
		bClearedActiveTutorial = true;
	}

	if (bChanged)
	{
		OnSettingsChanged.Broadcast();
	}
	if (bClearedActiveTutorial)
	{
		OnStateChanged.Broadcast();
	}
}

bool UShiftGameSubsystem::IsTutorialSpotlightActive() const
{
	switch (TutorialStep)
	{
	case EShiftTutorialStep::P1_DragCard:
	case EShiftTutorialStep::P1_ShiftReverse:
	case EShiftTutorialStep::P1_Beat_Colleague:
	case EShiftTutorialStep::P1_Beat_Whiteboard:
	case EShiftTutorialStep::P2_FlipDark:
	case EShiftTutorialStep::P2_DragBlameCard:
	case EShiftTutorialStep::P2_ShiftDefuse:
	case EShiftTutorialStep::P3_FreeRelevant:
	case EShiftTutorialStep::P3_ReadToneKeep:
	case EShiftTutorialStep::P4_Beat_Slacking:
		return true;
	default:
		return false;
	}
}

bool UShiftGameSubsystem::IsTutorialCognitiveBeatActive() const
{
	return TutorialStep == EShiftTutorialStep::P1_Beat_Colleague
		|| TutorialStep == EShiftTutorialStep::P1_Beat_Whiteboard
		|| TutorialStep == EShiftTutorialStep::P4_Beat_Slacking;
}

bool UShiftGameSubsystem::IsTutorialDailyDraftTipActive() const
{
	return TutorialStep == EShiftTutorialStep::WaitDailyDraftTip
		&& FlowState == EShiftFlowState::DailyDraft;
}

bool UShiftGameSubsystem::IsSlackingBlockedByTutorial() const
{
	switch (TutorialStep)
	{
	case EShiftTutorialStep::P1_DragCard:
	case EShiftTutorialStep::P1_ShiftReverse:
	case EShiftTutorialStep::P1_WaitResult:
	case EShiftTutorialStep::P1_Beat_Colleague:
	case EShiftTutorialStep::P1_Beat_Whiteboard:
	case EShiftTutorialStep::P2_FlipDark:
	case EShiftTutorialStep::P2_DragBlameCard:
	case EShiftTutorialStep::P2_ShiftDefuse:
	case EShiftTutorialStep::P2_WaitResult:
	case EShiftTutorialStep::P3_FreeRelevant:
	case EShiftTutorialStep::P3_ReadToneKeep:
	case EShiftTutorialStep::P3_WaitResult:
	case EShiftTutorialStep::P4_Beat_Slacking:
		return true;
	default:
		return false;
	}
}

FName UShiftGameSubsystem::GetTutorialTargetCardId() const
{
	if (!ActiveDataAsset)
	{
		return NAME_None;
	}

	auto ResolveTarget = [this](FName PreferredId, FName FallbackStubId) -> FName
	{
		for (const FShiftHandCardInstance& Inst : HandCards)
		{
			if (Inst.CardId == PreferredId)
			{
				return PreferredId;
			}
		}
		for (const FShiftHandCardInstance& Inst : HandCards)
		{
			if (Inst.CardId == FallbackStubId)
			{
				return FallbackStubId;
			}
		}
		return HandCards.IsEmpty() ? NAME_None : HandCards[0].CardId;
	};

	if (TutorialStep == EShiftTutorialStep::P1_DragCard)
	{
		return ResolveTarget(FName(TEXT("card_01")), FName(TEXT("stub_card_1")));
	}
	if (TutorialStep == EShiftTutorialStep::P2_DragBlameCard)
	{
		return ResolveTarget(FName(TEXT("card_02")), FName(TEXT("stub_card_1")));
	}
	return NAME_None;
}

void UShiftGameSubsystem::AdvanceTutorialBeat()
{
	if (bIsGamePaused || !IsTutorialCognitiveBeatActive())
	{
		return;
	}
	if ((FPlatformTime::Seconds() - TutorialBeatEnteredRealTime) < 0.24)
	{
		return;
	}

	ClearTutorialNudge();
	switch (TutorialStep)
	{
	case EShiftTutorialStep::P1_Beat_Colleague:
		TutorialStep = EShiftTutorialStep::P1_Beat_Whiteboard;
		TutorialBeatEnteredRealTime = FPlatformTime::Seconds();
		break;

	case EShiftTutorialStep::P1_Beat_Whiteboard:
		TutorialStep = EShiftTutorialStep::P2_FlipDark;
		break;

	case EShiftTutorialStep::P4_Beat_Slacking:
		TutorialStep = EShiftTutorialStep::WaitDailyDraftTip;
		break;

	default:
		break;
	}

	OnStateChanged.Broadcast();
}

void UShiftGameSubsystem::SkipTutorial()
{
	TutorialStep = EShiftTutorialStep::None;
	ClearTutorialNudge();
	if (!UserSettings.bOnboardingCompleted)
	{
		UserSettings.bOnboardingCompleted = true;
		SaveShiftUserSettings();
		OnSettingsChanged.Broadcast();
	}
	OnStateChanged.Broadcast();
}

void UShiftGameSubsystem::TriggerTutorialNudge(const FString& NudgeStr)
{
	LastTutorialNudgeText = FText::FromString(NudgeStr);
	++TutorialNudgeRevision;
	OnTutorialNudge.Broadcast(LastTutorialNudgeText);
}

void UShiftGameSubsystem::ClearTutorialNudge()
{
	LastTutorialNudgeText = FText::GetEmpty();
}

bool UShiftGameSubsystem::TryFindEventById(FName EventId, FShiftEventDefinition& OutEvent) const
{
	if (!ActiveDataAsset || EventId.IsNone())
	{
		return false;
	}
	for (const FShiftEventDefinition& Ev : ActiveDataAsset->Events)
	{
		if (Ev.EventId == EventId)
		{
			OutEvent = Ev;
			return true;
		}
	}
	return false;
}

bool UShiftGameSubsystem::TryAddFixedCardToHand(FName CardId)
{
	if (!ActiveDataAsset || CardId.IsNone())
	{
		return false;
	}
	if (HandCards.Num() >= GetEffectiveMaxHandSize())
	{
		return false;
	}
	FShiftCardDefinition CardDef;
	if (!ActiveDataAsset->GetCardDefinition(CardId, CardDef))
	{
		return false;
	}
	FShiftHandCardInstance NewCard{ NextCardInstanceId, CardDef.CardId, bIsDarkFaceMode };
	HandCards.Add(NewCard);
	++NextCardInstanceId;
	return true;
}

void UShiftGameSubsystem::SetupTutorialOpeningP1()
{
	// 1. P1 固定事件：ev_a_01（王总监电脑职聊 TypeA 推进任务），兼容无表测试桩回退
	FShiftEventDefinition OpeningEv;
	bool bFoundEv = TryFindEventById(FName(TEXT("ev_a_01")), OpeningEv);
	if (!bFoundEv)
	{
		TArray<FShiftEventDefinition> TypeAEvents;
		ActiveDataAsset->GetEventsByType(EShiftEventType::TypeA, TypeAEvents);
		if (!TypeAEvents.IsEmpty())
		{
			OpeningEv = TypeAEvents[0];
			bFoundEv = true;
		}
	}
	if (bFoundEv)
	{
		CurrentEvent = OpeningEv;
		if (!CurrentEvent.EventId.IsNone())
		{
			UsedEventIdsToday.Add(CurrentEvent.EventId);
		}
		LastRolledEventType = CurrentEvent.EventType;
		ConsecutiveSameEventTypeCount = 1;
		bHasLastRolledEventType = true;
		bPhaseResolved = false;
		bEventReactionBad = false;
		EventReactionSpeakerName = FText::GetEmpty();
		EventReactionText = FText::GetEmpty();
	}
	else
	{
		RollNextEvent(true);
	}

	// 2. 固定起手 4 牌：P1 用 card_01，P2 留 card_02，P3 留切题 card_11 与不切题对照 card_05
	HandCards.Empty();
	static const FName OpeningCardIds[] = {
		FName(TEXT("card_01")),
		FName(TEXT("card_02")),
		FName(TEXT("card_11")),
		FName(TEXT("card_05"))
	};
	for (const FName& Cid : OpeningCardIds)
	{
		TryAddFixedCardToHand(Cid);
	}
	if (HandCards.Num() < GetEffectiveMaxHandSize())
	{
		TryAddFixedCardToHand(FName(TEXT("stub_card_1")));
		TryAddFixedCardToHand(FName(TEXT("stub_card_2")));
		if (HandCards.Num() < GetEffectiveMaxHandSize())
		{
			DrawCard(GetEffectiveMaxHandSize() - HandCards.Num());
		}
	}

	TutorialStep = EShiftTutorialStep::P1_DragCard;
	ClearTutorialNudge();
}

bool UShiftGameSubsystem::TryRollTutorialEventForCurrentPhase(bool bClearReaction)
{
	if (!ActiveDataAsset || DayIndex != 0 || TutorialStep == EShiftTutorialStep::None)
	{
		return false;
	}

	FName TargetEventId = NAME_None;
	EShiftEventType FallbackType = EShiftEventType::TypeA;
	if (PhaseIndex == 1 && TutorialStep == EShiftTutorialStep::P1_WaitResult)
	{
		// P2：陈哥在座气泡 TypeB 需求变更翻车事件
		TargetEventId = FName(TEXT("ev_b_01"));
		FallbackType = EShiftEventType::TypeB;
	}
	else if (PhaseIndex == 2 && TutorialStep == EShiftTutorialStep::P2_WaitResult)
	{
		// P3：HR 姐姐电脑职聊 TypeC 6S 突击检查（亲自出题考切题与读空气）
		TargetEventId = FName(TEXT("ev_c_04"));
		FallbackType = EShiftEventType::TypeC;
	}
	else
	{
		return false;
	}

	FShiftEventDefinition ScriptedEv;
	bool bFound = TryFindEventById(TargetEventId, ScriptedEv);
	if (!bFound)
	{
		TArray<FShiftEventDefinition> FallbackPool;
		ActiveDataAsset->GetEventsByType(FallbackType, FallbackPool);
		if (!FallbackPool.IsEmpty())
		{
			ScriptedEv = FallbackPool[0];
			bFound = true;
		}
	}
	if (!bFound)
	{
		return false;
	}

	CurrentEvent = ScriptedEv;
	if (!CurrentEvent.EventId.IsNone())
	{
		UsedEventIdsToday.Add(CurrentEvent.EventId);
	}
	if (bHasLastRolledEventType && CurrentEvent.EventType == LastRolledEventType)
	{
		++ConsecutiveSameEventTypeCount;
	}
	else
	{
		LastRolledEventType = CurrentEvent.EventType;
		ConsecutiveSameEventTypeCount = 1;
		bHasLastRolledEventType = true;
	}

	bPhaseResolved = false;
	if (bClearReaction)
	{
		bEventReactionBad = false;
		EventReactionSpeakerName = FText::GetEmpty();
		EventReactionText = FText::GetEmpty();
	}
	return true;
}

bool UShiftGameSubsystem::TryDrawTutorialCardForCurrentPhase()
{
	if (!ActiveDataAsset || DayIndex != 0 || TutorialStep == EShiftTutorialStep::None)
	{
		return false;
	}

	if (PhaseIndex == 1 && TutorialStep == EShiftTutorialStep::P1_WaitResult)
	{
		return TryAddFixedCardToHand(FName(TEXT("card_06")));
	}
	if (PhaseIndex == 2 && TutorialStep == EShiftTutorialStep::P2_WaitResult)
	{
		return TryAddFixedCardToHand(FName(TEXT("card_03")));
	}
	return false;
}

bool UShiftGameSubsystem::HasActivePerkEffect(EShiftPerkEffectType EffectType) const
{
	if (!ActiveDataAsset || EffectType == EShiftPerkEffectType::None)
	{
		return false;
	}
	for (const FShiftActivePerkRuntime& Active : ActivePerks)
	{
		FShiftPerkDefinition Def;
		if (ActiveDataAsset->GetPerkDefinition(Active.PerkId, Def) && Def.EffectType == EffectType)
		{
			return true;
		}
	}
	return false;
}

int32 UShiftGameSubsystem::GetEffectiveMaxEnergy() const
{
	const int32 Base = ActiveDataAsset ? ActiveDataAsset->MaxAttributes.Energy : 8;
	return FMath::Max(1, Base + GetPassiveMagnitudeSum(EShiftPerkEffectType::MaxEnergyBonus));
}

int32 UShiftGameSubsystem::GetEffectiveMaxHandSize() const
{
	const int32 Base = ActiveDataAsset ? ActiveDataAsset->MaxHandSize : 4;
	return FMath::Max(1, Base + GetPassiveMagnitudeSum(EShiftPerkEffectType::MaxHandSizeBonus));
}

int32 UShiftGameSubsystem::GetEffectiveMaxColleagueBlame() const
{
	const int32 Base = ActiveDataAsset ? ActiveDataAsset->MaxColleagueBlame : 4;
	return FMath::Max(2, Base + GetPassiveMagnitudeSum(EShiftPerkEffectType::MaxColleagueBlameBonus));
}

int32 UShiftGameSubsystem::GetCurrentDailyKPITarget() const
{
	return ActiveDataAsset ? ActiveDataAsset->GetKPITargetForDay(DayIndex) : 6;
}

int32 UShiftGameSubsystem::GetCurrentScoldingThreshold() const
{
	return ActiveDataAsset ? ActiveDataAsset->GetHighBlameScoldingThresholdForDay(DayIndex) : 4;
}

int32 UShiftGameSubsystem::GetCurrentSlackExtraBlame() const
{
	return ActiveDataAsset ? ActiveDataAsset->GetSlackExtraBlameForDay(DayIndex) : 0;
}

FText UShiftGameSubsystem::GetDailyPressureSummaryText(int32 InDayIndex) const
{
	if (!ActiveDataAsset)
	{
		return FText::GetEmpty();
	}

	static const TCHAR* DayNames[] = {
		TEXT("周一"), TEXT("周二"), TEXT("周三"), TEXT("周四"), TEXT("周五"), TEXT("周六"), TEXT("周日")
	};
	const FString DayLabel = (InDayIndex >= 0 && InDayIndex < UE_ARRAY_COUNT(DayNames))
		? FString(DayNames[InDayIndex])
		: FString::Printf(TEXT("第 %d 天"), InDayIndex + 1);

	const int32 TargetKPI = ActiveDataAsset->GetKPITargetForDay(InDayIndex);
	const int32 MorningBlame = ActiveDataAsset->GetMorningBlamePressureForDay(InDayIndex);
	const int32 ScoldThresh = ActiveDataAsset->GetHighBlameScoldingThresholdForDay(InDayIndex);
	const FShiftStateAttribute ScoldPunish = ActiveDataAsset->GetHighBlameScoldingPunishForDay(InDayIndex);
	const FShiftStateAttribute OTPunish = ActiveDataAsset->GetLowKPIOvertimePunishForDay(InDayIndex);
	const FShiftStateAttribute BackfireExtra = ActiveDataAsset->GetBackfireExtraPunishForDay(InDayIndex);
	const int32 SlackExtra = ActiveDataAsset->GetSlackExtraBlameForDay(InDayIndex);
	const int32 PrevDecay = (InDayIndex > 0) ? ActiveDataAsset->GetColleagueOvernightDecayForDay(InDayIndex - 1) : 1;

	TArray<FString> Parts;
	Parts.Add(FString::Printf(TEXT("KPI目标升至 %d 格"), TargetKPI));
	if (MorningBlame > 0)
	{
		Parts.Add(FString::Printf(TEXT("早会遗留黑锅 +%d"), MorningBlame));
	}
	Parts.Add(FString::Printf(TEXT("训话红线 >=%d 锅(%s)"), ScoldThresh, *ShiftSubsystemInternal::FormatAttrDelta(ScoldPunish)));
	if (!OTPunish.IsZero())
	{
		Parts.Add(FString::Printf(TEXT("未满KPI加班追加%s"), *ShiftSubsystemInternal::FormatAttrDelta(OTPunish)));
	}
	if (!BackfireExtra.IsZero() || SlackExtra > 0)
	{
		TArray<FString> RiskParts;
		if (!BackfireExtra.IsZero())
		{
			RiskParts.Add(FString::Printf(TEXT("踩坑额外%s"), *ShiftSubsystemInternal::FormatAttrDelta(BackfireExtra)));
		}
		if (SlackExtra > 0)
		{
			RiskParts.Add(FString::Printf(TEXT("摸鱼额外黑锅+%d"), SlackExtra));
		}
		Parts.Add(FString::Join(RiskParts, TEXT("、")));
	}
	if (PrevDecay == 0)
	{
		Parts.Add(TEXT("发版前夜同事怨气彻夜不消"));
	}

	return FText::FromString(FString::Printf(
		TEXT("【明日高压预警 · %s】%s。"),
		*DayLabel,
		*FString::Join(Parts, TEXT("；"))));
}

int32 UShiftGameSubsystem::GetPassiveMagnitudeSum(EShiftPerkEffectType EffectType) const
{
	if (!ActiveDataAsset || EffectType == EShiftPerkEffectType::None)
	{
		return 0;
	}
	int32 Total = 0;
	for (const FShiftActivePerkRuntime& Active : ActivePerks)
	{
		FShiftPerkDefinition Def;
		if (ActiveDataAsset->GetPerkDefinition(Active.PerkId, Def) && Def.EffectType == EffectType)
		{
			Total += Def.Magnitude;
		}
	}
	return Total;
}

bool UShiftGameSubsystem::TryConsumeDailyPerkCharge(EShiftPerkEffectType EffectType, FShiftPerkDefinition* OutDef)
{
	if (!ActiveDataAsset || EffectType == EShiftPerkEffectType::None)
	{
		return false;
	}
	for (FShiftActivePerkRuntime& Active : ActivePerks)
	{
		FShiftPerkDefinition Def;
		if (!ActiveDataAsset->GetPerkDefinition(Active.PerkId, Def) || Def.EffectType != EffectType)
		{
			continue;
		}
		if (Def.DailyCharges <= 0)
		{
			if (OutDef) { *OutDef = Def; }
			return true;
		}
		if (Active.RemainingChargesToday > 0)
		{
			--Active.RemainingChargesToday;
			if (OutDef) { *OutDef = Def; }
			return true;
		}
	}
	return false;
}

void UShiftGameSubsystem::ResetDailyPerkCharges()
{
	if (!ActiveDataAsset)
	{
		return;
	}
	for (FShiftActivePerkRuntime& Active : ActivePerks)
	{
		FShiftPerkDefinition Def;
		if (ActiveDataAsset->GetPerkDefinition(Active.PerkId, Def))
		{
			Active.RemainingChargesToday = FMath::Max(0, Def.DailyCharges);
		}
	}
}

bool UShiftGameSubsystem::IsInstantPerkEligible(const FShiftPerkDefinition& Def) const
{
	switch (Def.EffectType)
	{
	case EShiftPerkEffectType::NextDayBonusKPI:
	case EShiftPerkEffectType::NextDayKPIAndReduceBlame:
		return true;

	case EShiftPerkEffectType::CalmAllColleaguesAndSelfBlame:
	{
		if (PlayerAttributes.Blame >= 1)
		{
			return true;
		}
		for (const TPair<EShiftColleagueId, FShiftColleagueRunTime>& Pair : ColleagueStates)
		{
			if (!Pair.Value.bIsLeaves && Pair.Value.CurrentBlame >= 1)
			{
				return true;
			}
		}
		return false;
	}

	case EShiftPerkEffectType::ReducePlayerBlame:
		return PlayerAttributes.Blame >= 2;

	case EShiftPerkEffectType::RecallLeftColleague:
	{
		for (const TPair<EShiftColleagueId, FShiftColleagueRunTime>& Pair : ColleagueStates)
		{
			if (Pair.Value.bIsLeaves)
			{
				return true;
			}
		}
		return false;
	}

	case EShiftPerkEffectType::CancelOvertimeAndBonusKPI:
		return bWorkedOvertimeToday;

	case EShiftPerkEffectType::RestoreSecondWindAndBonusKPI:
		return !bSecondWindAvailable;

	default:
		return true;
	}
}

bool UShiftGameSubsystem::RollDailyDraftChoices()
{
	PendingDraftPerkIds.Empty();
	if (!ActiveDataAsset || ActiveDataAsset->Perks.IsEmpty())
	{
		return false;
	}

	TSet<FName> OwnedPassiveIds;
	for (const FShiftActivePerkRuntime& Active : ActivePerks)
	{
		OwnedPassiveIds.Add(Active.PerkId);
	}

	TArray<FName> PassiveCandidates;
	TArray<FName> InstantCandidates;
	for (const FShiftPerkDefinition& Def : ActiveDataAsset->Perks)
	{
		if (Def.PerkId.IsNone())
		{
			continue;
		}
		if (Def.Category == EShiftPerkCategory::Passive)
		{
			if (!OwnedPassiveIds.Contains(Def.PerkId))
			{
				PassiveCandidates.Add(Def.PerkId);
			}
		}
		else if (IsInstantPerkEligible(Def))
		{
			InstantCandidates.Add(Def.PerkId);
		}
	}

	auto ShuffleIds = [](TArray<FName>& Arr)
	{
		for (int32 i = Arr.Num() - 1; i > 0; --i)
		{
			const int32 j = FMath::RandRange(0, i);
			if (i != j)
			{
				Arr.Swap(i, j);
			}
		}
	};

	ShuffleIds(PassiveCandidates);
	ShuffleIds(InstantCandidates);

	// 固定 2 常驻被动 + 1 一次性即时（任一池不足时自动由另一池补足至最多 3 项）
	int32 PassiveTaken = 0;
	while (PassiveTaken < 2 && PassiveTaken < PassiveCandidates.Num())
	{
		PendingDraftPerkIds.Add(PassiveCandidates[PassiveTaken++]);
	}

	int32 InstantTaken = 0;
	if (InstantTaken < InstantCandidates.Num())
	{
		PendingDraftPerkIds.Add(InstantCandidates[InstantTaken++]);
	}

	while (PendingDraftPerkIds.Num() < 3 && PassiveTaken < PassiveCandidates.Num())
	{
		PendingDraftPerkIds.Add(PassiveCandidates[PassiveTaken++]);
	}
	while (PendingDraftPerkIds.Num() < 3 && InstantTaken < InstantCandidates.Num())
	{
		PendingDraftPerkIds.Add(InstantCandidates[InstantTaken++]);
	}

	return !PendingDraftPerkIds.IsEmpty();
}

FText UShiftGameSubsystem::ApplySelectedPerk(const FShiftPerkDefinition& Def)
{
	if (!ActiveDataAsset)
	{
		return FText::GetEmpty();
	}

	const FString TitleStr = Def.Title.ToString();

	if (Def.Category == EShiftPerkCategory::Passive)
	{
		FShiftActivePerkRuntime NewRuntime;
		NewRuntime.PerkId = Def.PerkId;
		NewRuntime.RemainingChargesToday = FMath::Max(0, Def.DailyCharges);
		ActivePerks.Add(NewRuntime);

		if (Def.EffectType == EShiftPerkEffectType::MaxEnergyBonus)
		{
			// 兑现【三倍浓缩冰美式】文案：次日早会直接按新上限回满精力
			bFullEnergyRecoverNextMorning = true;
		}

		return FText::FromString(FString::Printf(TEXT("习得常驻锦囊【%s】！"), *TitleStr));
	}

	// 一次性即时补给
	const int32 Mag = FMath::Max(1, Def.Magnitude);
	switch (Def.EffectType)
	{
	case EShiftPerkEffectType::NextDayBonusKPI:
		PendingNextDayBonusKPI += Mag;
		return FText::FromString(FString::Printf(TEXT("【%s】生效：今日开局自带 KPI+%d！"), *TitleStr, Mag));

	case EShiftPerkEffectType::NextDayKPIAndReduceBlame:
		PendingNextDayBonusKPI += Mag;
		PlayerAttributes.Blame = FMath::Max(0, PlayerAttributes.Blame - Mag);
		return FText::FromString(FString::Printf(TEXT("【%s】生效：自身黑锅-%d，开局自带 KPI+%d！"), *TitleStr, Mag, Mag));

	case EShiftPerkEffectType::CalmAllColleaguesAndSelfBlame:
		PlayerAttributes.Blame = FMath::Max(0, PlayerAttributes.Blame - Mag);
		for (TPair<EShiftColleagueId, FShiftColleagueRunTime>& Pair : ColleagueStates)
		{
			if (!Pair.Value.bIsLeaves)
			{
				Pair.Value.CurrentBlame = FMath::Max(0, Pair.Value.CurrentBlame - Mag);
				OnColleagueUpdated.Broadcast(Pair.Value.ColleagueId, Pair.Value.CurrentBlame, Pair.Value.bIsLeaves);
			}
		}
		return FText::FromString(FString::Printf(TEXT("【%s】生效：全员同事消锅-%d，自身黑锅-%d！"), *TitleStr, Mag, Mag));

	case EShiftPerkEffectType::ReducePlayerBlame:
		PlayerAttributes.Blame = FMath::Max(0, PlayerAttributes.Blame - Mag);
		return FText::FromString(FString::Printf(TEXT("【%s】生效：已消除自身黑锅-%d！"), *TitleStr, Mag));

	case EShiftPerkEffectType::RecallLeftColleague:
	{
		static const EShiftColleagueId RecallOrder[] = {
			EShiftColleagueId::Li,
			EShiftColleagueId::Zhang,
			EShiftColleagueId::Chen
		};
		for (EShiftColleagueId ColId : RecallOrder)
		{
			if (FShiftColleagueRunTime* State = ColleagueStates.Find(ColId); State && State->bIsLeaves)
			{
				State->bIsLeaves = false;
				State->CurrentBlame = 0;
				NewlyLeftColleaguesSinceLastMorning.Remove(ColId);
				OnColleagueUpdated.Broadcast(ColId, 0, false);

				FShiftColleagueDefinition ColDef;
				const FString ColName = ActiveDataAsset->GetColleagueDefinition(ColId, ColDef)
					? ColDef.ShortName.ToString()
					: TEXT("同事");
				return FText::FromString(FString::Printf(TEXT("【%s】生效：%s 已被劝回工位！"), *TitleStr, *ColName));
			}
		}
		return FText::FromString(FString::Printf(TEXT("【%s】生效！"), *TitleStr));
	}

	case EShiftPerkEffectType::CancelOvertimeAndBonusKPI:
		bWorkedOvertimeToday = false;
		bFullEnergyRecoverNextMorning = true;
		PendingNextDayBonusKPI += Mag;
		return FText::FromString(FString::Printf(TEXT("【%s】生效：免除加班精力回满，开局 KPI+%d！"), *TitleStr, Mag));

	case EShiftPerkEffectType::RestoreSecondWindAndBonusKPI:
		bSecondWindAvailable = true;
		PendingNextDayBonusKPI += Mag;
		return FText::FromString(FString::Printf(TEXT("【%s】生效：濒死锁血已重置，开局 KPI+%d！"), *TitleStr, Mag));

	default:
		return FText::FromString(FString::Printf(TEXT("【%s】生效！"), *TitleStr));
	}
}

bool UShiftGameSubsystem::HasColleagueDebuff(EShiftColleagueId SourceColleague) const
{
	for (const FShiftActiveColleagueDebuff& Debuff : ActiveColleagueDebuffs)
	{
		if (Debuff.SourceColleague == SourceColleague)
		{
			return true;
		}
	}
	return false;
}

EShiftColleagueDebuffType UShiftGameSubsystem::GetDebuffTypeForColleague(EShiftColleagueId ColleagueId)
{
	switch (ColleagueId)
	{
	case EShiftColleagueId::Li:    return EShiftColleagueDebuffType::Li_DoubleEnergyLoss;
	case EShiftColleagueId::Zhang: return EShiftColleagueDebuffType::Zhang_ReduceKPIGain;
	case EShiftColleagueId::Chen:  return EShiftColleagueDebuffType::Chen_ExtraBlameGain;
	default:                       return EShiftColleagueDebuffType::None;
	}
}

FText UShiftGameSubsystem::GetColleagueDebuffTitle(EShiftColleagueDebuffType DebuffType)
{
	switch (DebuffType)
	{
	case EShiftColleagueDebuffType::Li_DoubleEnergyLoss: return FText::FromString(TEXT("小李怨念"));
	case EShiftColleagueDebuffType::Zhang_ReduceKPIGain: return FText::FromString(TEXT("老张摆烂"));
	case EShiftColleagueDebuffType::Chen_ExtraBlameGain: return FText::FromString(TEXT("陈哥小报告"));
	default:                                             return FText::GetEmpty();
	}
}

FText UShiftGameSubsystem::GetColleagueDebuffDesc(EShiftColleagueDebuffType DebuffType)
{
	switch (DebuffType)
	{
	case EShiftColleagueDebuffType::Li_DoubleEnergyLoss:
		return FText::FromString(TEXT("甩锅给小李后他疯狂私聊问低级问题：你下一次出牌或选边消耗精力时，扣除翻倍。"));
	case EShiftColleagueDebuffType::Zhang_ReduceKPIGain:
		return FText::FromString(TEXT("甩锅给老张后他悄悄把底层接口限流：你下一次出牌或选边获得 KPI 时，产出 -1。"));
	case EShiftColleagueDebuffType::Chen_ExtraBlameGain:
		return FText::FromString(TEXT("甩锅给陈哥后他转头去总监耳边吹风：你下一次出牌或选边增加自身黑锅时，额外 +1。"));
	default:
		return FText::GetEmpty();
	}
}

FString UShiftGameSubsystem::GrantColleagueDebuff(EShiftColleagueId ColleagueId)
{
	const EShiftColleagueDebuffType Type = GetDebuffTypeForColleague(ColleagueId);
	if (Type == EShiftColleagueDebuffType::None)
	{
		return FString();
	}

	// 同名同事的怨念最多保留 1 层，防止连续甩锅叠成 4 倍暴毙
	if (!HasColleagueDebuff(ColleagueId))
	{
		FShiftActiveColleagueDebuff NewDebuff;
		NewDebuff.SourceColleague = ColleagueId;
		NewDebuff.DebuffType = Type;
		ActiveColleagueDebuffs.Add(NewDebuff);
	}

	switch (Type)
	{
	case EShiftColleagueDebuffType::Li_DoubleEnergyLoss:
		return FString(TEXT("附加【小李怨念】：下次耗精翻倍"));
	case EShiftColleagueDebuffType::Zhang_ReduceKPIGain:
		return FString(TEXT("附加【老张摆烂】：下次得KPI-1"));
	case EShiftColleagueDebuffType::Chen_ExtraBlameGain:
		return FString(TEXT("附加【陈哥小报告】：下次背锅+1"));
	default:
		return FString();
	}
}

FString UShiftGameSubsystem::ClearColleagueDebuff(EShiftColleagueId ColleagueId)
{
	for (int32 i = 0; i < ActiveColleagueDebuffs.Num(); ++i)
	{
		if (ActiveColleagueDebuffs[i].SourceColleague == ColleagueId)
		{
			const FString Title = GetColleagueDebuffTitle(ActiveColleagueDebuffs[i].DebuffType).ToString();
			ActiveColleagueDebuffs.RemoveAt(i);
			return FString::Printf(TEXT("【%s】已安抚化解"), *Title);
		}
	}
	return FString();
}

bool UShiftGameSubsystem::ConsumeColleagueDebuff(EShiftColleagueDebuffType DebuffType)
{
	for (int32 i = 0; i < ActiveColleagueDebuffs.Num(); ++i)
	{
		if (ActiveColleagueDebuffs[i].DebuffType == DebuffType)
		{
			ActiveColleagueDebuffs.RemoveAt(i);
			return true;
		}
	}
	return false;
}

FString UShiftGameSubsystem::ResolveWeeklyPlaystyleTitle(bool bVictory) const
{
	const int32 MaxBlame = ActiveDataAsset ? ActiveDataAsset->MaxAttributes.Blame : 8;

	if (!bVictory)
	{
		if (PlayerAttributes.Energy <= 0)
		{
			if (RunStats.TotalKPIGained >= 20)
			{
				return TEXT("【猝死卷王·福报燃尽】");
			}
			return TEXT("【燃尽耗材·急诊常客】");
		}
		if (RunStats.BlamePassCount == 0)
		{
			return TEXT("【纯良背锅侠·HR最爱】");
		}
		if (RunStats.ColleaguesLeftCount >= 2)
		{
			return TEXT("【同归于尽·团灭发动机】");
		}
		return TEXT("【毕业校友·大礼包得主】");
	}

	if (RunStats.ColleaguesLeftCount >= 2)
	{
		return TEXT("【孤勇者·全员跑路幸存者】");
	}
	if (RunStats.BlamePassCount >= 10 && RunStats.CoverShiftCount >= 5)
	{
		return TEXT("【科学分锅大师·端水宗师】");
	}
	if (RunStats.BlamePassCount >= 8)
	{
		return TEXT("【甩锅宗师·不粘锅人柱力】");
	}
	if (RunStats.ShiftCount >= 8)
	{
		return TEXT("【变脸影帝·川剧嫡传】");
	}
	if (RunStats.SlackCount >= 6)
	{
		return TEXT("【带薪摸鱼王·茶水间战神】");
	}
	if (RunStats.TotalKPIGained >= 36)
	{
		return TEXT("【年度卷王·人形KPI永动机】");
	}
	if (RunStats.ColleaguesLeftCount == 0 && RunStats.CoverShiftCount >= 4)
	{
		return TEXT("【职场端水大师·团队粘合剂】");
	}
	if (!bSecondWindAvailable || PlayerAttributes.Blame >= (MaxBlame - 1) || PlayerAttributes.Energy <= 2)
	{
		return TEXT("【极限卡点生还者】");
	}
	return TEXT("【老练职场油条·稳健渡劫】");
}

void UShiftGameSubsystem::AppendWeeklyReportToModal(bool bVictory)
{
	const FString TitleStr = ResolveWeeklyPlaystyleTitle(bVictory);
	const FString ReportBlock = FString::Printf(
		TEXT("【本周职场体检单】\n累计KPI %d（含溢出） | 变脸 %d次 | 甩锅 %d次\n摸鱼 %d次 | 同事离场 %d人 | 顶班 %d人次\n职场诊断称号：%s"),
		RunStats.TotalKPIGained,
		RunStats.ShiftCount,
		RunStats.BlamePassCount,
		RunStats.SlackCount,
		RunStats.ColleaguesLeftCount,
		RunStats.CoverShiftCount,
		*TitleStr);
	ModalData.BodyText.Add(FText::FromString(ReportBlock));
}
