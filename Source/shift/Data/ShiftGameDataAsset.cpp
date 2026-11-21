// Fill out your copyright notice in the Description page of Project Settings.


#include "Data/ShiftGameDataAsset.h"

UShiftGameDataAsset::UShiftGameDataAsset()
{
	MaxAttributes = { 10,8,8 };
	ReplyTypeErrorPunish = { 0,-1,1 };
	LowKPIOvertimePunish = { 0,-1,0 };
	HighBlameScoldingPunish = { 0,-1,0 };
	InitMinimalTestStubData();
}

// 读取这几个Table
void UShiftGameDataAsset::LoadOrInitData()
{
	InitMinimalTestStubData();

	static const FString FS(TEXT("UShiftGameDataAsset::LoadOrInitData"));

	if (ColleagueTable)
	{
		Colleagues.Empty();
		TArray<FShiftColleagueDefinition*> Rows;
		ColleagueTable->GetAllRows<FShiftColleagueDefinition>(FS, Rows);
		for (const FShiftColleagueDefinition* Row : Rows)
		{
			if (Row)
				Colleagues.Add(*Row);
		}
	}

	if (CardTable)
	{
		Cards.Empty();
		TArray<FShiftCardDefinition*> Rows;
		CardTable->GetAllRows<FShiftCardDefinition>(FS, Rows);
		for (const FShiftCardDefinition* Row : Rows)
		{
			if (Row)
				Cards.Add(*Row);
		}
	}

	if (EventTable)
	{
		Events.Empty();
		TArray<FShiftEventDefinition*> Rows;
		EventTable->GetAllRows<FShiftEventDefinition>(FS, Rows);
		for (const FShiftEventDefinition* Row : Rows)
		{
			if (Row)
				Events.Add(*Row);
		}
	}

	if (ReplyTable)
	{
		ReplyGroups.Empty();
		TArray<FShiftReplyBranch*> Rows;
		ReplyTable->GetAllRows<FShiftReplyBranch>(FS, Rows);
		for (const FShiftReplyBranch* Row : Rows)
		{
			if (Row && !Row->ReplyGroupId.IsNone())
			{
				// 找到对应Reply所对应的组（这个组是打出卡牌后所对应的）
				// 卡牌通过ReplyGroupId与ReplyBranch连接，通过多个相同的ReplyGroupId组成回答池子
				ReplyGroups.FindOrAdd(Row->ReplyGroupId).Add(*Row);
			}
		}
	}
}

// 测试用 //
namespace ShiftDataStubInternal
{
	static FShiftStateAttribute MakeAttr(int32 InKPI, int32 InEnergy, int32 InBlame)
	{
		FShiftStateAttribute Attr;
		Attr.KPI = InKPI;
		Attr.Energy = InEnergy;
		Attr.Blame = InBlame;
		return Attr;
	}

	static FShiftReplyChoice MakeChoice(
		const TCHAR* InChoiceLabel,
		const TCHAR* InPlayerSay,
		const TCHAR* InResultSummary,
		const FShiftStateAttribute& InAttr,
		EShiftColleagueId InColleagueId = EShiftColleagueId::None,
		int32 InBlameChange = 0)
	{
		FShiftReplyChoice Choice{};
		Choice.ChoiceLabel = FText::FromString(InChoiceLabel);
		Choice.PlayerSay = FText::FromString(InPlayerSay);
		Choice.ResultSummary = FText::FromString(InResultSummary);
		Choice.ChoiceAttribute = InAttr;
		Choice.ColleagueId = InColleagueId;
		Choice.ColleagueBlameChange = InBlameChange;
		return Choice;
	}

