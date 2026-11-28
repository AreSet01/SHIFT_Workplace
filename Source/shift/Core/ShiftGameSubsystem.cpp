// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/ShiftGameSubsystem.h"
#include "Core/ShiftLocalization.h"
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
			Parts.Add(FString::Printf(TEXT("%s%+d"), ShiftLoc::Pick(TEXT("SAN"), TEXT("精力")), Delta.Energy));
		}
		if (Delta.Blame != 0)
		{
			Parts.Add(FString::Printf(TEXT("%s%+d"), ShiftLoc::Pick(TEXT("Blame"), TEXT("黑锅")), Delta.Blame));
		}
		return Parts.IsEmpty()
			? ShiftLoc::Str(TEXT("No change"), TEXT("无变化"))
			: FString::Join(Parts, ShiftLoc::Pick(TEXT(", "), TEXT("，")));
	}
}

void UShiftGameSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	LoadShiftUserSettings();
	ShiftLoc::Set(UserSettings.Language);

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
	ShiftLoc::Set(UserSettings.Language);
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
			TriggerTutorialNudge(EShiftTutorialNudgeKind::P1_ToggleGlobal);
			return;
		}
		if (TutorialStep == EShiftTutorialStep::P2_DragBlameCard)
		{
			TriggerTutorialNudge(EShiftTutorialNudgeKind::P2_ToggleGlobal);
			return;
		}
		if (TutorialStep == EShiftTutorialStep::P3_TryMismatch)
		{
			TriggerTutorialNudge(EShiftTutorialNudgeKind::P3_ToggleGlobal);
			return;
		}
		if (TutorialStep == EShiftTutorialStep::P3_RightClickFlip)
		{
			TriggerTutorialNudge(EShiftTutorialNudgeKind::P3_RightClickGlobal);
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
		TriggerTutorialNudge(EShiftTutorialNudgeKind::P1_FlipSingle);
		return;
	}
	if (TutorialStep == EShiftTutorialStep::P2_FlipDark)
	{
		TriggerTutorialNudge(EShiftTutorialNudgeKind::P2_FlipSingleNeedShift);
		return;
	}
	if (TutorialStep == EShiftTutorialStep::P2_DragBlameCard)
	{
		TriggerTutorialNudge(EShiftTutorialNudgeKind::P2_FlipSingleStayDark);
		return;
	}
	if (TutorialStep == EShiftTutorialStep::P3_TryMismatch)
	{
		TriggerTutorialNudge(EShiftTutorialNudgeKind::P3_FlipSingleNeedMismatch);
		return;
	}

	HandCards[HandIndex].bIsFlipped = !HandCards[HandIndex].bIsFlipped;
	if (TutorialStep == EShiftTutorialStep::P3_RightClickFlip)
	{
		TutorialStep = EShiftTutorialStep::P3_FreeRelevant;
		ClearTutorialNudge();
	}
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
				OutFailReason = ShiftLoc::Text(
					TEXT("This coworker already rage-quit! You can't pass tasks to an empty desk."),
					TEXT("这位同事已经离职撤场，没法再转交事项了！"));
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
			OnFeedbackTriggered.Broadcast(true, ShiftLoc::Text(TEXT("Hold on, can't chime in right now!"), TEXT("这时候可不能插嘴！")));
		}
		return false;
	}
	if (!HandCards.IsValidIndex(HandIndex))
	{
		OnFeedbackTriggered.Broadcast(true, ShiftLoc::Text(TEXT("That card is no longer valid!"), TEXT("卡牌失效了！")));
		return false;
	}

	// 周一入职培新前两阶段「前紧后松」约束：拦截未翻面或非指定演示牌，并用 HR 吐槽拉回
	if (TutorialStep == EShiftTutorialStep::P1_DragCard)
	{
		const FName TargetCardId = GetTutorialTargetCardId();
		if ((!TargetCardId.IsNone() && HandCards[HandIndex].CardId != TargetCardId) || HandCards[HandIndex].bIsFlipped)
		{
			TriggerTutorialNudge(EShiftTutorialNudgeKind::P1_PlayWrongCard);
			OnStateChanged.Broadcast();
			return false;
		}
	}
	else if (TutorialStep == EShiftTutorialStep::P2_FlipDark)
	{
		TriggerTutorialNudge(EShiftTutorialNudgeKind::P2_PlayNeedFlipDark);
		OnStateChanged.Broadcast();
		return false;
	}
	else if (TutorialStep == EShiftTutorialStep::P2_DragBlameCard)
	{
		const FName TargetCardId = GetTutorialTargetCardId();
		if ((!TargetCardId.IsNone() && HandCards[HandIndex].CardId != TargetCardId) || !HandCards[HandIndex].bIsFlipped)
		{
			TriggerTutorialNudge(EShiftTutorialNudgeKind::P2_PlayWrongCard);
			OnStateChanged.Broadcast();
			return false;
		}
	}
	else if (TutorialStep == EShiftTutorialStep::P3_TryMismatch)
	{
		const FName TargetCardId = GetTutorialTargetCardId();
		if ((!TargetCardId.IsNone() && HandCards[HandIndex].CardId != TargetCardId) || IsCardRelevantToCurrentEvent(HandIndex))
		{
			TriggerTutorialNudge(EShiftTutorialNudgeKind::P3_PlayNeedMismatch);
			OnStateChanged.Broadcast();
			return false;
		}
	}
	else if (TutorialStep == EShiftTutorialStep::P3_RightClickFlip)
	{
		TriggerTutorialNudge(EShiftTutorialNudgeKind::P3_PlayNeedRightClick);
		OnStateChanged.Broadcast();
		return false;
	}

	// 检查这张牌能不能出（比如目标同事是否已离职）
	FText FailReason;
	if (!CanPlayCard(HandIndex, FailReason))
	{
		EventReactionSpeakerName = FText::GetEmpty();
		EventReactionText = FailReason.IsEmpty()
			? ShiftLoc::Text(TEXT("Can't play that card right now!"), TEXT("当前无法打出该卡牌！"))
			: FailReason;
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
	FShiftCausalNoteRecord WildcardRecord;
	bool bHasWildcardNote = false;
	if (!bIsRelevant)
	{
		FShiftPerkDefinition WildcardDef;
		if (TryConsumeDailyPerkCharge(EShiftPerkEffectType::DailyFirstMismatchAsRelevant, &WildcardDef))
		{
			bIsRelevant = true;
			bHasWildcardNote = true;
			WildcardRecord.Kind = EShiftCausalNoteKind::WildcardMismatch;
			WildcardRecord.PerkId = WildcardDef.PerkId;
		}
	}

	// 打出新牌前先立即清空上一条白板回显与旧反问
	OnFeedbackCleared.Broadcast();

	// 分支处理：不切题 vs 切题（【万能话术模板】已在上方优先判为切题）
	if (!bIsRelevant)
	{
		ResetComboStreak();
		const FText AngrySpeaker = CurrentEvent.SpeakerName;
		const bool bSoftGrace = (DayIndex == 0) || !bUsedFirstMismatchGrace;
		if (bSoftGrace)
		{
			// [1B-1] 周一或本局首次不切题：无损退回原手牌、不扣黑锅、不跳阶段，发话人气泡就地吐槽带场景线索
			bUsedFirstMismatchGrace = true;
			bLastMismatchWasSoftGrace = true;
			LastMismatchPunishAttr = FShiftStateAttribute();

			EventReactionSpeakerName = AngrySpeaker;
			EventReactionText = BuildMismatchHintText(CurrentEvent.EventType);
			bEventReactionBad = true;
			++EventReactionRevision;
			bMismatchBeatActive = true;

			const bool bHoldForTutorialMismatchBeat = (TutorialStep == EShiftTutorialStep::P3_TryMismatch);
			if (bHoldForTutorialMismatchBeat)
			{
				TutorialStep = EShiftTutorialStep::P3_Beat_Mismatch;
				TutorialBeatEnteredRealTime = FPlatformTime::Seconds();
				ClearTutorialNudge();
			}

			const FText GraceEcho = BuildMismatchGraceEchoText();

			{
				FShiftFeedbackCueData GraceCue;
				GraceCue.Cue = EShiftFeedbackCue::MismatchReject;
				GraceCue.StampLabel = ShiftLoc::Text(TEXT("OFF-TOPIC!"), TEXT("答非所问！"));
				GraceCue.bIsBackfire = false;
				GraceCue.bIsDarkTarget = true; // 标记为软容错暖金印章+原路弹回，区别于离场顶栏拦截
				OnFeedbackCueTriggered.Broadcast(GraceCue);
			}
			OnFeedbackTriggered.Broadcast(false, GraceEcho);
			OnStateChanged.Broadcast();

			if (!bHoldForTutorialMismatchBeat)
			{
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
			}
			return true;
		}

		// [1B-1] 正式期不切题：按当前工作日递增惩罚扣锅/精力、作废该卡并在顿挫后补抽 1 张，不再跳过当前事件阶段
		bLastMismatchWasSoftGrace = false;
		HandCards.RemoveAt(HandIndex);

		TArray<FShiftCausalNoteRecord> MismatchNoteRecords;
		const FShiftStateAttribute MismatchPunish = ActiveDataAsset->GetMismatchPunishForDay(DayIndex);
		const FShiftStateAttribute AppliedPunish = ApplyAttributes(MismatchPunish, &MismatchNoteRecords);
		LastMismatchPunishAttr = AppliedPunish;
		EventReactionSpeakerName = AngrySpeaker;
		EventReactionText = ShiftLoc::Text(
			TEXT("Totally off-topic! Read what the chat is actually asking before replying!"),
			TEXT("回得牛头不对马嘴，先看清楚群里在问什么事再接话！"));
		bEventReactionBad = true;
		++EventReactionRevision;
		bMismatchBeatActive = true;

		TArray<FString> MismatchPerkNotes;
		RebuildCausalNoteStrings(MismatchNoteRecords, MismatchPerkNotes);
		FString PunishEchoStr = ShiftLoc::IsEN()
			? FString::Printf(TEXT("Off-topic -- card trashed & drew 1: %s"), *ShiftSubsystemInternal::FormatAttrDelta(AppliedPunish))
			: FString::Printf(TEXT("答非所问，卡牌作废并补抽1张：%s"), *ShiftSubsystemInternal::FormatAttrDelta(AppliedPunish));
		if (!MismatchPerkNotes.IsEmpty())
		{
			PunishEchoStr += ShiftLoc::Pick(TEXT(" | "), TEXT(" ｜ ")) + FString::Join(MismatchPerkNotes, ShiftLoc::Pick(TEXT(", "), TEXT("、")));
		}
		const FText PunishEcho = FText::FromString(PunishEchoStr);

		{
			FShiftFeedbackCueData MismatchCue;
			MismatchCue.Cue = EShiftFeedbackCue::MismatchReject;
			MismatchCue.StampLabel = ShiftLoc::Text(TEXT("OFF-TOPIC!"), TEXT("答非所问！"));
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
	TArray<FShiftCausalNoteRecord> Stage1NoteRecords;
	if (bHasWildcardNote)
	{
		Stage1NoteRecords.Add(WildcardRecord);
	}
	const FShiftStateAttribute AppliedStage1Attr = ApplyAttributes(Side.CardAttribute, &Stage1NoteRecords);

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
					FShiftCausalNoteRecord DebuffRec;
					DebuffRec.Kind = EShiftCausalNoteKind::GrantDebuff;
					DebuffRec.ColleagueId = Side.TargetColleagueId;
					Stage1NoteRecords.Add(DebuffRec);
				}
			}
			else if (Side.ColleagueBlame < 0)
			{
				const FString ClearNote = ClearColleagueDebuff(Side.TargetColleagueId);
				if (!ClearNote.IsEmpty())
				{
					FShiftCausalNoteRecord ClearRec;
					ClearRec.Kind = EShiftCausalNoteKind::ClearDebuff;
					ClearRec.ColleagueId = Side.TargetColleagueId;
					Stage1NoteRecords.Add(ClearRec);
				}
			}
		}
	}

	TArray<FString> Stage1PerkNotes;
	RebuildCausalNoteStrings(Stage1NoteRecords, Stage1PerkNotes);

	// 追踪连续正面出牌与连续零甩锅（驱动动态「得寸进尺压榨」与「软柿子惯性」；教学步不计入）
	if (TutorialStep == EShiftTutorialStep::None)
	{
		if (PlayedCard.bIsFlipped)
		{
			ConsecutiveFrontPlays = 0;
			if (bSoftTargetTipActive)
			{
				bSoftTargetTipActive = false;
				if (!UserSettings.bSoftTargetTipSeen)
				{
					UserSettings.bSoftTargetTipSeen = true;
					SaveShiftUserSettings();
				}
			}
		}
		else
		{
			++ConsecutiveFrontPlays;
		}

		if (Side.TargetColleagueId != EShiftColleagueId::None && Side.ColleagueBlame > 0)
		{
			ConsecutiveNoBlamePassPlays = 0;
		}
		else
		{
			++ConsecutiveNoBlamePassPlays;
		}
	}

	// 抽取二段回复分支（已离场同事严禁作为二段回话人出声；若分支池全部已离场则由王总监接管）
	TArray<FShiftReplyBranch> Branches;
	if (!Side.ReplyGroupId.IsNone())
	{
		ActiveDataAsset->GetReplyBranchesByGroup(Side.ReplyGroupId, Branches);
	}

	if (!Branches.IsEmpty())
	{
		TArray<FShiftReplyBranch> ActiveBranches;
		ActiveBranches.Reserve(Branches.Num());
		if (TutorialStep == EShiftTutorialStep::None)
		{
			for (const FShiftReplyBranch& Br : Branches)
			{
				const EShiftColleagueId RespColId = ResolveSpeakerColleagueIdFromText(Br.ResponderName.ToString());
				if (!IsColleagueLeft(RespColId))
				{
					ActiveBranches.Add(Br);
				}
			}
		}
		const bool bAllRespondersLeft = (TutorialStep == EShiftTutorialStep::None) && ActiveBranches.IsEmpty();
		const TArray<FShiftReplyBranch>& EffectiveBranches =
			(TutorialStep != EShiftTutorialStep::None || bAllRespondersLeft) ? Branches : ActiveBranches;

		ActiveInteraction = FShiftChoiceTimeInteraction();
		ActiveInteraction.PlayedCardId = PlayedCard.CardId;
		ActiveInteraction.bPlayedBackSide = PlayedCard.bIsFlipped;

		int32 PickedBranchIdx = FMath::RandRange(0, EffectiveBranches.Num() - 1);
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
			PickedBranchIdx = FMath::Min(1, EffectiveBranches.Num() - 1);
			TutorialStep = EShiftTutorialStep::P3_ReadToneKeep;
			ClearTutorialNudge();
		}
		else if (!PlayedCard.bIsFlipped && EffectiveBranches.Num() >= 2)
		{
			// 动态「得寸进尺」：连续零甩锅时，正面牌更容易撞上 _01 压榨/逼宫分支（50% -> 55% -> 64% -> 70%）
			static const float FrontPushyProbTable[4] = { 0.50f, 0.55f, 0.64f, 0.70f };
			const float PushyProb = FrontPushyProbTable[FMath::Clamp(ConsecutiveNoBlamePassPlays, 0, 3)];
			if (FMath::FRand() < PushyProb)
			{
				PickedBranchIdx = 0;
			}
			else
			{
				PickedBranchIdx = (EffectiveBranches.Num() > 2) ? FMath::RandRange(1, EffectiveBranches.Num() - 1) : 1;
			}
		}

		ActiveInteraction.CurrentBranch = EffectiveBranches[PickedBranchIdx];
		ActiveInteraction.CurrentBranchRowName = ActiveInteraction.CurrentBranch.BranchRowName;
		if (bAllRespondersLeft)
		{
			ActiveInteraction.CurrentBranch.ResponderName = ShiftLoc::Text(TEXT("Director Vance"), TEXT("王总监"));
		}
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
		OnFeedbackTriggered.Broadcast(false, FText::FromString(FString::Join(Stage1PerkNotes, ShiftLoc::Pick(TEXT(" | "), TEXT(" ｜ ")))));
	}

	{
		FShiftFeedbackCueData PlayCue;
		PlayCue.Cue = EShiftFeedbackCue::CardPlaySnap;
		PlayCue.bIsDarkTarget = PlayedCard.bIsFlipped;
		PlayCue.TargetColleague = Side.TargetColleagueId;
		OnFeedbackCueTriggered.Broadcast(PlayCue);
	}
	// 无二段分支的一次性切题牌直接结算时，也触发对应的成功庆贺印章与光效，并累加连准 Combo
	if (Branches.IsEmpty() && FlowState == EShiftFlowState::HandReady)
	{
		const bool bStage1Backfire = (AppliedStage1Attr.Blame > 0) || (AppliedStage1Attr.KPI < 0);
		if (!bStage1Backfire)
		{
			const FString ComboNote = RecordCleanComboAndGrantBonus();
			if (!ComboNote.IsEmpty())
			{
				OnFeedbackTriggered.Broadcast(false, FText::FromString(ComboNote));
			}
			FShiftFeedbackCueData DirectWinCue;
			DirectWinCue.Cue = EShiftFeedbackCue::KeepReplyCommit;
			DirectWinCue.TargetColleague = Side.TargetColleagueId;
			DirectWinCue.bIsBackfire = false;
			DirectWinCue.bIsDarkTarget = (AppliedStage1Attr.KPI >= 2);
			DirectWinCue.ComboCount = CurrentComboStreak;
			DirectWinCue.StampLabel = AppliedStage1Attr.KPI > 0
				? ShiftLoc::Text(TEXT("CLEAN KPI!"), TEXT("稳健得分！"))
				: (AppliedStage1Attr.Blame < 0
					? ShiftLoc::Text(TEXT("DODGED!"), TEXT("化险为夷！"))
					: (AppliedStage1Attr.Energy > 0
						? ShiftLoc::Text(TEXT("PAID BREAK!"), TEXT("带薪回血！"))
						: ShiftLoc::Text(TEXT("NAILED IT!"), TEXT("干脆利落！"))));
			OnFeedbackCueTriggered.Broadcast(DirectWinCue);
		}
		else
		{
			ResetComboStreak();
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
		TriggerTutorialNudge(EShiftTutorialNudgeKind::SlackBlocked);
		return;
	}

	// 摸鱼前先立即清空上一条白板回显与旧反问
	OnFeedbackCleared.Broadcast();
	LastResolvedResultBanner = FText::GetEmpty();
	LastResolvedCausalNotes.Reset();
	LastResolvedCausalNoteRecords.Reset();
	EventReactionSpeakerName = FText::GetEmpty();
	EventReactionText = FText::GetEmpty();
	bEventReactionBad = false;
	++RunStats.SlackCount;

	// 单卡单阶段下，右侧行动卡固定为「摸鱼」：回精力并承受事件摸鱼代价（周三起高压冲刺额外加锅），同时整手重抽新牌解卡手
	const bool bHadSecondWind = bSecondWindAvailable;
	FShiftStateAttribute EffectiveRawPunish = CurrentEvent.RawPunish;
	TArray<FShiftCausalNoteRecord> SlackNoteRecords;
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
			FShiftCausalNoteRecord ShieldRec;
			ShieldRec.Kind = EShiftCausalNoteKind::SlackShield;
			ShieldRec.PerkId = SlackDef.PerkId;
			SlackNoteRecords.Add(ShieldRec);
		}
	}
	if (ExtraSlackBlame > 0 && !bShieldedSlackBlame)
	{
		FShiftCausalNoteRecord ExtraRec;
		ExtraRec.Kind = EShiftCausalNoteKind::SlackExtraBlame;
		ExtraRec.IntA = ExtraSlackBlame;
		SlackNoteRecords.Add(ExtraRec);
	}
	ApplyAttributes(EffectiveRawPunish, &SlackNoteRecords);
	const bool bTriggeredSecondWind = bHadSecondWind && !bSecondWindAvailable;

	if (CheckGameOver())
	{
		OnStateChanged.Broadcast();
		return;
	}

	TArray<FString> SlackPerkNotes;
	RebuildCausalNoteStrings(SlackNoteRecords, SlackPerkNotes);
	FString EchoStr = CurrentEvent.RawReplyText.IsEmpty()
		? ShiftLoc::Str(TEXT("Slacked on the clock: SAN restored, hand reshuffled"), TEXT("带薪摸鱼喘口气：精力恢复，手牌已重洗"))
		: CurrentEvent.RawReplyText.ToString();
	if (!SlackPerkNotes.IsEmpty())
	{
		EchoStr += ShiftLoc::Pick(TEXT(" | "), TEXT(" ｜ ")) + FString::Join(SlackPerkNotes, ShiftLoc::Pick(TEXT(", "), TEXT("、")));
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

void UShiftGameSubsystem::SetShiftChargeState(bool bActive, float InChargeAlpha)
{
	const bool bEffectiveActive = bActive && !bIsGamePaused && (FlowState == EShiftFlowState::ShiftChoosing);
	bShiftChargingActive = bEffectiveActive;
	ShiftChargeAlpha = bEffectiveActive ? FMath::Clamp(InChargeAlpha, 0.0f, 1.0f) : 0.0f;
}

void UShiftGameSubsystem::ResolveDialogueChoice(bool bIsShift)
{
	ResolveDialogueChoiceWithCharge(bIsShift, 0.0f);
}

void UShiftGameSubsystem::ResolveDialogueChoiceWithCharge(bool bIsShift, float InChargeAlpha)
{
	if (!ActiveDataAsset || bIsGamePaused || FlowState != EShiftFlowState::ShiftChoosing)
		return;

	bShiftChargingActive = false;
	ShiftChargeAlpha = 0.0f;
	const float ClampedChargeAlpha = bIsShift ? FMath::Clamp(InChargeAlpha, 0.0f, 1.0f) : 0.0f;

	if (TutorialStep == EShiftTutorialStep::P1_ShiftReverse && !bIsShift)
	{
		TriggerTutorialNudge(EShiftTutorialNudgeKind::P1_ReplyNeedShift);
		return;
	}
	if (TutorialStep == EShiftTutorialStep::P2_ShiftDefuse && !bIsShift)
	{
		TriggerTutorialNudge(EShiftTutorialNudgeKind::P2_ReplyNeedShift);
		return;
	}

	ActiveInteraction.ChosenResult = bIsShift ? ActiveInteraction.CurrentBranch.ShiftOption : ActiveInteraction.CurrentBranch.KeepOption;

	ActiveInteraction.bChoseShiftFace = bIsShift;
	LastResolvedCausalNotes.Reset();
	LastResolvedCausalNoteRecords.Reset();
	if (bIsShift)
	{
		++RunStats.ShiftCount;
	}
	
	FShiftReplyChoice& Choice = ActiveInteraction.ChosenResult;
	const bool bRawBackfire = (Choice.ChoiceAttribute.Blame > 0);
	const bool bRawPenalized = (Choice.ChoiceAttribute.Blame > 0 || Choice.ChoiceAttribute.Energy < 0 || Choice.ChoiceAttribute.KPI < 0);

	FShiftStateAttribute EffectiveAttr = Choice.ChoiceAttribute;
	TArray<FShiftCausalNoteRecord> NoteRecords;

	// 周三起高压追责：二段读错空气 / 撞枪口反噬（原选项 Blame > 0）额外加码追责
	if (bRawBackfire)
	{
		const FShiftStateAttribute BackfireExtra = ActiveDataAsset->GetBackfireExtraPunishForDay(DayIndex);
		if (!BackfireExtra.IsZero())
		{
			EffectiveAttr += BackfireExtra;
			FShiftCausalNoteRecord Rec;
			Rec.Kind = EShiftCausalNoteKind::BackfireExtra;
			Rec.Attr = BackfireExtra;
			NoteRecords.Add(Rec);
		}
	}

	// 动态【软柿子惯性】：连续 3 次及以上只打正面牌后，二段临时按 SHIFT 变脸会遭质疑加压（3~4次精力-1/黑锅+1，>=5次精力-1/黑锅+2）
	const bool bSoftTargetInertiaActive =
		(TutorialStep == EShiftTutorialStep::None) &&
		!ActiveInteraction.bPlayedBackSide &&
		(ConsecutiveFrontPlays >= 3);
	if (bSoftTargetInertiaActive && bIsShift)
	{
		const int32 ExtraBlame = (ConsecutiveFrontPlays >= 5) ? 2 : 1;
		const FShiftStateAttribute InertiaPenalty{ 0, -1, ExtraBlame };
		EffectiveAttr += InertiaPenalty;

		FShiftCausalNoteRecord Rec;
		Rec.Kind = EShiftCausalNoteKind::SoftTargetInertia;
		Rec.Attr = InertiaPenalty;
		Rec.IntA = ConsecutiveFrontPlays;
		NoteRecords.Add(Rec);

		if (!UserSettings.bSoftTargetTipSeen)
		{
			bSoftTargetTipActive = true;
		}
	}

	// 被动【打一巴掌给颗糖】：背面起手后按 SHIFT 赔笑拆弹时，免除此次精力消耗
	if (bIsShift && ActiveInteraction.bPlayedBackSide && Choice.ColleagueBlameChange < 0 && EffectiveAttr.Energy < 0 &&
		HasActivePerkEffect(EShiftPerkEffectType::FreeBackShiftDefuse))
	{
		EffectiveAttr.Energy = 0;
		FShiftCausalNoteRecord Rec;
		Rec.Kind = EShiftCausalNoteKind::FreeBackShiftDefuse;
		NoteRecords.Add(Rec);
	}

	// 被动【影帝的自我修养】：每天首次按 SHIFT 当场变脸且未加黑锅时，额外 KPI+N（满 KPI 时亦可顺延触发溢出转化）
	if (bIsShift && !bRawBackfire)
	{
		FShiftPerkDefinition ShiftKpiDef;
		if (TryConsumeDailyPerkCharge(EShiftPerkEffectType::DailyFirstCleanShiftBonusKPI, &ShiftKpiDef))
		{
			const int32 BonusKPI = FMath::Max(1, ShiftKpiDef.Magnitude);
			EffectiveAttr.KPI += BonusKPI;
			FShiftCausalNoteRecord Rec;
			Rec.Kind = EShiftCausalNoteKind::ShiftBonusKPI;
			Rec.PerkId = ShiftKpiDef.PerkId;
			Rec.IntA = BonusKPI;
			NoteRecords.Add(Rec);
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
				FShiftCausalNoteRecord Rec;
				Rec.Kind = EShiftCausalNoteKind::KeepBonusEnergy;
				Rec.PerkId = KeepEnergyDef.PerkId;
				Rec.IntA = BonusEnergy;
				NoteRecords.Add(Rec);
			}
		}
	}

	// 统一应用属性并回写实际生效值（使揭晓条的数值胶囊与真实扣加完全一致）
	Choice.ChoiceAttribute = ApplyAttributes(EffectiveAttr, &NoteRecords);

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
					ConsecutiveNoBlamePassPlays = 0;
					const FString DebuffNote = GrantColleagueDebuff(Choice.ColleagueId);
					if (!DebuffNote.IsEmpty())
					{
						FShiftCausalNoteRecord Rec;
						Rec.Kind = EShiftCausalNoteKind::GrantDebuff;
						Rec.ColleagueId = Choice.ColleagueId;
						NoteRecords.Add(Rec);
					}
				}
				else if (Choice.ColleagueBlameChange < 0)
				{
					const FString ClearNote = ClearColleagueDebuff(Choice.ColleagueId);
					if (!ClearNote.IsEmpty())
					{
						FShiftCausalNoteRecord Rec;
						Rec.Kind = EShiftCausalNoteKind::ClearDebuff;
						Rec.ColleagueId = Choice.ColleagueId;
						NoteRecords.Add(Rec);
					}
				}
			}
		}
	}

	// [V5] 「职场顺风」连准 Combo 结算：切题且本拍无反噬且未陷软柿子惯性 +1（每日奖励上限 1 次）；反噬则归零
	const bool bStage2Backfire = bRawBackfire || (Choice.ChoiceAttribute.KPI < 0);
	if (!bStage2Backfire && !bSoftTargetInertiaActive)
	{
		int32 RewardKind = -1;
		const FString ComboBonusNote = RecordCleanComboAndGrantBonus(&RewardKind);
		if (!ComboBonusNote.IsEmpty() && RewardKind >= 0)
		{
			FShiftCausalNoteRecord Rec;
			Rec.Kind = EShiftCausalNoteKind::ComboBonus;
			Rec.IntA = CurrentComboStreak;
			Rec.IntB = RewardKind;
			NoteRecords.Add(Rec);
		}
	}
	else if (bStage2Backfire)
	{
		ResetComboStreak();
	}

	LastResolvedCausalNoteRecords = MoveTemp(NoteRecords);
	RebuildCausalNoteStrings(LastResolvedCausalNoteRecords, LastResolvedCausalNotes);

	LastResolvedResultBanner = BuildResolvedResultBanner(bIsShift, Choice, LastResolvedCausalNotes);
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
		ChoiceCue.ChargeAlpha = ClampedChargeAlpha;
		ChoiceCue.ComboCount = CurrentComboStreak;
		if (bIsShift)
		{
			ChoiceCue.Cue = EShiftFeedbackCue::ConfrontationShift;
			if (Choice.ColleagueId != EShiftColleagueId::None && Choice.ColleagueBlameChange > 0)
			{
				ChoiceCue.StampLabel = ShiftLoc::Text(TEXT("BLAME SHIFTED!"), TEXT("甩锅反转！"));
			}
			else if (Choice.ChoiceAttribute.KPI > 0 || Choice.ChoiceAttribute.Blame < 0)
			{
				ChoiceCue.StampLabel = ShiftLoc::Text(TEXT("OBJECTION!"), TEXT("我反对！"));
			}
			else
			{
				ChoiceCue.StampLabel = ShiftLoc::Text(TEXT("SHIFT FACE!"), TEXT("当场变脸！"));
			}
			ChoiceCue.bIsBackfire = bRawBackfire || (Choice.ChoiceAttribute.KPI < 0) || (bSoftTargetInertiaActive && bIsShift);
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
				ChoiceCue.StampLabel = Choice.ChoiceAttribute.Blame > 0
					? ShiftLoc::Text(TEXT("BACKFIRED!"), TEXT("当场背锅！"))
					: ShiftLoc::Text(TEXT("AMBUSHED!"), TEXT("惨遭背刺！"));
			}
			else if (bBigSuccess)
			{
				ChoiceCue.StampLabel = ShiftLoc::Text(TEXT("HUGE WIN!"), TEXT("大获全胜！"));
			}
			else if (bGainedKPI && ActiveInteraction.bPlayedBackSide)
			{
				ChoiceCue.StampLabel = ShiftLoc::Text(TEXT("PRESS ON!"), TEXT("乘胜追击！"));
			}
			else if (bGainedKPI)
			{
				ChoiceCue.StampLabel = ShiftLoc::Text(TEXT("CLEAN KPI!"), TEXT("稳健得分！"));
			}
			else if (bClearedBlame)
			{
				ChoiceCue.StampLabel = ShiftLoc::Text(TEXT("DODGED!"), TEXT("化险为夷！"));
			}
			else if (bSoothedColleague)
			{
				ChoiceCue.StampLabel = ShiftLoc::Text(TEXT("SMOOTH MOVE!"), TEXT("职场高情商！"));
			}
			else if (bGainedEnergy)
			{
				ChoiceCue.StampLabel = ShiftLoc::Text(TEXT("PAID BREAK!"), TEXT("带薪回血！"));
			}
			else
			{
				ChoiceCue.StampLabel = ShiftLoc::Text(TEXT("NAILED IT!"), TEXT("漂亮过关！"));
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
			bool bHasMismatchCard = false;
			for (int32 Idx = 0; Idx < HandCards.Num(); ++Idx)
			{
				if (!IsCardRelevantToCurrentEvent(Idx))
				{
					bHasMismatchCard = true;
					break;
				}
			}
			TutorialStep = bHasMismatchCard
				? EShiftTutorialStep::P3_TryMismatch
				: EShiftTutorialStep::P3_FreeRelevant;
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
					bHasPendingMorningBriefMeta = false;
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
				TEXT("%s%s%s"),
				*CombinedMorningEcho.ToString(),
				ShiftLoc::Pick(TEXT(" | "), TEXT(" ｜ ")),
				*PendingMorningBriefEcho.ToString()));
		}
		PendingMorningBriefEcho = FText::GetEmpty();
		bHasPendingMorningBriefMeta = false;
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
	if (bIsGamePaused)
	{
		return;
	}
	if (IsTutorialCognitiveBeatActive())
	{
		AdvanceTutorialBeat();
		return;
	}
	if (bMismatchBeatActive)
	{
		return;
	}
	const double ResultConfirmGuardSec = 0.28;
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
		ResolveDialogueChoiceWithCharge(true, 0.0f);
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
	if (bIsGamePaused)
	{
		return;
	}
	if (IsTutorialCognitiveBeatActive())
	{
		AdvanceTutorialBeat();
		return;
	}
	if (bMismatchBeatActive)
	{
		return;
	}
	const double ResultConfirmGuardSec = 0.28;
	switch (FlowState)
	{
	case EShiftFlowState::MorningStory:
		AdvanceMorningStoryLine();
		break;

	case EShiftFlowState::ModalPopup:
		ConfirmModal();
		break;

	case EShiftFlowState::ShiftChoosing:
		ResolveDialogueChoiceWithCharge(false, 0.0f);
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
	return BuildDayLabelText(DayIndex);
}

