#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "ShiftTypes.generated.h"

UENUM(BlueprintType)
enum class EShiftLanguage : uint8
{
	English = 0 UMETA(DisplayName = "English"),
	ChineseSimplified = 1 UMETA(DisplayName = "简体中文")
};

UENUM(BlueprintType)
enum class EShiftColleagueId : uint8
{
	None = 0 UMETA(DisplayName = "无"),
	Li UMETA(DisplayName = "实习生·小李"),
	Zhang UMETA(DisplayName = "驻场外包·老张"),
	Chen UMETA(DisplayName = "甩手产品·陈哥")
};

UENUM(BlueprintType)
enum class EShiftEventType : uint8
{
	TypeA UMETA(DisplayName = "稳步推进"),
	TypeB UMETA(DisplayName = "翻车倒后"),
	TypeC UMETA(DisplayName = "飞来横事")
};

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

UENUM(BlueprintType)
enum class EShiftHandRefreshKind : uint8
{
	None = 0 UMETA(DisplayName = "无"),
	SingleDraw UMETA(DisplayName = "常规补牌"),
	FullRedraw UMETA(DisplayName = "整手重洗")
};

USTRUCT(BlueprintType)
struct FShiftFeedbackCueData
{
	GENERATED_BODY();

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftFeedbackCue Cue = EShiftFeedbackCue::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText StampLabel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftColleagueId TargetColleague = EShiftColleagueId::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsDarkTarget = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsBackfire = false;

	// 0.0 = 点按，0.0~1.0 = 长按蓄力强度，仅影响表现不改数值
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float ChargeAlpha = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ComboCount = 0;
};

UENUM(BlueprintType)
enum class EShiftCoverShiftEffectType : uint8
{
	None = 0 UMETA(DisplayName = "无顶班效果"),
	ShieldLowKPIOvertime UMETA(DisplayName = "抵挡未满KPI加班惩罚"),
	ModifyPlayerAttributes UMETA(DisplayName = "直接结算玩家属性增益"),
	ShieldHighBlameScolding UMETA(DisplayName = "抵挡高黑锅训话惩罚")
};

USTRUCT(BlueprintType)
struct FShiftStateAttribute
{
	GENERATED_BODY();
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 KPI = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Energy = 0;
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

UENUM(BlueprintType)
enum class EShiftColleagueDebuffType : uint8
{
	None = 0 UMETA(DisplayName = "无"),
	Li_DoubleEnergyLoss UMETA(DisplayName = "小李怨念：下次精力减少翻倍"),
	Zhang_ReduceKPIGain UMETA(DisplayName = "老张摆烂：下次KPI增加-1"),
	Chen_ExtraBlameGain UMETA(DisplayName = "陈哥小报告：下次黑锅增加+1")
};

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
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText CoverShiftDesc;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FShiftStateAttribute BoomPunish;

	// false 时满锅不离场并清零锅槽
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bLeavesOnBoom = true;

	// 顶班生效区间：[CoverShiftMinBlame, MaxColleagueBlame - 1]
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "1"))
	int32 CoverShiftMinBlame = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftCoverShiftEffectType CoverShiftEffectType = EShiftCoverShiftEffectType::None;

	// 仅 CoverShiftEffectType == ModifyPlayerAttributes 时生效
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FShiftStateAttribute CoverShiftBonus;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftColleagueDebuffType DebuffType = EShiftColleagueDebuffType::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText DebuffTitle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText DebuffShortRule;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText DebuffDesc;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText DebuffGrantToast;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText DebuffCardHint;
};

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

USTRUCT(BlueprintType)
struct FShiftReplyChoice
{
	GENERATED_BODY();
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText ChoiceLabel;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText PlayerSay;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText ResultSummary;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FShiftStateAttribute ChoiceAttribute;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftColleagueId ColleagueId = EShiftColleagueId::None;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ColleagueBlameChange = 0;
	// 冲突反噬时上司/HR 空降定责；InterjectQuote 非空时于 ShiftResult 覆盖左侧回应
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText InterjectSpeakerName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText InterjectQuote;
};
USTRUCT(BlueprintType)
struct FShiftReplyBranch : public FTableRowBase
{
	
	GENERATED_BODY();
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName ReplyGroupId;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText ResponderName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText ReplyText;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FShiftReplyChoice KeepOption;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FShiftReplyChoice ShiftOption;

	// 运行时缓存的 DataTable RowName，供语言切换时精确重水合
	FName BranchRowName;
};
USTRUCT(BlueprintType)
struct FShiftCardSide
{
	GENERATED_BODY();
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FShiftStateAttribute CardAttribute;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText CardType;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText CardDesc;
	// 悬停短句，留空回退 CardDesc
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText ConciseDesc;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftColleagueId TargetColleagueId = EShiftColleagueId::None;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ColleagueBlame = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName ReplyGroupId;
};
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

	// 空数组表示通用牌
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<EShiftEventType> FitEventTypes;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0.01"))
	float DrawWeight = 1.0f;
};
USTRUCT(BlueprintType)
struct FShiftEventDefinition : public FTableRowBase
{
	GENERATED_BODY();
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName EventId;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftEventType EventType = EShiftEventType::TypeA;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText SpeakerName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText SpeakerRole;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText DialogueText;
	// 折叠态短句，留空回退 DialogueText
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText ConciseText;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FShiftStateAttribute RawPunish;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText RawReplyText;
};
USTRUCT(BlueprintType)
struct FShiftHandCardInstance
{
	GENERATED_BODY();
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 InstanceId = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName CardId;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsFlipped = false;
};
USTRUCT(BlueprintType)
struct FShiftChoiceTimeInteraction
{
	GENERATED_BODY();
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName PlayedCardId;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bPlayedBackSide = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FShiftReplyBranch CurrentBranch;
	UPROPERTY()
	FName CurrentBranchRowName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bChoseShiftFace = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FShiftReplyChoice ChosenResult;
};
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
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText FooterPrompt;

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

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bHasStructuredBoomReport = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText BoomHeadline;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FShiftSummaryChip> BoomPunishChips;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<uint8> BoomPunishIcons;
};

