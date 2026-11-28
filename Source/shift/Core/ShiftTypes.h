#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "ShiftTypes.generated.h"

// 界面与数据表语言
UENUM(BlueprintType)
enum class EShiftLanguage : uint8
{
	English = 0 UMETA(DisplayName = "English"),
	ChineseSimplified = 1 UMETA(DisplayName = "简体中文")
};

// 同事ID
UENUM(BlueprintType)
enum class EShiftColleagueId : uint8
{
	None = 0 UMETA(DisplayName = "无"),
	Li UMETA(DisplayName = "实习生·小李"),
	Zhang UMETA(DisplayName = "驻场外包·老张"),
	Chen UMETA(DisplayName = "甩手产品·陈哥")
};

// 事件类型
UENUM(BlueprintType)
enum class EShiftEventType : uint8
{
	TypeA UMETA(DisplayName = "稳步推进"),
	TypeB UMETA(DisplayName = "翻车倒后"),
	TypeC UMETA(DisplayName = "飞来横事")
};


// 交互状态的切换
UENUM(BlueprintType)
enum class EShiftFlowState : uint8
{
	HandReady = 0 UMETA(DisplayName = "出牌"),
	ShiftChoosing UMETA(DisplayName = "反转选择"),
	ShiftResult UMETA(DisplayName = "反转揭晓"),
	ModalPopup UMETA(DisplayName = "模态弹窗"),
	DailyDraft UMETA(DisplayName = "每日锦囊三选一"),
	TitleScreen UMETA(DisplayName = "开始标题界面"),
	MorningStory UMETA(DisplayName = "每日早会剧场")
};

// 模态弹窗类型
UENUM(BlueprintType)
enum class EShiftModalType : uint8
{
	None = 0 UMETA(DisplayName = "无"),
	GameIntro UMETA(DisplayName = "引导"),
	DaySummary UMETA(DisplayName = "单日结算"),
	Victory UMETA(DisplayName = "周五休假"),
	ColleagueBoom UMETA(DisplayName = "同事发火"),
	GameOver_Dismissal UMETA(DisplayName = "被开除"),
	GameOver_Overwork UMETA(DisplayName = "过劳")
};

// [V3.6] 语义化交互反馈分级（彻底区分出牌、翻面、答错、二段逆转、甩锅与爆煲表现）
UENUM(BlueprintType)
enum class EShiftFeedbackCue : uint8
{
	None = 0 UMETA(DisplayName = "无"),
	CardPlaySnap UMETA(DisplayName = "出牌递交"),
	GlobalFaceFlip UMETA(DisplayName = "全局翻面"),
	KeepReplyCommit UMETA(DisplayName = "顺着说确认"),
	MismatchReject UMETA(DisplayName = "答非所问/拦截"),
	ConfrontationShift UMETA(DisplayName = "二段当场变脸"),
	BlameSpike UMETA(DisplayName = "甩锅命中"),
	ColleagueBoom UMETA(DisplayName = "同事爆煲")
};

// [V4.2] 每阶段手牌刷新类型（驱动常规单补滑入+NEW角标 vs 摸鱼/换日整手重洗收牌发牌动效）
UENUM(BlueprintType)
enum class EShiftHandRefreshKind : uint8
{
	None = 0 UMETA(DisplayName = "无"),
	SingleDraw UMETA(DisplayName = "常规补牌"),
	FullRedraw UMETA(DisplayName = "整手重洗")
};

// [V3.6] 交互反馈载荷（驱动 3D 镜头/灯光分级联动、顶层漫画印章爆发与可选音效）
USTRUCT(BlueprintType)
struct FShiftFeedbackCueData
{
	GENERATED_BODY();

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftFeedbackCue Cue = EShiftFeedbackCue::None;