FText UShiftGameSubsystem::GetPhaseTimeText() const
{
	const int32 MaxPhases = ActiveDataAsset ? ActiveDataAsset->MaxPhaseOneDay : 4;

	if (MaxPhases == 4)
	{
		if (ShiftLoc::IsEN())
		{
			static const TCHAR* FourPhaseTimesEN[] = {
				TEXT("10:00 Standup"),
				TEXT("14:00 Afternoon"),
				TEXT("16:30 Tea Break"),
				TEXT("18:30 EOD")
			};
			if (PhaseIndex >= 0 && PhaseIndex < UE_ARRAY_COUNT(FourPhaseTimesEN))
			{
				return FText::FromString(FourPhaseTimesEN[PhaseIndex]);
			}
		}
		else
		{
			static const TCHAR* FourPhaseTimesZH[] = {
				TEXT("10:00 早会"),
				TEXT("14:00 午后"),
				TEXT("16:30 下午茶"),
				TEXT("18:30 下班前")
			};
			if (PhaseIndex >= 0 && PhaseIndex < UE_ARRAY_COUNT(FourPhaseTimesZH))
			{
				return FText::FromString(FourPhaseTimesZH[PhaseIndex]);
			}
		}
	}
	else if (MaxPhases == 6)
	{
		if (ShiftLoc::IsEN())
		{
			static const TCHAR* SixPhaseTimesEN[] = {
				TEXT("09:30 Clock-In"),
				TEXT("11:00 Pre-Lunch"),
				TEXT("14:00 Afternoon"),
				TEXT("15:30 Tea Break"),
				TEXT("17:00 Crunch"),
				TEXT("18:30 EOD")
			};
			if (PhaseIndex >= 0 && PhaseIndex < UE_ARRAY_COUNT(SixPhaseTimesEN))
			{
				return FText::FromString(SixPhaseTimesEN[PhaseIndex]);
			}
		}
		else
		{
			static const TCHAR* SixPhaseTimesZH[] = {
				TEXT("09:30 打卡"),
				TEXT("11:00 午间前"),
				TEXT("14:00 午后"),
				TEXT("15:30 下午茶"),
				TEXT("17:00 赶进度"),
				TEXT("18:30 下班前")
			};
			if (PhaseIndex >= 0 && PhaseIndex < UE_ARRAY_COUNT(SixPhaseTimesZH))
			{
				return FText::FromString(SixPhaseTimesZH[PhaseIndex]);
			}
		}
	}

	return FText::Format(
		ShiftLoc::Text(TEXT("Phase {0}/{1}"), TEXT("阶段 {0}/{1}")),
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

	auto IsEventSpeakerAvailable = [this](const FShiftEventDefinition& Ev) -> bool
	{
		const EShiftColleagueId SpeakerColId = ResolveSpeakerColleagueIdFromText(
			Ev.SpeakerName.ToString(),
			Ev.SpeakerRole.ToString());
		return !IsColleagueLeft(SpeakerColId);
	};

	// 1. 选择事件类型：当日最后阶段固定 TypeA；其余阶段防同一类型连续超过 MaxConsecutiveSameEventType 次，且优先选择尚有未用可用事件的类型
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

			bool bHasAvailable = false;
			bool bHasUnused = false;
			for (const FShiftEventDefinition& Ev : TypeEvents)
			{
				if (!IsEventSpeakerAvailable(Ev))
				{
					continue;
				}
				bHasAvailable = true;
				if (!UsedEventIdsToday.Contains(Ev.EventId))
				{
					bHasUnused = true;
					break;
				}
			}
			if (!bHasAvailable)
			{
				continue;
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
		if (IsEventSpeakerAvailable(Ev) && !UsedEventIdsToday.Contains(Ev.EventId))
		{
			CandidatePool.Add(&Ev);
		}
	}
	if (CandidatePool.IsEmpty())
	{
		for (const FShiftEventDefinition& Ev : AllTypeEvents)
		{
			if (IsEventSpeakerAvailable(Ev))
			{
				CandidatePool.Add(&Ev);
			}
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
		LastResolvedCausalNoteRecords.Reset();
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

FShiftStateAttribute UShiftGameSubsystem::ApplyAttributes(const FShiftStateAttribute& Delta, TArray<FShiftCausalNoteRecord>* OutNoteRecords, bool bTriggerColleagueDebuffs)
{
	LastKPIOverflowBlameReduced = 0;
	LastKPIOverflowCarriedNextDay = 0;

	if (!ActiveDataAsset)
		return Delta;

	FShiftStateAttribute EffectiveDelta = Delta;
	TArray<FShiftCausalNoteRecord> InternalNoteRecords;

	// 1. 触发已挂在玩家身上的被甩锅同事怨念负面（仅在玩家出牌/选择/摸鱼等主动行动结算时触发，单次消耗）
	if (bTriggerColleagueDebuffs)
	{
		if (EffectiveDelta.Energy < 0 && ConsumeColleagueDebuff(EShiftColleagueDebuffType::Li_DoubleEnergyLoss))
		{
			const int32 OldEnergy = EffectiveDelta.Energy;
			EffectiveDelta.Energy *= 2;
			FShiftCausalNoteRecord Rec;
			Rec.Kind = EShiftCausalNoteKind::DebuffLi;
			Rec.IntA = OldEnergy;
			Rec.IntB = EffectiveDelta.Energy;
			InternalNoteRecords.Add(Rec);
		}

		if (EffectiveDelta.KPI > 0 && ConsumeColleagueDebuff(EShiftColleagueDebuffType::Zhang_ReduceKPIGain))
		{
			const int32 OldKPI = EffectiveDelta.KPI;
			EffectiveDelta.KPI = FMath::Max(0, EffectiveDelta.KPI - 1);
			FShiftCausalNoteRecord Rec;
			Rec.Kind = EShiftCausalNoteKind::DebuffZhang;
			Rec.IntA = OldKPI;
			Rec.IntB = EffectiveDelta.KPI;
			InternalNoteRecords.Add(Rec);
		}

		if (EffectiveDelta.Blame > 0 && ConsumeColleagueDebuff(EShiftColleagueDebuffType::Chen_ExtraBlameGain))
		{
			const int32 OldBlame = EffectiveDelta.Blame;
			EffectiveDelta.Blame += 1;
			FShiftCausalNoteRecord Rec;
			Rec.Kind = EShiftCausalNoteKind::DebuffChen;
			Rec.IntA = OldBlame;
			Rec.IntB = EffectiveDelta.Blame;
			InternalNoteRecords.Add(Rec);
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
			FShiftCausalNoteRecord Rec;
			Rec.Kind = EShiftCausalNoteKind::BlameShield;
			Rec.PerkId = ShieldDef.PerkId;
			Rec.IntA = Blocked;
			InternalNoteRecords.Add(Rec);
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
				FShiftCausalNoteRecord Rec;
				Rec.Kind = EShiftCausalNoteKind::KPIOverflowBlame;
				Rec.IntA = BlameReduced;
				InternalNoteRecords.Add(Rec);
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
					FShiftCausalNoteRecord Rec;
					Rec.Kind = EShiftCausalNoteKind::KPIOverflowCarry;
					Rec.IntA = CarriedNextDay;
					InternalNoteRecords.Add(Rec);
				}
			}
		}
	}
	else
	{
		PlayerAttributes.KPI = FMath::Clamp((PlayerAttributes.KPI + EffectiveDelta.KPI), 0, MaxKPI);
	}

	PlayerAttributes.Energy = FMath::Clamp((PlayerAttributes.Energy + EffectiveDelta.Energy), 0, EffectiveMaxEnergy);

	if (!InternalNoteRecords.IsEmpty())
	{
		if (OutNoteRecords)
		{
			OutNoteRecords->Append(InternalNoteRecords);
		}
		else
		{
			TArray<FString> InternalNotes;
			RebuildCausalNoteStrings(InternalNoteRecords, InternalNotes);
			OnFeedbackTriggered.Broadcast(false, FText::FromString(FString::Join(InternalNotes, ShiftLoc::Pick(TEXT(", "), TEXT("、")))));
		}
	}

	if (PlayerAttributes.Energy <= 0 && bSecondWindAvailable)
	{
		PlayerAttributes.Energy = FMath::Min(2, EffectiveMaxEnergy);
		OnFeedbackTriggered.Broadcast(true, ShiftLoc::Text(TEXT("Second Wind Clutch!"), TEXT("濒死喘息锁血")));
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
			ShiftLoc::Text(TEXT("{0} BOILED OVER: {1}!"), TEXT("{0} 发火：{1}！")),
			ColleagueDef.ShortName,
			ColleagueDef.BoomTitle
		);
		{
			FShiftFeedbackCueData BoomCue;
			BoomCue.Cue = EShiftFeedbackCue::ColleagueBoom;
			BoomCue.TargetColleague = ColleagueDef.ColleagueId;
			BoomCue.StampLabel = ShiftLoc::Text(TEXT("BOIL OVER!"), TEXT("同事破防！"));
			OnFeedbackCueTriggered.Broadcast(BoomCue);
		}
		OnFeedbackTriggered.Broadcast(true, EchoText);

		// 填充模态弹窗并切换为 ModalPopup，单次只处理第一个发火的同事
		LastBoomColleagueId = ColleagueDef.ColleagueId;
		PopulateColleagueBoomModal(ColleagueDef);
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
		PopulateGameOverModal(EShiftModalType::GameOver_Overwork);
		return true;
	}

	if (PlayerAttributes.Blame >= ActiveDataAsset->MaxAttributes.Blame)
	{
		PopulateGameOverModal(EShiftModalType::GameOver_Dismissal);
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
	LastEndOfDayCausalNoteRecords.Reset();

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

	FShiftStateAttribute EndOfDayDelta;
	bWorkedOvertimeToday = false;
	bFullEnergyRecoverNextMorning = false;

	const int32 DailyKPITarget = GetCurrentDailyKPITarget();
	const bool bIsLastWorkDay = (DayIndex >= ActiveDataAsset->WorkDaysInWeek - 1);
	const int32 NextDayBaseEnergyRec = bIsLastWorkDay ? EffectiveMaxEnergy : ActiveDataAsset->GetMorningEnergyRecoveryForDay(DayIndex + 1);
	const int32 TodayOTEnergyPenalty = ActiveDataAsset->GetOvertimeEnergyPenaltyForDay(DayIndex);

	FShiftDaySummarySnapshot Snap;
	Snap.bValid = true;
	Snap.DayIndex = DayIndex;
	Snap.DailyKPITarget = DailyKPITarget;
	Snap.EffectiveMaxEnergy = EffectiveMaxEnergy;
	Snap.NextDayBaseEnergyRec = NextDayBaseEnergyRec;
	Snap.TodayOTEnergyPenalty = TodayOTEnergyPenalty;
	Snap.PreEndOfDayEnergy = PlayerAttributes.Energy;
	Snap.bIsLastWorkDay = bIsLastWorkDay;
	Snap.bKPIMet = (PlayerAttributes.KPI >= DailyKPITarget);
	Snap.CoveringColleagueCount = CoveringColleagueCount;
	Snap.CoveringColleagues = YesterdayCoveringColleagues;

	// KPI 达标考核
	if (!Snap.bKPIMet)
	{
		if (LowKPIShieldColleague)
		{
			bFullEnergyRecoverNextMorning = true;
			Snap.LowKPIShieldId = LowKPIShieldColleague->ColleagueId;
		}
		else
		{
			bWorkedOvertimeToday = true;
			Snap.bWorkedOvertime = true;
			const FShiftStateAttribute OvertimePunish = ActiveDataAsset->GetLowKPIOvertimePunishForDay(DayIndex);
			if (!OvertimePunish.IsZero())
			{
				EndOfDayDelta += OvertimePunish;
				Snap.AppliedOvertimePunish = OvertimePunish;
			}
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
		Snap.BonusColleagueIds.Add(BonusColleague->ColleagueId);
		Snap.BonusColleagueBonuses.Add(Bonus);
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
			Snap.MultiCoverActualReduce = ActualReduce;
		}
	}

	// 高黑锅训话考核
	const int32 FinalProjectedBlame = FMath::Clamp(
		PlayerAttributes.Blame + EndOfDayDelta.Blame,
		0,
		ActiveDataAsset->MaxAttributes.Blame
	);
	const int32 DailyScoldThreshold = ActiveDataAsset->GetHighBlameScoldingThresholdForDay(DayIndex);
	const FShiftStateAttribute DailyScoldPunish = ActiveDataAsset->GetHighBlameScoldingPunishForDay(DayIndex);
	Snap.DailyScoldThreshold = DailyScoldThreshold;
	if (FinalProjectedBlame >= DailyScoldThreshold)
	{
		Snap.bTriggeredScolding = true;
		if (HighBlameShieldColleague)
		{
			Snap.HighBlameShieldId = HighBlameShieldColleague->ColleagueId;
		}
		else
		{
			EndOfDayDelta += DailyScoldPunish;
			Snap.AppliedScoldPunish = DailyScoldPunish;
		}
	}

	// 统一结算日终属性变化，并立即拦截过劳/开除结局
	if (!EndOfDayDelta.IsZero())
	{
		ApplyAttributes(EndOfDayDelta, &LastEndOfDayCausalNoteRecords, false);
	}

	LastDaySummarySnapshot = MoveTemp(Snap);

	if (CheckGameOver())
	{
		return;
	}

	if (bIsLastWorkDay)
	{
		PopulateVictoryModal();
	}
	else
	{
		PopulateDaySummaryModalFromSnapshot();
	}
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
	LastResolvedCausalNoteRecords.Reset();
	LastEndOfDayCausalNoteRecords.Reset();
	LastDaySummarySnapshot = FShiftDaySummarySnapshot();

	const int32 PrevDayIndex = DayIndex;
	DayIndex++;
	PhaseIndex = 0;
	DailyOverflowBlameReducedToday = 0;
	DailyOverflowKPICarriedToday = 0;
	LastKPIOverflowBlameReduced = 0;
	LastKPIOverflowCarriedNextDay = 0;
	DailyComboRewardsGranted = 0;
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
	bHasPendingMorningBriefMeta = true;
	PendingMorningBriefDayIndex = DayIndex;
	PendingMorningBriefKPITarget = NewDayKPITarget;
	PendingMorningBriefBlameAdded = ActualMorningBlameAdded;
	PendingMorningBriefBlameRequested = MorningBlame;
	PendingMorningBriefDecay = ColleagueDecay;
	PendingMorningBriefEcho = BuildMorningBriefEchoText(
		DayIndex,
		NewDayKPITarget,
		ActualMorningBlameAdded,
		MorningBlame,
		ColleagueDecay);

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
	CurrentComboStreak = 0;
	LastComboRewardText = FText::GetEmpty();
	ComboRewardRevision = 0;
	DailyComboRewardsGranted = 0;
	ConsecutiveFrontPlays = 0;
	ConsecutiveNoBlamePassPlays = 0;
	bSoftTargetTipActive = false;

	DayIndex = 0;
	PhaseIndex = 0;
	const FShiftStateAttribute initAttribute{ 0, GetEffectiveMaxEnergy(), 0};
	PlayerAttributes = initAttribute;
	bSecondWindAvailable = true;
	bIsDarkFaceMode = false;
	bPhaseResolved = false;
	ShiftResultEnteredRealTime = -100.0;
	bShiftChargingActive = false;
	ShiftChargeAlpha = 0.0f;
	LastResolvedResultBanner = FText::GetEmpty();
	LastResolvedCausalNotes.Reset();
	LastResolvedCausalNoteRecords.Reset();
	LastEndOfDayCausalNoteRecords.Reset();
	LastDaySummarySnapshot = FShiftDaySummarySnapshot();
	LastBoomColleagueId = EShiftColleagueId::None;
	LastComboRewardKind = -1;
	bHasPendingMorningBriefMeta = false;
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
		PopulateGameIntroModal();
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
	CurrentComboStreak = 0;
	LastComboRewardText = FText::GetEmpty();
	ComboRewardRevision = 0;
	DailyComboRewardsGranted = 0;
	ConsecutiveFrontPlays = 0;
	ConsecutiveNoBlamePassPlays = 0;
	bSoftTargetTipActive = false;
	LastResolvedCausalNotes.Reset();
	LastResolvedCausalNoteRecords.Reset();
	LastEndOfDayCausalNoteRecords.Reset();
	LastDaySummarySnapshot = FShiftDaySummarySnapshot();
	LastBoomColleagueId = EShiftColleagueId::None;
	LastComboRewardKind = -1;
	bHasPendingMorningBriefMeta = false;

	DayIndex = 0;
	PhaseIndex = 0;
	const FShiftStateAttribute InitAttribute{ 0, GetEffectiveMaxEnergy(), 0 };
	PlayerAttributes = InitAttribute;
	bSecondWindAvailable = true;
	bIsDarkFaceMode = false;
	bPhaseResolved = false;
	ShiftResultEnteredRealTime = -100.0;
	bShiftChargingActive = false;
	ShiftChargeAlpha = 0.0f;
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
	if (bIsGamePaused)
	{
		bShiftChargingActive = false;
		ShiftChargeAlpha = 0.0f;
	}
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
		bool bSoftTipSeen = UserSettings.bSoftTargetTipSeen;
		if (GConfig->GetBool(Section, TEXT("bSoftTargetTipSeen"), bSoftTipSeen, GGameUserSettingsIni))
		{
			UserSettings.bSoftTargetTipSeen = bSoftTipSeen;
		}
		bool bMorningStoryOn = UserSettings.bEnableMorningStory;
		if (GConfig->GetBool(Section, TEXT("bEnableMorningStory"), bMorningStoryOn, GGameUserSettingsIni))
		{
			UserSettings.bEnableMorningStory = bMorningStoryOn;
		}
		FString LangStr;
		if (GConfig->GetString(Section, TEXT("Language"), LangStr, GGameUserSettingsIni))
		{
			LangStr.TrimStartAndEndInline();
			if (LangStr.Equals(TEXT("ChineseSimplified"), ESearchCase::IgnoreCase) ||
				LangStr.Equals(TEXT("ZH"), ESearchCase::IgnoreCase) ||
				LangStr.Equals(TEXT("zh-CN"), ESearchCase::IgnoreCase) ||
				LangStr == TEXT("1"))
			{
				UserSettings.Language = EShiftLanguage::ChineseSimplified;
			}
			else
			{
				UserSettings.Language = EShiftLanguage::English;
			}
		}
		else
		{
			UserSettings.Language = EShiftLanguage::English;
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
		GConfig->SetBool(Section, TEXT("bSoftTargetTipSeen"), UserSettings.bSoftTargetTipSeen, GGameUserSettingsIni);
		GConfig->SetBool(Section, TEXT("bEnableMorningStory"), UserSettings.bEnableMorningStory, GGameUserSettingsIni);
		GConfig->SetString(
			Section,
			TEXT("Language"),
			UserSettings.Language == EShiftLanguage::ChineseSimplified ? TEXT("ChineseSimplified") : TEXT("English"),
			GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

void UShiftGameSubsystem::SetLanguage(EShiftLanguage InLanguage)
{
	const bool bChanged = (UserSettings.Language != InLanguage) || (ShiftLoc::Get() != InLanguage);
	UserSettings.Language = InLanguage;
	ShiftLoc::Set(InLanguage);
	SaveShiftUserSettings();

	if (!bChanged)
	{
		return;
	}

	if (ActiveDataAsset)
	{
		ActiveDataAsset->LoadOrInitData();
		RehydrateLocalizedStateAfterLanguageSwitch();
	}

	for (const TPair<EShiftColleagueId, FShiftColleagueRunTime>& Pair : ColleagueStates)
	{
		OnColleagueUpdated.Broadcast(Pair.Key, Pair.Value.CurrentBlame, Pair.Value.bIsLeaves);
	}

	OnSettingsChanged.Broadcast();
	OnStateChanged.Broadcast();
}

void UShiftGameSubsystem::ToggleLanguage()
{
	SetLanguage(UserSettings.Language == EShiftLanguage::English
		? EShiftLanguage::ChineseSimplified
		: EShiftLanguage::English);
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
			bHasPendingMorningBriefMeta = false;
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
		bHasPendingMorningBriefMeta = false;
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
		bLastMorningSnapOvertime = false;
		LastMorningSnapCoveringColleagues.Reset();
		LastMorningSnapNewlyLeft.Reset();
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

EShiftColleagueId UShiftGameSubsystem::ResolveSpeakerColleagueIdFromText(const FString& SpeakerName, const FString& SpeakerRole)
{
	const FString Combined = SpeakerName + TEXT(" ") + SpeakerRole;
	if (Combined.Contains(TEXT("小李")) ||
		Combined.Contains(TEXT("实习")) ||
		Combined.Contains(TEXT("Leo"), ESearchCase::IgnoreCase) ||
		Combined.Contains(TEXT("Intern"), ESearchCase::IgnoreCase))
	{
		return EShiftColleagueId::Li;
	}
	if (Combined.Contains(TEXT("老张")) ||
		Combined.Contains(TEXT("张哥")) ||
		Combined.Contains(TEXT("外包")) ||
		Combined.Contains(TEXT("Hank"), ESearchCase::IgnoreCase) ||
		Combined.Contains(TEXT("Contractor"), ESearchCase::IgnoreCase) ||
		Combined.Contains(TEXT("Vendor"), ESearchCase::IgnoreCase))
	{
		return EShiftColleagueId::Zhang;
	}
	if (Combined.Contains(TEXT("陈哥")) ||
		Combined.Contains(TEXT("王哥")) ||
		Combined.Contains(TEXT("Chad"), ESearchCase::IgnoreCase))
	{
		return EShiftColleagueId::Chen;
	}
	if (Combined.Contains(TEXT("老板")) ||
		Combined.Contains(TEXT("总监")) ||
		Combined.Contains(TEXT("主管")) ||
		Combined.Contains(TEXT("组长")) ||
		Combined.Contains(TEXT("领导")) ||
		Combined.Contains(TEXT("HR"), ESearchCase::IgnoreCase) ||
		Combined.Contains(TEXT("人事")) ||
		Combined.Contains(TEXT("行政")) ||
		Combined.Contains(TEXT("Vance"), ESearchCase::IgnoreCase) ||
		Combined.Contains(TEXT("Director"), ESearchCase::IgnoreCase) ||
		Combined.Contains(TEXT("Boss"), ESearchCase::IgnoreCase) ||
		Combined.Contains(TEXT("Brenda"), ESearchCase::IgnoreCase) ||
		Combined.Contains(TEXT("People Ops"), ESearchCase::IgnoreCase))
	{
		return EShiftColleagueId::None;
	}
	if (Combined.Contains(TEXT("产品")) ||
		Combined.Contains(TEXT("Product"), ESearchCase::IgnoreCase) ||
		SpeakerRole.Equals(TEXT("PM"), ESearchCase::IgnoreCase))
	{
		return EShiftColleagueId::Chen;
	}
	return EShiftColleagueId::None;
}

bool UShiftGameSubsystem::IsColleagueLeft(EShiftColleagueId ColleagueId) const
{
	if (ColleagueId == EShiftColleagueId::None)
	{
		return false;
	}
	const FShiftColleagueRunTime* State = ColleagueStates.Find(ColleagueId);
	return State && State->bIsLeaves;
}

bool UShiftGameSubsystem::BuildDynamicReactiveMorningLine(FShiftMorningLineDefinition& OutLine)
{
	if (!ActiveDataAsset || DayIndex < 1)
	{
		return false;
	}

	TArray<FShiftMorningLineDefinition> Candidates;
	ActiveDataAsset->GetMorningReactiveLines(Candidates);
	if (Candidates.IsEmpty())
	{
		return false;
	}

	TArray<EShiftColleagueId> ActiveNewlyLeft;
	for (EShiftColleagueId ColId : NewlyLeftColleaguesSinceLastMorning)
	{
		if (const FShiftColleagueRunTime* State = ColleagueStates.Find(ColId); State && State->bIsLeaves)
		{
			ActiveNewlyLeft.AddUnique(ColId);
		}
	}

	TArray<EShiftColleagueId> ActiveYesterdayCover;
	for (EShiftColleagueId CoverId : YesterdayCoveringColleagues)
	{
		if (const FShiftColleagueRunTime* State = ColleagueStates.Find(CoverId); State && !State->bIsLeaves)
		{
			ActiveYesterdayCover.AddUnique(CoverId);
		}
	}

	for (const FShiftMorningLineDefinition& Rule : Candidates)
	{
		if (Rule.DayIndex >= 0 && Rule.DayIndex != DayIndex)
		{
			continue;
		}

		bool bMatched = false;
		switch (Rule.TriggerType)
		{
		case EShiftMorningTriggerType::ColleaguesLeftMultiple:
			bMatched = ActiveNewlyLeft.Num() >= FMath::Max(2, Rule.TriggerThreshold);
			break;

		case EShiftMorningTriggerType::ColleagueNewlyLeft:
			if (!ActiveNewlyLeft.IsEmpty())
			{
				bMatched = (Rule.TriggerColleagueId == EShiftColleagueId::None)
					? true
					: ActiveNewlyLeft.Contains(Rule.TriggerColleagueId);
			}
			break;

		case EShiftMorningTriggerType::YesterdayOvertime:
			bMatched = bYesterdayWorkedOvertime;
			break;

		case EShiftMorningTriggerType::HighPlayerBlame:
			bMatched = (PlayerAttributes.Blame >= FMath::Max(1, Rule.TriggerThreshold));
			break;

		case EShiftMorningTriggerType::YesterdayCoverShift:
			if (!ActiveYesterdayCover.IsEmpty())
			{
				bMatched = (Rule.TriggerColleagueId == EShiftColleagueId::None)
					? true
					: ActiveYesterdayCover.Contains(Rule.TriggerColleagueId);
			}
			break;

		default:
			break;
		}

		if (!bMatched)
		{
			continue;
		}

		FShiftMorningLineDefinition Resolved = Rule;
		Resolved.DayIndex = DayIndex;
		if (IsMorningSpeakerLeft(Resolved.Speaker))
		{
			if (!Resolved.FallbackLineIfLeft.IsEmpty() && !IsMorningSpeakerLeft(Resolved.FallbackSpeakerIfLeft))
			{
				Resolved.Speaker = Resolved.FallbackSpeakerIfLeft;
				Resolved.SpeakerName = FText::GetEmpty();
				Resolved.SpeakerRole = FText::GetEmpty();
				Resolved.LineText = Resolved.FallbackLineIfLeft;
				Resolved.DarkThoughtText = FText::GetEmpty();
			}
			else
			{
				continue;
			}
		}

		OutLine = MoveTemp(Resolved);
		return true;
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
			if (Target.SpeakerName.IsEmpty()) { Target.SpeakerName = ShiftLoc::Text(TEXT("Me"), TEXT("我")); }
			if (Target.SpeakerRole.IsEmpty()) { Target.SpeakerRole = ShiftLoc::Text(TEXT("Full-Stack Dev"), TEXT("超级全栈")); }
			break;
		case EShiftMorningSpeaker::Li:
			if (Target.SpeakerName.IsEmpty()) { Target.SpeakerName = ShiftLoc::Text(TEXT("Leo"), TEXT("小李")); }
			if (Target.SpeakerRole.IsEmpty()) { Target.SpeakerRole = ShiftLoc::Text(TEXT("Campus Intern"), TEXT("校招新人")); }
			break;
		case EShiftMorningSpeaker::Zhang:
			if (Target.SpeakerName.IsEmpty()) { Target.SpeakerName = ShiftLoc::Text(TEXT("Hank"), TEXT("老张")); }
			if (Target.SpeakerRole.IsEmpty()) { Target.SpeakerRole = ShiftLoc::Text(TEXT("Vendor Dev"), TEXT("驻场开发")); }
			break;
		case EShiftMorningSpeaker::Chen:
			if (Target.SpeakerName.IsEmpty()) { Target.SpeakerName = ShiftLoc::Text(TEXT("Chad"), TEXT("陈哥")); }
			if (Target.SpeakerRole.IsEmpty()) { Target.SpeakerRole = ShiftLoc::Text(TEXT("Product Mgr"), TEXT("产品经理")); }
			break;
		case EShiftMorningSpeaker::Boss:
			if (Target.SpeakerName.IsEmpty()) { Target.SpeakerName = ShiftLoc::Text(TEXT("Director Vance"), TEXT("王总监")); }
			if (Target.SpeakerRole.IsEmpty()) { Target.SpeakerRole = ShiftLoc::Text(TEXT("Dept. Director"), TEXT("部门总监")); }
			break;
		case EShiftMorningSpeaker::HR:
			if (Target.SpeakerName.IsEmpty()) { Target.SpeakerName = ShiftLoc::Text(TEXT("HR Brenda"), TEXT("HR姐姐")); }
			if (Target.SpeakerRole.IsEmpty()) { Target.SpeakerRole = ShiftLoc::Text(TEXT("People Ops"), TEXT("人事专员")); }
			break;
		default:
			break;
		}
	};

	bLastMorningSnapOvertime = bYesterdayWorkedOvertime;
	LastMorningSnapCoveringColleagues = YesterdayCoveringColleagues;
	LastMorningSnapNewlyLeft = NewlyLeftColleaguesSinceLastMorning;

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
			// 周五双人离职彩蛋：优先从 DT_ShiftMorningStory 查找 FridayBothColleaguesLeft 替身覆盖行
			FShiftMorningLineDefinition OverrideLine;
			if (bLiLeft && bZhangLeft && Line.Speaker == EShiftMorningSpeaker::Li &&
				ActiveDataAsset->FindMorningOverrideLine(EShiftMorningTriggerType::FridayBothColleaguesLeft, DayIndex, OverrideLine) &&
				!IsMorningSpeakerLeft(OverrideLine.Speaker))
			{
				Line = OverrideLine;
				Line.DayIndex = DayIndex;
				FillDefaultIdentity(Line);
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
	bool bChanged = (UserSettings.bOnboardingCompleted != bCompleted);
	UserSettings.bOnboardingCompleted = bCompleted;
	if (!bCompleted && UserSettings.bSoftTargetTipSeen)
	{
		UserSettings.bSoftTargetTipSeen = false;
		bChanged = true;
	}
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

void UShiftGameSubsystem::DismissSoftTargetTip()
{
	const bool bWasActive = bSoftTargetTipActive;
	const bool bSettingChanged = !UserSettings.bSoftTargetTipSeen;
	bSoftTargetTipActive = false;
	if (bSettingChanged)
	{
		UserSettings.bSoftTargetTipSeen = true;
		SaveShiftUserSettings();
		OnSettingsChanged.Broadcast();
	}
	if (bWasActive)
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
	case EShiftTutorialStep::P3_TryMismatch:
	case EShiftTutorialStep::P3_Beat_Mismatch:
	case EShiftTutorialStep::P3_RightClickFlip:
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
		|| TutorialStep == EShiftTutorialStep::P3_Beat_Mismatch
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
	case EShiftTutorialStep::P3_TryMismatch:
	case EShiftTutorialStep::P3_Beat_Mismatch:
	case EShiftTutorialStep::P3_RightClickFlip:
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
	if (TutorialStep == EShiftTutorialStep::P3_TryMismatch)
	{
		for (int32 Idx = 0; Idx < HandCards.Num(); ++Idx)
		{
			if (HandCards[Idx].CardId == FName(TEXT("card_05")) && !IsCardRelevantToCurrentEvent(Idx))
			{
				return HandCards[Idx].CardId;
			}
		}
		for (int32 Idx = 0; Idx < HandCards.Num(); ++Idx)
		{
			if (!IsCardRelevantToCurrentEvent(Idx))
			{
				return HandCards[Idx].CardId;
			}
		}
		return ResolveTarget(FName(TEXT("card_05")), FName(TEXT("stub_card_1")));
	}
	if (TutorialStep == EShiftTutorialStep::P3_RightClickFlip)
	{
		for (int32 Idx = 0; Idx < HandCards.Num(); ++Idx)
		{
			if (HandCards[Idx].CardId == FName(TEXT("card_11")) && IsCardRelevantToCurrentEvent(Idx))
			{
				return HandCards[Idx].CardId;
			}
		}
		for (int32 Idx = 0; Idx < HandCards.Num(); ++Idx)
		{
			if (IsCardRelevantToCurrentEvent(Idx))
			{
				return HandCards[Idx].CardId;
			}
		}
		return ResolveTarget(FName(TEXT("card_11")), FName(TEXT("stub_card_1")));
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

	case EShiftTutorialStep::P3_Beat_Mismatch:
		TutorialStep = EShiftTutorialStep::P3_RightClickFlip;
		if (bMismatchBeatActive)
		{
			FinishMismatchBeat();
			return;
		}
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
	const bool bClearHeldMismatch = (TutorialStep == EShiftTutorialStep::P3_Beat_Mismatch) && bMismatchBeatActive;
	TutorialStep = EShiftTutorialStep::None;
	ClearTutorialNudge();
	if (bClearHeldMismatch)
	{
		FinishMismatchBeat();
	}
	if (!UserSettings.bOnboardingCompleted)
	{
		UserSettings.bOnboardingCompleted = true;
		SaveShiftUserSettings();
		OnSettingsChanged.Broadcast();
	}
	OnStateChanged.Broadcast();
}

void UShiftGameSubsystem::TriggerTutorialNudge(EShiftTutorialNudgeKind NudgeKind)
{
	LastTutorialNudgeKind = NudgeKind;
	LastTutorialNudgeText = FText::FromString(FormatTutorialNudgeText(NudgeKind));
	++TutorialNudgeRevision;
	OnTutorialNudge.Broadcast(LastTutorialNudgeText);
}

void UShiftGameSubsystem::ClearTutorialNudge()
{
	LastTutorialNudgeKind = EShiftTutorialNudgeKind::None;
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

	const FString DayLabel = BuildDayLabelText(InDayIndex).ToString();

	const int32 TargetKPI = ActiveDataAsset->GetKPITargetForDay(InDayIndex);
	const int32 MorningBlame = ActiveDataAsset->GetMorningBlamePressureForDay(InDayIndex);
	const int32 ScoldThresh = ActiveDataAsset->GetHighBlameScoldingThresholdForDay(InDayIndex);
	const FShiftStateAttribute ScoldPunish = ActiveDataAsset->GetHighBlameScoldingPunishForDay(InDayIndex);
	const FShiftStateAttribute OTPunish = ActiveDataAsset->GetLowKPIOvertimePunishForDay(InDayIndex);
	const FShiftStateAttribute BackfireExtra = ActiveDataAsset->GetBackfireExtraPunishForDay(InDayIndex);
	const int32 SlackExtra = ActiveDataAsset->GetSlackExtraBlameForDay(InDayIndex);
	const int32 PrevDecay = (InDayIndex > 0) ? ActiveDataAsset->GetColleagueOvernightDecayForDay(InDayIndex - 1) : 1;

	TArray<FString> Parts;
	if (ShiftLoc::IsEN())
	{
		Parts.Add(FString::Printf(TEXT("KPI Goal %d"), TargetKPI));
		if (MorningBlame > 0)
		{
			Parts.Add(FString::Printf(TEXT("Standup Blame +%d"), MorningBlame));
		}
		Parts.Add(FString::Printf(TEXT("Scold Limit >=%d (%s)"), ScoldThresh, *ShiftSubsystemInternal::FormatAttrDelta(ScoldPunish)));
		if (!OTPunish.IsZero())
		{
			Parts.Add(FString::Printf(TEXT("Overtime Extra %s"), *ShiftSubsystemInternal::FormatAttrDelta(OTPunish)));
		}
		if (!BackfireExtra.IsZero() || SlackExtra > 0)
		{
			TArray<FString> RiskParts;
			if (!BackfireExtra.IsZero())
			{
				RiskParts.Add(FString::Printf(TEXT("Trap Extra %s"), *ShiftSubsystemInternal::FormatAttrDelta(BackfireExtra)));
			}
			if (SlackExtra > 0)
			{
				RiskParts.Add(FString::Printf(TEXT("Slack Blame +%d"), SlackExtra));
			}
			Parts.Add(FString::Join(RiskParts, TEXT(", ")));
		}
		if (PrevDecay == 0)
		{
			Parts.Add(TEXT("Pre-launch crunch: coworker pots won't decay overnight"));
		}

		return FText::FromString(FString::Printf(
			TEXT("[Tomorrow Alert · %s] %s."),
			*DayLabel,
			*FString::Join(Parts, TEXT("; "))));
	}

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

		return FText::FromString(ShiftLoc::IsEN()
			? FString::Printf(TEXT("Acquired Passive Perk [%s]!"), *TitleStr)
			: FString::Printf(TEXT("习得常驻锦囊【%s】！"), *TitleStr));
	}

	// 一次性即时补给
	const int32 Mag = FMath::Max(1, Def.Magnitude);
	switch (Def.EffectType)
	{
	case EShiftPerkEffectType::NextDayBonusKPI:
		PendingNextDayBonusKPI += Mag;
		return FText::FromString(ShiftLoc::IsEN()
			? FString::Printf(TEXT("[%s] active: tomorrow starts with KPI +%d!"), *TitleStr, Mag)
			: FString::Printf(TEXT("【%s】生效：今日开局自带 KPI+%d！"), *TitleStr, Mag));

	case EShiftPerkEffectType::NextDayKPIAndReduceBlame:
		PendingNextDayBonusKPI += Mag;
		PlayerAttributes.Blame = FMath::Max(0, PlayerAttributes.Blame - Mag);
		return FText::FromString(ShiftLoc::IsEN()
			? FString::Printf(TEXT("[%s] active: self Blame -%d, tomorrow KPI +%d!"), *TitleStr, Mag, Mag)
			: FString::Printf(TEXT("【%s】生效：自身黑锅-%d，开局自带 KPI+%d！"), *TitleStr, Mag, Mag));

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
		return FText::FromString(ShiftLoc::IsEN()
			? FString::Printf(TEXT("[%s] active: all coworkers -%d Pots, self Blame -%d!"), *TitleStr, Mag, Mag)
			: FString::Printf(TEXT("【%s】生效：全员同事消锅-%d，自身黑锅-%d！"), *TitleStr, Mag, Mag));

	case EShiftPerkEffectType::ReducePlayerBlame:
		PlayerAttributes.Blame = FMath::Max(0, PlayerAttributes.Blame - Mag);
		return FText::FromString(ShiftLoc::IsEN()
			? FString::Printf(TEXT("[%s] active: self Blame -%d!"), *TitleStr, Mag)
			: FString::Printf(TEXT("【%s】生效：已消除自身黑锅-%d！"), *TitleStr, Mag));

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
					: ShiftLoc::Str(TEXT("coworker"), TEXT("同事"));
				return FText::FromString(ShiftLoc::IsEN()
					? FString::Printf(TEXT("[%s] active: %s returned to desk!"), *TitleStr, *ColName)
					: FString::Printf(TEXT("【%s】生效：%s 已被劝回工位！"), *TitleStr, *ColName));
			}
		}
		return FText::FromString(ShiftLoc::IsEN()
			? FString::Printf(TEXT("[%s] active!"), *TitleStr)
			: FString::Printf(TEXT("【%s】生效！"), *TitleStr));
	}

	case EShiftPerkEffectType::CancelOvertimeAndBonusKPI:
		bWorkedOvertimeToday = false;
		bFullEnergyRecoverNextMorning = true;
		PendingNextDayBonusKPI += Mag;
		return FText::FromString(ShiftLoc::IsEN()
			? FString::Printf(TEXT("[%s] active: overtime waived, full SAN & tomorrow KPI +%d!"), *TitleStr, Mag)
			: FString::Printf(TEXT("【%s】生效：免除加班精力回满，开局 KPI+%d！"), *TitleStr, Mag));

	case EShiftPerkEffectType::RestoreSecondWindAndBonusKPI:
		bSecondWindAvailable = true;
		PendingNextDayBonusKPI += Mag;
		return FText::FromString(ShiftLoc::IsEN()
			? FString::Printf(TEXT("[%s] active: Second Wind reset & tomorrow KPI +%d!"), *TitleStr, Mag)
			: FString::Printf(TEXT("【%s】生效：濒死锁血已重置，开局 KPI+%d！"), *TitleStr, Mag));

	default:
		return FText::FromString(ShiftLoc::IsEN()
			? FString::Printf(TEXT("[%s] active!"), *TitleStr)
			: FString::Printf(TEXT("【%s】生效！"), *TitleStr));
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

EShiftColleagueDebuffType UShiftGameSubsystem::ResolveDebuffTypeForColleague(EShiftColleagueId ColleagueId) const
{
	if (ActiveDataAsset)
	{
		FShiftColleagueDefinition ColDef;
		if (ActiveDataAsset->GetColleagueDefinition(ColleagueId, ColDef) && ColDef.DebuffType != EShiftColleagueDebuffType::None)
		{
			return ColDef.DebuffType;
		}
	}
	return GetDebuffTypeForColleague(ColleagueId);
}

FText UShiftGameSubsystem::ResolveColleagueDebuffTitle(EShiftColleagueDebuffType DebuffType) const
{
	if (ActiveDataAsset)
	{
		FShiftColleagueDefinition ColDef;
		if (ActiveDataAsset->GetColleagueDefinitionByDebuff(DebuffType, ColDef) && !ColDef.DebuffTitle.IsEmpty())
		{
			return ColDef.DebuffTitle;
		}
	}
	return GetColleagueDebuffTitle(DebuffType);
}

FText UShiftGameSubsystem::ResolveColleagueDebuffShortRule(EShiftColleagueDebuffType DebuffType) const
{
	if (ActiveDataAsset)
	{
		FShiftColleagueDefinition ColDef;
		if (ActiveDataAsset->GetColleagueDefinitionByDebuff(DebuffType, ColDef) && !ColDef.DebuffShortRule.IsEmpty())
		{
			return ColDef.DebuffShortRule;
		}
	}
	return ShiftLoc::Text(TEXT("Pending"), TEXT("待触发"));
}

FText UShiftGameSubsystem::ResolveColleagueDebuffDesc(EShiftColleagueDebuffType DebuffType) const
{
	if (ActiveDataAsset)
	{
		FShiftColleagueDefinition ColDef;
		if (ActiveDataAsset->GetColleagueDefinitionByDebuff(DebuffType, ColDef) && !ColDef.DebuffDesc.IsEmpty())
		{
			return ColDef.DebuffDesc;
		}
	}
	return GetColleagueDebuffDesc(DebuffType);
}

FText UShiftGameSubsystem::ResolveColleagueDebuffCardHint(EShiftColleagueDebuffType DebuffType) const
{
	if (ActiveDataAsset)
	{
		FShiftColleagueDefinition ColDef;
		if (ActiveDataAsset->GetColleagueDefinitionByDebuff(DebuffType, ColDef) && !ColDef.DebuffCardHint.IsEmpty())
		{
			return ColDef.DebuffCardHint;
		}
	}
	return ResolveColleagueDebuffTitle(DebuffType);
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
	case EShiftColleagueDebuffType::Li_DoubleEnergyLoss: return ShiftLoc::Text(TEXT("Leo's Grudge"), TEXT("小李怨念"));
	case EShiftColleagueDebuffType::Zhang_ReduceKPIGain: return ShiftLoc::Text(TEXT("Hank's Slacking"), TEXT("老张摆烂"));
	case EShiftColleagueDebuffType::Chen_ExtraBlameGain: return ShiftLoc::Text(TEXT("Chad's Snitch"), TEXT("陈哥小报告"));
	default:                                             return FText::GetEmpty();
	}
}

FText UShiftGameSubsystem::GetColleagueDebuffDesc(EShiftColleagueDebuffType DebuffType)
{
	switch (DebuffType)
	{
	case EShiftColleagueDebuffType::Li_DoubleEnergyLoss:
		return ShiftLoc::Text(TEXT("Leo's Grudge: Next SAN cost x2"), TEXT("小李怨念：下次精力减少翻倍"));
	case EShiftColleagueDebuffType::Zhang_ReduceKPIGain:
		return ShiftLoc::Text(TEXT("Hank's Slacking: Next KPI gain -1"), TEXT("老张摆烂：下次KPI增加-1"));
	case EShiftColleagueDebuffType::Chen_ExtraBlameGain:
		return ShiftLoc::Text(TEXT("Chad's Snitch: Next Blame +1"), TEXT("陈哥小报告：下次黑锅增加+1"));
	default:
		return FText::GetEmpty();
	}
}

FString UShiftGameSubsystem::GrantColleagueDebuff(EShiftColleagueId ColleagueId)
{
	const EShiftColleagueDebuffType Type = ResolveDebuffTypeForColleague(ColleagueId);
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

	if (ActiveDataAsset)
	{
		FShiftColleagueDefinition ColDef;
		if (ActiveDataAsset->GetColleagueDefinition(ColleagueId, ColDef) && !ColDef.DebuffGrantToast.IsEmpty())
		{
			return ColDef.DebuffGrantToast.ToString();
		}
	}

	const FString Title = ResolveColleagueDebuffTitle(Type).ToString();
	const FString ShortRule = ResolveColleagueDebuffShortRule(Type).ToString();
	return ShiftLoc::IsEN()
		? FString::Printf(TEXT("Added [%s]: %s"), *Title, *ShortRule)
		: FString::Printf(TEXT("附加【%s】：%s"), *Title, *ShortRule);
}

FString UShiftGameSubsystem::ClearColleagueDebuff(EShiftColleagueId ColleagueId)
{
	for (int32 i = 0; i < ActiveColleagueDebuffs.Num(); ++i)
	{
		if (ActiveColleagueDebuffs[i].SourceColleague == ColleagueId)
		{
			const FString Title = ResolveColleagueDebuffTitle(ActiveColleagueDebuffs[i].DebuffType).ToString();
			ActiveColleagueDebuffs.RemoveAt(i);
			return ShiftLoc::IsEN()
				? FString::Printf(TEXT("[%s] smoothed over"), *Title)
				: FString::Printf(TEXT("【%s】已安抚化解"), *Title);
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
	const bool bEnergyZero = (PlayerAttributes.Energy <= 0);
	const bool bNearLimitOrSecondWind = (!bSecondWindAvailable || PlayerAttributes.Blame >= (MaxBlame - 1) || PlayerAttributes.Energy <= 2);

	if (ActiveDataAsset)
	{
		for (const FShiftPlaystyleTitleDefinition& Rule : ActiveDataAsset->GetPlaystyleTitles())
		{
			if (Rule.TitleText.IsEmpty())
			{
				continue;
			}
			if (Rule.OutcomeFilter == EShiftTitleOutcomeFilter::VictoryOnly && !bVictory)
			{
				continue;
			}
			if (Rule.OutcomeFilter == EShiftTitleOutcomeFilter::DefeatOnly && bVictory)
			{
				continue;
			}
			if (Rule.bRequireEnergyZero && !bEnergyZero)
			{
				continue;
			}
			if (Rule.bRequireNearLimitOrSecondWind && !bNearLimitOrSecondWind)
			{
				continue;
			}
			if (Rule.MinTotalKPI >= 0 && RunStats.TotalKPIGained < Rule.MinTotalKPI)
			{
				continue;
			}
			if (Rule.MinShiftCount >= 0 && RunStats.ShiftCount < Rule.MinShiftCount)
			{
				continue;
			}
			if (Rule.MinBlamePassCount >= 0 && RunStats.BlamePassCount < Rule.MinBlamePassCount)
			{
				continue;
			}
			if (Rule.MaxBlamePassCount >= 0 && RunStats.BlamePassCount > Rule.MaxBlamePassCount)
			{
				continue;
			}
			if (Rule.MinSlackCount >= 0 && RunStats.SlackCount < Rule.MinSlackCount)
			{
				continue;
			}
			if (Rule.MinCoverShiftCount >= 0 && RunStats.CoverShiftCount < Rule.MinCoverShiftCount)
			{
				continue;
			}
			if (Rule.MinColleaguesLeft >= 0 && RunStats.ColleaguesLeftCount < Rule.MinColleaguesLeft)
			{
				continue;
			}
			if (Rule.MaxColleaguesLeft >= 0 && RunStats.ColleaguesLeftCount > Rule.MaxColleaguesLeft)
			{
				continue;
			}
			return Rule.TitleText.ToString();
		}
	}

	return bVictory
		? ShiftLoc::Str(TEXT("[Corporate Survivor]"), TEXT("【职场幸存者】"))
		: ShiftLoc::Str(TEXT("[Battle-Hardened Dev]"), TEXT("【职场历练者】"));
}

FString UShiftGameSubsystem::RecordCleanComboAndGrantBonus(int32* OutRewardKind)
{
	++CurrentComboStreak;
	RunStats.MaxComboStreak = FMath::Max(RunStats.MaxComboStreak, CurrentComboStreak);

	// 每日最多发放 1 次 3 连顺风实质奖励（防全程不翻面靠无限连准循环白嫖回血）
	if (CurrentComboStreak > 0 && (CurrentComboStreak % 3 == 0) && DailyComboRewardsGranted < 1)
	{
		++DailyComboRewardsGranted;
		const int32 MaxEnergy = GetEffectiveMaxEnergy();
		int32 RewardKind = 2;
		if (PlayerAttributes.Energy < MaxEnergy)
		{
			PlayerAttributes.Energy = FMath::Min(MaxEnergy, PlayerAttributes.Energy + 1);
			RewardKind = 0;
		}
		else if (PlayerAttributes.Blame > 0)
		{
			PlayerAttributes.Blame = FMath::Max(0, PlayerAttributes.Blame - 1);
			RewardKind = 1;
		}

		LastComboRewardKind = RewardKind;
		if (OutRewardKind)
		{
			*OutRewardKind = RewardKind;
		}
		const FString RewardStr = FormatComboRewardText(CurrentComboStreak, RewardKind);
		LastComboRewardText = FText::FromString(RewardStr);
		++ComboRewardRevision;
		return RewardStr;
	}
	return FString();
}

void UShiftGameSubsystem::ResetComboStreak()
{
	CurrentComboStreak = 0;
	LastComboRewardKind = -1;
	LastComboRewardText = FText::GetEmpty();
}

void UShiftGameSubsystem::AppendWeeklyReportToModal(bool bVictory)
{
	const FString TitleStr = ResolveWeeklyPlaystyleTitle(bVictory);
	const FString ReportBlock = ShiftLoc::IsEN()
		? FString::Printf(
			TEXT("[Weekly Career Checkup]\nTotal KPI %d (incl. overflow) | Shifts %d | Blame Passed %d\nSlack %d | Max Streak %d | Coworkers Left %d | Cover Shifts %d\nCareer Diagnosis: %s"),
			RunStats.TotalKPIGained,
			RunStats.ShiftCount,
			RunStats.BlamePassCount,
			RunStats.SlackCount,
			RunStats.MaxComboStreak,
			RunStats.ColleaguesLeftCount,
			RunStats.CoverShiftCount,
			*TitleStr)
		: FString::Printf(
			TEXT("【本周职场体检单】\n累计KPI %d（含溢出） | 变脸 %d次 | 甩锅 %d次\n摸鱼 %d次 | 最高连准 %d连 | 同事离场 %d人 | 顶班 %d人次\n职场诊断称号：%s"),
			RunStats.TotalKPIGained,
			RunStats.ShiftCount,
			RunStats.BlamePassCount,
			RunStats.SlackCount,
			RunStats.MaxComboStreak,
			RunStats.ColleaguesLeftCount,
			RunStats.CoverShiftCount,
			*TitleStr);
	ModalData.BodyText.Add(FText::FromString(ReportBlock));

	// [V5.2] 填充精简 2x3 像素图标战报结构化数据（告别纯白文字墙）
	ModalData.bHasStructuredEndingReport = true;
	if (bVictory)
	{
		ModalData.EndingVerdictLine = ShiftLoc::Text(
			TEXT("With two-faced spin and surgical blame-shifting, you survived to Friday 18:30!"),
			TEXT("靠两面话术与科学分锅，周五 18:30 准点平安渡劫！"));
	}
	else if (ModalData.ModalType == EShiftModalType::GameOver_Overwork)
	{
		ModalData.EndingVerdictLine = ShiftLoc::Text(
			TEXT("Burned out right at your keyboard -- remember to slack off next time to stay alive."),
			TEXT("精力彻底透支倒在工位，下回记得摸鱼保命。"));
	}
	else
	{
		ModalData.EndingVerdictLine = ShiftLoc::Text(
			TEXT("Your Blame tray overflowed -- HR Brenda had your box packed before standup."),
			TEXT("自身黑锅已经堆满，HR 连夜请你收拾工位。"));
	}

	FString CleanCareerTitle = TitleStr;
	CleanCareerTitle.TrimStartAndEndInline();
	if ((CleanCareerTitle.StartsWith(TEXT("【")) && CleanCareerTitle.EndsWith(TEXT("】")) && CleanCareerTitle.Len() >= 2) ||
		(CleanCareerTitle.StartsWith(TEXT("[")) && CleanCareerTitle.EndsWith(TEXT("]")) && CleanCareerTitle.Len() >= 2))
	{
		CleanCareerTitle = CleanCareerTitle.Mid(1, CleanCareerTitle.Len() - 2);
	}
	ModalData.EndingCareerTitle = FText::FromString(CleanCareerTitle);

	auto AddHighlightChip = [this](EShiftPerkIconType Icon, const FString& Label, EShiftSummaryTone Tone)
	{
		FShiftSummaryChip Chip;
		Chip.Label = FText::FromString(Label);
		Chip.Tone = Tone;
		ModalData.EndingHighlightChips.Add(MoveTemp(Chip));
		ModalData.EndingHighlightIcons.Add(static_cast<uint8>(Icon));
	};
	if (RunStats.CoverShiftCount > 0)
	{
		AddHighlightChip(
			EShiftPerkIconType::TargetCrosshair,
			ShiftLoc::IsEN() ? FString::Printf(TEXT("Cover x%d"), RunStats.CoverShiftCount) : FString::Printf(TEXT("顶班 %d次"), RunStats.CoverShiftCount),
			EShiftSummaryTone::Positive);
	}
	if (RunStats.ColleaguesLeftCount > 0)
	{
		AddHighlightChip(
			EShiftPerkIconType::BoomWarn,
			ShiftLoc::IsEN() ? FString::Printf(TEXT("Quit x%d"), RunStats.ColleaguesLeftCount) : FString::Printf(TEXT("离场 %d人"), RunStats.ColleaguesLeftCount),
			EShiftSummaryTone::Danger);
	}
	else if (bVictory)
	{
		AddHighlightChip(
			EShiftPerkIconType::TargetCrosshair,
			ShiftLoc::Str(TEXT("Full Squad"), TEXT("全员在岗")),
			EShiftSummaryTone::Positive);
	}

	auto AddStatTile = [this](EShiftPerkIconType Icon, const FString& ValueStr, const FString& LabelStr, EShiftSummaryTone Tone)
	{
		ModalData.EndingStatIcons.Add(static_cast<uint8>(Icon));
		ModalData.EndingStatValues.Add(FText::FromString(ValueStr));
		ModalData.EndingStatLabels.Add(FText::FromString(LabelStr));
		ModalData.EndingStatTones.Add(Tone);
	};

	const FString DaySurviveVal = bVictory
		? ShiftLoc::Str(TEXT("5/5 Days"), TEXT("全勤 5天"))
		: (ShiftLoc::IsEN()
			? FString::Printf(TEXT("Day %d · %s"), DayIndex + 1, *GetDayNameText().ToString())
			: FString::Printf(TEXT("第%d天·%s"), DayIndex + 1, *GetDayNameText().ToString()));
	AddStatTile(EShiftPerkIconType::ClockOut,   DaySurviveVal, ShiftLoc::Str(TEXT("Days Survived"), TEXT("坚持天数")), bVictory ? EShiftSummaryTone::Positive : EShiftSummaryTone::Warning);
	AddStatTile(EShiftPerkIconType::KPI,        FString::Printf(TEXT("%d"), RunStats.TotalKPIGained), ShiftLoc::Str(TEXT("Total KPI"), TEXT("累计KPI")), EShiftSummaryTone::Positive);
	AddStatTile(EShiftPerkIconType::San,        ShiftLoc::IsEN() ? FString::Printf(TEXT("%dx"), RunStats.MaxComboStreak) : FString::Printf(TEXT("%d连"), RunStats.MaxComboStreak), ShiftLoc::Str(TEXT("Max Streak"), TEXT("最高连准")), RunStats.MaxComboStreak >= 3 ? EShiftSummaryTone::Positive : EShiftSummaryTone::Neutral);
	AddStatTile(EShiftPerkIconType::ShiftArrow, ShiftLoc::IsEN() ? FString::Printf(TEXT("%d"), RunStats.ShiftCount) : FString::Printf(TEXT("%d次"), RunStats.ShiftCount), ShiftLoc::Str(TEXT("Shift Faces"), TEXT("当场变脸")), EShiftSummaryTone::Warning);
	AddStatTile(EShiftPerkIconType::Blame,      ShiftLoc::IsEN() ? FString::Printf(TEXT("%d"), RunStats.BlamePassCount) : FString::Printf(TEXT("%d次"), RunStats.BlamePassCount), ShiftLoc::Str(TEXT("Blame Shifted"), TEXT("成功甩锅")), RunStats.BlamePassCount > 0 ? EShiftSummaryTone::Danger : EShiftSummaryTone::Neutral);
	AddStatTile(EShiftPerkIconType::Slacking,   ShiftLoc::IsEN() ? FString::Printf(TEXT("%d"), RunStats.SlackCount) : FString::Printf(TEXT("%d次"), RunStats.SlackCount), ShiftLoc::Str(TEXT("Paid Slacks"), TEXT("带薪摸鱼")), EShiftSummaryTone::Neutral);
}

FString UShiftGameSubsystem::GetCardTitleOrFallback(FName CardId, const TCHAR* EnFallback, const TCHAR* ZhFallback) const
{
	if (ActiveDataAsset && !CardId.IsNone())
	{
		FShiftCardDefinition CardDef;
		if (ActiveDataAsset->GetCardDefinition(CardId, CardDef) && !CardDef.CardTitle.IsEmpty())
		{
			return CardDef.CardTitle.ToString();
		}
	}
	return ShiftLoc::Str(EnFallback, ZhFallback);
}

FString UShiftGameSubsystem::GetPerkTitleOrFallback(FName PerkId, const TCHAR* EnFallback, const TCHAR* ZhFallback) const
{
	if (ActiveDataAsset && !PerkId.IsNone())
	{
		FShiftPerkDefinition PerkDef;
		if (ActiveDataAsset->GetPerkDefinition(PerkId, PerkDef) && !PerkDef.Title.IsEmpty())
		{
			return PerkDef.Title.ToString();
		}
	}
	return ShiftLoc::Str(EnFallback, ZhFallback);
}

FString UShiftGameSubsystem::GetPerkTitleByEffectOrFallback(EShiftPerkEffectType EffectType, const TCHAR* EnFallback, const TCHAR* ZhFallback) const
{
	if (ActiveDataAsset && EffectType != EShiftPerkEffectType::None)
	{
		for (const FShiftPerkDefinition& Def : ActiveDataAsset->Perks)
		{
			if (Def.EffectType == EffectType && !Def.Title.IsEmpty())
			{
				return Def.Title.ToString();
			}
		}
	}
	return ShiftLoc::Str(EnFallback, ZhFallback);
}

FString UShiftGameSubsystem::FormatCausalNoteRecord(const FShiftCausalNoteRecord& Rec) const
{
	switch (Rec.Kind)
	{
	case EShiftCausalNoteKind::WildcardMismatch:
	{
		const FString PerkName = GetPerkTitleOrFallback(Rec.PerkId, TEXT("Universal Script"), TEXT("万能话术模板"));
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("[%s] forced alignment -- treated as On-Topic!"), *PerkName)
			: FString::Printf(TEXT("【%s】强行拉齐颗粒度，按切题生效！"), *PerkName);
	}
	case EShiftCausalNoteKind::GrantDebuff:
	{
		if (ActiveDataAsset)
		{
			FShiftColleagueDefinition ColDef;
			if (ActiveDataAsset->GetColleagueDefinition(Rec.ColleagueId, ColDef) && !ColDef.DebuffGrantToast.IsEmpty())
			{
				return ColDef.DebuffGrantToast.ToString();
			}
		}
		const EShiftColleagueDebuffType DebuffType = ResolveDebuffTypeForColleague(Rec.ColleagueId);
		const FString Title = ResolveColleagueDebuffTitle(DebuffType).ToString();
		const FString ShortRule = ResolveColleagueDebuffShortRule(DebuffType).ToString();
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("Added [%s]: %s"), *Title, *ShortRule)
			: FString::Printf(TEXT("附加【%s】：%s"), *Title, *ShortRule);
	}
	case EShiftCausalNoteKind::ClearDebuff:
	{
		const EShiftColleagueDebuffType DebuffType = ResolveDebuffTypeForColleague(Rec.ColleagueId);
		const FString Title = ResolveColleagueDebuffTitle(DebuffType).ToString();
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("[%s] smoothed over"), *Title)
			: FString::Printf(TEXT("【%s】已安抚化解"), *Title);
	}
	case EShiftCausalNoteKind::SlackShield:
	{
		const FString PerkName = GetPerkTitleOrFallback(Rec.PerkId, TEXT("Privacy Screen"), TEXT("防窥屏贴膜"));
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("[%s] blocked slack Blame"), *PerkName)
			: FString::Printf(TEXT("【%s】免除摸鱼黑锅"), *PerkName);
	}
	case EShiftCausalNoteKind::SlackExtraBlame:
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("[Crunch Slack] Blame +%d"), Rec.IntA)
			: FString::Printf(TEXT("【高压冲刺摸鱼】黑锅+%d"), Rec.IntA);

	case EShiftCausalNoteKind::BackfireExtra:
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("[High-Pressure Escalation] Backfire (%s)"), *ShiftSubsystemInternal::FormatAttrDelta(Rec.Attr))
			: FString::Printf(TEXT("【高压追责】反噬加码(%s)"), *ShiftSubsystemInternal::FormatAttrDelta(Rec.Attr));

	case EShiftCausalNoteKind::FreeBackShiftDefuse:
	{
		const FString PerkName = GetPerkTitleByEffectOrFallback(
			EShiftPerkEffectType::FreeBackShiftDefuse,
			TEXT("Good Cop Bad Cop"),
			TEXT("打一巴掌给颗糖"));
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("[%s] free defuse (0 SAN)"), *PerkName)
			: FString::Printf(TEXT("【%s】拆弹免耗精力"), *PerkName);
	}
	case EShiftCausalNoteKind::ShiftBonusKPI:
	{
		const FString PerkName = GetPerkTitleOrFallback(Rec.PerkId, TEXT("Method Acting"), TEXT("影帝的自我修养"));
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("[%s] KPI+%d"), *PerkName, Rec.IntA)
			: FString::Printf(TEXT("【%s】KPI+%d"), *PerkName, Rec.IntA);
	}
	case EShiftCausalNoteKind::KeepBonusEnergy:
	{
		const FString PerkName = GetPerkTitleOrFallback(Rec.PerkId, TEXT("Good Kid Dividend"), TEXT("老实人红利"));
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("[%s] SAN+%d"), *PerkName, Rec.IntA)
			: FString::Printf(TEXT("【%s】精力+%d"), *PerkName, Rec.IntA);
	}
	case EShiftCausalNoteKind::DebuffLi:
	{
		const FString Title = ResolveColleagueDebuffTitle(EShiftColleagueDebuffType::Li_DoubleEnergyLoss).ToString();
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("[%s] SAN cost x2 (%d->%d)"), *Title, Rec.IntA, Rec.IntB)
			: FString::Printf(TEXT("【%s】耗精翻倍(%d->%d)"), *Title, Rec.IntA, Rec.IntB);
	}
	case EShiftCausalNoteKind::DebuffZhang:
	{
		const FString Title = ResolveColleagueDebuffTitle(EShiftColleagueDebuffType::Zhang_ReduceKPIGain).ToString();
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("[%s] KPI gain -1 (+%d->+%d)"), *Title, Rec.IntA, Rec.IntB)
			: FString::Printf(TEXT("【%s】得KPI-1(+%d->+%d)"), *Title, Rec.IntA, Rec.IntB);
	}
	case EShiftCausalNoteKind::DebuffChen:
	{
		const FString Title = ResolveColleagueDebuffTitle(EShiftColleagueDebuffType::Chen_ExtraBlameGain).ToString();
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("[%s] Blame +1 (+%d->+%d)"), *Title, Rec.IntA, Rec.IntB)
			: FString::Printf(TEXT("【%s】背锅加码(+%d->+%d)"), *Title, Rec.IntA, Rec.IntB);
	}
	case EShiftCausalNoteKind::BlameShield:
	{
		const FString PerkName = GetPerkTitleOrFallback(Rec.PerkId, TEXT("Teflon Skin Primer"), TEXT("厚黑锅底漆"));
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("[%s] blocked Blame -%d"), *PerkName, Rec.IntA)
			: FString::Printf(TEXT("【%s】抵消黑锅-%d"), *PerkName, Rec.IntA);
	}
	case EShiftCausalNoteKind::KPIOverflowBlame:
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("[KPI Overflow] Self Blame -%d"), Rec.IntA)
			: FString::Printf(TEXT("【KPI溢出】转化自身黑锅-%d"), Rec.IntA);

	case EShiftCausalNoteKind::KPIOverflowCarry:
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("[KPI Overflow] Next Day KPI +%d"), Rec.IntA)
			: FString::Printf(TEXT("【KPI溢出】结转明日KPI+%d"), Rec.IntA);

	case EShiftCausalNoteKind::ComboBonus:
		return FormatComboRewardText(Rec.IntA, Rec.IntB);

	case EShiftCausalNoteKind::SoftTargetInertia:
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("[Pushover Inertia] %d straight Polite plays -- sudden Shift cost (%s)"), Rec.IntA, *ShiftSubsystemInternal::FormatAttrDelta(Rec.Attr))
			: FString::Printf(TEXT("【软柿子惯性】连续%d次只打正面，临时变脸额外(%s)"), Rec.IntA, *ShiftSubsystemInternal::FormatAttrDelta(Rec.Attr));

	default:
		return FString();
	}
}