UENUM(BlueprintType)
enum class EShiftPerkCategory : uint8
{
	Passive = 0 UMETA(DisplayName = "常驻被动"),
	Instant UMETA(DisplayName = "一次性即时")
};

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

UENUM(BlueprintType)
enum class EShiftPerkEffectType : uint8
{
	None = 0 UMETA(DisplayName = "无"),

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

	NextDayBonusKPI UMETA(DisplayName = "明日开局自带KPI+N"),
	NextDayKPIAndReduceBlame UMETA(DisplayName = "明日KPI+N且立即消锅N"),
	CalmAllColleaguesAndSelfBlame UMETA(DisplayName = "全员同事消锅N且自身消锅N"),
	ReducePlayerBlame UMETA(DisplayName = "立即消除自身黑锅N"),
	RecallLeftColleague UMETA(DisplayName = "召回1名已离场同事"),
	CancelOvertimeAndBonusKPI UMETA(DisplayName = "免除今晚加班且明日KPI+N"),
	RestoreSecondWindAndBonusKPI UMETA(DisplayName = "重置濒死锁血且明日KPI+N")
};

USTRUCT(BlueprintType)
struct FShiftPerkDefinition : public FTableRowBase
{
	GENERATED_BODY();

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName PerkId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText TagLabel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText EffectDesc;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText FlavorText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftPerkCategory Category = EShiftPerkCategory::Passive;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftPerkEffectType EffectType = EShiftPerkEffectType::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftPerkIconType IconType = EShiftPerkIconType::KPI;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Magnitude = 1;

	// 0 表示不限次常驻被动或一次性即时效果
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0"))
	int32 DailyCharges = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bUseDarkCardStyle = false;
};

USTRUCT(BlueprintType)
struct FShiftActivePerkRuntime
{
	GENERATED_BODY();

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName PerkId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 RemainingChargesToday = 0;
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

USTRUCT(BlueprintType)
struct FShiftRunStats
{
	GENERATED_BODY();

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 TotalKPIGained = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ShiftCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 BlamePassCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SlackCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ColleaguesLeftCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CoverShiftCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MaxComboStreak = 0;
};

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

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftMorningTriggerType TriggerType = EShiftMorningTriggerType::ScheduledDay;

	// 0=周一..4=周五；-1 表示动态彩蛋周二~周五通用
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 DayIndex = 0;

	// 升序播放；动态彩蛋默认 35，插在主角收尾句之前
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 LineOrder = 0;

	// 越小越优先，每日最多插入 1 条动态彩蛋
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ReactivePriority = 100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftColleagueId TriggerColleagueId = EShiftColleagueId::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 TriggerThreshold = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText ChapterSubtitle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftMorningSpeaker Speaker = EShiftMorningSpeaker::Boss;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText SpeakerName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText SpeakerRole;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bAngryExpression = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText LineText;

	// 仅主角行有效，非空时允许按 Shift 偷看内心 OS
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText DarkThoughtText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftMorningSpeaker FallbackSpeakerIfLeft = EShiftMorningSpeaker::Chen;

	// 留空则直接跳过该句
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText FallbackLineIfLeft;
};

USTRUCT(BlueprintType)
struct FShiftRichKeywordRule : public FTableRowBase
{
	GENERATED_BODY();

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Keyword;

	// 富文本样式标签：kw / warn / col / dim
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName StyleTag = FName(TEXT("kw"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SortOrder = 100;
};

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

	// 按 Priority 升序匹配首条全满足项；下方数值门槛填 -1 表示不限制
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Priority = 100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftTitleOutcomeFilter OutcomeFilter = EShiftTitleOutcomeFilter::Any;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bRequireEnergyZero = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bRequireNearLimitOrSecondWind = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MinTotalKPI = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MinShiftCount = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MinBlamePassCount = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MaxBlamePassCount = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MinSlackCount = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MinCoverShiftCount = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MinColleaguesLeft = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MaxColleaguesLeft = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText TitleText;
};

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

USTRUCT(BlueprintType)
struct FShiftUserSettings
{
	GENERATED_BODY();

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bLockMouseToViewport = true;

	// 边缘环顾起步悬停秒数；<= -0.5 表示关闭
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float EdgePanHoverDelay = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SFXVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bOnboardingCompleted = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bSoftTargetTipSeen = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bEnableMorningStory = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShiftLanguage Language = EShiftLanguage::English;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnShiftStateChanged);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnShiftFaceModeChanged, bool, bIsDarkMode, bool, bIsInstantShift);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnShiftColleagueUpdated, EShiftColleagueId, ColleagueId, int32, NewBlame, bool, bIsLeave);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnShiftFeedbackTriggered, bool, bTriggerShake, const FText&, EchoText);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShiftFeedbackCueTriggered, const FShiftFeedbackCueData&, CueData);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnShiftFeedbackCleared);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnShiftSettingsChanged);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShiftPauseStateChanged, bool, bIsPaused);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShiftTutorialNudge, const FText&, NudgeText);