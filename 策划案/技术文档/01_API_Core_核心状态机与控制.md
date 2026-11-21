# 01 · API 文档：`Core/` 核心状态机与控制层

> **覆盖文件及推荐编写顺序**：
> 1. `Source/shift/Core/ShiftTypes.h`（**Step 2** · 零依赖底层契约，已按当前代码命名完全对齐）
> 2. `Source/shift/Core/ShiftGameSubsystem.h/.cpp`（**Step 4** · 唯一玩法状态机大脑，在写完 `Data/ShiftGameDataAsset` 后立即编写）
> 3. `Source/shift/Core/ShiftPlayerController.h/.cpp`（**Step 5** · 键鼠输入转发）
> 4. `Source/shift/Core/ShiftGameMode.h/.cpp`（**Step 9** · 开局总装，在写完 `ShiftMainWidget` 后编写）
>
> **阅读提示**：本文档对每个类均按 **【设计思路】 $\rightarrow$ 【属性清单 (Properties)】 $\rightarrow$ 【函数清单 (Functions，按编写先后排列)】** 的结构组织，方便对照逐行实现。

---

## 一、 `Core/ShiftTypes.h` [Step 2]

### 【设计思路】
全项目的所有类（`DataAsset`、`DataTable`、`Subsystem`、`UI`、`Stage3D`）都要用到同一批枚举、结构体和事件信号。把它们统一放在 `ShiftTypes.h` 里（**顶部需 `#include "Engine/DataTable.h"` 以支持 `FTableRowBase`**），相当于先定义好全团队通用的“普通话字典”，既支持 `UDataTable` 扁平填表，又避免后续循环 `#include` 报错。

### 1.1 枚举定义 (`UENUM(BlueprintType)`)

```cpp
// 同事ID
UENUM(BlueprintType)
enum class EShiftColleagueId : uint8
{
    None = 0 UMETA(DisplayName = "无"),
    Li       UMETA(DisplayName = "实习生·小李"),
    Zhang    UMETA(DisplayName = "驻场外包·老张"),
    Chen     UMETA(DisplayName = "甩手产品·陈哥")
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
    ShiftResult   UMETA(DisplayName = "反转揭晓"),
    ModalPopup    UMETA(DisplayName = "模态弹窗")
};

// 模态弹窗类型
UENUM(BlueprintType)
enum class EShiftModalType : uint8
{
    None = 0           UMETA(DisplayName = "无"),
    GameIntro          UMETA(DisplayName = "引导"),
    DaySummary         UMETA(DisplayName = "单日结算"),
    Victory            UMETA(DisplayName = "周五休假"),
    ColleagueBoom      UMETA(DisplayName = "同事发火"),
    GameOver_Dismissal UMETA(DisplayName = "被开除"),
    GameOver_Overwork  UMETA(DisplayName = "过劳")
};

// 同事日终顶班效果类型（在数据表中配置，驱动日终结算逻辑）
UENUM(BlueprintType)
enum class EShiftCoverShiftEffectType : uint8
{
    None = 0                UMETA(DisplayName = "无顶班效果"),
    ShieldLowKPIOvertime    UMETA(DisplayName = "抵挡未满KPI加班惩罚"),
    ModifyPlayerAttributes  UMETA(DisplayName = "直接结算玩家属性增益"),
    ShieldHighBlameScolding UMETA(DisplayName = "抵挡高黑锅训话惩罚")
};
```

### 1.2 核心结构体 (`USTRUCT(BlueprintType)`)

> **结构命名已与 `Core/ShiftTypes.h` 完全同步**。按被依赖顺序从上往下排列：

#### 1) `FShiftStateAttribute` —— 角色可变化三维属性包
通用三维属性结构：既作为 `UShiftGameSubsystem::PlayerAttributes` 记录当前属性，也作为 `UShiftGameDataAsset::MaxAttributes` 配置上限，同时还作为卡牌/事件/交锋/日终规则的数值变化包（`CardAttribute`, `ChoiceAttribute`, `RawPunish`, `BoomPunish`, `CoverShiftBonus`, `ReplyTypeErrorPunish`, `LowKPIOvertimePunish`, `HighBlameScoldingPunish`）；附带 C++ 便捷方法 `IsZero()` 与 `operator+=`。

| UPROPERTY 修饰 | 字段类型 | 字段名 | 作用说明 |
| :--- | :--- | :--- | :--- |
| `EditAnywhere, BlueprintReadWrite` | `int32` | `KPI = 0` | **工作指标进度**：每日目标，推进或倒退（Clamp 在 `0 ~ MaxAttributes.KPI`）。 |
| `EditAnywhere, BlueprintReadWrite` | `int32` | `Energy = 0` | **精力值**：回血或消耗（Clamp 在 `0 ~ MaxAttributes.Energy`）；归零时先触发濒死锁血，否则触发 `GameOver_Overwork`。 |
| `EditAnywhere, BlueprintReadWrite` | `int32` | `Blame = 0` | **被责骂/自身黑锅**：背锅或消锅（Clamp 在 `0 ~ MaxAttributes.Blame`）；达到上限触发 `GameOver_Dismissal`。 |

#### 2) `FShiftColleagueDefinition`（继承 `: public FTableRowBase`）—— 同事静态配置行
对应 **`DT_Colleagues` (`DataTable`)** 与 `UShiftGameDataAsset::Colleagues` 运行时缓存，以**全数据驱动**方式定义各位替罪羊同事的身份文本、满锅发火规则与日终顶班能力。