void UShiftGameSubsystem::RebuildCausalNoteStrings(const TArray<FShiftCausalNoteRecord>& Records, TArray<FString>& OutStrings) const
{
	OutStrings.Reset();
	OutStrings.Reserve(Records.Num());
	for (const FShiftCausalNoteRecord& Rec : Records)
	{
		const FString Str = FormatCausalNoteRecord(Rec);
		if (!Str.IsEmpty())
		{
			OutStrings.Add(Str);
		}
	}
}

FText UShiftGameSubsystem::BuildResolvedResultBanner(bool bIsShift, const FShiftReplyChoice& Choice, const TArray<FString>& NoteStrings) const
{
	FString SummaryStr = Choice.ResultSummary.ToString().TrimStartAndEnd();
	if (SummaryStr.IsEmpty())
	{
		SummaryStr = ShiftSubsystemInternal::FormatAttrDelta(Choice.ChoiceAttribute);
	}
	if (!NoteStrings.IsEmpty())
	{
		SummaryStr += ShiftLoc::Pick(TEXT(" | "), TEXT(" ｜ ")) + FString::Join(NoteStrings, ShiftLoc::Pick(TEXT(", "), TEXT("、")));
	}
	return FText::FromString(bIsShift
		? (ShiftLoc::IsEN() ? FString::Printf(TEXT("SHIFT FACE! %s"), *SummaryStr) : FString::Printf(TEXT("当场变脸！%s"), *SummaryStr))
		: SummaryStr);
}

