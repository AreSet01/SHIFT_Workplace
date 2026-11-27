// Fill out your copyright notice in the Description page of Project Settings.


#include "Data/ShiftGameDataAsset.h"

UShiftGameDataAsset::UShiftGameDataAsset()
{
	MaxAttributes = { 6,8,8 };
	ReplyTypeErrorPunish = { 0,-1,1 };
	LowKPIOvertimePunish = { 0,0,0 };
	OvertimeEnergyRecoveryPenalty = 2;
	HighBlameScoldingThreshold = 4;
	HighBlameScoldingPunish = { 0,0,1 };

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

	if (PerkTable)
	{
		TArray<FShiftPerkDefinition*> Rows;
		PerkTable->GetAllRows<FShiftPerkDefinition>(FS, Rows);
		if (!Rows.IsEmpty())
		{
			Perks.Empty();
			for (const FShiftPerkDefinition* Row : Rows)
			{
				if (Row && !Row->PerkId.IsNone())
				{
					Perks.Add(*Row);
				}
			}
		}
	}

	if (MorningStoryTable)
	{
		TArray<FShiftMorningLineDefinition*> Rows;
		MorningStoryTable->GetAllRows<FShiftMorningLineDefinition>(FS, Rows);
		if (!Rows.IsEmpty())
		{
			MorningStoryLines.Empty();
			for (const FShiftMorningLineDefinition* Row : Rows)
			{
				if (Row && !Row->LineText.IsEmpty())
				{
					MorningStoryLines.Add(*Row);
				}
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
		Li.BoomDesc = FText::FromString(TEXT("[测试桩] 小李破防离场：黑锅+2。"));
		Li.CoverShiftDesc = FText::FromString(TEXT("[测试桩] 小李顶班：免除未满 KPI 强制加班，明早精力照常回满。"));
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
		Zhang.BoomDesc = FText::FromString(TEXT("[测试桩] 老张破防跑路：黑锅+2，KPI-1。"));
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
		Chen.BoomDesc = FText::FromString(TEXT("[测试桩] 陈哥破防不离场：精力-2，黑锅+1，陈哥锅槽清零。"));
		Chen.CoverShiftDesc = FText::FromString(TEXT("[测试桩] 陈哥顶班：免除高黑锅日终训话加锅惩罚。"));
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

	AddStubEvent(TEXT("stub_ev_a"), EShiftEventType::TypeA, TEXT("王总监"), TEXT("部门总监"),
		TEXT("[测试事件A·稳步推进] 今天必须把核心模块交付上线！"),
		MakeAttr(0, 2, 1), TEXT("[摸鱼A] 躲进茶水间带薪摸鱼，精力+2，黑锅+1。"));

	AddStubEvent(TEXT("stub_ev_b"), EShiftEventType::TypeB, TEXT("陈哥"), TEXT("产品经理"),
		TEXT("[测试事件B·翻车倒后] 需求有变，代码全部回滚重写！"),
		MakeAttr(-1, 2, 1), TEXT("[摸鱼B] 假装没看见群消息先喘口气，KPI-1，精力+2，黑锅+1。"));

	AddStubEvent(TEXT("stub_ev_c"), EShiftEventType::TypeC, TEXT("HR姐姐"), TEXT("人事专员"),
		TEXT("[测试事件C·飞来横事] 下午全员360绩效互评会开麦发言哦~"),
		MakeAttr(0, 2, 0), TEXT("[摸鱼C] 戴上耳机假装开会放空大脑，精力+2。"));

	// ================= 3. 分组回复池桩 (4 组共 5 条二段交锋分支) =================
	const FName GroupC1Front(TEXT("stub_c1_front"));
	const FName GroupC1Back(TEXT("stub_c1_back"));
	const FName GroupC2Front(TEXT("stub_c2_front"));
	const FName GroupC2Back(TEXT("stub_c2_back"));

	// 卡1正面分支0：对方得寸进尺 -> 顺着吃亏 / 变脸甩锅老张大赚
	ReplyGroups.FindOrAdd(GroupC1Front).Add(MakeBranch(
		GroupC1Front,
		TEXT("王总监"),
		TEXT("[分支0·得寸进尺] 既然你主动认错，这次扣绩效也全算你头上！"),
		MakeChoice(
			TEXT("维持认怂（顺着认罚）"),
			TEXT("好的总监，我深刻检讨……"),
			TEXT("吃哑巴亏：黑锅额外 +1。"),
			MakeAttr(0, 0, 1)),
		MakeChoice(
			TEXT("SHIFT 变脸：甩锅给老张"),
			TEXT("等等总监！刚查出日志其实是老张底层埋的雷！"),
			TEXT("欲擒故纵反杀成功！总监转头追责老张：老张锅+1，自身黑锅-1，精力+1！"),
			MakeAttr(0, 1, -1), EShiftColleagueId::Zhang, 1)));

	// 卡1正面分支1：对方满意试探 -> 顺着拿赏 / 盲目变脸撞枪口
	ReplyGroups.FindOrAdd(GroupC1Front).Add(MakeBranch(
		GroupC1Front,
		TEXT("王总监"),
		TEXT("[分支1·满意试探] 勇于担当态度不错！我最讨厌往同事身上泼脏水的人。"),
		MakeChoice(
			TEXT("维持认怂（顺着认罚）"),
			TEXT("分内之事，我这就抓紧修完上线！"),
			TEXT("总监十分赏识：KPI +1，精力 +1！"),
			MakeAttr(1, 1, 0)),
		MakeChoice(
			TEXT("SHIFT 变脸：甩锅给老张"),
			TEXT("等等总监！刚查出日志其实是老张底层埋的雷！"),
			TEXT("撞在枪口上！总监怒斥你出尔反尔：自身黑锅 +2，精力 -1。"),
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

	InitDefaultPerkPool();
	InitDefaultMorningStoryPool();
}

void UShiftGameDataAsset::InitDefaultPerkPool()
{
	Perks.Empty();

	auto AddPerk = [this](
		const TCHAR* Id,
		const TCHAR* Title,
		const TCHAR* TagLabel,
		const TCHAR* EffectDesc,
		const TCHAR* FlavorText,
		EShiftPerkCategory Category,
		EShiftPerkEffectType EffectType,
		EShiftPerkIconType IconType,
		int32 Magnitude,
		int32 DailyCharges,
		bool bDarkStyle)
	{
		FShiftPerkDefinition Def{};
		Def.PerkId = FName(Id);
		Def.Title = FText::FromString(Title);
		Def.TagLabel = FText::FromString(TagLabel);
		Def.EffectDesc = FText::FromString(EffectDesc);
		Def.FlavorText = FText::FromString(FlavorText);
		Def.Category = Category;
		Def.EffectType = EffectType;
		Def.IconType = IconType;
		Def.Magnitude = Magnitude;
		Def.DailyCharges = DailyCharges;
		Def.bUseDarkCardStyle = bDarkStyle;
		Perks.Add(Def);
	};

	// --- 10 条常驻被动词条（本局不重复抽取） ---
	AddPerk(
		TEXT("perk_p_shift_kpi"),
		TEXT("影帝的自我修养"),
		TEXT("变脸"),
		TEXT("每天首次按 SHIFT 当场变脸且未加黑锅时，额外 KPI+1。"),
		TEXT("奥斯卡欠打工人们一座小金人。"),
		EShiftPerkCategory::Passive,
		EShiftPerkEffectType::DailyFirstCleanShiftBonusKPI,
		EShiftPerkIconType::ShiftArrow,
		1, 1, true);

	AddPerk(
		TEXT("perk_p_defuse_free"),
		TEXT("打一巴掌给颗糖"),
		TEXT("变脸"),
		TEXT("背面起手后按 SHIFT 赔笑拆弹时，免除此次精力消耗。"),
		TEXT("只要翻脸够快，尴尬就追不上你。"),
		EShiftPerkCategory::Passive,
		EShiftPerkEffectType::FreeBackShiftDefuse,
		EShiftPerkIconType::ShiftArrow,
		1, 0, true);

	AddPerk(
		TEXT("perk_p_honest_energy"),
		TEXT("老实人红利"),
		TEXT("认怂"),
		TEXT("每天首次以正面牌维持原态度且未受罚时，额外精力+1。"),
		TEXT("偶尔真情实感干活，反而把领导整不会了。"),
		EShiftPerkCategory::Passive,
		EShiftPerkEffectType::DailyFirstCleanFrontKeepBonusEnergy,
		EShiftPerkIconType::San,
		1, 1, false);

	AddPerk(
		TEXT("perk_p_universal_talk"),
		TEXT("万能话术模板"),
		TEXT("容错"),
		TEXT("每天首次打出不切题卡牌时，不触发惩罚，改为强行切题结算。"),
		TEXT("不管领导问什么，先对齐一下底层抓手和闭环赋能。"),
		EShiftPerkCategory::Passive,
		EShiftPerkEffectType::DailyFirstMismatchAsRelevant,
		EShiftPerkIconType::KPI,
		1, 1, false);

	AddPerk(
		TEXT("perk_p_privacy_screen"),
		TEXT("防窥屏贴膜"),
		TEXT("摸鱼"),
		TEXT("每天首次选择摸鱼跳过阶段时，免除该事件的黑锅惩罚。"),
		TEXT("斜看一片漆黑，老板以为你在疯狂查报错日志。"),
		EShiftPerkCategory::Passive,
		EShiftPerkEffectType::DailyFirstSlackNoBlame,
		EShiftPerkIconType::Slacking,
		1, 1, false);

	AddPerk(
		TEXT("perk_p_big_drawer"),
		TEXT("大号工位抽屉"),
		TEXT("手牌"),
		TEXT("手牌上限永久 +1（4 -> 5 张），早会与摸鱼重抽多拿 1 张。"),
		TEXT("抽屉里塞满备选方案，心里彻底不慌。"),
		EShiftPerkCategory::Passive,
		EShiftPerkEffectType::MaxHandSizeBonus,
		EShiftPerkIconType::ClockOut,
		1, 0, false);

	AddPerk(
		TEXT("perk_p_triple_coffee"),
		TEXT("三倍浓缩冰美式"),
		TEXT("精力"),
		TEXT("精力上限永久 +2（8 -> 10 格），次日早会按新上限回满。"),
		TEXT("血管里流的不是血，是纯正的美式萃取液。"),
		EShiftPerkCategory::Passive,
		EShiftPerkEffectType::MaxEnergyBonus,
		EShiftPerkIconType::San,
		2, 0, false);

	AddPerk(
		TEXT("perk_p_pie_master"),
		TEXT("画饼安抚大师"),
		TEXT("控温"),
		TEXT("所有同事满锅破防上限 +1（4 -> 5 格），顶班安全区扩至 1~4 格。"),
		TEXT("这锅先放你这锻炼锻炼，明年晋升我重点提名你！"),
		EShiftPerkCategory::Passive,
		EShiftPerkEffectType::MaxColleagueBlameBonus,
		EShiftPerkIconType::BoomWarn,
		1, 0, true);

	AddPerk(
		TEXT("perk_p_team_building"),
		TEXT("团建画饼券"),
		TEXT("顶班"),
		TEXT("日终结算时，若有 2 位及以上同事顶班，额外自身黑锅-1。"),
		TEXT("大家一起熬夜查故障，这叫有凝聚力的狼性团队！"),
		EShiftPerkCategory::Passive,
		EShiftPerkEffectType::EndOfDayMultiCoverReduceBlame,
		EShiftPerkIconType::TargetCrosshair,
		1, 0, false);

	AddPerk(
		TEXT("perk_p_thick_pot_paint"),
		TEXT("厚黑锅底漆"),
		TEXT("抗压"),
		TEXT("每天首次使自身黑锅增加时，抵消 1 点黑锅。"),
		TEXT("工位摸爬滚打三年，脸皮已自动镀上不粘锅涂层。"),
		EShiftPerkCategory::Passive,
		EShiftPerkEffectType::DailyFirstBlameShield,
		EShiftPerkIconType::Blame,
		1, 1, true);

	// --- 7 条一次性即时选项（按当前局势智能过滤） ---
	AddPerk(
		TEXT("perk_i_headstart_kpi"),
		TEXT("提前抢跑偷步"),
		TEXT("抢跑"),
		TEXT("明日早会开局直接自带 KPI+2。"),
		TEXT("昨晚趁大家下班，顺手把明天的周报提前写好了。"),
		EShiftPerkCategory::Instant,
		EShiftPerkEffectType::NextDayBonusKPI,
		EShiftPerkIconType::KPI,
		2, 0, false);

	AddPerk(
		TEXT("perk_i_boss_pie"),
		TEXT("老板画的绩效饼"),
		TEXT("补给"),
		TEXT("明日开局自带 KPI+1，且立即消除自身黑锅-1。"),
		TEXT("虽然饼吃不饱，但至少今晚能少挨一顿骂。"),
		EShiftPerkCategory::Instant,
		EShiftPerkEffectType::NextDayKPIAndReduceBlame,
		EShiftPerkIconType::KPI,
		1, 0, false);

	AddPerk(
		TEXT("perk_i_milk_tea"),
		TEXT("请全员喝奶茶"),
		TEXT("安抚"),
		TEXT("所有在岗同事锅槽额外 -1，且自身黑锅 -1。"),
		TEXT("职场没有一杯全糖去冰加珍珠化解不了的怨气。"),
		EShiftPerkCategory::Instant,
		EShiftPerkEffectType::CalmAllColleaguesAndSelfBlame,
		EShiftPerkIconType::Slacking,
		1, 0, false);

	AddPerk(
		TEXT("perk_i_delete_logs"),
		TEXT("偷偷删日志"),
		TEXT("消锅"),
		TEXT("立即消除自身黑锅 -2。"),
		TEXT("只要操作记录看不见，那线上告警就没发生过。"),
		EShiftPerkCategory::Instant,
		EShiftPerkEffectType::ReducePlayerBlame,
		EShiftPerkIconType::Blame,
		2, 0, true);

	AddPerk(
		TEXT("perk_i_hr_recall"),
		TEXT("HR 紧急捞人"),
		TEXT("救急"),
		TEXT("立即召回 1 位已离场同事满血归位（锅槽清零）。"),
		TEXT("HR 画了一张更大的饼，连夜把人劝回工位了。"),
		EShiftPerkCategory::Instant,
		EShiftPerkEffectType::RecallLeftColleague,
		EShiftPerkIconType::TargetCrosshair,
		1, 0, false);

	AddPerk(
		TEXT("perk_i_overtime_sub"),
		TEXT("外包代打救火"),
		TEXT("救急"),
		TEXT("抵消今晚强制加班惩罚（明早满精），并赠明日 KPI+1。"),
		TEXT("花小钱保大命，明天照样精神抖擞准点摸鱼。"),
		EShiftPerkCategory::Instant,
		EShiftPerkEffectType::CancelOvertimeAndBonusKPI,
		EShiftPerkIconType::ClockOut,
		1, 0, false);

	AddPerk(
		TEXT("perk_i_red_bull"),
		TEXT("续命红牛一箱"),
		TEXT("保命"),
		TEXT("重置【濒死摸鱼锁血】保命机会，并赠明日 KPI+1。"),
		TEXT("困到灵魂出窍的时候，一罐冰红牛直接原地复活。"),
		EShiftPerkCategory::Instant,
		EShiftPerkEffectType::RestoreSecondWindAndBonusKPI,
		EShiftPerkIconType::San,
		1, 0, false);
}

void UShiftGameDataAsset::InitDefaultMorningStoryPool()
{
	MorningStoryLines.Empty();

	auto AddLine = [this](
		int32 InDay,
		int32 InOrder,
		const TCHAR* InSubtitle,
		EShiftMorningSpeaker InSpeaker,
		const TCHAR* InName,
		const TCHAR* InRole,
		bool bInAngry,
		const TCHAR* InText,
		const TCHAR* InDarkThought = TEXT(""),
		EShiftMorningSpeaker InFallbackSpeaker = EShiftMorningSpeaker::Chen,
		const TCHAR* InFallbackText = TEXT(""))
	{
		FShiftMorningLineDefinition Line{};
		Line.DayIndex = InDay;
		Line.LineOrder = InOrder;
		Line.ChapterSubtitle = FText::FromString(InSubtitle);
		Line.Speaker = InSpeaker;
		Line.SpeakerName = FText::FromString(InName);
		Line.SpeakerRole = FText::FromString(InRole);
		Line.bAngryExpression = bInAngry;
		Line.LineText = FText::FromString(InText);
		Line.DarkThoughtText = FText::FromString(InDarkThought);
		Line.FallbackSpeakerIfLeft = InFallbackSpeaker;
		Line.FallbackLineIfLeft = FText::FromString(InFallbackText);
		MorningStoryLines.Add(Line);
	};

	// ==================== DAY 1 · 周一｜全栈接盘侠 ====================
	AddLine(0, 10, TEXT("全栈接盘侠"), EShiftMorningSpeaker::HR, TEXT("HR姐姐"), TEXT("人事专员"), false,
		TEXT("欢迎咱们新入职的超级全栈！前后端、运维、安全、脚本你样样精通，左边是实习生小李，右边是驻场老张，那头是产品经理陈哥哦~"));
	AddLine(0, 20, TEXT("全栈接盘侠"), EShiftMorningSpeaker::Chen, TEXT("陈哥"), TEXT("产品经理"), false,
		TEXT("超级全栈大佬你好！我是产品经理陈哥，以后画页面写接口做埋点全拜托你啦——放心我需求极度稳定，只要总监别突然改主意就行。"));
	AddLine(0, 30, TEXT("全栈接盘侠"), EShiftMorningSpeaker::Boss, TEXT("王总监"), TEXT("部门总监"), false,
		TEXT("人齐了正好！既然你超级全栈什么都会，本周五集团年度大版本汇报，核心支付全链路这五天必须稳稳落地，谁都别给我掉链子！"));
	AddLine(0, 40, TEXT("全栈接盘侠"), EShiftMorningSpeaker::Player, TEXT("我"), TEXT("超级全栈"), false,
		TEXT("请总监和各位放心！前后端运维我全兜得住，保证准时把核心版本稳稳交付上线！"),
		TEXT("（简历写太满被当成全能驴拉磨了？什么都会不代表啥都我扛，先观察下周围三位谁最好分锅……）"));

	// ==================== DAY 2 · 周二｜需求大挪移 ====================
	AddLine(1, 10, TEXT("需求大挪移"), EShiftMorningSpeaker::Chen, TEXT("陈哥"), TEXT("产品经理"), false,
		TEXT("早啊各位！昨晚总监刷短视频突发奇想，咱们的核心交互流程微调了八成，我刚把新版原型扔大群里啦~"));
	AddLine(1, 20, TEXT("需求大挪移"), EShiftMorningSpeaker::Zhang, TEXT("老张"), TEXT("驻场开发"), true,
		TEXT("微调八成？！这套祖传接口动一行就要雪崩，谁爱改谁改，先说好出了事别往我头上扣锅！"),
		TEXT(""),
		EShiftMorningSpeaker::Chen,
		TEXT("呃……老张工位都搬空了，他留下的底层逻辑也没写注释，今天看来全靠你这位超级全栈挑大梁啦~"));
	AddLine(1, 40, TEXT("需求大挪移"), EShiftMorningSpeaker::Player, TEXT("我"), TEXT("超级全栈"), false,
		TEXT("没问题陈哥，前后端联动影响面我一并评估，马上按新原型拉齐颗粒度！"),
		TEXT("（微调八成叫微调？待会儿哪行报错我就按 SHIFT 把飞书聊天截图直接糊你脸上！）"));

	// ==================== DAY 3 · 周三｜周中大高压 ====================
	AddLine(2, 10, TEXT("周中大高压"), EShiftMorningSpeaker::HR, TEXT("HR姐姐"), TEXT("人事专员"), false,
		TEXT("周中早安~ 今天人事考勤核查和 360 绩效互评扎堆，另外人事这边每周都会重点复盘大家的【自身黑锅】余额哦~"));
	AddLine(2, 20, TEXT("周中大高压"), EShiftMorningSpeaker::Li, TEXT("小李"), TEXT("校招新人"), false,
		TEXT("哥……我早上刚坐下就被塞了三份报表和两个压测脚本，再出点线上事故我转正答辩真的要凉了呜呜……"),
		TEXT(""),
		EShiftMorningSpeaker::HR,
		TEXT("说起来小李请假离职后，组里好多跑腿和杂活都没人接了，大家今天可得自己多担待点呀~"));
	AddLine(2, 40, TEXT("周中大高压"), EShiftMorningSpeaker::Player, TEXT("我"), TEXT("超级全栈"), false,
		TEXT("谢谢 HR 姐提醒，能用脚本自动化的我都顺手帮大家扛着，一起稳稳撑过周中！"),
		TEXT("（才周三就高压拉满……今天得精准控温，既让同事下班替我顶班，又别把人逼得当场破防！）"));

	// ==================== DAY 4 · 周四｜决战前夜 ====================
	AddLine(3, 10, TEXT("决战前夜"), EShiftMorningSpeaker::Boss, TEXT("王总监"), TEXT("部门总监"), true,
		TEXT("离明天的集团终审只剩最后二十四小时了！今天必须封版跑通全链路，谁的模块敢在演示前冒红灯，直接年终打 C！"));
	AddLine(3, 20, TEXT("决战前夜"), EShiftMorningSpeaker::Chen, TEXT("陈哥"), TEXT("产品经理"), false,
		TEXT("总监您放宽心，验收口径我都口头对齐得明明白白了！至于前后端运维稳不稳嘛，全看咱们超级全栈的手艺咯~"));
	AddLine(3, 40, TEXT("决战前夜"), EShiftMorningSpeaker::Player, TEXT("我"), TEXT("超级全栈"), false,
		TEXT("收到总监！今天前后端链路和线上告警我全盯着，保证明天的集团演示零失误！"),
		TEXT("（口头对齐？好家伙陈哥提前把自己摘得一干二净，今天谁惹我谁就留下来给我顶班！）"));

	// ==================== DAY 5 · 周五｜终局渡劫日 ====================
	AddLine(4, 10, TEXT("终局渡劫日"), EShiftMorningSpeaker::Boss, TEXT("王总监"), TEXT("部门总监"), false,
		TEXT("大老板今天亲自巡场盯盘！扛过最后这六个时段，今晚六点半全组就能准点解放过周末——都给我打起十二分精神！"));
	AddLine(4, 20, TEXT("终局渡劫日"), EShiftMorningSpeaker::Li, TEXT("小李"), TEXT("校招新人"), false,
		TEXT("终于熬到周五了哥！咱们今天稳扎稳打别出幺蛾子，今晚准点下班一起去吃顿好的！"),
		TEXT(""),
		EShiftMorningSpeaker::Zhang,
		TEXT("小李都走了，就剩咱们几个老伙计扛最后一天了——兄弟你今天手下留情，别把我逼得也提桶跑路啊！"));
	AddLine(4, 40, TEXT("终局渡劫日"), EShiftMorningSpeaker::Player, TEXT("我"), TEXT("超级全栈"), false,
		TEXT("熬过今天就是胜利！保证站好本周最后一班岗，给集团交出一份满分答卷！"),
		TEXT("（只剩最后 6 个时段了！全栈能写代码也能甩锅，今晚 18:30 我必须活着准点打卡下班！）"));
}

void UShiftGameDataAsset::GetMorningStoryLinesForDay(int32 InDayIndex, TArray<FShiftMorningLineDefinition>& OutLines) const
{
	OutLines.Empty();
	for (const FShiftMorningLineDefinition& Line : MorningStoryLines)
	{
		if (Line.DayIndex == InDayIndex)
		{
			OutLines.Add(Line);
		}
	}
	OutLines.Sort([](const FShiftMorningLineDefinition& A, const FShiftMorningLineDefinition& B)
	{
		return A.LineOrder < B.LineOrder;
	});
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