| UPROPERTY 修饰 | 字段类型 | 字段名 | 作用说明 |
| :--- | :--- | :--- | :--- |
| `EditAnywhere, BlueprintReadWrite` | `EShiftColleagueId` | `ColleagueId` | **同事唯一枚举**：`Li` / `Zhang` / `Chen`。 |
| `EditAnywhere, BlueprintReadWrite` | `FText` | `ShortName` | **简短称呼**：如 `"小李"`，用于手牌 `@小李` 标签与顶栏展示。 |
| `EditAnywhere, BlueprintReadWrite` | `FText` | `FullName` | **完整头衔名**：如 `"实习生·小李"`，用于发火弹窗标题。 |
| `EditAnywhere, BlueprintReadWrite` | `FText` | `BoomTitle` | **发火爆煲标题**：如 `"整顿职场"` / `"提桶跑路"` / `"拉群批斗"`。 |
| `EditAnywhere, BlueprintReadWrite` | `FText` | `BoomDesc` | **发火反噬描述**：背锅值满时展示在 `ColleagueBoom` 弹窗中的剧情说明。 |
| `EditAnywhere, BlueprintReadWrite` | `FText` | `CoverShiftDesc` | **顶班自救描述**：日终结算时处于顶班安全区并触发效果的反馈文案。 |
| `EditAnywhere, BlueprintReadWrite` | `FShiftStateAttribute` | `BoomPunish` | **背锅值满后惩罚**：该同事发火时直接反噬给玩家的属性扣减。 |
| `EditAnywhere, BlueprintReadWrite` | `bool` | `bLeavesOnBoom = true` | **满锅发火后是否离场**：`true` 置 `bIsLeaves = true`（如小李/老张）；`false` 不离场并清空 `CurrentBlame = 0`（如陈哥）。 |
| `EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "1")` | `int32` | `CoverShiftMinBlame = 1` | **顶班生效最小背锅格数**：安全区自动判定为 `[CoverShiftMinBlame, MaxColleagueBlame - 1]`。 |
| `EditAnywhere, BlueprintReadWrite` | `EShiftCoverShiftEffectType` | `CoverShiftEffectType` | **日终顶班效果类型**：决定该同事在日终结算时抵挡哪类考核惩罚或提供直接属性增益。 |
| `EditAnywhere, BlueprintReadWrite` | `FShiftStateAttribute` | `CoverShiftBonus` | **顶班属性增益包**：当 `CoverShiftEffectType == ModifyPlayerAttributes` 时结算给玩家（如老张 `{0, 0, -1}` 消 1 格黑锅）。 |

> **数据驱动说明**：`CheckColleagueBooms()` 与 `EvaluateEndOfDayCoverShift()` 均直接遍历 `ActiveDataAsset->Colleagues` 并读取上述配置字段，**代码层不硬编码任何具体同事 ID**。

#### 3) `FShiftColleagueRunTime` —— 同事运行时状态
由 `UShiftGameSubsystem` 维护，记录每位同事当前背锅值与离场情况。

| UPROPERTY 修饰 | 字段类型 | 字段名 | 作用说明 |
| :--- | :--- | :--- | :--- |
| `EditAnywhere, BlueprintReadWrite` | `EShiftColleagueId` | `ColleagueId` | **同事标识**。 |
| `EditAnywhere, BlueprintReadWrite` | `int32` | `CurrentBlame` | **当前背锅值**（`0 ~ MaxColleagueBlame`；`[CoverShiftMinBlame, MaxColleagueBlame - 1]` 为日终顶班安全区，`>= MaxColleagueBlame` 触发发火爆煲）。 |
| `EditAnywhere, BlueprintReadWrite` | `bool` | `bIsLeaves` | **是否已离场**：为 `true` 时徽章置灰、3D 占位体隐藏，对应甩锅牌禁出，且无法日终顶班。 |

#### 4) `FShiftReplyChoice` —— 反转阶段的单个选项
描述二段交锋中【维持原态度】或【当场变脸】单个分支的态度倾向、台词与拍板后的对方最终回答。

| UPROPERTY 修饰 | 字段类型 | 字段名 | 作用说明 |
| :--- | :--- | :--- | :--- |
| `EditAnywhere, BlueprintReadWrite` | `FText` | `ChoiceLabel` | **按钮态度提示**：优先显示在抉择按钮上（防剧透）；留空时回退用 `PlayerSay`。 |
| `EditAnywhere, BlueprintReadWrite` | `FText` | `PlayerSay` | **玩家实际台词**：拍板进入 `ShiftResult` 揭晓阶段后展示。 |
| `EditAnywhere, BlueprintReadWrite` | `FText` | `ResultSummary` | **对方回答与结果旁白**：承载不同分支的好坏反差，拍板后展示。 |
| `EditAnywhere, BlueprintReadWrite` | `FShiftStateAttribute` | `ChoiceAttribute` | **选项的追加值变化**：抉择前对玩家隐藏，拍板后立即生效。 |
| `EditAnywhere, BlueprintReadWrite` | `EShiftColleagueId` | `ColleagueId` | **影响的同事**：二段交锋额外波及背锅值的同事（`None` 表示不改动）。 |
| `EditAnywhere, BlueprintReadWrite` | `int32` | `ColleagueBlameChange` | **同事的背锅值变化**：支持 `+1` 当场甩锅或 `-1` 赔笑消锅。 |

#### 5) `FShiftReplyBranch`（继承 `: public FTableRowBase`）—— 二段交锋随机回应行
对应 **`DT_Replies` (`DataTable`)**，将原本嵌套在卡牌里的 `ReplyPool` 拆平为独立数据表行，通过 `ReplyGroupId` 归组关联，彻底兼容 Excel/CSV 批量编辑并支持多张卡牌共享同一公共回应池。