FString UShiftGameSubsystem::FormatComboRewardText(int32 Streak, int32 RewardKind) const
{
	if (ShiftLoc::IsEN())
	{
		switch (RewardKind)
		{
		case 0:  return FString::Printf(TEXT("%dx Flow Streak! SAN +1"), Streak);
		case 1:  return FString::Printf(TEXT("%dx Flow Streak! Blame -1"), Streak);
		default: return FString::Printf(TEXT("%dx Flow Streak! Peak Focus"), Streak);
		}
	}
	switch (RewardKind)
	{
	case 0:  return FString::Printf(TEXT("%d连顺风！精力+1"), Streak);
	case 1:  return FString::Printf(TEXT("%d连顺风！黑锅-1"), Streak);
	default: return FString::Printf(TEXT("%d连顺风！满态稳如神"), Streak);
	}
}

FString UShiftGameSubsystem::FormatTutorialNudgeText(EShiftTutorialNudgeKind Kind) const
{
	const FString Card01Title = GetCardTitleOrFallback(FName(TEXT("card_01")), TEXT("Debug Prod Outage"), TEXT("排查线上故障"));
	const FString Card02Title = GetCardTitleOrFallback(FName(TEXT("card_02")), TEXT("Spec Mismatch Fix"), TEXT("需求理解偏差"));
	const FString Card05Title = GetCardTitleOrFallback(FName(TEXT("card_05")), TEXT("Core Tech Refactor"), TEXT("底层架构赋能"));
	const FString Card11Title = GetCardTitleOrFallback(FName(TEXT("card_11")), TEXT("HR Compliance Form"), TEXT("应对人事抽查"));

	const FString BossName = ShiftLoc::Str(TEXT("Director Vance"), TEXT("王总监"));
	const FString ChenName = ShiftLoc::Str(TEXT("Chad"), TEXT("陈哥"));
	const FString ActiveSpeaker = CurrentEvent.SpeakerName.IsEmpty() ? BossName : CurrentEvent.SpeakerName.ToString();
	const FString ActiveResponder = ActiveInteraction.CurrentBranch.ResponderName.IsEmpty() ? ChenName : ActiveInteraction.CurrentBranch.ResponderName.ToString();

	switch (Kind)
	{
	case EShiftTutorialNudgeKind::P1_ToggleGlobal:
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("Save the fancy flips for later! Drag POLITE [%s] up to %s first."), *Card01Title, *BossName)
			: FString::Printf(TEXT("全栈大佬先别急着花活！先把正面的【%s】拖上去交给%s~"), *Card01Title, *BossName);

	case EShiftTutorialNudgeKind::P2_ToggleGlobal:
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("Don't flip back! Stay SHADY and drag [%s] up to pass the blame to %s!"), *Card02Title, *ChenName)
			: FString::Printf(TEXT("别又翻回去了！保持腹黑背面，把【%s】拖上去甩给%s！"), *Card02Title, *ChenName);

	case EShiftTutorialNudgeKind::P3_ToggleGlobal:
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("Hold the flip! Drag the glowing [%s] up first for a risk-free taste of Off-Topic!"), *Card05Title)
			: FString::Printf(TEXT("先别急着翻面！直接把亮起的【%s】拖上去，无损体验一次答非所问~"), *Card05Title);

	case EShiftTutorialNudgeKind::P3_RightClickGlobal:
		return ShiftLoc::Str(
			TEXT("Try [Right-Click] on the glowing card here! Flipping a single card to compare sides is way cleaner."),
			TEXT("这一步先试试用【鼠标右键】单独点一下亮起的手牌，单张翻开对比正反收益更灵活！"));

	case EShiftTutorialNudgeKind::P1_FlipSingle:
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("Stick to the script on ticket #1! Drag POLITE [%s] up into the chat window."), *Card01Title)
			: FString::Printf(TEXT("第一单先老实走流程，直接把正面的【%s】拖进上方职聊区吧~"), *Card01Title);

	case EShiftTutorialNudgeKind::P2_FlipSingleNeedShift:
		return ShiftLoc::Str(
			TEXT("Press [SHIFT] or click the glowing SHIFT keycap to flip your whole hand at once!"),
			TEXT("按键盘 [SHIFT] 或点上方亮起的 SHIFT 键帽，整手一起翻面更顺手！"));

	case EShiftTutorialNudgeKind::P2_FlipSingleStayDark:
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("Keep it SHADY! Drag the glowing [%s] onto %s's bubble!"), *Card02Title, *ChenName)
			: FString::Printf(TEXT("保持背面甩锅姿态，把亮起的【%s】拖给%s试试！"), *Card02Title, *ChenName);

	case EShiftTutorialNudgeKind::P3_FlipSingleNeedMismatch:
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("Drag the glowing [%s] up first for a free Off-Topic demo -- single-card flip is next!"), *Card05Title)
			: FString::Printf(TEXT("先直接把亮起的【%s】拖上去无损体验一次答非所问，下一步马上教你右键单翻~"), *Card05Title);

	case EShiftTutorialNudgeKind::P1_PlayWrongCard:
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("Step 1: drag the glowing POLITE [%s] up to handle %s's deploy request."), *Card01Title, *BossName)
			: FString::Printf(TEXT("这一步先演示把亮起的【%s】（正面）拖上去应对%s的发版任务~"), *Card01Title, *BossName);

	case EShiftTutorialNudgeKind::P2_PlayNeedFlipDark:
		return ShiftLoc::Str(
			TEXT("Don't eat the blame yet! Hit [SHIFT] or click the glowing SHIFT keycap to flip SHADY first!"),
			TEXT("先别急着老实接锅！按 [SHIFT] 或点亮起的 SHIFT 键帽，把牌翻到腹黑背面再出！"));

	case EShiftTutorialNudgeKind::P2_PlayWrongCard:
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("Drag the glowing SHADY [%s] up to bounce the scope creep blame onto %s!"), *Card02Title, *ChenName)
			: FString::Printf(TEXT("把亮起的背面【%s】拖上去，把需求变更锅甩回给%s试试！"), *Card02Title, *ChenName);

	case EShiftTutorialNudgeKind::P3_PlayNeedMismatch:
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("Drag the glowing [%s] (PUSH card) up on purpose to test Off-Topic -- Monday is 100%% penalty-free!"), *Card05Title)
			: FString::Printf(TEXT("先故意拖一次亮起的【%s】（推进牌）体验一下「答非所问」，周一完全无损放心试！"), *Card05Title);

	case EShiftTutorialNudgeKind::P3_PlayNeedRightClick:
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("Wait before playing! [Right-Click] the glowing [%s] first to inspect both sides."), *Card11Title)
			: FString::Printf(TEXT("先别急着拖出牌！用【鼠标右键】点一下亮起的【%s】，体验单张翻面对比正反收益~"), *Card11Title);

	case EShiftTutorialNudgeKind::SlackBlocked:
		return ShiftLoc::Str(
			TEXT("Orientation isn't over yet -- no slacking off early! Slack training comes right up."),
			TEXT("入职培新还没结业呢，先别急着摸鱼溜号呀！等会儿我会专门教你摸鱼大法~"));

	case EShiftTutorialNudgeKind::P1_ReplyNeedShift:
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("Careful -- %s is about to put your name on the incident report! Hit [SHIFT] to show the gateway logs!"), *ActiveSpeaker)
			: TEXT("看王总这语气是准备把改进责任人填你名字了，快按 [SHIFT] 把日志根因摆出来！");

	case EShiftTutorialNudgeKind::P2_ReplyNeedShift:
		return ShiftLoc::IsEN()
			? FString::Printf(TEXT("%s has a call recording ready to pull in the Director! Hit [SHIFT] to smooth things over!"), *ActiveResponder)
			: TEXT("陈哥手里有会议录音正要拉总监核对呢，快按 [SHIFT] 给个台阶把事圆过去！");

	default:
		return FString();
	}
}

