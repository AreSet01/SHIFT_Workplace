# 02 · API 文档：`Data/` 数据配置与 DataTable 配表方案 [Step 3]

> **覆盖文件**：`Source/shift/Data/ShiftGameDataAsset.h / .cpp`  
> **推荐编写顺序**：**Step 3**（紧跟在 `ShiftTypes.h` 之后、`ShiftGameSubsystem` 之前编写）。  
> **架构定位**：**`UShiftGameDataAsset`（规则总控台） + 4 张扁平 `UDataTable`（Excel/CSV 友好配表） + 兜底测试桩缓存**。

---

## 一、 【设计思路（新手必看：为什么用 DataAsset + DataTable 混合方案？）】

如果只用纯 `DataAsset` 嵌套大数组，以后做几十张牌时全挤在一个资产的 Details 面板里，没法用 Excel 批量写文案；反过来如果只用 `DataTable`，上限常量（如精力上限 `8`）又没地方放，而且多张表得在 `GameMode` 上拖 4 个槽位。

采用 **“总控 DataAsset 挂载 4 张扁平 DataTable”** 的工业标准架构，同时兼顾三件事：
1. **7 天原型期零配置就能跑**：只要 `DataTable` 槽位留空（`nullptr`），`LoadOrInitData()` 会自动调用 `InitMinimalTestStubData()` 把测试桩填进内存缓存。你**不用先建任何 `.uasset` 表就能写完整个游戏**。
2. **随时渐进式接管真配表**：哪天你在编辑器建好了 `DT_Cards` 拖上去，那一张表就自动覆盖对应的测试桩，其余还没建的表继续走测试桩兜底。
3. **100% 支持 Excel / CSV 批量导表**：把原本嵌套在卡牌里的 `ReplyPool` 拆出来做成独立的 `DT_Replies`（通过 `ReplyGroupId` 分组关联），4 张表全都是扁平结构，还顺便实现了**多张牌复用同一个公共回复池**。

```text
DA_ShiftConfig (UShiftGameDataAsset，全局只建 1 个总控资产)
 ├── 规则上限与日终考勤配置：MaxAttributes / MaxHandSize / MaxColleagueBlame / MaxPhaseOneDay / WorkDaysInWeek
 │                         ReplyTypeErrorPunish / LowKPIOvertimePunish / HighBlameScoldingThreshold / HighBlameScoldingPunish
 ├── 4 个 DataTable 槽位 (未填时自动走内存测试桩兜底)
 │    ├── ColleagueTable -> DT_Colleagues (RowStruct: FShiftColleagueDefinition，含发火离场与顶班效果)
 │    ├── EventTable     -> DT_Events     (RowStruct: FShiftEventDefinition)
 │    ├── CardTable      -> DT_Cards      (RowStruct: FShiftCardDefinition)
 │    └── ReplyTable     -> DT_Replies    (RowStruct: FShiftReplyBranch，按 ReplyGroupId 分组)
 └── 运行时统一缓存：Colleagues / Events / Cards / ReplyGroups (供 Subsystem 只读查表)
```

---

## 二、 `Data/ShiftGameDataAsset.h` 完整声明（Properties + Functions）

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/DataTable.h"
#include "Core/ShiftTypes.h"
#include "ShiftGameDataAsset.generated.h"