| UPROPERTY 修饰 | 字段类型 | 字段名 | 作用说明 |
| :--- | :--- | :--- | :--- |
| `EditAnywhere, BlueprintReadWrite` | `FName` | `ReplyGroupId` | **所属回复池分组 ID**：如 `"card_1_front"` 或 `"pool_zhang_blame"`，与 `FShiftCardSide::ReplyGroupId` 配对。 |
| `EditAnywhere, BlueprintReadWrite` | `FText` | `ResponderName` | **出牌后回话人名称**：如 `"群里冒泡的老张"`（解决人物错位；留空用当前事件发起人）。 |
| `EditAnywhere, BlueprintReadWrite` | `FText` | `ReplyText` | **回应的台词**：第一段出牌后抽中并展示，供玩家察言观色。 |
| `EditAnywhere, BlueprintReadWrite` | `FShiftReplyChoice` | `KeepOption` | **顺着说分支**：点击维持原态度或按 `Space/Enter` 触发。 |
| `EditAnywhere, BlueprintReadWrite` | `FShiftReplyChoice` | `ShiftOption` | **当场变脸分支**：按下 `Shift` 当场变脸反转态度时触发。 |

#### 6) `FShiftCardSide` —— 卡牌的单面定义
分别用于配置卡牌的正面（表·认怂）或背面（里·甩锅）。

| UPROPERTY 修饰 | 字段类型 | 字段名 | 作用说明 |
| :--- | :--- | :--- | :--- |
| `EditAnywhere, BlueprintReadWrite` | `FShiftStateAttribute` | `CardAttribute` | **默认变更的值**：卡牌脱手瞬间立即生效（第一段结算）。 |
| `EditAnywhere, BlueprintReadWrite` | `FText` | `CardType` | **卡牌类型注解**：简短提示该牌面的基本倾向（如 `"自己扛下问题"`）。 |
| `EditAnywhere, BlueprintReadWrite` | `FText` | `CardDesc` | **详细描述/牌面台词**：手牌气泡框中的话术文字。 |
| `EditAnywhere, BlueprintReadWrite` | `EShiftColleagueId` | `TargetColleagueId` | **甩锅目标**：出牌前 `CanPlayCard` 校验该同事是否在岗（`bIsLeaves == false`）。 |
| `EditAnywhere, BlueprintReadWrite` | `int32` | `ColleagueBlame` | **甩锅增加的值**：脱手瞬间加到 `TargetColleagueId` 身上的背锅格数。 |
| `EditAnywhere, BlueprintReadWrite` | `FName` | `ReplyGroupId` | **关联的回复池分组 ID**：指向 `DT_Replies` 中同 `ReplyGroupId` 的全部行；填 `NAME_None` 则跳过二段交锋。 |

#### 7) `FShiftCardDefinition`（继承 `: public FTableRowBase`）—— 双面手牌主表行
对应 **`DT_Cards` (`DataTable`)** 与 `UShiftGameDataAsset::Cards` 运行时缓存。

| UPROPERTY 修饰 | 字段类型 | 字段名 | 作用说明 |
| :--- | :--- | :--- | :--- |
| `EditAnywhere, BlueprintReadWrite` | `FName` | `CardId` | **卡牌唯一逻辑 ID**：如 `"stub_card_1"`，供运行时手牌实例查表。 |
| `EditAnywhere, BlueprintReadWrite` | `FText` | `CardTitle` | **卡牌标题**：正反面共用同一标题。 |
| `EditAnywhere, BlueprintReadWrite` | `FShiftCardSide` | `FrontSide` | **【表·认怂】正面数据**（`bIsFlipped == false` 时使用）。 |
| `EditAnywhere, BlueprintReadWrite` | `FShiftCardSide` | `BackSide` | **【里·甩锅】背面数据**（`bIsFlipped == true` 时使用）。 |
| `EditAnywhere, BlueprintReadWrite` | `TArray<EShiftEventType>` | `FitEventTypes` | **合适的事件类型**：空则为通用牌；非空且不含当前事件类型时打出跳过反转并强扣属性。 |

#### 8) `FShiftEventDefinition`（继承 `: public FTableRowBase`）—— 阶段事件表行
对应 **`DT_Events` (`DataTable`)** 与 `UShiftGameDataAsset::Events` 运行时缓存。

| UPROPERTY 修饰 | 字段类型 | 字段名 | 作用说明 |
| :--- | :--- | :--- | :--- |
| `EditAnywhere, BlueprintReadWrite` | `FName` | `EventId` | **事件唯一逻辑 ID**。 |
| `EditAnywhere, BlueprintReadWrite` | `EShiftEventType` | `EventType` | **事件类型**：`TypeA` / `TypeB` / `TypeC`（`18:30` 固定抽 `TypeA`）。 |
| `EditAnywhere, BlueprintReadWrite` | `FText` | `SpeakerName` | **说话者名字**：如 `"老板"` / `"陈哥"`。 |
| `EditAnywhere, BlueprintReadWrite` | `FText` | `SpeakerRole` | **说话者职称**：如 `"部门总监"`。 |
| `EditAnywhere, BlueprintReadWrite` | `FText` | `DialogueText` | **详细的对话内容**：事件开场台词。 |
| `EditAnywhere, BlueprintReadWrite` | `FShiftStateAttribute` | `RawPunish` | **原生惩罚**：本阶段未出牌直接点【硬扛摸鱼】时的默认属性变化。 |
| `EditAnywhere, BlueprintReadWrite` | `FText` | `RawReplyText` | **硬抗结果文案**：硬扛后的结算提示文本。 |

#### 9) `FShiftHandCardInstance` —— 运行时手牌实例
存放于 `UShiftGameSubsystem::HandCards`。