FText UShiftGameSubsystem::BuildDayLabelText(int32 InDayIndex) const
{
	if (ShiftLoc::IsEN())
	{
		static const TCHAR* DayNamesEN[] = {
			TEXT("MON"), TEXT("TUE"), TEXT("WED"), TEXT("THU"), TEXT("FRI"), TEXT("SAT"), TEXT("SUN")
		};
		if (InDayIndex >= 0 && InDayIndex < UE_ARRAY_COUNT(DayNamesEN))
		{
			return FText::FromString(DayNamesEN[InDayIndex]);
		}
		return FText::Format(FText::FromString(TEXT("Day {0}")), FText::AsNumber(InDayIndex + 1));
	}

	static const TCHAR* DayNamesZH[] = {
		TEXT("周一"), TEXT("周二"), TEXT("周三"), TEXT("周四"), TEXT("周五"), TEXT("周六"), TEXT("周日")
	};
	if (InDayIndex >= 0 && InDayIndex < UE_ARRAY_COUNT(DayNamesZH))
	{
		return FText::FromString(DayNamesZH[InDayIndex]);
	}
	return FText::Format(FText::FromString(TEXT("第 {0} 天")), FText::AsNumber(InDayIndex + 1));
}

FText UShiftGameSubsystem::BuildMismatchHintText(EShiftEventType EventType) const
{
	switch (EventType)
	{
	case EShiftEventType::TypeA:
		return ShiftLoc::Text(
			TEXT("We're talking release schedule and milestones right now -- answer how you're hitting the deadline!"),
			TEXT("咱们现在对的是核心版本推进排期，先别扯别的，正面回我进度怎么保！"));
	case EShiftEventType::TypeB:
		return ShiftLoc::Text(
			TEXT("Prod is on fire right now! Why are you talking about something else? Give me a fix!"),
			TEXT("现在线上故障还在告警呢，说这些不沾边的干嘛？先拿止损修复方案出来！"));
	case EShiftEventType::TypeC:
	default:
		return ShiftLoc::Text(
			TEXT("This is about HR attendance and team ops, not sprint deliverables! Stay on topic!"),
			TEXT("这会儿跟你核对的是人事考勤和部门协作事项，扯业务排期干嘛？先回我这事！"));
	}
}

