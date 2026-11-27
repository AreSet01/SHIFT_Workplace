#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "ShiftTypes.generated.h"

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
	// 最终变量与否
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bChoseShiftFace = false;
	// 最终结果拷贝
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FShiftReplyChoice ChosenResult;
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
// 同事被甩锅后的怨念负面（每人对应一种针对玩家的短期负面，触发一次或赔笑拆弹即解除）
// =========================================================================

UENUM(BlueprintType)
enum class EShiftColleagueDebuffType : uint8
{
	None = 0 UMETA(DisplayName = "无"),
	Li_DoubleEnergyLoss UMETA(DisplayName = "小李怨念：下次精力减少翻倍"),
	Zhang_ReduceKPIGain UMETA(DisplayName = "老张摆烂：下次KPI增加-1"),
	Chen_ExtraBlameGain UMETA(DisplayName = "陈哥小报告：下次黑锅增加+1")
};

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
};
// =========================================================================
// 每日早会小剧场（支持内置五天递进主线 + 动态局势彩蛋 + 可选 DataTable 覆盖）
// =========================================================================

UENUM(BlueprintType)
enum class EShiftMorningSpeaker : uint8
{
	Player = 0 UMETA(DisplayName = "主角（我）"),
	Li         UMETA(DisplayName = "实习生·小李"),
	Zhang      UMETA(DisplayName = "驻场外包·老张"),
	Chen       UMETA(DisplayName = "甩手产品·陈哥"),
	Boss       UMETA(DisplayName = "部门总监·王总监"),
	HR         UMETA(DisplayName = "人事·HR姐姐")
};

USTRUCT(BlueprintType)
struct FShiftMorningLineDefinition : public FTableRowBase
{
	GENERATED_BODY();

	/** 所属工作日索引（0=周一 .. 4=周五） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 DayIndex = 0;

	/** 同日台词排序值（按升序播放） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 LineOrder = 0;

	/** 当日章节副标题（显示在顶部像素日历条，如「入职接盘侠」） */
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

	/** 是否开启每日早会小剧场对话（可在工位配置中切换开启/自动跳过） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bEnableMorningStory = true;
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