| UPROPERTY 修饰 | 字段类型 | 字段名 | 作用说明 |
| :--- | :--- | :--- | :--- |
| `EditAnywhere, BlueprintReadWrite` | `int32` | `InstanceId` | **运行时唯一实例 ID**：单调递增，供拖拽载荷防错位校验。 |
| `EditAnywhere, BlueprintReadWrite` | `FName` | `CardId` | **静态卡牌引用**：指向 `FShiftCardDefinition::CardId`。 |
| `EditAnywhere, BlueprintReadWrite` | `bool` | `bIsFlipped` | **翻面状态**：`false` 为正面，`true` 为背面。 |

#### 10) `FShiftChoiceTimeInteraction` —— 反转阶段上下文保存
由 `UShiftGameSubsystem` 维护，暂存“卡牌已脱手但第二段反转交锋尚未结束”的会话快照。

| UPROPERTY 修饰 | 字段类型 | 字段名 | 作用说明 |
| :--- | :--- | :--- | :--- |
| `EditAnywhere, BlueprintReadWrite` | `FName` | `PlayedCardId` | **打出的卡牌 ID**：供 UI 追溯刚才出的是哪张牌。 |
| `EditAnywhere, BlueprintReadWrite` | `bool` | `bPlayedBackSide` | **起手态度记录**：`true` 表示以背面（里·甩锅）起手打出。 |
| `EditAnywhere, BlueprintReadWrite` | `FShiftReplyBranch` | `CurrentBranch` | **当前随机抽中的回应分支**：保存 `ResponderName`、`ReplyText` 与双选项。 |
| `EditAnywhere, BlueprintReadWrite` | `bool` | `bChoseShiftFace` | **最终变脸与否**：供 `ShiftResult` 面板切换主角变脸反馈。 |
| `EditAnywhere, BlueprintReadWrite` | `FShiftReplyChoice` | `ChosenResult` | **最终结果拷贝**：保存 `KeepOption` 或 `ShiftOption` 供揭晓面板展示。 |

#### 11) `FShiftModalData` —— 模态弹窗展示数据
由 `UShiftGameSubsystem` 维护，驱动 `Panel_ModalOverlay`。

| UPROPERTY 修饰 | 字段类型 | 字段名 | 作用说明 |
| :--- | :--- | :--- | :--- |
| `EditAnywhere, BlueprintReadWrite` | `EShiftModalType` | `ModalType` | **弹窗种类**：决定 `ConfirmModal()` 点击后的流转方向（区分过劳或开除结局）。 |
| `EditAnywhere, BlueprintReadWrite` | `FText` | `Title` | **弹窗标题**。 |
| `EditAnywhere, BlueprintReadWrite` | `TArray<FText>` | `BodyText` | **弹窗正文行列表**（如引导条款、发火说明、顶班结算明细）。 |
| `EditAnywhere, BlueprintReadWrite` | `FText` | `FooterPrompt` | **底部交互提示**：如 `"按 SHIFT 或点击继续"`。 |

### 1.3 跨层多播委托签名（写在 `ShiftTypes.h` 末尾）

```cpp
// 状态刷新
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnShiftStateChanged);

// 变脸状态变更
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnShiftFaceModeChanged, bool, bIsDarkMode, bool, bIsInstantShift);

// 同事状态变更
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnShiftColleagueUpdated, EShiftColleagueId, ColleagueId, int32, NewBlame, bool, bIsLeave);

// 震屏与操作回显
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnShiftFeedbackTriggered, bool, bTriggerShake, const FText&, EchoText);
```

---

## 二、 `Core/ShiftGameSubsystem.h / .cpp` [Step 4]

### 【设计思路】
继承 `UGameInstanceSubsystem` 的好处是：**只要游戏运行着，它就自动存在且全局唯一**，关卡重启或切换时无需手动 `SpawnActor`，任何界面、控制器、3D 舞台只需一句 `GetGameInstance()->GetSubsystem<UShiftGameSubsystem>()` 就能拿到同一个大脑。

### 2.1 属性清单 (`Properties`)

#### A. 对外广播委托（⚠️ 必须放在 `public:` 区域，UI 和 3D 才能 `AddDynamic` 订阅）
| UPROPERTY 修饰 | 类型 | 属性名 | 什么时候触发 `.Broadcast(...)`？ |
| :--- | :--- | :--- | :--- |
| `BlueprintAssignable` | `FOnShiftStateChanged` | `OnStateChanged` | 每次状态写入操作末尾：开局、翻面、出牌、选择回复、确认弹窗、阶段推进后广播。 |
| `BlueprintAssignable` | `FOnShiftFaceModeChanged` | `OnFaceModeChanged` | 全局按 `Shift` 切换表/里态，或二段交锋瞬间变脸时广播。 |
| `BlueprintAssignable` | `FOnShiftFeedbackTriggered` | `OnFeedbackTriggered` | 扣精力、加黑锅、出牌被拒、爆煲、触发锁血/变脸/摸鱼回显时广播。 |
| `BlueprintAssignable` | `FOnShiftColleagueUpdated` | `OnColleagueUpdated` | 任何同事的 `CurrentBlame` 或 `bIsLeaves` 发生变化时广播。 |

#### B. 核心数据源与游戏账本状态（`private:` 封装保护 + `BlueprintPure` 只读读取）
> **为什么 `PlayerAttributes` 直接复用 `FShiftStateAttribute`？**  
> 你的写法比拆成 3 个散装 `int32` 更统一：`KPI / Energy / Blame` 收进一个结构体后，和 `ActiveDataAsset->MaxAttributes` 以及每张牌的 `CardAttribute` 属于同一套结构模型，传入 `ApplyAttributes` 与做 Clamp 上下限对齐更整洁。