FText UShiftGameSubsystem::BuildMismatchGraceEchoText() const
{
	if (DayIndex == 0)
	{
		return ShiftLoc::Text(
			TEXT("Monday grace return: match the event tag or play an ANY card!"),
			TEXT("周一答偏无损退回：看准事件分类或换通用牌再出！"));
	}
	return ShiftLoc::Text(
		TEXT("First-mistake grace: card returned safely -- read the subtext and try again!"),
		TEXT("首错容错：卡牌无损退回，读准对方潜台词再出牌！"));
}

FText UShiftGameSubsystem::BuildMorningBriefEchoText(
	int32 InDayIndex,
	int32 NewDayKPITarget,
	int32 ActualMorningBlameAdded,
	int32 MorningBlameRequested,
	int32 ColleagueDecay) const
{
	const FString DayLabel = BuildDayLabelText(InDayIndex).ToString();
	TArray<FString> MorningNotes;
	if (ShiftLoc::IsEN())
	{
		MorningNotes.Add(FString::Printf(TEXT("KPI Goal %d"), NewDayKPITarget));
		if (InDayIndex == 1)
		{
			MorningNotes.Add(TEXT("Cheat tags removed -- read chat carefully"));
		}
		if (ActualMorningBlameAdded > 0)
		{
			MorningNotes.Add(FString::Printf(TEXT("Standup Blame +%d"), ActualMorningBlameAdded));
		}
		else if (MorningBlameRequested > 0)
		{
			MorningNotes.Add(TEXT("Blame at critical warning"));
		}
		if (ColleagueDecay == 0)
		{
			MorningNotes.Add(TEXT("Pre-launch crunch -- coworker pots won't decay"));
		}
		return FText::FromString(FString::Printf(
			TEXT("%s Kickoff: %s"),
			*DayLabel,
			*FString::Join(MorningNotes, TEXT(", "))));
	}

	MorningNotes.Add(FString::Printf(TEXT("今日KPI目标%d"), NewDayKPITarget));
	if (InDayIndex == 1)
	{
		MorningNotes.Add(TEXT("分类小条已撤，注意看清群消息再回话"));
	}
	if (ActualMorningBlameAdded > 0)
	{
		MorningNotes.Add(FString::Printf(TEXT("早会高压遗留黑锅+%d"), ActualMorningBlameAdded));
	}
	else if (MorningBlameRequested > 0)
	{
		MorningNotes.Add(TEXT("黑锅已达临界警告"));
	}
	if (ColleagueDecay == 0)
	{
		MorningNotes.Add(TEXT("发版前夜同事怨气未消"));
	}
	return FText::FromString(FString::Printf(
		TEXT("%s开工：%s"),
		*DayLabel,
		*FString::Join(MorningNotes, TEXT("，"))));
}