	static FShiftReplyBranch MakeBranch(
		const FName& InGroupId,
		const TCHAR* InResponderName,
		const TCHAR* InReplyText,
		const FShiftReplyChoice& InKeep,
		const FShiftReplyChoice& InShift)
	{
		FShiftReplyBranch Branch{};
		Branch.ReplyGroupId = InGroupId;
		Branch.ResponderName = FText::FromString(InResponderName);
		Branch.ReplyText = FText::FromString(InReplyText);
		Branch.KeepOption = InKeep;
		Branch.ShiftOption = InShift;
		return Branch;
	}
}
void UShiftGameDataAsset::InitMinimalTestStubData()
{
	using namespace ShiftDataStubInternal;

	Colleagues.Empty();
	Events.Empty();
	Cards.Empty();
	ReplyGroups.Empty();

	// ================= 1. 三位同事规则桩 =================
	{
		FShiftColleagueDefinition Li{};
		Li.ColleagueId = EShiftColleagueId::Li;
		Li.ShortName = FText::FromString(TEXT("小李"));
		Li.FullName = FText::FromString(TEXT("实习生·小李"));
		Li.BoomTitle = FText::FromString(TEXT("整顿职场"));
		Li.BoomDesc = FText::FromString(TEXT("[测试桩] 小李爆煲离场：黑锅+2。"));
		Li.CoverShiftDesc = FText::FromString(TEXT("[测试桩] 小李顶班：免除未满 KPI 加班扣精力。"));
		Li.BoomPunish = MakeAttr(0, 0, 2);
		Li.bLeavesOnBoom = true;
		Li.CoverShiftMinBlame = 1;
		Li.CoverShiftEffectType = EShiftCoverShiftEffectType::ShieldLowKPIOvertime;
		Colleagues.Add(Li);

		FShiftColleagueDefinition Zhang{};
		Zhang.ColleagueId = EShiftColleagueId::Zhang;
		Zhang.ShortName = FText::FromString(TEXT("老张"));
		Zhang.FullName = FText::FromString(TEXT("驻场外包·老张"));
		Zhang.BoomTitle = FText::FromString(TEXT("提桶跑路"));
		Zhang.BoomDesc = FText::FromString(TEXT("[测试桩] 老张爆煲跑路：黑锅+2，KPI-1。"));
		Zhang.CoverShiftDesc = FText::FromString(TEXT("[测试桩] 老张顶班：消除自身黑锅 1 格。"));
		Zhang.BoomPunish = MakeAttr(-1, 0, 2);
		Zhang.bLeavesOnBoom = true;
		Zhang.CoverShiftMinBlame = 1;
		Zhang.CoverShiftEffectType = EShiftCoverShiftEffectType::ModifyPlayerAttributes;
		Zhang.CoverShiftBonus = MakeAttr(0, 0, -1);
		Colleagues.Add(Zhang);

		FShiftColleagueDefinition Chen{};
		Chen.ColleagueId = EShiftColleagueId::Chen;
		Chen.ShortName = FText::FromString(TEXT("陈哥"));
		Chen.FullName = FText::FromString(TEXT("甩手产品·陈哥"));
		Chen.BoomTitle = FText::FromString(TEXT("拉群批斗"));
		Chen.BoomDesc = FText::FromString(TEXT("[测试桩] 陈哥爆煲不离场：精力-2，黑锅+1，陈哥锅槽清零。"));
		Chen.CoverShiftDesc = FText::FromString(TEXT("[测试桩] 陈哥顶班：免除高黑锅日终训话扣精力。"));
		Chen.BoomPunish = MakeAttr(0, -2, 1);
		Chen.bLeavesOnBoom = false;
		Chen.CoverShiftMinBlame = 1;
		Chen.CoverShiftEffectType = EShiftCoverShiftEffectType::ShieldHighBlameScolding;
		Colleagues.Add(Chen);
	}

	// ================= 2. 三类阶段事件桩 (A/B/C 各 1 条) =================
	auto AddStubEvent = [this](const TCHAR* InId, EShiftEventType InType, const TCHAR* InSpeaker,
		const TCHAR* InRole, const TCHAR* InDialogue, const FShiftStateAttribute& InRawPunish, const TCHAR* InRawReply)
	{
		FShiftEventDefinition Ev{};
		Ev.EventId = FName(InId);
		Ev.EventType = InType;
		Ev.SpeakerName = FText::FromString(InSpeaker);
		Ev.SpeakerRole = FText::FromString(InRole);
		Ev.DialogueText = FText::FromString(InDialogue);
		Ev.RawPunish = InRawPunish;
		Ev.RawReplyText = FText::FromString(InRawReply);
		Events.Add(Ev);
	};

	AddStubEvent(TEXT("stub_ev_a"), EShiftEventType::TypeA, TEXT("老板"), TEXT("部门总监"),
		TEXT("[测试事件A·稳步推进] 今天必须把核心模块交付上线！"),
		MakeAttr(1, -1, 1), TEXT("[硬扛A] 闷头苦干推进1点进度，精力-1，黑锅+1。"));

	AddStubEvent(TEXT("stub_ev_b"), EShiftEventType::TypeB, TEXT("陈哥"), TEXT("产品经理"),
		TEXT("[测试事件B·翻车倒后] 需求有变，代码全部回滚重写！"),
		MakeAttr(-1, -1, 1), TEXT("[硬扛B] 含泪回滚，KPI-1，精力-1，黑锅+1。"));

	AddStubEvent(TEXT("stub_ev_c"), EShiftEventType::TypeC, TEXT("HR姐姐"), TEXT("人事部"),
		TEXT("[测试事件C·飞来横事] 下午跨部门对齐大会全员开麦哦~"),
		MakeAttr(0, -1, 0), TEXT("[硬扛C] 纯耗精力-1，正事没干成。"));

	// ================= 3. 分组回复池桩 (4 组共 5 条二段交锋分支) =================
	const FName GroupC1Front(TEXT("stub_c1_front"));
	const FName GroupC1Back(TEXT("stub_c1_back"));
	const FName GroupC2Front(TEXT("stub_c2_front"));
	const FName GroupC2Back(TEXT("stub_c2_back"));

	// 卡1正面分支0：对方得寸进尺 -> 顺着吃亏 / 变脸甩锅老张大赚
	ReplyGroups.FindOrAdd(GroupC1Front).Add(MakeBranch(
		GroupC1Front,
		TEXT("路过的主管"),
		TEXT("[分支0·得寸进尺] 既然你主动认错，这次扣绩效也全算你头上！"),
		MakeChoice(
			TEXT("维持认怂（顺着认罚）"),
			TEXT("好的领导，我深刻检讨……"),
			TEXT("吃哑巴亏：黑锅额外 +1。"),
			MakeAttr(0, 0, 1)),
		MakeChoice(
			TEXT("SHIFT 变脸：甩锅给老张"),
			TEXT("等等领导！刚查出日志其实是老张底层埋的雷！"),
			TEXT("欲擒故纵反杀成功！主管转头追责老张：老张锅+1，自身黑锅-1，精力+1！"),
			MakeAttr(0, 1, -1), EShiftColleagueId::Zhang, 1)));

	// 卡1正面分支1：对方满意试探 -> 顺着拿赏 / 盲目变脸撞枪口
	ReplyGroups.FindOrAdd(GroupC1Front).Add(MakeBranch(
		GroupC1Front,
		TEXT("路过的主管"),
		TEXT("[分支1·满意试探] 勇于担当态度不错！我最讨厌往同事身上泼脏水的人。"),
		MakeChoice(
			TEXT("维持认怂（顺着认罚）"),
			TEXT("分内之事，我这就抓紧修完上线！"),
			TEXT("领导十分赏识：KPI +1，精力 +1！"),
			MakeAttr(1, 1, 0)),
		MakeChoice(
			TEXT("SHIFT 变脸：甩锅给老张"),
			TEXT("等等领导！刚查出日志其实是老张底层埋的雷！"),
			TEXT("撞在枪口上！主管怒斥你出尔反尔：自身黑锅 +2，精力 -1。"),
			MakeAttr(0, -1, 2))));

	// 卡1背面分支：老张暴怒 -> 死扛加锅 / 变脸赔笑给老张消1锅
	ReplyGroups.FindOrAdd(GroupC1Back).Add(MakeBranch(
		GroupC1Back,
		TEXT("群里冒泡的老张"),
		TEXT("[老张暴怒] 放屁！Git 提交记录全写着你的名字，别血口喷人！"),
		MakeChoice(
			TEXT("硬刚到底（继续甩锅）"),
			TEXT("提交是我又怎样，底层逻辑还不是抄你旧版的！"),
			TEXT("鱼死网破：老张甩截图发大群，自身黑锅 +2，老张锅 +1，精力 -1。"),
			MakeAttr(0, -1, 2), EShiftColleagueId::Zhang, 1),
		MakeChoice(
			TEXT("SHIFT 变脸：赔笑安抚老张"),
			TEXT("哎呀张哥消消气！刚看岔眼了，您代码写得最稳！"),
			TEXT("打一巴掌揉三揉！保住一段收益且安抚老张消 1 格锅，KPI +1，精力 -1。"),
			MakeAttr(1, -1, 0), EShiftColleagueId::Zhang, -1)));

	// 卡2正面分支：通用摸鱼 -> 顺着过渡 / 变脸跨目标甩锅陈哥
	ReplyGroups.FindOrAdd(GroupC2Front).Add(MakeBranch(
		GroupC2Front,
		TEXT("行政同事"),
		TEXT("[测试回话] 收到，辛苦多盯着点群消息。"),
		MakeChoice(
			TEXT("顺势摸鱼（保持低调）"),
			TEXT("放心，有消息我随时在群里同步~"),
			TEXT("平稳摸鱼过关：精力 +1。"),
			MakeAttr(0, 1, 0)),
		MakeChoice(
			TEXT("SHIFT 变脸：顺手甩锅陈哥"),
			TEXT("不过具体细节产品陈哥最熟，让他来对接吧！"),
			TEXT("顺手把杂活推给陈哥：陈哥锅 +1，KPI +1！"),
			MakeAttr(1, 0, 0), EShiftColleagueId::Chen, 1)));

	// 卡2背面分支：小李快哭 -> 继续压榨加锅 / 变脸慈祥导师消锅
	ReplyGroups.FindOrAdd(GroupC2Back).Add(MakeBranch(
		GroupC2Back,
		TEXT("工位旁的小李"),
		TEXT("[小李委屈] 哥……我手头还有三个报告没写完，真的搞不定呜呜……"),
		MakeChoice(
			TEXT("继续压榨（硬派给他）"),
			TEXT("年轻人多锻炼是好事，今晚必须交！"),
			TEXT("怨气飙升：小李锅 +1，且向 HR 吐槽致你黑锅 +1。"),
			MakeAttr(0, 0, 1), EShiftColleagueId::Li, 1),
		MakeChoice(
			TEXT("SHIFT 变脸：温柔安抚小李"),
			TEXT("别哭别哭，核心我来扛，你帮跑个小脚本就行~"),
			TEXT("慈祥导师人设拉满！小李感激涕零消 1 格锅，KPI +1，精力 +1！"),
			MakeAttr(1, 1, 0), EShiftColleagueId::Li, -1)));

	// ================= 4. 两张双面测试卡牌桩 =================
	{
		// 卡牌 1：仅适配 TypeA / TypeB（打到 TypeC 上将触发“不切题跳过反转强扣”）
		FShiftCardDefinition Card1{};
		Card1.CardId = FName(TEXT("stub_card_1"));
		Card1.CardTitle = FText::FromString(TEXT("[业务卡] 排查系统故障"));
		Card1.FitEventTypes = { EShiftEventType::TypeA, EShiftEventType::TypeB };

		Card1.FrontSide.CardType = FText::FromString(TEXT("认怂·自扛"));
		Card1.FrontSide.CardDesc = FText::FromString(TEXT("怪我没考虑周全，今晚我熬夜排查！"));
		Card1.FrontSide.CardAttribute = MakeAttr(1, -1, 0);
		Card1.FrontSide.TargetColleagueId = EShiftColleagueId::None;
		Card1.FrontSide.ColleagueBlame = 0;
		Card1.FrontSide.ReplyGroupId = GroupC1Front;

		Card1.BackSide.CardType = FText::FromString(TEXT("甩锅·老张"));
		Card1.BackSide.CardDesc = FText::FromString(TEXT("查出来了，是老张留下的祖传屎山！"));
		Card1.BackSide.CardAttribute = MakeAttr(1, 0, -1);
		Card1.BackSide.TargetColleagueId = EShiftColleagueId::Zhang;
		Card1.BackSide.ColleagueBlame = 1;
		Card1.BackSide.ReplyGroupId = GroupC1Back;

		Cards.Add(Card1);
	}

	{
		// 卡牌 2：FitEventTypes 留空（通用牌，任意事件均切题进入二段）
		FShiftCardDefinition Card2{};
		Card2.CardId = FName(TEXT("stub_card_2"));
		Card2.CardTitle = FText::FromString(TEXT("[通用卡] 咖啡与新人的艺术"));
		Card2.FitEventTypes.Empty();

		Card2.FrontSide.CardType = FText::FromString(TEXT("认怂·摸鱼"));
		Card2.FrontSide.CardDesc = FText::FromString(TEXT("大家辛苦了，先点杯咖啡缓一缓~"));
		Card2.FrontSide.CardAttribute = MakeAttr(0, 1, -1);
		Card2.FrontSide.TargetColleagueId = EShiftColleagueId::None;
		Card2.FrontSide.ColleagueBlame = 0;
		Card2.FrontSide.ReplyGroupId = GroupC2Front;

		Card2.BackSide.CardType = FText::FromString(TEXT("甩锅·小李"));
		Card2.BackSide.CardDesc = FText::FromString(TEXT("这活正好交给小李练练手！"));
		Card2.BackSide.CardAttribute = MakeAttr(1, 1, 0);
		Card2.BackSide.TargetColleagueId = EShiftColleagueId::Li;
		Card2.BackSide.ColleagueBlame = 1;
		Card2.BackSide.ReplyGroupId = GroupC2Back;

		Cards.Add(Card2);
	}
}