| UPROPERTY 修饰 | 类型 | 属性名 | 初始值 / 作用说明 |
| :--- | :--- | :--- | :--- |
| `UPROPERTY(Transient)` | `TObjectPtr<UShiftGameDataAsset>` | `ActiveDataAsset` | 当前的配置表资产（未外部注入时自动创建测试桩）。 |
| `UPROPERTY()` | `EShiftFlowState` | `FlowState` | 当前交互阶段，决定 `Shift` 键与点击能否执行。 |
| `—` | `int32` | `DayIndex = 0` | 当前星期几索引（`0 ~ WorkDaysInWeek - 1`）。 |
| `—` | `int32` | `PhaseIndex = 0` | 当前每天第几时段（`0 ~ MaxPhaseOneDay - 1`）。 |
| `UPROPERTY()` | `FShiftStateAttribute` | `PlayerAttributes` | **玩家当前三维属性**（含 `KPI`, `Energy`, `Blame`）。 |
| `—` | `bool` | `bSecondWindAvailable = true` | 濒死喘息锁血保护（每局一次，`Energy <= 0` 时锁为 `2`）。 |
| `—` | `bool` | `bIsDarkFaceMode = false` | **全局当前是否处于【里·腹黑甩锅】起手态度**（需补入 `.h`）。 |
| `—` | `bool` | `bPhaseResolved = false` | 本阶段是否已经出过牌（决定阶段结束时是否吃硬扛惩罚）。 |
| `—` | `int32` | `NextCardInstanceId = 0` | 卡牌自增器，保证每张手牌 `InstanceId` 唯一。 |
| `UPROPERTY()` | `TMap<EShiftColleagueId, FShiftColleagueRunTime>` | `ColleagueStates` | 3 位同事的实时背锅值与离场表。 |
| `UPROPERTY()` | `TArray<FShiftHandCardInstance>` | `HandCards` | 玩家当前手牌列表（最多 `MaxHandSize = 4` 张）。 |
| `UPROPERTY()` | `FShiftEventDefinition` | `CurrentEvent` | 当前阶段正在面对的事件。 |
| `UPROPERTY()` | `FShiftChoiceTimeInteraction` | `ActiveInteraction` | 正在进行的反转阶段上下文记录。 |
| `UPROPERTY()` | `FShiftModalData` | `ModalData` | 当前展示的弹窗数据。 |
| `—` | `FText` | `EventReactionText` | 事件临时反馈文字（离场拒绝或答非所问生气提示）。 |
| `—` | `bool` | `bEventReactionBad = false` | 反馈文字是否为负面警示颜色。 |

---

### 2.2 函数清单 (`Functions`，建议按以下 6 步顺序编写 `.cpp`)

#### 第 1 步：生命周期与开局重置
1. `virtual void Initialize(FSubsystemCollectionBase& Collection) override;`
   - 若 `ActiveDataAsset == nullptr`，`NewObject<UShiftGameDataAsset>(this)`；随后调用 `ActiveDataAsset->LoadOrInitData()`（有 DataTable 读表，无表自动用测试桩兜底），再调用 `StartNewGame(true)`。
2. `UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay") void SetGameDataAsset(UShiftGameDataAsset* InAsset);`
   - 替换 `ActiveDataAsset`（非空时），调用 `ActiveDataAsset->LoadOrInitData()` 刷新配表缓存，并调用 `StartNewGame(false)` 立即用新配表重开。（*注：原头文件写了 `protected` 和 `"Shift|Gdddameplay"`，建议改到 `public` 并修正 Category 拼写以便 GameMode 调用。*）
3. `UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay") void StartNewGame(bool bShowIntroModal = true);`
   - 重置 `DayIndex=0, PhaseIndex=0`、`PlayerAttributes = {0, MaxAttributes.Energy, 0}`、`bSecondWindAvailable=true, bIsDarkFaceMode=false`、重建 3 位同事 `FShiftColleagueRunTime`（`CurrentBlame=0, bIsLeaves=false`）、抽满 `MaxHandSize` 张牌、调用 `RollNextEvent()`。若 `bShowIntroModal` 为真则写入 `GameIntro` 弹窗并设 `FlowState = ModalPopup`，否则设为 `HandReady`；最后广播 `OnFaceModeChanged` 和 `OnStateChanged`。

#### 第 2 步：底层内部工具函数 (`private`，先写好给后面所有操作复用)
4. `void DrawCard(int32 Count);`
   - 循环直到抽够 `Count` 张或 `HandCards.Num() >= ActiveDataAsset->MaxHandSize`：从 `ActiveDataAsset->Cards` 随机挑 1 张，分配 `NextCardInstanceId++`，`bIsFlipped = bIsDarkFaceMode`。
5. `void RollNextEvent();`
   - 若 `PhaseIndex == ActiveDataAsset->MaxPhaseOneDay - 1`（当日末阶段）固定筛选 `EShiftEventType::TypeA`，否则随机 `TypeA/B/C`；从 `ActiveDataAsset->GetEventsByType(...)` 随机抽取 1 条赋给 `CurrentEvent`，重置 `bPhaseResolved = false` 与 `EventReactionText`。
6. `void ApplyAttributes(const FShiftStateAttribute& Delta);`
   - 先记录 `TempEnergy`, `TempBlame`，分别对 `PlayerAttributes.KPI`、`Energy`、`Blame` 累加并对照 `ActiveDataAsset->MaxAttributes` 做 Clamp。
   - **濒死喘息锁血**：若 `PlayerAttributes.Energy <= 0 && bSecondWindAvailable`，置 `bSecondWindAvailable = false`、`PlayerAttributes.Energy = 2`，广播 `OnFeedbackTriggered.Broadcast(true, TEXT("濒死喘息锁血"))`。
   - 若 `PlayerAttributes.Energy < TempEnergy || PlayerAttributes.Blame > TempBlame`，广播 `OnFeedbackTriggered.Broadcast(true, FText::GetEmpty())` 触发震屏。