void UShiftGameSubsystem::BuildEndOfDaySummaryLinesAndRows(
	const FShiftDaySummarySnapshot& Snap,
	TArray<FText>& OutSummaryLines,
	TArray<FShiftDaySummaryRow>& OutStructuredRows,
	FText& OutPlayerBadge,
	EShiftSummaryTone& OutPlayerTone,
	TMap<EShiftColleagueId, FString>& OutActiveBonusBadges) const
{
	OutSummaryLines.Reset();
	OutStructuredRows.Reset();
	OutActiveBonusBadges.Reset();

	auto MakeChip = [](const FString& InLabel, EShiftSummaryTone InTone) -> FShiftSummaryChip
	{
		FShiftSummaryChip Chip;
		Chip.Label = FText::FromString(InLabel);
		Chip.Tone = InTone;
		return Chip;
	};

	auto AppendAttrChips = [&MakeChip](TArray<FShiftSummaryChip>& OutChips, const FShiftStateAttribute& Attr)
	{
		if (Attr.KPI != 0)
		{
			OutChips.Add(MakeChip(
				FString::Printf(TEXT("KPI %+d"), Attr.KPI),
				Attr.KPI > 0 ? EShiftSummaryTone::Positive : EShiftSummaryTone::Danger));
		}
		if (Attr.Energy != 0)
		{
			OutChips.Add(MakeChip(
				FString::Printf(TEXT("%s %+d"), ShiftLoc::Pick(TEXT("SAN"), TEXT("精力")), Attr.Energy),
				Attr.Energy > 0 ? EShiftSummaryTone::Positive : EShiftSummaryTone::Danger));
		}
		if (Attr.Blame != 0)
		{
			OutChips.Add(MakeChip(
				FString::Printf(TEXT("%s %+d"), ShiftLoc::Pick(TEXT("Blame"), TEXT("黑锅")), Attr.Blame),
				Attr.Blame < 0 ? EShiftSummaryTone::Positive : EShiftSummaryTone::Danger));
		}
	};

	auto GetColleagueDefOrFallbackName = [this](EShiftColleagueId ColId, FShiftColleagueDefinition& OutDef) -> FString
	{
		if (ActiveDataAsset && ActiveDataAsset->GetColleagueDefinition(ColId, OutDef))
		{
			return OutDef.ShortName.ToString();
		}
		switch (ColId)
		{
		case EShiftColleagueId::Li:    return ShiftLoc::Str(TEXT("Leo"), TEXT("小李"));
		case EShiftColleagueId::Zhang: return ShiftLoc::Str(TEXT("Hank"), TEXT("老张"));
		case EShiftColleagueId::Chen:  return ShiftLoc::Str(TEXT("Chad"), TEXT("陈哥"));
		default:                       return ShiftLoc::Str(TEXT("Coworker"), TEXT("同事"));
		}
	};

	// 1. KPI 达标考核
	if (!Snap.bKPIMet)
	{
		if (Snap.LowKPIShieldId != EShiftColleagueId::None)
		{
			FShiftColleagueDefinition LowDef;
			const FString ShortName = GetColleagueDefOrFallbackName(Snap.LowKPIShieldId, LowDef);
			OutPlayerBadge = ShiftLoc::Text(TEXT("COVERED"), TEXT("顶班免加班"));
			OutPlayerTone = EShiftSummaryTone::Positive;

			OutSummaryLines.Add(
				!LowDef.CoverShiftDesc.IsEmpty()
					? LowDef.CoverShiftDesc
					: FText::Format(
						ShiftLoc::Text(
							TEXT("{0} covered your shift -- overtime waived and full SAN restored tomorrow!"),
							TEXT("{0} 留下来帮你顶班，免除了未满 KPI 的强制加班与追责，明早精力照常回满！")),
						FText::FromString(ShortName)));

			FShiftDaySummaryRow Row;
			Row.Title = FText::FromString(ShiftLoc::IsEN()
				? FString::Printf(TEXT("Today KPI %d/%d · Covered by %s"), PlayerAttributes.KPI, Snap.DailyKPITarget, *ShortName)
				: FString::Printf(TEXT("今日绩效 %d/%d · %s顶班兜底"), PlayerAttributes.KPI, Snap.DailyKPITarget, *ShortName));
			Row.RowTone = EShiftSummaryTone::Positive;
			Row.Chips.Add(MakeChip(ShiftLoc::Str(TEXT("No Overtime"), TEXT("免加班")), EShiftSummaryTone::Positive));
			if (!Snap.bIsLastWorkDay)
			{
				Row.Chips.Add(MakeChip(
					ShiftLoc::IsEN()
						? FString::Printf(TEXT("Full SAN %d/%d"), Snap.EffectiveMaxEnergy, Snap.EffectiveMaxEnergy)
						: FString::Printf(TEXT("明早满精 %d/%d"), Snap.EffectiveMaxEnergy, Snap.EffectiveMaxEnergy),
					EShiftSummaryTone::Positive));
			}
			OutStructuredRows.Add(MoveTemp(Row));
		}
		else
		{
			OutPlayerBadge = ShiftLoc::Text(TEXT("OVERTIME"), TEXT("强制加班"));
			OutPlayerTone = EShiftSummaryTone::Danger;

			if (Snap.bIsLastWorkDay)
			{
				if (ShiftLoc::IsEN())
				{
					const FString LastSuffix = Snap.AppliedOvertimePunish.IsZero()
						? FString(TEXT("barely scraped by"))
						: FString::Printf(TEXT("Director raged: %s"), *ShiftSubsystemInternal::FormatAttrDelta(Snap.AppliedOvertimePunish));
					OutSummaryLines.Add(FText::FromString(FString::Printf(
						TEXT("Final deploy KPI missed (%d/%d), %s!"),
						PlayerAttributes.KPI, Snap.DailyKPITarget, *LastSuffix)));
				}
				else
				{
					const FString LastSuffix = Snap.AppliedOvertimePunish.IsZero()
						? FString(TEXT("惊险卡点交差"))
						: FString::Printf(TEXT("老板震怒追责：%s"), *ShiftSubsystemInternal::FormatAttrDelta(Snap.AppliedOvertimePunish));
					OutSummaryLines.Add(FText::FromString(FString::Printf(
						TEXT("今日终极发版 KPI 未达标（%d/%d），%s！"),
						PlayerAttributes.KPI, Snap.DailyKPITarget, *LastSuffix)));
				}
			}
			else
			{
				const int32 ActualRec = FMath::Max(1, Snap.NextDayBaseEnergyRec - Snap.TodayOTEnergyPenalty);
				const int32 ProjectedEnergy = FMath::Min(Snap.EffectiveMaxEnergy, Snap.PreEndOfDayEnergy + ActualRec);
				if (ShiftLoc::IsEN())
				{
					const FString PunishSuffix = Snap.AppliedOvertimePunish.IsZero()
						? FString()
						: FString::Printf(TEXT(" with Director penalty (%s)"), *ShiftSubsystemInternal::FormatAttrDelta(Snap.AppliedOvertimePunish));
					OutSummaryLines.Add(FText::FromString(FString::Printf(
						TEXT("Today's KPI missed (%d/%d) -- forced overtime%s: SAN +%d tomorrow (%d/%d est.)."),
						PlayerAttributes.KPI, Snap.DailyKPITarget, *PunishSuffix, ActualRec, ProjectedEnergy, Snap.EffectiveMaxEnergy)));
				}
				else
				{
					const FString PunishSuffix = Snap.AppliedOvertimePunish.IsZero()
						? FString()
						: FString::Printf(TEXT("并遭老板追责（%s）"), *ShiftSubsystemInternal::FormatAttrDelta(Snap.AppliedOvertimePunish));
					OutSummaryLines.Add(FText::FromString(FString::Printf(
						TEXT("今日 KPI 未达标（%d/%d），被迫强制加班%s：明早精力仅恢复 +%d（预计 %d/%d）。"),
						PlayerAttributes.KPI, Snap.DailyKPITarget, *PunishSuffix, ActualRec, ProjectedEnergy, Snap.EffectiveMaxEnergy)));
				}

				FShiftDaySummaryRow Row;
				Row.Title = FText::FromString(ShiftLoc::IsEN()
					? FString::Printf(TEXT("Today KPI %d/%d · Forced Overtime"), PlayerAttributes.KPI, Snap.DailyKPITarget)
					: FString::Printf(TEXT("今日绩效 %d/%d · 强制加班"), PlayerAttributes.KPI, Snap.DailyKPITarget));
				Row.RowTone = EShiftSummaryTone::Danger;
				AppendAttrChips(Row.Chips, Snap.AppliedOvertimePunish);
				Row.Chips.Add(MakeChip(
					ShiftLoc::IsEN()
						? FString::Printf(TEXT("Tomorrow SAN %d/%d"), ProjectedEnergy, Snap.EffectiveMaxEnergy)
						: FString::Printf(TEXT("明早精力 %d/%d"), ProjectedEnergy, Snap.EffectiveMaxEnergy),
					EShiftSummaryTone::Warning));
				OutStructuredRows.Add(MoveTemp(Row));
			}
		}
	}
	else
	{
		OutPlayerBadge = ShiftLoc::Text(TEXT("ON TIME"), TEXT("准点下班"));
		OutPlayerTone = EShiftSummaryTone::Positive;

		if (Snap.bIsLastWorkDay)
		{
			OutSummaryLines.Add(FText::FromString(ShiftLoc::IsEN()
				? FString::Printf(TEXT("Final deploy KPI hit (%d/%d) -- clean wrap, clocked out on time!"), PlayerAttributes.KPI, Snap.DailyKPITarget)
				: FString::Printf(TEXT("今日终极发版 KPI 已达标（%d/%d），完美收官准点下班！"), PlayerAttributes.KPI, Snap.DailyKPITarget)));
		}
		else
		{
			const int32 ProjectedEnergy = FMath::Min(Snap.EffectiveMaxEnergy, Snap.PreEndOfDayEnergy + Snap.NextDayBaseEnergyRec);
			OutSummaryLines.Add(FText::FromString(ShiftLoc::IsEN()
				? FString::Printf(TEXT("Today's KPI hit (%d/%d) -- clocked out on time! SAN +%d tomorrow (%d/%d est.)."),
					PlayerAttributes.KPI, Snap.DailyKPITarget, Snap.NextDayBaseEnergyRec, ProjectedEnergy, Snap.EffectiveMaxEnergy)
				: FString::Printf(TEXT("今日 KPI 已达标（%d/%d），准点打卡下班！明早精力恢复 +%d（预计 %d/%d）。"),
					PlayerAttributes.KPI, Snap.DailyKPITarget, Snap.NextDayBaseEnergyRec, ProjectedEnergy, Snap.EffectiveMaxEnergy)));

			FShiftDaySummaryRow Row;
			Row.Title = FText::FromString(ShiftLoc::IsEN()
				? FString::Printf(TEXT("Today KPI %d/%d · On Time"), PlayerAttributes.KPI, Snap.DailyKPITarget)
				: FString::Printf(TEXT("今日绩效 %d/%d · 准点下班"), PlayerAttributes.KPI, Snap.DailyKPITarget));
			Row.RowTone = EShiftSummaryTone::Positive;
			Row.Chips.Add(MakeChip(
				ShiftLoc::IsEN()
					? FString::Printf(TEXT("Tomorrow SAN +%d (%d/%d)"), Snap.NextDayBaseEnergyRec, ProjectedEnergy, Snap.EffectiveMaxEnergy)
					: FString::Printf(TEXT("明早精力 +%d (%d/%d)"), Snap.NextDayBaseEnergyRec, ProjectedEnergy, Snap.EffectiveMaxEnergy),
				EShiftSummaryTone::Positive));
			OutStructuredRows.Add(MoveTemp(Row));
		}
	}

	// 2. 在岗顶班同事直接属性增益
	for (int32 Idx = 0; Idx < Snap.BonusColleagueIds.Num(); ++Idx)
	{
		const EShiftColleagueId ColId = Snap.BonusColleagueIds[Idx];
		const FShiftStateAttribute Bonus = Snap.BonusColleagueBonuses.IsValidIndex(Idx) ? Snap.BonusColleagueBonuses[Idx] : FShiftStateAttribute();
		FShiftColleagueDefinition ColDef;
		const FString ShortName = GetColleagueDefOrFallbackName(ColId, ColDef);
		const bool bOnlyReducesBlame = (Bonus.KPI == 0 && Bonus.Energy == 0 && Bonus.Blame < 0);

		OutSummaryLines.Add(
			!ColDef.CoverShiftDesc.IsEmpty()
				? ColDef.CoverShiftDesc
				: FText::Format(
					ShiftLoc::Text(TEXT("{0} Cover Shift active: {1}."), TEXT("{0} 顶班生效：{1}。")),
					FText::FromString(ShortName),
					FText::FromString(ShiftSubsystemInternal::FormatAttrDelta(Bonus))));

		OutActiveBonusBadges.Add(
			ColId,
			bOnlyReducesBlame
				? (ShiftLoc::IsEN()
					? FString::Printf(TEXT("COVER · BLAME %d"), Bonus.Blame)
					: FString::Printf(TEXT("顶班·消锅%d"), Bonus.Blame))
				: ShiftLoc::Str(TEXT("COVER ACTIVE"), TEXT("顶班生效")));

		FShiftDaySummaryRow Row;
		FString ColReason;
		if (ColId == EShiftColleagueId::Zhang)
		{
			ColReason = ShiftLoc::Str(TEXT("Hank Covered · Late-Night Hotfix"), TEXT("老张顶班 · 连夜排查隐患"));
		}
		else
		{
			ColReason = ShiftLoc::IsEN()
				? FString::Printf(TEXT("%s Covered · Cleanup Duty"), *ShortName)
				: FString::Printf(TEXT("%s顶班 · 留守善后"), *ShortName);
		}
		Row.Title = FText::FromString(ColReason);
		Row.RowTone = EShiftSummaryTone::Positive;
		AppendAttrChips(Row.Chips, Bonus);
		OutStructuredRows.Add(MoveTemp(Row));
	}

	// 3. 被动【团建画饼券】
	if (Snap.MultiCoverActualReduce > 0)
	{
		const FString PerkName = GetPerkTitleByEffectOrFallback(
			EShiftPerkEffectType::EndOfDayMultiCoverReduceBlame,
			TEXT("Team Building Voucher"),
			TEXT("团建画饼券"));
		OutSummaryLines.Add(FText::FromString(ShiftLoc::IsEN()
			? FString::Printf(TEXT("[%s] %d coworkers covered -- self Blame -%d!"), *PerkName, Snap.CoveringColleagueCount, Snap.MultiCoverActualReduce)
			: FString::Printf(TEXT("【%s】%d 位同事同时留守顶班，额外消除自身黑锅 -%d！"), *PerkName, Snap.CoveringColleagueCount, Snap.MultiCoverActualReduce)));

		FShiftDaySummaryRow Row;
		Row.Title = FText::FromString(ShiftLoc::IsEN()
			? FString::Printf(TEXT("%s · %d Covering"), *PerkName, Snap.CoveringColleagueCount)
			: FString::Printf(TEXT("%s · %d人同时留守"), *PerkName, Snap.CoveringColleagueCount));
		Row.RowTone = EShiftSummaryTone::Positive;
		Row.Chips.Add(MakeChip(
			ShiftLoc::IsEN()
				? FString::Printf(TEXT("Blame -%d"), Snap.MultiCoverActualReduce)
				: FString::Printf(TEXT("黑锅 -%d"), Snap.MultiCoverActualReduce),
			EShiftSummaryTone::Positive));
		OutStructuredRows.Add(MoveTemp(Row));
	}

	// 4. 高黑锅训话考核
	if (Snap.bTriggeredScolding)
	{
		if (Snap.HighBlameShieldId != EShiftColleagueId::None)
		{
			FShiftColleagueDefinition HighDef;
			const FString ShortName = GetColleagueDefOrFallbackName(Snap.HighBlameShieldId, HighDef);
			OutSummaryLines.Add(
				!HighDef.CoverShiftDesc.IsEmpty()
					? HighDef.CoverShiftDesc
					: FText::Format(
						ShiftLoc::Text(TEXT("{0} intercepted the Director's end-of-day scolding for you!"), TEXT("{0} 替你挡下了下班前的老板训话！")),
						FText::FromString(ShortName)));

			FShiftDaySummaryRow Row;
			Row.Title = FText::FromString(ShiftLoc::IsEN()
				? FString::Printf(TEXT("%s Covered · Blocked Scolding"), *ShortName)
				: FString::Printf(TEXT("%s顶班 · 替你挡下老板训话"), *ShortName));
			Row.RowTone = EShiftSummaryTone::Positive;
			Row.Chips.Add(MakeChip(ShiftLoc::Str(TEXT("Scolding Blocked"), TEXT("免除追责")), EShiftSummaryTone::Positive));
			OutStructuredRows.Add(MoveTemp(Row));
		}
		else
		{
			OutSummaryLines.Add(FText::FromString(ShiftLoc::IsEN()
				? FString::Printf(TEXT("Self Blame hit today's limit (>= %d) -- scolded before clocking out: %s."),
					Snap.DailyScoldThreshold, *ShiftSubsystemInternal::FormatAttrDelta(Snap.AppliedScoldPunish))
				: FString::Printf(TEXT("自身黑锅触及今日红线（>= %d），下班前被老板叫去训话：%s。"),
					Snap.DailyScoldThreshold, *ShiftSubsystemInternal::FormatAttrDelta(Snap.AppliedScoldPunish))));

			FShiftDaySummaryRow Row;
			Row.Title = FText::FromString(ShiftLoc::IsEN()
				? FString::Printf(TEXT("Blame Limit (>=%d) · Director Scolding"), Snap.DailyScoldThreshold)
				: FString::Printf(TEXT("黑锅触及红线 (>=%d) · 老板训话"), Snap.DailyScoldThreshold));
			Row.RowTone = EShiftSummaryTone::Danger;
			AppendAttrChips(Row.Chips, Snap.AppliedScoldPunish);
			OutStructuredRows.Add(MoveTemp(Row));
		}
	}

	// 5. 日终锦囊抵消/溢出结算条目
	TArray<FString> EndOfDayNotes;
	RebuildCausalNoteStrings(LastEndOfDayCausalNoteRecords, EndOfDayNotes);
	for (const FString& Note : EndOfDayNotes)
	{
		OutSummaryLines.Add(FText::FromString(Note));

		FShiftDaySummaryRow Row;
		Row.Title = FText::FromString(Note);
		Row.RowTone = EShiftSummaryTone::Positive;
		Row.Chips.Add(MakeChip(ShiftLoc::Str(TEXT("Perk Active"), TEXT("锦囊生效")), EShiftSummaryTone::Positive));
		OutStructuredRows.Add(MoveTemp(Row));
	}
}

void UShiftGameSubsystem::PopulateGameIntroModal()
{
	ModalData = FShiftModalData();
	ModalData.ModalType = EShiftModalType::GameIntro;
	ModalData.Title = ShiftLoc::Text(TEXT("NEW HIRE! LEARN THE ROPES!"), TEXT("新来的！学着点！"));
	ModalData.BodyText.Add(ShiftLoc::Text(
		TEXT("1. Drag an on-topic card up to respond (Monday & 1st mismatch return free with a hint; later ones cost Blame and redraw)."),
		TEXT("1. 把切题手牌拖进上方事件区应对（周一与首次答偏无损退回并给提示，之后扣1锅补抽重选）。")));
	ModalData.BodyText.Add(ShiftLoc::Text(
		TEXT("2. Press SHIFT to flip your hand between POLITE and SHADY; during replies, hit SHIFT again to pull a dramatic 180!"),
		TEXT("2. 按 SHIFT 可全局翻面；出牌后的交锋阶段按 SHIFT 还能当场变脸！")));
	ModalData.BodyText.Add(ShiftLoc::Text(
		TEXT("3. Giving coworkers 1-3 Blame Pots forces them to Cover Shift at EOD, but 4/4 triggers BOIL OVER!"),
		TEXT("3. 适当给同事分摊黑锅能让他们下班帮你顶班，但锅槽放满会当场发火反噬！")));
	ModalData.FooterPrompt = ShiftLoc::Text(TEXT("Press SHIFT or Click to Clock In!"), TEXT("按 SHIFT 或点击开始进入工作！"));
	FlowState = EShiftFlowState::ModalPopup;
}

void UShiftGameSubsystem::PopulateColleagueBoomModal(const FShiftColleagueDefinition& ColleagueDef)
{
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
			? ShiftLoc::Text(
				TEXT("This coworker rage-quit! You can no longer shift Blame to them or rely on them to Cover Shift."),
				TEXT("该同事已离场，本局无法再向其甩锅，也无法下班帮你顶班。"))
			: ShiftLoc::Text(
				TEXT("This coworker stayed on board, and their Blame Pots reset to 0."),
				TEXT("该同事未离场，但锅槽已清零。"))
	);

	// [V5.2] 填充同事破防结构化图标惩罚胶囊
	ModalData.bHasStructuredBoomReport = true;
	ModalData.BoomHeadline = ColleagueDef.BoomDesc;
	auto AddBoomChip = [this](EShiftPerkIconType Icon, const FString& Text, EShiftSummaryTone Tone)
	{
		FShiftSummaryChip Chip;
		Chip.Label = FText::FromString(Text);
		Chip.Tone = Tone;
		ModalData.BoomPunishChips.Add(MoveTemp(Chip));
		ModalData.BoomPunishIcons.Add(static_cast<uint8>(Icon));
	};
	if (ColleagueDef.BoomPunish.Blame != 0)
	{
		AddBoomChip(
			EShiftPerkIconType::Blame,
			FString::Printf(TEXT("%s %+d"), ShiftLoc::Pick(TEXT("Blame"), TEXT("黑锅")), ColleagueDef.BoomPunish.Blame),
			EShiftSummaryTone::Danger);
	}
	if (ColleagueDef.BoomPunish.KPI != 0)
	{
		AddBoomChip(EShiftPerkIconType::KPI, FString::Printf(TEXT("KPI %+d"), ColleagueDef.BoomPunish.KPI), EShiftSummaryTone::Danger);
	}
	if (ColleagueDef.BoomPunish.Energy != 0)
	{
		AddBoomChip(
			EShiftPerkIconType::San,
			FString::Printf(TEXT("%s %+d"), ShiftLoc::Pick(TEXT("SAN"), TEXT("精力")), ColleagueDef.BoomPunish.Energy),
			EShiftSummaryTone::Danger);
	}
	if (ColleagueDef.bLeavesOnBoom)
	{
		AddBoomChip(
			EShiftPerkIconType::BoomWarn,
			ShiftLoc::Str(TEXT("Left · No Blame / Cover"), TEXT("已离场 · 不可再甩锅/顶班")),
			EShiftSummaryTone::Danger);
	}
	else
	{
		AddBoomChip(
			EShiftPerkIconType::TargetCrosshair,
			ShiftLoc::Str(TEXT("Stayed · Pots Cleared"), TEXT("留岗 · 锅槽已清零")),
			EShiftSummaryTone::Warning);
	}

	ModalData.FooterPrompt = ShiftLoc::Text(TEXT("Press SHIFT or Click to Continue"), TEXT("按 SHIFT 或点击继续"));
	FlowState = EShiftFlowState::ModalPopup;
}