	/** 逆转印章短词（如「当场变脸！」「甩锅反转！」「我反对！」） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText StampLabel;

	/** 关联背锅同事（驱动镜头轻偏看向与工位铭牌锅槽弹跳） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftColleagueId TargetColleague = EShiftColleagueId::None;

	/** 是否转向腹黑态（供 GlobalFaceFlip 区分表->里 / 里->表） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsDarkTarget = false;

	/** 是否变脸反噬（霸气反转后实际被领导加锅，触发落地后的喜剧反差微抖） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsBackfire = false;

	/** [V5] 二段 [SHIFT] 长按蓄力拍桌强度（0.0 = 快点常规，0.0~1.0 = 蓄力满格，仅放大演出/震动/音效） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float ChargeAlpha = 0.0f;

	/** [V5] 当前「职场顺风」连准计数（驱动音高爬升、连击徽章与庆祝粒子加量） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ComboCount = 0;
};

// 同事日终顶班效果类型（在数据表中配置，驱动日终结算逻辑）
UENUM(BlueprintType)
enum class EShiftCoverShiftEffectType : uint8
{
	None = 0 UMETA(DisplayName = "无顶班效果"),
	ShieldLowKPIOvertime UMETA(DisplayName = "抵挡未满KPI加班惩罚"),
	ModifyPlayerAttributes UMETA(DisplayName = "直接结算玩家属性增益"),
	ShieldHighBlameScolding UMETA(DisplayName = "抵挡高黑锅训话惩罚")
};

// 角色可变化属性
USTRUCT(BlueprintType)
struct FShiftStateAttribute
{
	GENERATED_BODY();
	// 进度
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 KPI = 0;
	// 精力
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Energy = 0;
	// 被责骂
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Blame = 0;

	bool IsZero() const
	{
		return KPI == 0 && Energy == 0 && Blame == 0;
	}

	FShiftStateAttribute& operator+=(const FShiftStateAttribute& Other)
	{
		KPI += Other.KPI;
		Energy += Other.Energy;
		Blame += Other.Blame;
		return *this;
	}
};

// 同事被甩锅后的怨念负面（每人对应一种针对玩家的短期负面，触发一次或赔笑拆弹即解除）
UENUM(BlueprintType)
enum class EShiftColleagueDebuffType : uint8
{
	None = 0 UMETA(DisplayName = "无"),
	Li_DoubleEnergyLoss UMETA(DisplayName = "小李怨念：下次精力减少翻倍"),
	Zhang_ReduceKPIGain UMETA(DisplayName = "老张摆烂：下次KPI增加-1"),
	Chen_ExtraBlameGain UMETA(DisplayName = "陈哥小报告：下次黑锅增加+1")
};

// 定义同事
USTRUCT(BlueprintType)
struct FShiftColleagueDefinition : public FTableRowBase
{
	GENERATED_BODY();

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftColleagueId ColleagueId = EShiftColleagueId::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText ShortName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText FullName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText BoomTitle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText BoomDesc;
	
	// 顶班自救描述
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText CoverShiftDesc;

	// 背锅值满后惩罚
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FShiftStateAttribute BoomPunish;

	// 满锅发火后是否离场（false 则不离场并清零锅槽）
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bLeavesOnBoom = true;

	// 顶班生效的最小背锅格数（安全区为 [CoverShiftMinBlame, MaxColleagueBlame - 1]）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "1"))
	int32 CoverShiftMinBlame = 1;

	// 日终顶班效果类型
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftCoverShiftEffectType CoverShiftEffectType = EShiftCoverShiftEffectType::None;

	// 当 CoverShiftEffectType == ModifyPlayerAttributes 时应用的玩家属性增益（例如消 1 格黑锅：{0, 0, -1}）
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FShiftStateAttribute CoverShiftBonus;

	// 被甩锅后挂给玩家的怨念负面类型
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftColleagueDebuffType DebuffType = EShiftColleagueDebuffType::None;

	// 怨念负面标题（如「小李怨念」「老张摆烂」「陈哥小报告」）
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText DebuffTitle;

	// 怨念底栏简短规则标签（如「下次耗精翻倍」「下次得KPI-1」「下次背锅+1」）
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText DebuffShortRule;

	// 怨念负面悬停详细说明
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText DebuffDesc;

	// 挂上怨念时的白板回显短提示（如「附加【小李怨念】：下次耗精翻倍」）
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText DebuffGrantToast;

	// 卡面悬停预警短句（如「小李怨念:本牌耗精翻倍」）
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText DebuffCardHint;
};

// 当前同事实例的一个状态
USTRUCT(BlueprintType)
struct FShiftColleagueRunTime
{
	GENERATED_BODY();
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftColleagueId ColleagueId = EShiftColleagueId::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CurrentBlame = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsLeaves = false;
};

// 反转阶段的选项 
USTRUCT(BlueprintType)
struct FShiftReplyChoice
{
	GENERATED_BODY();
	// 按钮态度提示
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText ChoiceLabel;
	// 玩家实际台词，选择后显示
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText PlayerSay;
	// 对方回答与结果旁白
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText ResultSummary;
	// 选项的追加值变化
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FShiftStateAttribute ChoiceAttribute;
	// 影响的同事
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftColleagueId ColleagueId = EShiftColleagueId::None;
	// 同事的背锅值变化
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ColleagueBlameChange = 0;
	// 同级冲突反噬时上司/HR 空降定责的发言人名称（留空则沿用原回应人）
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText InterjectSpeakerName;
	// 同级冲突反噬时上司/HR 空降定责的直接喊话（非空时于 ShiftResult 切换至左侧职聊窗定责）
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText InterjectQuote;
};
// 选项分支
USTRUCT(BlueprintType)
struct FShiftReplyBranch : public FTableRowBase
{
	
	GENERATED_BODY();
	// 给选项分组
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName ReplyGroupId;
	// 出牌后回话人名称
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText ResponderName;
	// 回应的台词
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText ReplyText;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FShiftReplyChoice KeepOption;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FShiftReplyChoice ShiftOption;

	// 运行时缓存的 DataTable RowName，用于语言切换时精确重水合当前分支
	FName BranchRowName;
};
// 卡牌的单面定义
USTRUCT(BlueprintType)
struct FShiftCardSide
{
	GENERATED_BODY();
	// 默认变更的值
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FShiftStateAttribute CardAttribute;
	// 卡牌类型注解
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText CardType;
	// 详细描述
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText CardDesc;
	// 卡面悬停/拖拽展示的 1~2 行精炼短句（留空时自动回退 CardDesc）
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText ConciseDesc;
	// 甩锅目标
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftColleagueId TargetColleagueId = EShiftColleagueId::None;
	// 甩锅扣除的值
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ColleagueBlame = 0;
	// 回复池
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName ReplyGroupId;
};
// 卡牌的定义
USTRUCT(BlueprintType)
struct FShiftCardDefinition : public FTableRowBase
{
	GENERATED_BODY();

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName CardId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText CardTitle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FShiftCardSide FrontSide;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FShiftCardSide BackSide;

	// 合适的卡牌类型，空则为通用
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<EShiftEventType> FitEventTypes;

	// 卡牌基础抽卡权重（默认 1.0，可在配表中按单卡稀有度微调；未配置列时自动采用默认值）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0.01"))
	float DrawWeight = 1.0f;
};
// 阶段事件的定义
USTRUCT(BlueprintType)
struct FShiftEventDefinition : public FTableRowBase
{
	GENERATED_BODY();
	// 事件唯一逻辑ID
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName EventId;
	// 事件类型
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftEventType EventType = EShiftEventType::TypeA;
	// 说话者名字
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText SpeakerName;
	// 说话者职称
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText SpeakerRole;
	// 详细的对话内容
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText DialogueText;
	// 气泡/职聊窗默认折叠态展示的 1~2 行精炼核心句（留空或与 DialogueText 相同时直接展示全文并隐藏展开提示）
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText ConciseText;
	// 原生惩罚，点硬抗的默认变换
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FShiftStateAttribute RawPunish;
	// 硬抗结果文案
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText RawReplyText;
};
// 卡牌运行时的实例
USTRUCT(BlueprintType)
struct FShiftHandCardInstance
{
	GENERATED_BODY();
	// 运行时唯一实例ID，单调递增
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 InstanceId = 0;
	// 静态卡牌引用，指向FShiftCardDefinition
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName CardId;
	// 翻面状态
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsFlipped = false;
};
// 打出卡牌以及最终结果上下文保存
USTRUCT(BlueprintType)
struct FShiftChoiceTimeInteraction
{
	GENERATED_BODY();
	// 打出的卡牌ID，供UI追溯
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName PlayedCardId;
	// 起手态度（翻面状态）
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bPlayedBackSide = false;
	// 当前随机抽中的回应分支
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FShiftReplyBranch CurrentBranch;
	// 当前抽中分支在 DataTable 中的 RowName
	UPROPERTY()
	FName CurrentBranchRowName;
	// 最终变量与否
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bChoseShiftFace = false;
	// 最终结果拷贝
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FShiftReplyChoice ChosenResult;
};
// [V5.1] 日终结算卡片与胶囊语义色档
UENUM(BlueprintType)
enum class EShiftSummaryTone : uint8
{
	Neutral = 0 UMETA(DisplayName = "中性"),
	Positive    UMETA(DisplayName = "正面收益"),
	Warning     UMETA(DisplayName = "预警提醒"),
	Danger      UMETA(DisplayName = "高压惩罚")
};

USTRUCT(BlueprintType)
struct FShiftSummaryChip
{
	GENERATED_BODY();

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Label;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftSummaryTone Tone = EShiftSummaryTone::Neutral;
};

USTRUCT(BlueprintType)
struct FShiftDaySummaryRow
{
	GENERATED_BODY();

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftSummaryTone RowTone = EShiftSummaryTone::Neutral;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FShiftSummaryChip> Chips;
};

USTRUCT(BlueprintType)
struct FShiftDaySummaryColleagueStatus
{
	GENERATED_BODY();

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftColleagueId ColleagueId = EShiftColleagueId::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText BadgeText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftSummaryTone Tone = EShiftSummaryTone::Neutral;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bHighlighted = false;
};

// 模态弹窗展示数据
USTRUCT(BlueprintType)
struct FShiftModalData
{
	GENERATED_BODY();
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftModalType ModalType = EShiftModalType::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FText> BodyText;
	// 底部交互提示
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText FooterPrompt;

	/** [V5.1] DaySummary 结构化结算视图数据（非空时启用清晰分层卡片 + 头像状态签 + 明日变动胶囊） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bHasStructuredDaySummary = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText PlayerStatusBadge;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftSummaryTone PlayerStatusTone = EShiftSummaryTone::Neutral;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FShiftDaySummaryColleagueStatus> ColleagueStatuses;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FShiftDaySummaryRow> SummaryRows;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText TomorrowHeader;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FShiftSummaryChip> TomorrowChips;

	/** [V5.2] 三大结局（Victory / Overwork / Dismissal）2x3 像素图标战报结构化数据 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bHasStructuredEndingReport = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText EndingVerdictLine;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText EndingCareerTitle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FShiftSummaryChip> EndingHighlightChips;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<uint8> EndingHighlightIcons;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FText> EndingStatValues;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FText> EndingStatLabels;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<uint8> EndingStatIcons;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<EShiftSummaryTone> EndingStatTones;

	/** [V5.2] 同事破防（ColleagueBoom）图标化惩罚胶囊结构化数据 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bHasStructuredBoomReport = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText BoomHeadline;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FShiftSummaryChip> BoomPunishChips;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<uint8> BoomPunishIcons;
};

// =========================================================================
// 每日下班 3 选 1 职场锦囊（轻度 Roguelike 被动词条 / 一次性即时补给）
// =========================================================================

// 锦囊类别
UENUM(BlueprintType)
enum class EShiftPerkCategory : uint8
{
	Passive = 0 UMETA(DisplayName = "常驻被动"),
	Instant UMETA(DisplayName = "一次性即时")
};

// 锦囊语义图标（直接映射到 DA_ShiftUITheme 存量 32x32 像素图标）
UENUM(BlueprintType)
enum class EShiftPerkIconType : uint8
{
	KPI = 0 UMETA(DisplayName = "KPI图标"),
	San UMETA(DisplayName = "精力图标"),
	Blame UMETA(DisplayName = "黑锅图标"),
	ShiftArrow UMETA(DisplayName = "变脸图标"),
	Slacking UMETA(DisplayName = "摸鱼图标"),
	ClockOut UMETA(DisplayName = "打卡图标"),
	TargetCrosshair UMETA(DisplayName = "同事准星"),
	BoomWarn UMETA(DisplayName = "爆煲预警")
};

// 锦囊效果类型（驱动 UShiftGameSubsystem 各阶段钩子）
UENUM(BlueprintType)
enum class EShiftPerkEffectType : uint8
{
	None = 0 UMETA(DisplayName = "无"),

	// --- 常驻被动 (10) ---
	DailyFirstCleanShiftBonusKPI UMETA(DisplayName = "每日首次安全变脸KPI+N"),
	FreeBackShiftDefuse UMETA(DisplayName = "背面赔笑拆弹免耗精力"),
	DailyFirstCleanFrontKeepBonusEnergy UMETA(DisplayName = "每日首次正面顺着说精力+N"),
	DailyFirstMismatchAsRelevant UMETA(DisplayName = "每日首次不切题强行切题"),
	DailyFirstSlackNoBlame UMETA(DisplayName = "每日首次摸鱼免黑锅"),
	MaxHandSizeBonus UMETA(DisplayName = "手牌上限+N"),
	MaxEnergyBonus UMETA(DisplayName = "精力上限+N"),
	MaxColleagueBlameBonus UMETA(DisplayName = "同事爆煲上限+N"),
	EndOfDayMultiCoverReduceBlame UMETA(DisplayName = "双人以上顶班额外消锅N"),
	DailyFirstBlameShield UMETA(DisplayName = "每日首次加锅抵消N点"),

	// --- 一次性即时 (7) ---
	NextDayBonusKPI UMETA(DisplayName = "明日开局自带KPI+N"),
	NextDayKPIAndReduceBlame UMETA(DisplayName = "明日KPI+N且立即消锅N"),
	CalmAllColleaguesAndSelfBlame UMETA(DisplayName = "全员同事消锅N且自身消锅N"),
	ReducePlayerBlame UMETA(DisplayName = "立即消除自身黑锅N"),
	RecallLeftColleague UMETA(DisplayName = "召回1名已离场同事"),
	CancelOvertimeAndBonusKPI UMETA(DisplayName = "免除今晚加班且明日KPI+N"),
	RestoreSecondWindAndBonusKPI UMETA(DisplayName = "重置濒死锁血且明日KPI+N")
};

// 锦囊静态定义（支持 DT_ShiftPerks.csv 导入或内置默认初始化）
USTRUCT(BlueprintType)
struct FShiftPerkDefinition : public FTableRowBase
{
	GENERATED_BODY();

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName PerkId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Title;

	/** 简短分类标签（如「变脸」「摸鱼」「控温」「急救」） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText TagLabel;

	/** 清晰一句话规则说明 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText EffectDesc;

	/** 职场吐槽风味副文案 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText FlavorText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftPerkCategory Category = EShiftPerkCategory::Passive;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftPerkEffectType EffectType = EShiftPerkEffectType::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftPerkIconType IconType = EShiftPerkIconType::KPI;

	/** 效果数值强度（如 KPI+1、精力上限+2、消锅 2） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Magnitude = 1;

	/** 每日可触发次数（0 表示不限次常驻被动或即时一次性效果） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0"))
	int32 DailyCharges = 0;

	/** 被动卡是否使用腹黑深色样式渲染 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bUseDarkCardStyle = false;
};

// 运行时已持有的常驻被动状态
USTRUCT(BlueprintType)
struct FShiftActivePerkRuntime
{
	GENERATED_BODY();

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName PerkId;

	/** 今日剩余触发次数（DailyCharges > 0 时有效，次日自动重置） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 RemainingChargesToday = 0;
};

// =========================================================================
// 同事被甩锅后的怨念负面运行时实例（枚举定义已前置至 FShiftColleagueDefinition 上方）
// =========================================================================

USTRUCT(BlueprintType)
struct FShiftActiveColleagueDebuff
{
	GENERATED_BODY();

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftColleagueId SourceColleague = EShiftColleagueId::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftColleagueDebuffType DebuffType = EShiftColleagueDebuffType::None;
};

// =========================================================================
// 单局职场周报体检单埋点统计（用于周五通关/失败结局展示与打法称号评定）
// =========================================================================

USTRUCT(BlueprintType)
struct FShiftRunStats
{
	GENERATED_BODY();

	/** 本局累计获得 KPI 总量（含溢出转化部分） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 TotalKPIGained = 0;

	/** 本局二段当场变脸次数 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ShiftCount = 0;

	/** 本局甩锅给同事的次数 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 BlamePassCount = 0;

	/** 本局摸鱼次数 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SlackCount = 0;

	/** 本局同事爆煲离场人数 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ColleaguesLeftCount = 0;

	/** 本局触发同事顶班总人次 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CoverShiftCount = 0;

	/** [V5] 本局最高连续精准应对（职场顺风连准）次数 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MaxComboStreak = 0;
};
// =========================================================================
// 每日早会小剧场（固定五天主线 + 动态局势彩蛋，统一由 DT_ShiftMorningStory 驱动）
// =========================================================================

UENUM(BlueprintType)
enum class EShiftMorningSpeaker : uint8
{
	Player = 0 UMETA(DisplayName = "主角（我）"),
	Li         UMETA(DisplayName = "实习生·小李"),
	Zhang      UMETA(DisplayName = "驻场外包·老张"),
	Chen       UMETA(DisplayName = "产品经理·陈哥"),
	Boss       UMETA(DisplayName = "部门总监·王总监"),
	HR         UMETA(DisplayName = "人事·HR姐姐")
};

UENUM(BlueprintType)
enum class EShiftMorningTriggerType : uint8
{
	ScheduledDay = 0             UMETA(DisplayName = "固定日程主线"),
	ColleaguesLeftMultiple       UMETA(DisplayName = "昨日多名同事离职"),
	ColleagueNewlyLeft           UMETA(DisplayName = "昨日指定同事离职"),
	YesterdayOvertime            UMETA(DisplayName = "昨晚强制加班"),
	HighPlayerBlame              UMETA(DisplayName = "自身黑锅预警"),
	YesterdayCoverShift          UMETA(DisplayName = "昨晚指定同事顶班"),
	FridayBothColleaguesLeft     UMETA(DisplayName = "周五双人离职替身彩蛋")
};

USTRUCT(BlueprintType)
struct FShiftMorningLineDefinition : public FTableRowBase
{
	GENERATED_BODY();

	/** 触发类型：ScheduledDay 为固定日程主线；其余为按局势条件匹配的动态彩蛋或替身覆盖行 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftMorningTriggerType TriggerType = EShiftMorningTriggerType::ScheduledDay;

	/** 所属工作日索引（0=周一 .. 4=周五；动态彩蛋填 -1 表示周二~周五通用） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 DayIndex = 0;

	/** 同日台词排序值（按升序播放；动态彩蛋默认 35，自动插在主角收尾句之前） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 LineOrder = 0;

	/** 动态彩蛋竞争优先级（数值越小越优先，每日最多选最高优 1 条插入） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ReactivePriority = 100;

	/** 动态彩蛋关联同事条件（供 ColleagueNewlyLeft / YesterdayCoverShift 匹配，None 表示通用兜底） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftColleagueId TriggerColleagueId = EShiftColleagueId::None;

	/** 动态彩蛋数值门槛（如 HighPlayerBlame=5、ColleaguesLeftMultiple=2） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 TriggerThreshold = 0;

	/** 当日章节副标题（显示在顶部像素日历条，如「全栈接盘侠」） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText ChapterSubtitle;

	/** 发言角色（驱动双表情头像、3D 立牌弹跳与离职防穿帮判定） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftMorningSpeaker Speaker = EShiftMorningSpeaker::Boss;

	/** 自定义说话人姓名（留空时按 Speaker 自动回退） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText SpeakerName;

	/** 自定义说话人职称（留空时按 Speaker 自动回退） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText SpeakerRole;

	/** 是否使用破防/暴怒表情（HighBlame / Angry / MeDark） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bAngryExpression = false;

	/** 正常台词正文 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText LineText;

	/** 仅主角行可选：按 [SHIFT] 切换偷看的腹黑内心 OS 彩蛋台词（非空即点亮 SHIFT 提示） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText DarkThoughtText;

	/** 离职防穿帮替身角色（当 Speaker 为已离职的小李/老张时生效） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftMorningSpeaker FallbackSpeakerIfLeft = EShiftMorningSpeaker::Chen;

	/** 离职防穿帮替身台词（留空则直接跳过该句） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText FallbackLineIfLeft;
};

// =========================================================================
// 富文本关键词自动高亮词库（对应 DT_ShiftRichKeywords）
// =========================================================================

USTRUCT(BlueprintType)
struct FShiftRichKeywordRule : public FTableRowBase
{
	GENERATED_BODY();

	/** 匹配关键词（大小写敏感，长词优先建议配置较小 SortOrder） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Keyword;

	/** 富文本样式标签：kw（行动/重点词）、warn（危机警示词）、col（同事名）、dim（弱化词） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName StyleTag = FName(TEXT("kw"));

	/** 匹配顺序（升序生效；同句最多高亮 MaxHighlights 处） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SortOrder = 100;
};

// =========================================================================
// 单局结局/周报打法称号评定表（对应 DT_ShiftPlaystyleTitles）
// =========================================================================

UENUM(BlueprintType)
enum class EShiftTitleOutcomeFilter : uint8
{
	Any = 0      UMETA(DisplayName = "胜负通用"),
	VictoryOnly  UMETA(DisplayName = "仅通关胜利"),
	DefeatOnly   UMETA(DisplayName = "仅失败结局")
};

USTRUCT(BlueprintType)
struct FShiftPlaystyleTitleDefinition : public FTableRowBase
{
	GENERATED_BODY();

	/** 判定优先级（按升序逐条匹配，命中第一条满足全部条件的行） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Priority = 100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftTitleOutcomeFilter OutcomeFilter = EShiftTitleOutcomeFilter::Any;

	/** 是否要求精力归零（过劳败局专属） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bRequireEnergyZero = false;

	/** 是否要求本局触发过锁血或通关时黑锅/精力濒危 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bRequireNearLimitOrSecondWind = false;

	/** 最小累计获得 KPI（-1 表示不限制） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MinTotalKPI = -1;

	/** 最小二段变脸次数（-1 表示不限制） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MinShiftCount = -1;

	/** 最小甩锅次数（-1 表示不限制） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MinBlamePassCount = -1;

	/** 最大甩锅次数（-1 表示不限制，例如 0 表示全程零甩锅） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MaxBlamePassCount = -1;

	/** 最小摸鱼次数（-1 表示不限制） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MinSlackCount = -1;

	/** 最小同事顶班总人次（-1 表示不限制） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MinCoverShiftCount = -1;

	/** 最小同事离场人数（-1 表示不限制） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MinColleaguesLeft = -1;

	/** 最大同事离场人数（-1 表示不限制，例如 0 表示全员健在） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MaxColleaguesLeft = -1;

	/** 评定展示称号文本（如「【科学分锅大师·端水宗师】」） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText TitleText;
};

// =========================================================================
// 周一前 3 阶段「HR 姐姐入职培新」新手引导状态机
// =========================================================================

UENUM(BlueprintType)
enum class EShiftTutorialStep : uint8
{
	None = 0           UMETA(DisplayName = "无引导"),
	P1_DragCard        UMETA(DisplayName = "P1 拖牌切题"),
	P1_ShiftReverse    UMETA(DisplayName = "P1 二段SHIFT反杀"),
	P1_WaitResult      UMETA(DisplayName = "P1 等待结果确认"),
	P1_Beat_Colleague  UMETA(DisplayName = "P1 认知拍·锅槽与怨念"),
	P1_Beat_Whiteboard UMETA(DisplayName = "P1 认知拍·白板KPI"),
	P2_FlipDark        UMETA(DisplayName = "P2 按SHIFT翻里态"),
	P2_DragBlameCard   UMETA(DisplayName = "P2 拖出背面甩锅牌"),
	P2_ShiftDefuse     UMETA(DisplayName = "P2 二段SHIFT拆弹"),
	P2_WaitResult      UMETA(DisplayName = "P2 等待结果确认"),
	P3_TryMismatch     UMETA(DisplayName = "P3 强制体验答非所问"),
	P3_Beat_Mismatch   UMETA(DisplayName = "P3 认知拍·答非所问与通用牌"),
	P3_RightClickFlip  UMETA(DisplayName = "P3 强制体验右键单张翻牌"),
	P3_FreeRelevant    UMETA(DisplayName = "P3 自由切题选牌"),
	P3_ReadToneKeep    UMETA(DisplayName = "P3 二段读空气顺着说"),
	P3_WaitResult      UMETA(DisplayName = "P3 等待结果确认"),
	P4_Beat_Slacking   UMETA(DisplayName = "P4 认知拍·摸鱼重洗"),
	WaitDailyDraftTip  UMETA(DisplayName = "待触发下班锦囊轻提示")
};

// =========================================================================
// 玩家运行时工位设置（持久化至 GameUserSettings.ini [ShiftUserSettings]）
// =========================================================================

USTRUCT(BlueprintType)
struct FShiftUserSettings
{
	GENERATED_BODY();

	/** 是否在局内将鼠标锁定在游戏视口内 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bLockMouseToViewport = true;

	/** 边缘环顾起步悬停容错时长（秒；<= -0.5 表示关闭边缘转头，常用 0.2 / 0.5 / 0.8 / -1.0） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float EdgePanHoverDelay = 0.5f;

	/** 办公室音效全局音量倍率（0.0 ~ 1.0） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SFXVolume = 1.0f;

	/** 是否已完成（或主动跳过）周一入职培新新手引导（持久化后后续新局自动跳过，可在工位配置中重新开启） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bOnboardingCompleted = false;

	/** 是否已看过「软柿子惯性」首次触发时的 HR 提示横幅 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bSoftTargetTipSeen = false;

	/** 是否开启每日早会小剧场对话（可在工位配置中切换开启/自动跳过） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bEnableMorningStory = true;

	/** 当前游戏语言设置（默认英文） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftLanguage Language = EShiftLanguage::English;
};
/*UI Change*/

// 状态刷新
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnShiftStateChanged);