7. `bool CheckGameOver();`
   - 检查 `PlayerAttributes.Energy <= 0`（弹出 **`EShiftModalType::GameOver_Overwork`**）或 `PlayerAttributes.Blame >= ActiveDataAsset->MaxAttributes.Blame`（弹出 **`EShiftModalType::GameOver_Dismissal`**）；若满足则填充 `ModalData`，置 `FlowState = ModalPopup`，返回 `true`。

#### 第 3 步：手牌准备态操作
8. `UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay") void ToggleGlobalFaceMode();`
   - 仅 `FlowState == HandReady` 生效：反转 `bIsDarkFaceMode`，同步遍历 `HandCards` 置 `bIsFlipped = bIsDarkFaceMode`，广播 `OnFaceModeChanged(bIsDarkFaceMode, false)`、`OnFeedbackTriggered` 与 `OnStateChanged`。
9. `UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay") void FlipSingleHandCard(int32 HandIndex);`
   - 仅 `FlowState == HandReady` 生效：校验索引后反转单张 `bIsFlipped`，广播 `OnStateChanged`。
10. `UFUNCTION(BlueprintPure, Category = "Shift|Gameplay") bool CanPlayCard(int32 HandIndex, FText& OutFailReason) const;`
    - 取当前激活面（`bIsFlipped ? BackSide : FrontSide`）；若 `TargetColleagueId != None` 且该同事 `bIsLeaves == true`，返回 `false` 并写 `OutFailReason`。
11. `UFUNCTION(BlueprintPure, Category = "Shift|Gameplay") bool IsCardRelevantToCurrentEvent(int32 HandIndex) const;`
    - 取卡牌定义；若 `FitEventTypes.IsEmpty()`（通用牌）或包含 `CurrentEvent.EventType` 返回 `true`，否则返回 `false`。

#### 第 4 步：出牌、不切题惩罚、反转交锋与同事发火（核心玩法主链）
12. `UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay") bool TryPlayCard(int32 HandIndex);`
    - 仅 `FlowState == HandReady` 生效；校验 `CanPlayCard`（失败则触发震屏+设置 `EventReactionText` 并返回 `false`）。
    - 移除 `HandCards[HandIndex]`，置 `bPhaseResolved = true`。
    - **切题分支**：
      - **不切题 (`!IsCardRelevantToCurrentEvent`)**：作废卡牌效果并**跳过二段反转**，直接 `ApplyAttributes(ActiveDataAsset->ReplyTypeErrorPunish)`，写入生气提示到 `EventReactionText` 并置 `bEventReactionBad = true`，广播 `OnFeedbackTriggered`，执行 `CheckGameOver()`，广播 `OnStateChanged` 返回 `true`。
      - **切题**：执行 `ApplyAttributes(Side.CardAttribute)`，若有 `TargetColleagueId != None` 则累加 `Side.ColleagueBlame` 到 `CurrentBlame` 并广播 `OnColleagueUpdated`。随后调用 `ActiveDataAsset->GetReplyBranchesByGroup(Side.ReplyGroupId, Branches)`：若 `Branches` 非空，随机抽 1 条写入 `ActiveInteraction.CurrentBranch` 并切 `FlowState = ShiftChoosing`；若为空则直接调用 `CheckColleagueBooms()`，未弹窗再调用 `CheckGameOver()`。最后广播 `OnStateChanged` 返回 `true`。
13. `UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay") void ResolveDialogueChoice(bool bIsShift);`
    - 仅 `FlowState == ShiftChoosing` 生效；取 `ShiftOption` 或 `KeepOption` 写入 `ActiveInteraction.ChosenResult` 与 `bChoseShiftFace`。
    - 调用 `ApplyAttributes(Choice.ChoiceAttribute)`；若 `Choice.ColleagueId != None` 且未离场则累加 `Choice.ColleagueBlameChange`（Clamp 在 `0 ~ MaxColleagueBlame`）并广播 `OnColleagueUpdated`。
    - 若 `bIsShift` 为真，广播 `OnFaceModeChanged(true, true)` 与回显 `"直接变脸！"`；置 `FlowState = ShiftResult` 并广播 `OnStateChanged`。
14. `UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay") void ConfirmDialogueResult();`
    - 仅 `FlowState == ShiftResult` 生效；先用 `OnFaceModeChanged(bIsDarkFaceMode, false)` 恢复全局灯光；随后先执行 `CheckColleagueBooms()`，若未弹出弹窗再执行 `CheckGameOver()`，若都没弹窗则切回 `FlowState = HandReady`；末尾统一广播 `OnStateChanged`。
15. `bool CheckColleagueBooms();` (`private`)
    - 按 `ActiveDataAsset->Colleagues` 表内配置顺序查找第一位 `!bIsLeaves && CurrentBlame >= ActiveDataAsset->MaxColleagueBlame` 的同事：
      - 调用 `ApplyAttributes(ColleagueDef.BoomPunish)` 结算发火反噬。
      - 按配表字段 `ColleagueDef.bLeavesOnBoom` 决定后果：`true` 置 `bIsLeaves = true`（离场），`false` 不离场且清零 `CurrentBlame = 0`。
    - 状态修改后再广播 `OnColleagueUpdated` 与震屏回显，构造 `ColleagueBoom` 弹窗并置 `FlowState = ModalPopup` 返回 `true`。