bool UShiftGameDataAsset::GetCardDefinition(FName CardId, FShiftCardDefinition& OutDef) const
{
	if (!Cards.IsEmpty())
	{
		for (const FShiftCardDefinition& Card : Cards)
		{
			if (CardId == Card.CardId)
			{
				OutDef = Card;
				return true;
			}
		}
	}
	
	return false;
}

bool UShiftGameDataAsset::GetColleagueDefinition(EShiftColleagueId ColleagueId, FShiftColleagueDefinition& OutDef) const
{
	if (!Colleagues.IsEmpty())
	{
		for (const FShiftColleagueDefinition& Colleague : Colleagues)
		{
			if (ColleagueId == Colleague.ColleagueId)
			{
				OutDef = Colleague;
				return true;
			}
		}
	}
	return false;
}

void UShiftGameDataAsset::GetEventsByType(EShiftEventType Type, TArray<FShiftEventDefinition>& OutEvents) const
{
	OutEvents.Empty();
	if (!Events.IsEmpty())
	{
		for (const FShiftEventDefinition& Event : Events)
		{
			if (Type == Event.EventType)
			{
				OutEvents.Add(Event);
			}
		}
	}
}

void UShiftGameDataAsset::GetReplyBranchesByGroup(FName ReplyGroupId, TArray<FShiftReplyBranch>& OutBranches) const
{
	OutBranches.Empty();
	if (const TArray< FShiftReplyBranch>* Found = ReplyGroups.Find(ReplyGroupId))
	{
		OutBranches = *Found;
	}
}