void UShiftGameSubsystem::PopulateDaySummaryModalFromSnapshot()
{
	if (!LastDaySummarySnapshot.bValid || !ActiveDataAsset)
	{
		return;
	}

	TArray<FText> SummaryLines;
	TArray<FShiftDaySummaryRow> StructuredRows;
	FText PlayerSummaryBadge;
	EShiftSummaryTone PlayerSummaryTone = EShiftSummaryTone::Neutral;
	TMap<EShiftColleagueId, FString> ActiveBonusBadgeByColleague;
	BuildEndOfDaySummaryLinesAndRows(
		LastDaySummarySnapshot,
		SummaryLines,
		StructuredRows,
		PlayerSummaryBadge,
		PlayerSummaryTone,
		ActiveBonusBadgeByColleague);

	auto MakeChip = [](const FString& InLabel, EShiftSummaryTone InTone) -> FShiftSummaryChip
	{
		FShiftSummaryChip Chip;
		Chip.Label = FText::FromString(InLabel);
		Chip.Tone = InTone;
		return Chip;
	};

	const int32 CurDayIdx = LastDaySummarySnapshot.DayIndex;
	const int32 NextDayIdx = CurDayIdx + 1;
	const FString TodayLabel = BuildDayLabelText(CurDayIdx).ToString();
	const FString NextDayLabel = BuildDayLabelText(NextDayIdx).ToString();

	ModalData = FShiftModalData();
	ModalData.ModalType = EShiftModalType::DaySummary;
	ModalData.Title = FText::FromString(ShiftLoc::IsEN()
		? FString::Printf(TEXT("Day %d · %s EOD Summary"), CurDayIdx + 1, *TodayLabel)
		: FString::Printf(TEXT("第 %d 天 · %s 下班结算"), CurDayIdx + 1, *TodayLabel));
	ModalData.BodyText = MoveTemp(SummaryLines);
	if (PendingNextDayBonusKPI > 0)
	{
		ModalData.BodyText.Add(FText::FromString(ShiftLoc::IsEN()
			? FString::Printf(TEXT("Excess KPI carried forward: starting tomorrow with KPI +%d!"), PendingNextDayBonusKPI)
			: FString::Printf(TEXT("今日超额绩效结转：明日开局自带 KPI+%d！"), PendingNextDayBonusKPI)));
	}
	const FText NextDayPreview = GetDailyPressureSummaryText(NextDayIdx);
	if (!NextDayPreview.IsEmpty())
	{
		ModalData.BodyText.Add(NextDayPreview);
	}
	if (ModalData.BodyText.IsEmpty())
	{
		ModalData.BodyText.Add(ShiftLoc::Text(TEXT("Smooth sailing today -- clocked out right on time!"), TEXT("今天风平浪静，准点下班！")));
	}

	// --- 填充 V5.1 结构化日终结算卡片数据 ---
	ModalData.bHasStructuredDaySummary = true;
	ModalData.PlayerStatusBadge = PlayerSummaryBadge;
	ModalData.PlayerStatusTone = PlayerSummaryTone;
	ModalData.SummaryRows = MoveTemp(StructuredRows);

	const EShiftColleagueId OrderedColleagues[] = {
		EShiftColleagueId::Li,
		EShiftColleagueId::Zhang,
		EShiftColleagueId::Chen
	};
	for (EShiftColleagueId ColId : OrderedColleagues)
	{
		FShiftDaySummaryColleagueStatus Status;
		Status.ColleagueId = ColId;
		const FShiftColleagueRunTime* State = ColleagueStates.Find(ColId);
		if (State && State->bIsLeaves)
		{
			Status.BadgeText = ShiftLoc::Text(TEXT("LEFT"), TEXT("已离职"));
			Status.Tone = EShiftSummaryTone::Neutral;
			Status.bHighlighted = false;
		}
		else if (ColId == LastDaySummarySnapshot.LowKPIShieldId)
		{
			Status.BadgeText = ShiftLoc::Text(TEXT("COVER · NO OT"), TEXT("顶班·免加班"));
			Status.Tone = EShiftSummaryTone::Positive;
			Status.bHighlighted = true;
		}
		else if (const FString* BonusBadge = ActiveBonusBadgeByColleague.Find(ColId))
		{
			Status.BadgeText = FText::FromString(*BonusBadge);
			Status.Tone = EShiftSummaryTone::Positive;
			Status.bHighlighted = true;
		}
		else if (ColId == LastDaySummarySnapshot.HighBlameShieldId)
		{
			Status.BadgeText = ShiftLoc::Text(TEXT("COVER · SHIELD"), TEXT("顶班·挡训话"));
			Status.Tone = EShiftSummaryTone::Positive;
			Status.bHighlighted = true;
		}
		else if (LastDaySummarySnapshot.CoveringColleagues.Contains(ColId))
		{
			Status.BadgeText = ShiftLoc::Text(TEXT("ON CALL"), TEXT("留守待命"));
			Status.Tone = EShiftSummaryTone::Warning;
			Status.bHighlighted = true;
		}
		else
		{
			Status.BadgeText = ShiftLoc::Text(TEXT("LOGGED OFF"), TEXT("准点溜了"));
			Status.Tone = EShiftSummaryTone::Neutral;
			Status.bHighlighted = false;
		}
		ModalData.ColleagueStatuses.Add(MoveTemp(Status));
	}

	// --- 明日关键变动精简胶囊 ---
	ModalData.TomorrowHeader = FText::FromString(ShiftLoc::IsEN()
		? FString::Printf(TEXT("Tomorrow · %s"), *NextDayLabel)
		: FString::Printf(TEXT("明日变动 · %s"), *NextDayLabel));
	if (PendingNextDayBonusKPI > 0)
	{
		ModalData.TomorrowChips.Add(MakeChip(
			ShiftLoc::IsEN() ? FString::Printf(TEXT("Carry KPI+%d"), PendingNextDayBonusKPI) : FString::Printf(TEXT("结转 KPI+%d"), PendingNextDayBonusKPI),
			EShiftSummaryTone::Positive));
	}

	const int32 DailyKPITarget = LastDaySummarySnapshot.DailyKPITarget;
	const int32 NextKPITarget = ActiveDataAsset->GetKPITargetForDay(NextDayIdx);
	if (NextKPITarget != DailyKPITarget)
	{
		ModalData.TomorrowChips.Add(MakeChip(
			FString::Printf(TEXT("KPI %d->%d"), DailyKPITarget, NextKPITarget),
			EShiftSummaryTone::Warning));
	}
	else
	{
		ModalData.TomorrowChips.Add(MakeChip(
			ShiftLoc::IsEN() ? FString::Printf(TEXT("KPI Goal %d"), NextKPITarget) : FString::Printf(TEXT("KPI目标 %d"), NextKPITarget),
			EShiftSummaryTone::Neutral));
	}

	if (NextDayIdx == 1)
	{
		ModalData.TomorrowChips.Add(MakeChip(ShiftLoc::Str(TEXT("Cheat Tags Off"), TEXT("分类小条撤除")), EShiftSummaryTone::Warning));
	}

	const int32 NextMorningBlame = ActiveDataAsset->GetMorningBlamePressureForDay(NextDayIdx);
	if (NextMorningBlame > 0)
	{
		ModalData.TomorrowChips.Add(MakeChip(
			ShiftLoc::IsEN() ? FString::Printf(TEXT("Standup +%d Blame"), NextMorningBlame) : FString::Printf(TEXT("早会 +%d锅"), NextMorningBlame),
			EShiftSummaryTone::Danger));
	}

	const int32 DailyScoldThreshold = LastDaySummarySnapshot.DailyScoldThreshold;
	const FShiftStateAttribute DailyScoldPunish = ActiveDataAsset->GetHighBlameScoldingPunishForDay(CurDayIdx);
	const int32 NextScoldThresh = ActiveDataAsset->GetHighBlameScoldingThresholdForDay(NextDayIdx);
	const FShiftStateAttribute NextScoldPunish = ActiveDataAsset->GetHighBlameScoldingPunishForDay(NextDayIdx);
	if (NextScoldThresh < DailyScoldThreshold || NextScoldPunish.Blame > DailyScoldPunish.Blame)
	{
		FString ScoldLabel;
		if (ShiftLoc::IsEN())
		{
			ScoldLabel = (NextScoldPunish.Blame >= 2)
				? FString::Printf(TEXT("Scold >=%d (+%d)"), NextScoldThresh, NextScoldPunish.Blame)
				: FString::Printf(TEXT("Scold >=%d"), NextScoldThresh);
		}
		else
		{
			ScoldLabel = (NextScoldPunish.Blame >= 2)
				? FString::Printf(TEXT("训话 >=%d锅(+%d)"), NextScoldThresh, NextScoldPunish.Blame)
				: FString::Printf(TEXT("训话线 >=%d锅"), NextScoldThresh);
		}
		ModalData.TomorrowChips.Add(MakeChip(ScoldLabel, EShiftSummaryTone::Danger));
	}

	const FShiftStateAttribute TodayOTPunish = ActiveDataAsset->GetLowKPIOvertimePunishForDay(CurDayIdx);
	const FShiftStateAttribute NextOTPunish = ActiveDataAsset->GetLowKPIOvertimePunishForDay(NextDayIdx);
	if (NextOTPunish.Blame > TodayOTPunish.Blame)
	{
		ModalData.TomorrowChips.Add(MakeChip(
			ShiftLoc::IsEN() ? FString::Printf(TEXT("OT +%d Blame"), NextOTPunish.Blame) : FString::Printf(TEXT("加班 +%d锅"), NextOTPunish.Blame),
			EShiftSummaryTone::Danger));
	}

	const FShiftStateAttribute TodayBackfire = ActiveDataAsset->GetBackfireExtraPunishForDay(CurDayIdx);
	const FShiftStateAttribute NextBackfire = ActiveDataAsset->GetBackfireExtraPunishForDay(NextDayIdx);
	const int32 TodaySlackExtra = ActiveDataAsset->GetSlackExtraBlameForDay(CurDayIdx);
	const int32 NextSlackExtra = ActiveDataAsset->GetSlackExtraBlameForDay(NextDayIdx);
	const bool bBackfireChanged = (NextBackfire.Blame > TodayBackfire.Blame || NextBackfire.Energy < TodayBackfire.Energy);
	const bool bSlackChanged = (NextSlackExtra > TodaySlackExtra);
	if (bBackfireChanged && bSlackChanged && NextBackfire.Energy == 0 && NextBackfire.Blame == NextSlackExtra)
	{
		ModalData.TomorrowChips.Add(MakeChip(
			ShiftLoc::IsEN() ? FString::Printf(TEXT("Trap/Slack +%d Blame"), NextBackfire.Blame) : FString::Printf(TEXT("踩坑/摸鱼 +%d锅"), NextBackfire.Blame),
			EShiftSummaryTone::Warning));
	}
	else if (bBackfireChanged)
	{
		FString BackfireStr;
		if (ShiftLoc::IsEN())
		{
			BackfireStr = (NextBackfire.Energy < 0)
				? FString::Printf(TEXT("Trap +%dB %dSAN"), NextBackfire.Blame, NextBackfire.Energy)
				: FString::Printf(TEXT("Trap +%d Blame"), NextBackfire.Blame);
		}
		else
		{
			BackfireStr = (NextBackfire.Energy < 0)
				? FString::Printf(TEXT("踩坑 +%d锅%d精"), NextBackfire.Blame, NextBackfire.Energy)
				: FString::Printf(TEXT("踩坑 +%d锅"), NextBackfire.Blame);
		}
		ModalData.TomorrowChips.Add(MakeChip(BackfireStr, EShiftSummaryTone::Danger));
	}
	else if (bSlackChanged)
	{
		ModalData.TomorrowChips.Add(MakeChip(
			ShiftLoc::IsEN() ? FString::Printf(TEXT("Slack +%d Blame"), NextSlackExtra) : FString::Printf(TEXT("摸鱼 +%d锅"), NextSlackExtra),
			EShiftSummaryTone::Warning));
	}

	if (ActiveDataAsset->GetColleagueOvernightDecayForDay(CurDayIdx) == 0)
	{
		ModalData.TomorrowChips.Add(MakeChip(ShiftLoc::Str(TEXT("Grudge No Decay"), TEXT("同事怨气不消")), EShiftSummaryTone::Danger));
	}

	ModalData.FooterPrompt = ShiftLoc::Text(TEXT("Press SHIFT or Click to Draft Shift Perk"), TEXT("按 SHIFT 或点击领取下班锦囊"));
	FlowState = EShiftFlowState::ModalPopup;
}

void UShiftGameSubsystem::PopulateVictoryModal()
{
	TArray<FText> SummaryLines;
	TArray<FShiftDaySummaryRow> UnusedRows;
	FText UnusedBadge;
	EShiftSummaryTone UnusedTone = EShiftSummaryTone::Neutral;
	TMap<EShiftColleagueId, FString> UnusedBonusBadges;
	if (LastDaySummarySnapshot.bValid)
	{
		BuildEndOfDaySummaryLinesAndRows(
			LastDaySummarySnapshot,
			SummaryLines,
			UnusedRows,
			UnusedBadge,
			UnusedTone,
			UnusedBonusBadges);
	}

	ModalData = FShiftModalData();
	ModalData.ModalType = EShiftModalType::Victory;
	ModalData.Title = ShiftLoc::Text(TEXT("FRIDAY CLOCK-OUT! YOU SURVIVED!"), TEXT("周五打卡下班！平安渡劫！"));
	ModalData.BodyText = MoveTemp(SummaryLines);
	ModalData.BodyText.Add(ShiftLoc::Text(
		TEXT("Through elite corporate spin and scientific blame-shifting, you survived the whole week!"),
		TEXT("恭喜你靠两面派话术与科学分锅，顺利熬过了整整一周！")));
	AppendWeeklyReportToModal(true);
	ModalData.FooterPrompt = ShiftLoc::Text(TEXT("Press SHIFT or Click to Play Again"), TEXT("按 SHIFT 或点击重新开始"));
	FlowState = EShiftFlowState::ModalPopup;
}

void UShiftGameSubsystem::PopulateGameOverModal(EShiftModalType InModalType)
{
	ModalData = FShiftModalData();
	ModalData.ModalType = InModalType;
	if (InModalType == EShiftModalType::GameOver_Overwork)
	{
		ModalData.Title = ShiftLoc::Text(TEXT("BURNOUT COLLAPSE!"), TEXT("你过劳倒下了！"));
		ModalData.BodyText.Add(ShiftLoc::Text(
			TEXT("Your SAN hit zero at the desk. Next run, remember to slack off before your soul leaves your body."),
			TEXT("这一世的你辛苦劳作，精力彻底耗尽。下一世请注意摸鱼保命。")));
	}
	else
	{
		ModalData.Title = ShiftLoc::Text(TEXT("PROMOTED TO CUSTOMER!"), TEXT("你被优化了！"));
		ModalData.BodyText.Add(ShiftLoc::Text(
			TEXT("Your Blame meter maxed out. HR Brenda booked an exit interview before you even closed your IDE."),
			TEXT("自身黑锅已经堆到顶，HR 连夜请你收拾工位。下回记得提前甩锅。")));
	}
	AppendWeeklyReportToModal(false);
	ModalData.FooterPrompt = ShiftLoc::Text(TEXT("Press SHIFT or Click to Restart"), TEXT("按 SHIFT 或点击重新开始"));
	FlowState = EShiftFlowState::ModalPopup;
}

void UShiftGameSubsystem::RehydrateLocalizedStateAfterLanguageSwitch()
{
	if (!ActiveDataAsset)
	{
		return;
	}

	// 1. 刷新当前事件
	if (!CurrentEvent.EventId.IsNone())
	{
		FShiftEventDefinition RefreshedEv;
		if (TryFindEventById(CurrentEvent.EventId, RefreshedEv))
		{
			CurrentEvent = RefreshedEv;
		}
	}

	// 2. 刷新临时事件吐槽/拦截反馈
	if (bMismatchBeatActive)
	{
		EventReactionSpeakerName = CurrentEvent.SpeakerName;
		EventReactionText = bLastMismatchWasSoftGrace
			? BuildMismatchHintText(CurrentEvent.EventType)
			: ShiftLoc::Text(
				TEXT("Totally off-topic! Read what the chat is actually asking before replying!"),
				TEXT("回得牛头不对马嘴，先看清楚群里在问什么事再接话！"));
	}
	else if (!EventReactionText.IsEmpty() && EventReactionSpeakerName.IsEmpty())
	{
		EventReactionText = ShiftLoc::Text(
			TEXT("This coworker already rage-quit! You can't pass tasks to an empty desk."),
			TEXT("这位同事已经离职撤场，没法再转交事项了！"));
	}

	// 3. 刷新二段抉择 / 结果揭晓上下文（保留已结算的数值与目标，仅重水合分支文案与因果明细）
	if (FlowState == EShiftFlowState::ShiftChoosing || FlowState == EShiftFlowState::ShiftResult)
	{
		FName TargetReplyGroupId = ActiveInteraction.CurrentBranch.ReplyGroupId;
		if (!ActiveInteraction.PlayedCardId.IsNone())
		{
			FShiftCardDefinition CardDef;
			if (ActiveDataAsset->GetCardDefinition(ActiveInteraction.PlayedCardId, CardDef))
			{
				const FShiftCardSide& Side = ActiveInteraction.bPlayedBackSide ? CardDef.BackSide : CardDef.FrontSide;
				if (!Side.ReplyGroupId.IsNone())
				{
					TargetReplyGroupId = Side.ReplyGroupId;
				}
			}
		}

		TArray<FShiftReplyBranch> Branches;
		if (!TargetReplyGroupId.IsNone())
		{
			ActiveDataAsset->GetReplyBranchesByGroup(TargetReplyGroupId, Branches);
		}

		const FShiftReplyBranch* MatchedBranch = nullptr;
		if (!ActiveInteraction.CurrentBranchRowName.IsNone())
		{
			for (const FShiftReplyBranch& Branch : Branches)
			{
				if (Branch.BranchRowName == ActiveInteraction.CurrentBranchRowName)
				{
					MatchedBranch = &Branch;
					break;
				}
			}
		}
		if (!MatchedBranch && !Branches.IsEmpty())
		{
			int32 FallbackIdx = 0;
			if (TutorialStep == EShiftTutorialStep::P3_ReadToneKeep || TutorialStep == EShiftTutorialStep::P3_WaitResult)
			{
				FallbackIdx = FMath::Min(1, Branches.Num() - 1);
			}
			MatchedBranch = &Branches[FallbackIdx];
		}

		if (MatchedBranch)
		{
			ActiveInteraction.CurrentBranch = *MatchedBranch;
			ActiveInteraction.CurrentBranchRowName = MatchedBranch->BranchRowName;
			if (IsColleagueLeft(ResolveSpeakerColleagueIdFromText(ActiveInteraction.CurrentBranch.ResponderName.ToString())))
			{
				ActiveInteraction.CurrentBranch.ResponderName = ShiftLoc::Text(TEXT("Director Vance"), TEXT("王总监"));
			}

			if (FlowState == EShiftFlowState::ShiftResult)
			{
				const FShiftReplyChoice& LocalizedChoice = ActiveInteraction.bChoseShiftFace
					? MatchedBranch->ShiftOption
					: MatchedBranch->KeepOption;
				ActiveInteraction.ChosenResult.ChoiceLabel = LocalizedChoice.ChoiceLabel;
				ActiveInteraction.ChosenResult.PlayerSay = LocalizedChoice.PlayerSay;
				ActiveInteraction.ChosenResult.ResultSummary = LocalizedChoice.ResultSummary;
				ActiveInteraction.ChosenResult.InterjectSpeakerName = LocalizedChoice.InterjectSpeakerName;
				ActiveInteraction.ChosenResult.InterjectQuote = LocalizedChoice.InterjectQuote;

				RebuildCausalNoteStrings(LastResolvedCausalNoteRecords, LastResolvedCausalNotes);
				LastResolvedResultBanner = BuildResolvedResultBanner(
					ActiveInteraction.bChoseShiftFace,
					ActiveInteraction.ChosenResult,
					LastResolvedCausalNotes);
			}
		}
	}

	// 4. 刷新连准奖励、教学纠正提示、跨日早报
	if (LastComboRewardKind >= 0 && !LastComboRewardText.IsEmpty())
	{
		LastComboRewardText = FText::FromString(FormatComboRewardText(CurrentComboStreak, LastComboRewardKind));
	}
	if (LastTutorialNudgeKind != EShiftTutorialNudgeKind::None && !LastTutorialNudgeText.IsEmpty())
	{
		LastTutorialNudgeText = FText::FromString(FormatTutorialNudgeText(LastTutorialNudgeKind));
	}
	if (bHasPendingMorningBriefMeta && !PendingMorningBriefEcho.IsEmpty())
	{
		PendingMorningBriefEcho = BuildMorningBriefEchoText(
			PendingMorningBriefDayIndex,
			PendingMorningBriefKPITarget,
			PendingMorningBriefBlameAdded,
			PendingMorningBriefBlameRequested,
			PendingMorningBriefDecay);
	}

	// 5. 刷新早会小剧场当前对白并保留阅读进度
	if (FlowState == EShiftFlowState::MorningStory)
	{
		const int32 SavedLineIndex = ActiveMorningLineIndex;
		const bool bSavedDarkThought = bMorningDarkThoughtActive;
		bYesterdayWorkedOvertime = bLastMorningSnapOvertime;
		YesterdayCoveringColleagues = LastMorningSnapCoveringColleagues;
		NewlyLeftColleaguesSinceLastMorning = LastMorningSnapNewlyLeft;
		if (TryStartMorningStoryForCurrentDay() && !ActiveMorningLines.IsEmpty())
		{
			ActiveMorningLineIndex = FMath::Clamp(SavedLineIndex, 0, ActiveMorningLines.Num() - 1);
			bMorningDarkThoughtActive = bSavedDarkThought && CanToggleMorningDarkThought();
		}
	}

	// 6. 刷新当前打开的模态弹窗
	if (FlowState == EShiftFlowState::ModalPopup)
	{
		switch (ModalData.ModalType)
		{
		case EShiftModalType::GameIntro:
			PopulateGameIntroModal();
			break;

		case EShiftModalType::DaySummary:
			PopulateDaySummaryModalFromSnapshot();
			break;

		case EShiftModalType::Victory:
			PopulateVictoryModal();
			break;

		case EShiftModalType::GameOver_Overwork:
		case EShiftModalType::GameOver_Dismissal:
			PopulateGameOverModal(ModalData.ModalType);
			break;

		case EShiftModalType::ColleagueBoom:
			if (LastBoomColleagueId != EShiftColleagueId::None)
			{
				FShiftColleagueDefinition ColDef;
				if (ActiveDataAsset->GetColleagueDefinition(LastBoomColleagueId, ColDef))
				{
					PopulateColleagueBoomModal(ColDef);
				}
			}
			break;

		default:
			break;
		}
	}

	// 7. 若处于二段结果揭晓，同步刷新 3D 白板常亮横幅
	if (FlowState == EShiftFlowState::ShiftResult && !LastResolvedResultBanner.IsEmpty())
	{
		OnFeedbackTriggered.Broadcast(false, LastResolvedResultBanner);
	}
}