#### 第 5 步：阶段结束、日终顶班与弹窗流转
16. `UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay") void EndCurrentPhase();`
    - 仅 `ActiveDataAsset != nullptr && FlowState == HandReady` 生效：
      1. 若 `!bPhaseResolved`（**硬扛摸鱼**）：直接调用 `ApplyAttributes(CurrentEvent.RawPunish)`（数值完全以事件表 `RawPunish` 为准，不额外硬编码加精力）；**立刻执行 `if (CheckGameOver()) { OnStateChanged.Broadcast(); return; }` 拦截死亡**；存活后再 `DrawCard(1)` 摸鱼额外补 1 张牌，若未刚触发濒死锁血则广播 `CurrentEvent.RawReplyText` 回显。
      2. 若 `PhaseIndex >= ActiveDataAsset->MaxPhaseOneDay - 1`（当日末阶段），调用 `EvaluateEndOfDayCoverShift()`；否则 `PhaseIndex++`、`DrawCard(1)`、`RollNextEvent()`。最后统一广播 `OnStateChanged`。
17. `void EvaluateEndOfDayCoverShift();` (`private`)
    - 全数据驱动扫描 `ActiveDataAsset->Colleagues`：筛选在岗（`!bIsLeaves`）且处于顶班安全区 `[CoverShiftMinBlame, MaxColleagueBlame - 1]` 的同事，按 `CoverShiftEffectType` 归类：
      - **KPI 达标考核**：若 `PlayerAttributes.KPI < MaxAttributes.KPI`，有 `ShieldLowKPIOvertime` 同事顶班则豁免，否则累加上 `ActiveDataAsset->LowKPIOvertimePunish`。
      - **直接属性增益**：所有 `ModifyPlayerAttributes` 顶班同事应用 `CoverShiftBonus`（例如老张 `{0, 0, -1}` 帮消 1 格黑锅，自身黑锅为 `0` 时跳过纯消锅项）。
      - **高黑锅训话考核**：按消锅后的预计黑锅值判定 `>= ActiveDataAsset->HighBlameScoldingThreshold`，有 `ShieldHighBlameScolding` 同事顶班则豁免，否则累加上 `ActiveDataAsset->HighBlameScoldingPunish`。
    - 将日终净变化合并为 `EndOfDayDelta` 一次性调用 `ApplyAttributes(EndOfDayDelta)`（防中途误触锁血），**立刻执行 `if (CheckGameOver()) return;`**；存活则按 `DayIndex >= ActiveDataAsset->WorkDaysInWeek - 1` 弹出 `Victory` 或 `DaySummary` 弹窗并置 `FlowState = ModalPopup`。
18. `void AdvanceToNextDay();` (`private`)
    - `DayIndex++`, `PhaseIndex = 0`, `PlayerAttributes.KPI = 0`, `ApplyAttributes({0, 2, 0})`，所有在岗同事 `CurrentBlame = Max(0, CurrentBlame - 1)` 并广播 `OnColleagueUpdated`，补满 `MaxHandSize` 张牌并调用 `RollNextEvent()`。
19. `UFUNCTION(BlueprintCallable, Category = "Shift|Gameplay") void ConfirmModal();`
    - 仅 `FlowState == ModalPopup` 生效：先备份 `ModalData.ModalType` 并清空 `ModalData`，再按类型路由——`GameIntro` 切回 `HandReady`；`ColleagueBoom` 先测 `CheckColleagueBooms()` 再测 `CheckGameOver()`（均未弹新窗才回 `HandReady`）；`DaySummary` 调 `AdvanceToNextDay()` 回 `HandReady`；`Victory` / `GameOver_Dismissal` / `GameOver_Overwork` 调 `StartNewGame(false)` 并直接返回（避免重复广播）。其余分支末尾统一广播 `OnStateChanged`。

#### 第 6 步：统一快捷键入口、只读 Getter 与 Day 7 调试函数
20. **智能快捷键路由**（给 `ShiftPlayerController` 和主按钮调用）：
    - `UFUNCTION(BlueprintCallable, Category = "Shift|Input") void HandleSmartShiftInput();`
      - 按状态分发：`ModalPopup` $\rightarrow$ `ConfirmModal()`；`ShiftChoosing` $\rightarrow$ `ResolveDialogueChoice(true)`；`ShiftResult` $\rightarrow$ `ConfirmDialogueResult()`；`HandReady` $\rightarrow$ `ToggleGlobalFaceMode()`。
    - `UFUNCTION(BlueprintCallable, Category = "Shift|Input") void HandleSmartConfirmInput();`
      - 按状态分发：`ModalPopup` $\rightarrow$ `ConfirmModal()`；`ShiftChoosing` $\rightarrow$ `ResolveDialogueChoice(false)`；`ShiftResult` $\rightarrow$ `ConfirmDialogueResult()`；`HandReady` $\rightarrow$ `EndCurrentPhase()`。
21. **只读查询 API (`BlueprintPure`)**：
    - `GetFlowState()`, `GetDayIndex()`, `GetPhaseIndex()`, `GetPlayerAttributes()`（直接返回 `const FShiftStateAttribute&`！也可按需保留 `GetEnergy() / GetBlame() / GetKPI()` 便捷访问）、`IsDarkFaceMode()`, `IsPhaseResolved()`, `GetHandCards()`, `GetCurrentEvent()`, `GetActiveInteraction()`, `GetModalData()`, `GetColleagueState(EShiftColleagueId Id)`, `GetGameData()`, `GetEventReactionText()`, `IsEventReactionBad()`, `GetDayNameText()`, `GetPhaseTimeText()`。
22. **开发调试 API (`BlueprintCallable`, Day 7)**：
    - `DebugModifyStats(const FShiftStateAttribute& Delta)`
    - `DebugAddColleagueBlame(EShiftColleagueId Id, int32 DeltaBlame)`
    - `DebugSkipToEndOfDay()`
    - `DebugSkipToFriday()`