// 变脸状态变更
// bIsInsatnceShift 变脸阶段是否临时变脸
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnShiftFaceModeChanged, bool, bIsDarkMode, bool, bIsInstantShift);

// 同事状态变更
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnShiftColleagueUpdated, EShiftColleagueId, ColleagueId, int32, NewBlame, bool, bIsLeave);

// 震屏与操作回显
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnShiftFeedbackTriggered, bool, bTriggerShake, const FText&, EchoText);

// [V3.6] 分级语义交互反馈（出牌 / 翻面 / 顺着说 / 答错摇头 / 逆转印章 / 甩锅 / 爆煲）
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShiftFeedbackCueTriggered, const FShiftFeedbackCueData&, CueData);

// 清空当前白板操作回显与临时反问弹窗（打出下张牌 / 推进下阶段 / 跨天 / 新开局时立即清空）
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnShiftFeedbackCleared);

// 玩家工位设置变更（鼠标锁定 / 边缘环顾容错 / 音量）
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnShiftSettingsChanged);

// 局内暂停菜单开关状态变更
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShiftPauseStateChanged, bool, bIsPaused);

// 新手引导跑偏拦截温柔吐槽提醒（驱动 HR 指引卡抖动与破防文案刷新）
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShiftTutorialNudge, const FText&, NudgeText);