UCLASS(BlueprintType)
class SHIFT_API UShiftGameDataAsset : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    UShiftGameDataAsset();

    // =========================================================================
    // 1. Properties：规则上限与日终考勤惩罚配置 (直接复用 FShiftStateAttribute)
    // =========================================================================

    /** 三维属性上限配置：KPI=每日目标, Energy=精力上限, Blame=黑锅开除上限 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules")
    FShiftStateAttribute MaxAttributes;

    /** 玩家手牌上限（默认 4 张） */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules", meta = (ClampMin = "1"))
    int32 MaxHandSize = 4;

    /** 同事满锅发火阈值（默认 4 格，安全顶班区为 [CoverShiftMinBlame, MaxColleagueBlame - 1]） */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules", meta = (ClampMin = "1"))
    int32 MaxColleagueBlame = 4;

    /** 每日时段数量（索引 0 ~ MaxPhaseOneDay - 1） */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules", meta = (ClampMin = "1"))
    int32 MaxPhaseOneDay = 6;

    /** 每周工作天数（索引 0 ~ WorkDaysInWeek - 1） */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules", meta = (ClampMin = "1"))
    int32 WorkDaysInWeek = 5;

    /** 打出毫不相干卡牌时的“答非所问”强扣属性惩罚（默认 Energy=-1, Blame=+1） */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules")
    FShiftStateAttribute ReplyTypeErrorPunish;

    /** 日终未满 KPI 时的强制加班惩罚（可被 ShieldLowKPIOvertime 顶班同事抵挡，默认 Energy=-1） */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules")
    FShiftStateAttribute LowKPIOvertimePunish;

    /** 日终触发高黑锅训话的阈值（默认 Blame >= 4） */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules", meta = (ClampMin = "1"))
    int32 HighBlameScoldingThreshold = 4;

    /** 日终高黑锅训话惩罚（可被 ShieldHighBlameScolding 顶班同事抵挡，默认 Energy=-1） */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules")
    FShiftStateAttribute HighBlameScoldingPunish;

    // =========================================================================
    // 2. Properties：外部 DataTable 配表引用（策划填表入口，可留空走兜底）
    // =========================================================================

    /** 同事静态配置表 (RowStruct = FShiftColleagueDefinition) */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|DataTables")
    TObjectPtr<UDataTable> ColleagueTable;

    /** 阶段事件表 (RowStruct = FShiftEventDefinition) */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|DataTables")
    TObjectPtr<UDataTable> EventTable;

    /** 双面卡牌主表 (RowStruct = FShiftCardDefinition) */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|DataTables")
    TObjectPtr<UDataTable> CardTable;

    /** 二段交锋回复分支表 (RowStruct = FShiftReplyBranch，按 ReplyGroupId 关联) */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|DataTables")
    TObjectPtr<UDataTable> ReplyTable;

    // =========================================================================
    // 3. Properties：运行时合并缓存（只读预览，由 LoadOrInitData 自动填充）
    // =========================================================================

    UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category = "Shift|RuntimeCache")
    TArray<FShiftColleagueDefinition> Colleagues;

    UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category = "Shift|RuntimeCache")
    TArray<FShiftEventDefinition> Events;

    UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category = "Shift|RuntimeCache")
    TArray<FShiftCardDefinition> Cards;

    /** 按 ReplyGroupId 归组的二段回复分支缓存
     *  注意：UE UHT 不允许在 UPROPERTY 里写 TMap<..., TArray<...>>，所以这里故意不加 UPROPERTY()！ */
    TMap<FName, TArray<FShiftReplyBranch>> ReplyGroups;

    // =========================================================================
    // 4. Functions：加载合并与统一查表 API (UFUNCTION)
    // =========================================================================

    /** 优先从已配置的 DataTable 读取数据；任意表为空时保留对应的最小测试桩兜底 */
    UFUNCTION(BlueprintCallable, CallInEditor, Category = "Shift|Data")
    void LoadOrInitData();

    /** 直接填充全套最小测试桩数据到运行时缓存（不依赖任何外部 DataTable 资产） */
    UFUNCTION(BlueprintCallable, CallInEditor, Category = "Shift|Data")
    void InitMinimalTestStubData();

    /** 按 CardId 查询双面卡牌定义，找到返回 true */
    UFUNCTION(BlueprintPure, Category = "Shift|Data")
    bool GetCardDefinition(FName CardId, FShiftCardDefinition& OutDef) const;

    /** 按 ColleagueId 查询同事静态规则定义，找到返回 true */
    UFUNCTION(BlueprintPure, Category = "Shift|Data")
    bool GetColleagueDefinition(EShiftColleagueId ColleagueId, FShiftColleagueDefinition& OutDef) const;

    /** 按事件大类筛选事件候选列表（供 RollNextEvent 抽取） */
    void GetEventsByType(EShiftEventType Type, TArray<FShiftEventDefinition>& OutEvents) const;

    /** 按 ReplyGroupId 获取对应的二段回复分支池（供 TryPlayCard 随机抽取） */
    void GetReplyBranchesByGroup(FName ReplyGroupId, TArray<FShiftReplyBranch>& OutBranches) const;
};
```

---

## 三、 `.cpp` 编写顺序与 `LoadOrInitData()` 实现逻辑

按以下 **1 $\rightarrow$ 4 顺序**在 `ShiftGameDataAsset.cpp` 里编写函数：

1. **构造函数 `UShiftGameDataAsset()`**：
   ```cpp
   MaxAttributes = { 10, 8, 8 };          // KPI=10, Energy=8, Blame=8
   ReplyTypeErrorPunish = { 0, -1, 1 };   // KPI=0, Energy=-1, Blame=+1
   LowKPIOvertimePunish = { 0, -1, 0 };   // 日终未满 KPI 加班惩罚
   HighBlameScoldingPunish = { 0, -1, 0 };// 日终高黑锅训话惩罚
   InitMinimalTestStubData();
   ```
2. **`LoadOrInitData()`（有表读表，无表走桩）**：
   - 先调用一次 `InitMinimalTestStubData()` 铺好完整测试桩底座；
   - 接着逐个检查 4 张 `DataTable` 指针：
     - 若 `ColleagueTable` 非空：`Colleagues.Empty();`，调用 `ColleagueTable->GetAllRows<FShiftColleagueDefinition>(TEXT("LoadColleagues"), Rows)` 拷贝进 `Colleagues`。
     - 若 `EventTable` 非空：`Events.Empty();`，用 `GetAllRows<FShiftEventDefinition>` 填入 `Events`。
     - 若 `CardTable` 非空：`Cards.Empty();`，用 `GetAllRows<FShiftCardDefinition>` 填入 `Cards`。
     - 若 `ReplyTable` 非空：`ReplyGroups.Empty();`，遍历 `GetAllRows<FShiftReplyBranch>`，按 `Row->ReplyGroupId` 分组 `ReplyGroups.FindOrAdd(Row->ReplyGroupId).Add(*Row)`。
3. **四个查表方法**：`GetCardDefinition`、`GetColleagueDefinition`、`GetEventsByType`、`GetReplyBranchesByGroup`（从 `ReplyGroups.Find(ReplyGroupId)` 取出数组）。
4. **`InitMinimalTestStubData()`**：构造下面的最小完备测试桩。

---

## 四、 最小测试桩设计规范（不写正式文案，仅跑通全部分支）

### 4.1 三位同事规则桩（全数据驱动配置）
1. `Li` (小李)：`BoomPunish = {0, 0, +2}`，`bLeavesOnBoom = true`，`CoverShiftMinBlame = 1`，`CoverShiftEffectType = ShieldLowKPIOvertime`
2. `Zhang` (老张)：`BoomPunish = {-1, 0, +2}`，`bLeavesOnBoom = true`，`CoverShiftMinBlame = 1`，`CoverShiftEffectType = ModifyPlayerAttributes`，`CoverShiftBonus = {0, 0, -1}`
3. `Chen` (陈哥)：`BoomPunish = {0, -2, +1}`，`bLeavesOnBoom = false`（爆煲不离场且清零锅槽），`CoverShiftMinBlame = 1`，`CoverShiftEffectType = ShieldHighBlameScolding`

### 4.2 阶段事件桩（A / B / C 每类各 1 条）
| `EventId` | `EventType` | `RawPunish` (硬扛直接结算) | 验证目的 |
| :--- | :--- | :--- | :--- |
| `stub_ev_a` | `TypeA` | `{KPI +1, Energy -1, Blame +1}` | 验证当日末阶段 (`MaxPhaseOneDay - 1`) 必定抽中 A 类事件 |
| `stub_ev_b` | `TypeB` | `{KPI -1, Energy -1, Blame +1}` | 验证负 KPI 事件与非末阶段随机分布 |
| `stub_ev_c` | `TypeC` | `{KPI  0, Energy -1, Blame  0}` | 验证纯干扰事件与硬扛直接按 `RawPunish` 扣血并额外摸 1 张牌 |

### 4.3 双面卡牌桩 + 分组回复池桩（2 张卡 + 4 个 `ReplyGroupId`）

1. **测试卡 1 (`stub_card_1`)**：`FitEventTypes = { TypeA, TypeB }`（遇 `TypeC` 时触发答非所问强扣）
   - `FrontSide`（表·认怂）：`CardAttribute = {+1, -1, 0}`，`TargetColleagueId = None`，`ReplyGroupId = "stub_c1_front"`
     - 对应 `ReplyGroups["stub_c1_front"]` 存 2 条分支：
       - 分支 0：`KeepOption` 微惩；`ShiftOption` **当场甩锅给 `Zhang` (`ColleagueBlameChange = +1`)**
       - 分支 1：`KeepOption` 正向奖励；`ShiftOption` 翻脸反噬 (`Blame +2`)
   - `BackSide`（里·甩锅）：`CardAttribute = {+1, 0, -1}`，`TargetColleagueId = Zhang`, `ColleagueBlame = +1`，`ReplyGroupId = "stub_c1_back"`
     - 对应 `ReplyGroups["stub_c1_back"]` 存 1 条分支：
       - 分支 0：`KeepOption` 引发争执加锅；`ShiftOption` **赔笑消锅 (`ColleagueId = Zhang, ColleagueBlameChange = -1`)**

2. **测试卡 2 (`stub_card_2`)**：`FitEventTypes = {}`（空数组 = 通用牌，打任意事件均进入二段交锋）
   - `FrontSide`（表·认怂）：`CardAttribute = {0, +1, -1}`，`TargetColleagueId = None`，`ReplyGroupId = "stub_c2_front"`
     - 对应 `ReplyGroups["stub_c2_front"]`：`KeepOption` 平稳过渡；`ShiftOption` 甩锅给 `Chen` (`ColleagueBlameChange = +1`)
   - `BackSide`（里·甩锅）：`CardAttribute = {+1, +1, 0}`，`TargetColleagueId = Li`, `ColleagueBlame = +1`，`ReplyGroupId = "stub_c2_back"`
     - 对应 `ReplyGroups["stub_c2_back"]`：`KeepOption` 继续压榨 (`Li +1`)；`ShiftOption` 安抚实习生 (`Li -1`)

---

## 五、 后续如何在 UE5 / Excel 中正式配表？（量产工作流）

7 天原型跑通、进入正式配表阶段时，**无需修改任何 C++ 代码**：
1. 在 Excel 里按表头分别维护 **4 张扁平 CSV/表**：
   - `DT_Colleagues.csv`（行结构 `FShiftColleagueDefinition`）
   - `DT_Events.csv`（行结构 `FShiftEventDefinition`）
   - `DT_Cards.csv`（行结构 `FShiftCardDefinition`，正反面各填一个 `ReplyGroupId`）
   - `DT_Replies.csv`（行结构 `FShiftReplyBranch`，每行写上所属 `ReplyGroupId`；多张同类型牌可写同一个 `ReplyGroupId` 复用回复池）
2. 将 4 份 CSV 拖入 UE5 Content Browser 导入为 `DataTable` 资产；
3. 右键新建一个 `ShiftGameDataAsset` 资产（命名为 `DA_ShiftProduction`），把 4 张 `DataTable` 拖进对应的 `DataTables` 槽位，最后把 `DA_ShiftProduction` 赋给 `BP_ShiftGameMode::GameDataAsset` 即可生效。