### 2.3 新手一眼看懂：一次切题出牌的调用链
```text
玩家拖牌松手 (ShiftMainWidget::NativeOnDrop)
  └─▶ Subsystem->TryPlayCard(HandIndex)
        ├─ 校验同事是否在岗 (CanPlayCard)
        ├─ 校验是否切题 (IsCardRelevantToCurrentEvent)
        │     ├─ [不切题] ApplyAttributes(ReplyTypeErrorPunish) -> CheckGameOver() -> Broadcast(OnStateChanged)
        │     └─ [切题]   ApplyAttributes(Side.CardAttribute) -> GetReplyBranchesByGroup(Side.ReplyGroupId) -> 进 ShiftChoosing -> Broadcast(OnStateChanged)
        ▼
玩家按 Shift 变脸 (PlayerController -> HandleSmartShiftInput)
  └─▶ Subsystem->ResolveDialogueChoice(true)
        ├─ ApplyAttributes(ShiftOption.ChoiceAttribute) -> 广播 OnFaceModeChanged(true, true) -> 进 ShiftResult
        ▼
玩家点击继续或再按 Shift
  └─▶ Subsystem->ConfirmDialogueResult()
        ├─ CheckColleagueBooms() -> 若背锅>=MaxColleagueBlame 弹 ColleagueBoom 弹窗
        └─ CheckGameOver()       -> 若 Energy<=0 弹 GameOver_Overwork / 若 Blame>=上限 弹 GameOver_Dismissal
```

---

## 三、 `Core/ShiftPlayerController.h / .cpp` [Step 5]

### 【设计思路】
玩家控制器只做两件事：开局放出鼠标指针并注册 **Enhanced Input** 映射上下文，以及把键盘按键转交给 `UShiftGameSubsystem`。

### 3.1 类声明（Properties + Functions）
```cpp
class UInputMappingContext;
class UInputAction;

UCLASS()
class SHIFT_API AShiftPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Input")
    TObjectPtr<UInputMappingContext> DefaultMappingContext;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Input")
    TObjectPtr<UInputAction> ShiftInputAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Input")
    TObjectPtr<UInputAction> ConfirmInputAction;

protected:
    virtual void BeginPlay() override;
    virtual void SetupInputComponent() override;

private:
    // --- Properties (内部状态属性，Day 7 按需补充) ---
    /** 用于调试键 F2 循环轮流给小李(0)/老张(1)/陈哥(2)加背锅值 */
    int32 DebugPotCycleIndex = 0;

    // --- Functions (按键响应函数) ---
    void OnShiftKeyPressed();   // IA_Shift (LeftShift / RightShift) -> HandleSmartShiftInput()
    void OnConfirmKeyPressed(); // IA_Confirm (SpaceBar / Enter) -> HandleSmartConfirmInput()

    // Day 7 开发调试按键 (#if !UE_BUILD_SHIPPING)
    void OnDebugKeyF1();        // 调用 DebugModifyStats({0, +2, -2})
    void OnDebugKeyF2();        // 轮流给 3 位同事 +1 背锅，测试发火爆煲
    void OnDebugKeyF3();        // 调用 DebugSkipToEndOfDay()
    void OnDebugKeyF4();        // 调用 DebugSkipToFriday()
};
```
**新手注意点**：
1. 在 `BeginPlay()` 中除了设置 `bShowMouseCursor = true;` 与 `FInputModeGameAndUI`（含 `SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock)` 和 `SetHideCursorDuringCapture(false)`）外，务必获取 `UEnhancedInputLocalPlayerSubsystem` 并调用 `AddMappingContext(DefaultMappingContext, 0)`。
2. 在 `SetupInputComponent()` 中将 `InputComponent` 转为 `UEnhancedInputComponent`，以 `ETriggerEvent::Started` 绑定 `ShiftInputAction` 和 `ConfirmInputAction`。

---

## 四、 `Core/ShiftGameMode.h / .cpp` [Step 9]

### 【设计思路】
关卡启动时的“装配工”。在编辑器蓝图子类 `BP_ShiftGameMode` 里把 `MainWidgetClass` 指定为 `WBP_MainHUD`，游戏一运行就能自动把 UI 挂到屏幕上、把相机锁定到 3D 工位舞台。

### 4.1 类声明（Properties + Functions）
```cpp
UCLASS()
class SHIFT_API AShiftGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AShiftGameMode();

    // --- Properties (编辑器可配属性 & 运行时引用) ---
    /** 可选：若在蓝图指定了正式配表 DataAsset，则在开局时覆盖测试桩 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Config")
    TObjectPtr<UShiftGameDataAsset> GameDataAsset;

    /** 必填：2D 主界面控件蓝图类（在 BP_ShiftGameMode 中指定 WBP_MainHUD） */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Config")
    TSubclassOf<UShiftMainWidget> MainWidgetClass;

    /** 运行时持有的主界面实例，防止被 GC 回收 */
    UPROPERTY(Transient, BlueprintReadOnly, Category = "Shift|UI")
    TObjectPtr<UShiftMainWidget> ActiveMainWidget;

    // --- Functions ---
    UFUNCTION(BlueprintPure, Category = "Shift|UI")
    UShiftMainWidget* GetActiveMainWidget() const { return ActiveMainWidget; }

protected:
    virtual void BeginPlay() override;
};
```
**`BeginPlay()` 编写顺序**：
1. 拿 `UShiftGameSubsystem`；如果配置了 `GameDataAsset`，调用 `SetGameDataAsset(GameDataAsset)`。
2. 用 `UGameplayStatics::GetActorOfClass(GetWorld(), AShiftOfficeStageActor::StaticClass())` 查找舞台（Day 6 接入）；找到后调用 `PC->SetViewTarget(StageActor)`。
3. 若 `MainWidgetClass` 有效，调用 `CreateWidget<UShiftMainWidget>(PC, MainWidgetClass)` 并 `ActiveMainWidget->AddToViewport()`。
