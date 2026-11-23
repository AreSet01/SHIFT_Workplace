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
	ModalPopup UMETA(DisplayName = "模态弹窗")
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

// 清空当前白板操作回显与临时反问弹窗（打出下张牌 / 推进下阶段 / 跨天 / 新开局时立即清空）
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnShiftFeedbackCleared);