# 《Shift Happens》配表设计规范与 Agent 执行手册

> **文档定位**：本规范面向负责编写、导入、校验《Shift Happens》正式游戏数据表的 AI Agent / 策划人员。所有结构体字段名、枚举名、资产路径、数值逻辑与 UI 约束均 100% 对齐当前 UE5.7 C++ 源码（截至 2026-11-22）。
>
> **核心源码依据**：
> - 类型与表结构：`Source/shift/Core/ShiftTypes.h`
> - 配表资产与加载器：`Source/shift/Data/ShiftGameDataAsset.h` / `.cpp`
> - 核心状态机与结算：`Source/shift/Core/ShiftGameSubsystem.h` / `.cpp`
> - UI 文本清洗、字号、头像路由：`Source/shift/UI/ShiftMainWidget.cpp`、`Source/shift/UI/ShiftCardWidget.cpp`
> - 3D 同事工位：`Source/shift/Stage3D/ShiftColleagueSpotActor.h` / `.cpp`

---

## 1. 目标资产拓扑与挂载关系

当前关卡 GameMode（`/Game/Blueprint/Core/BP_ShiftGameMode`）已绑定全局配置资产 `/Game/Blueprint/Data/DA_ShiftConfig`，全部 **8 张正式 DataTable** 均存放于 `/Game/Table/`，源 CSV 统一存放于 `E:\SHIFT\DesignData\`，并已显式挂载到 `DA_ShiftConfig`（同时 `UShiftGameDataAsset::LoadOrInitData()` 会在槽位留空时自动按 `/Game/Table/DT_Shift*` 路径加载，C++ 内不再保留重复的正式文案硬编码）：

| DataTable 资产路径 | 绑定 RowStruct 路径 | `DA_ShiftConfig` 属性名 | 当前行数 | 用途 |
|---|---|---|---|---|
| `/Game/Table/DT_ShiftColleagues` | `/Script/shift.ShiftColleagueDefinition` | `ColleagueTable` | **严格 3 行** | 3 位同事档案、发火/顶班规则与甩锅怨念负面文案 |
| `/Game/Table/DT_ShiftEvents` | `/Script/shift.ShiftEventDefinition` | `EventTable` | **21 行** | 阶段突发职场事件池（含 `ConciseText` 气泡折叠精炼句） |
| `/Game/Table/DT_ShiftCards` | `/Script/shift.ShiftCardDefinition` | `CardTable` | **14 行** | 双面手牌池（正反面均含 `ConciseDesc` 悬停精炼短句） |
| `/Game/Table/DT_ShiftReplies` | `/Script/shift.ShiftReplyBranch` | `ReplyTable` | **56 行** | 出牌后的二段交锋分支池（按 `ReplyGroupId` 分组） |
| `/Game/Table/DT_ShiftPerks` | `/Script/shift.ShiftPerkDefinition` | `PerkTable` | **17 行** | 每日下班 3 选 1 职场锦囊池（10 常驻被动 + 7 一次性即时） |
| `/Game/Table/DT_ShiftMorningStory` | `/Script/shift.ShiftMorningLineDefinition` | `MorningStoryTable` | **29 行** | 每日早会小剧场（19 行五天主线 + 1 行周五双离职替身 + 9 行昨日局势动态彩蛋） |
| `/Game/Table/DT_ShiftRichKeywords` | `/Script/shift.ShiftRichKeywordRule` | `RichKeywordTable` | **97 行** | 气泡/职聊富文本高信号关键词自动高亮词库（同时支持文案手写 `<kw>/<warn>/<col>/<dim>` 标签覆盖） |
| `/Game/Table/DT_ShiftPlaystyleTitles` | `/Script/shift.ShiftPlaystyleTitleDefinition` | `PlaystyleTitleTable` | **14 行** | 周五通关/失败职场周报打法称号评定条件与文案 |

> **关键注意事项**：
> - `Card.FrontSide.ReplyGroupId` / `BackSide.ReplyGroupId` 须在 `DT_ShiftReplies` 中存在对应分组。
> - `DT_ShiftEvents.ConciseText` 留空或与 `DialogueText` 相同时，气泡/职聊窗直接显示全文并隐藏「展开原文 ▼」。
> - 任意事件/追问台词若手写了 `<kw>词</>`、`<warn>词</>` 或 `<col>词</>`，UI 优先按手写标签渲染；未手写时自动按 `DT_ShiftRichKeywords` 词库高亮最多 3 处。

---

## 2. 核心玩法机制与数值状态机（配表平衡依据）

### 2.1 完整状态流转

```mermaid
flowchart TD
    Start["StartNewGame<br/>周一 09:30 / 精力=8 / 黑锅=0 / KPI=0<br/>抽4张牌 + 抽首个事件"] --> Intro["ModalPopup: GameIntro"]
    Intro --> Hand["HandReady 出牌阶段<br/>可按 SHIFT 全局翻面 / 右键单张翻面"]

    Hand -->|"拖牌到事件框 TryPlayCard"| Rel{"切题判定<br/>FitEventTypes 为空<br/>或包含 CurrentEvent.EventType?"}
    Rel -->|"否（不切题）"| Err["弃牌 + 扣 ReplyTypeErrorPunish<br/>跳过二段交锋"] --> GO1{"CheckGameOver"}
    GO1 -->|"存活"| Hand
    GO1 -->|"过劳/开除"| Over["ModalPopup: GameOver"]

    Rel -->|"是（切题）"| S1["一段即时结算<br/>ApplyAttributes(Side.CardAttribute)<br/>目标同事锅 += Side.ColleagueBlame<br/>（暂不判定同事发火！）"]
    S1 --> HasBr{"ReplyGroupId<br/>存在分支?"}
    HasBr -->|"是"| Choose["ShiftChoosing 二段交锋<br/>随机抽1条 Branch<br/>只显示 NPC 台词与双选项台词（隐藏数值！）"]
    Choose -->|"维持 [Space] / 变脸 [Shift]"| S2["ShiftResult 揭晓阶段<br/>累加 ChoiceAttribute 与 ColleagueBlameChange"]
    S2 -->|"确认继续"| Boom{"CheckColleagueBooms<br/>任一在岗同事锅 >= 4?"}
    HasBr -->|"否"| Boom

    Boom -->|"是"| BoomModal["ModalPopup: ColleagueBoom<br/>扣 BoomPunish / 离场或清零锅槽"] --> BoomNext{"连续检测发火与死亡"}
    BoomNext -->|"均安全"| Hand
    Boom -->|"否"| GO2{"CheckGameOver"}
    GO2 -->|"存活"| Hand
    GO2 -->|"过劳/开除"| Over

    Hand -->|"点击硬扛摸鱼 / 下一阶段 [Space]"| Res{"本阶段已出过牌?<br/>bPhaseResolved"}
    Res -->|"否（硬扛摸鱼）"| Raw["扣 CurrentEvent.RawPunish<br/>存活后额外补 1 张牌"] --> PhaseEnd
    Res -->|"是"| PhaseEnd{"是否当日最后阶段?<br/>PhaseIndex == 5"}

    PhaseEnd -->|"否"| NextP["PhaseIndex++ / 补 1 张牌 / 抽新事件"] --> Hand
    PhaseEnd -->|"是"| EOD["EvaluateEndOfDayCoverShift<br/>日终考核 + 同事顶班结算"]
    EOD --> EODGO{"CheckGameOver"}
    EODGO -->|"过劳/开除"| Over
    EODGO -->|"周五存活"| Win["ModalPopup: Victory"]
    EODGO -->|"周一~周四存活"| DaySum["ModalPopup: DaySummary"]
    DaySum --> NextDay["AdvanceToNextDay<br/>KPI清零 / 精力+2 / 在岗同事锅-1<br/>手牌补满至4张 / 抽新事件"] --> Hand
```

### 2.2 `DA_ShiftConfig` 全局规则基线（当前真实配置）

| 参数名 | 当前值 | 运行时行为与配表含义 |
|---|---:|---|
| `MaxAttributes.KPI` | `10` | 每日 KPI 达标线；范围钳制 `[0, 10]`；**每天早晨清零**。 |
| `MaxAttributes.Energy` | `8` | 开局满值 `8`；范围 `[0, 8]`；每天早晨回复 `+2`；首次 `<= 0` 触发**濒死锁血**回 `2`（全剧仅 1 次），再次 `<= 0` 触发 **过劳败局**。 |
| `MaxAttributes.Blame` | `8` | 开局 `0`；范围 `[0, 8]`；**跨天不清零**；`>= 8` 立即触发 **被开除败局**。 |
| `MaxHandSize` | `4` | 手牌上限 `4` 张；开局抽 4 张；每推进阶段补 1 张；硬扛摸鱼再额外补 1 张；跨天补满至 4 张。 |
| `MaxColleagueBlame` | `4` | 同事锅槽上限 `4`；**硬编码上限为 `4`**（`AShiftColleagueSpotActor::MaxPotSlotCount = 4`），请勿超过 `4`。 |
| `MaxPhaseOneDay` | `6` | 每日 6 个时段：`09:30 打卡`、`11:00 午间前`、`14:00 午后`、`15:30 下午茶`、`17:00 赶进度`、`18:30 下班前`。 |
| `WorkDaysInWeek` | `5` | 完整一局共 5 天（周一～周五）= **30 个阶段**。 |
| `ReplyTypeErrorPunish` | `KPI:0, Energy:-1, Blame:+1` | 打出不切题卡牌时的强扣惩罚（卡牌原效果全作废）。 |
| `LowKPIOvertimePunish` | `KPI:0, Energy:-1, Blame:0` | 日终 `KPI < 10` 时的强制加班惩罚（可被 `ShieldLowKPIOvertime` 顶班免除）。 |
| `HighBlameScoldingThreshold` | `4` | 日终消锅结算后，若 `Blame >= 4` 触发老板训话惩罚。 |
| `HighBlameScoldingPunish` | `KPI:0, Energy:-1, Blame:0` | 日终高黑锅训话惩罚（可被 `ShieldHighBlameScolding` 顶班免除）。 |

### 2.3 配表必须知道的 6 条底层引擎机制

1. **属性正负号铁律（最容易配反！）**：
   - `KPI`：**正数为利好**（推进进度），负数为回退。
   - `Energy`：**正数为利好**（恢复精力），负数为消耗。
   - `Blame`（玩家黑锅）：**负数为利好（消锅），正数为惩罚（背锅）！**
   - `ColleagueBlame` / `ColleagueBlameChange`（同事锅槽）：**正数为给同事甩锅**（推向爆煲），**负数为替同事消锅安抚**（拉回安全区）。
2. **有放回均匀随机抽牌**：
   - `DrawCard()` 使用 `Cards[FMath::RandRange(0, Cards.Num() - 1)]`，**无牌库洗牌、无权重字段**，手牌中允许出现同名卡。
   - 因此 **卡池中各类型与各目标同事的卡片数量比例，就是实际抽率**。
3. **每日最后阶段强制 `TypeA`**：
   - 每天第 1～5 阶段随机等概率抽取 `TypeA / TypeB / TypeC`（各 1/3）；**第 6 阶段（`18:30 下班前`）强制抽取 `TypeA`（稳步推进）**。
   - 换算全周 30 阶段理论事件分布：`TypeA ≈ 44.4%`、`TypeB ≈ 27.8%`、`TypeC ≈ 27.8%`。因此 `TypeA` 事件池应最丰富，适配 `TypeA` 的手牌覆盖率应最高。
4. **单阶段允许连出多张牌**：
   - 打出第 1 张牌标记 `bPhaseResolved = true` 后，玩家仍停留在 `HandReady`（直到主动按 `[Space]` 或点「下一阶段」），因此玩家可消耗多张手牌冲刺 KPI 或控锅。配表时应避免出现“零代价白嫖无限收益”的卡牌。
5. **发火延迟判定 = 惊险拆弹机制**：
   - 一段甩锅即使把同事锅槽推到 `4/4`（被钳制在 `4`），`CheckColleagueBooms()` 直到**二段结算确认后**才执行！
   - 若玩家在二段果断 `SHIFT` 变脸安抚（`ColleagueBlameChange = -1`），同事锅槽会降回 `3/4` 从而**避免发火并保留顶班资格**！这是极具爽点的核心玩法，建议在甩锅卡的背面回复池中刻意设计此类分支。
6. **离场同事防护机制**：
   - 若某同事已离场（`bIsLeaves == true`），手牌中 `ActiveSide.TargetColleagueId == 该同事` 的那一面会被禁用灰显，但**玩家可以右键翻到另一面打出**（前提是另一面目标为 `None` 或未离场同事）。因此强烈建议：**每张牌至少有一面的 `TargetColleagueId` 为 `None`，或正反面指向不同同事**，避免卡死手牌！
   - 二段选项中若 `Choice.ColleagueId` 对应同事已离场，系统会自动跳过其 `ColleagueBlameChange`（不报错、不生效），但 `ChoiceAttribute` 仍正常结算。

### 2.4 数值经济预算参考（确保 5 天 30 阶段张力平衡）

- **每日精力收支**：开局 8 精力，跨天自然回复 `+2`。每日 6 阶段若平均每次净耗 `-0.4 ~ -0.6` 精力，则靠正确读懂二段话术（盈利 `+1` 精力）与摸鱼回血卡可维持在 3～7 的紧张波动带；若连续盲选踩坑或硬扛加班，会在周三～周四逼出濒死锁血。
- **每日 KPI 目标（10 点 / 6 阶段）**：
  - 全部硬扛（`RawPunish`）几乎无法凑满 10 KPI 且大耗精力。
  - 正常打 4～5 张切题卡（每张一段 `+1 ~ +2` + 二段选对 `+1 ~ +2`），配合 1～2 次精准变脸，即可在每天拿到 `8 ~ 11` KPI；偶有差 1～2 点未达标时，靠**小李顶班（安全区 1～3 锅）**免除加班罚精力，形成“冲 KPI”与“养小李保底”的双路线策略！
- **建议单次数值幅度红线**：

| 结算位置 | `KPI` 建议区间 | `Energy` 建议区间 | `Blame` 建议区间 | `ColleagueBlame` 建议区间 |
|---|---:|---:|---:|---:|
| 事件 `RawPunish`（硬扛） | `TypeA: +1`, `TypeB: -1`, `TypeC: 0` | `-1`（重度事件可 `-2`） | `0` 或 `+1` | N/A |
| 卡牌正面 `FrontSide`（表·认怂/稳健） | `0` ~ `+2` | `-1` ~ `+1` | `-1` ~ `+1` | `0`（偶有 `+1`） |
| 卡牌背面 `BackSide`（里·腹黑/甩锅） | `0` ~ `+2` | `0` ~ `+1` | `-2` ~ `0` | `+1` ~ `+2` |
| 二段**选对**分支（读懂暗示） | `0` ~ `+2` | `0` ~ `+2` | `-2` ~ `0` | 视战术 `+1`（反甩）或 `-1`（安抚拆弹） |
| 二段**选错**分支（撞枪口/吃哑巴亏） | `-1` ~ `0` | `-2` ~ `0` | `+1` ~ `+2` | `0` ~ `+1`（激怒额外加锅） |

> **单张卡数值平衡原则**：
> - **正面（表·认怂）**：主打“自耗精力换 KPI / 稳妥保底 / 温和回血”，低甩锅风险。
> - **背面（里·腹黑）**：主打“省精力 + 消自己黑锅 + 推高 KPI”，但会**把锅甩给同事（+1 或 +2）**，并触发更凶险的二段对峙！
> - **切忌数值膨胀**：单次属性变化绝对值原则上不超过 `2`（仅极端高风险爆点允许 `+3 / -3`）。

---

## 3. 四张 DataTable 精确 Schema 规范

### 3.1 通用枚举与嵌套结构体

#### 枚举精确值（区分大小写，UE JSON/MCP 导入必须原样拼写）

- **`EShiftColleagueId`**：`"None"` | `"Li"` | `"Zhang"` | `"Chen"`
- **`EShiftEventType`**：`"TypeA"`（稳步推进） | `"TypeB"`（翻车倒后） | `"TypeC"`（飞来横事）
- **`EShiftCoverShiftEffectType`**：
  - `"None"`：无顶班效果
  - `"ShieldLowKPIOvertime"`：抵挡日终未满 KPI 加班惩罚
  - `"ModifyPlayerAttributes"`：日终结算 `CoverShiftBonus` 属性增益
  - `"ShieldHighBlameScolding"`：抵挡日终高黑锅老板训话惩罚

#### 嵌套结构体 `FShiftStateAttribute`
```json
{
  "KPI": 0,
  "Energy": 0,
  "Blame": 0
}
```

---

### 3.2 表 1：`DT_ShiftColleagues`（同事档案表）

- **RowStruct**：`/Script/shift.ShiftColleagueDefinition`
- **行数硬约束**：**严格 3 行**（`RowName` 建议：`Li`、`Zhang`、`Chen`），不可增删同事 ID（3D 关卡 `ShiftMap` 与顶栏 UI 硬绑定这 3 人）。

| 字段名 | 类型 | 必填 | 约束与说明 |
|---|---|---|---|
| `ColleagueId` | `EShiftColleagueId` | 是 | 分别为 `"Li"`、`"Zhang"`、`"Chen"`，严禁重复或填 `"None"`。 |
| `ShortName` | `FText` | 是 | 2 字短名：`小李`、`老张`、`陈哥`。 |
| `FullName` | `FText` | 是 | 5–7 字全称；**必须包含对应关键词（`小李`/`老张`/`陈哥`）**，否则发火弹窗匹配不到对应头像！ |
| `BoomTitle` | `FText` | 是 | 4 字发火事件名，如 `整顿职场`、`提桶跑路`、`拉群批斗`。 |
| `BoomDesc` | `FText` | 是 | 16–36 字发火剧情描述（显示在弹窗正文第 1 段）。 |
| `CoverShiftDesc` | `FText` | 是 | 16–36 字顶班生效剧情描述（显示在日终结算弹窗中）。 |
| `BoomPunish` | `FShiftStateAttribute` | 是 | 满 4 锅发火时的即时惩罚。 |
| `bLeavesOnBoom` | `bool` | 是 | `true` = 永久离场（小李、老张）；`false` = 不离场但锅槽清零（陈哥，可循环压榨但发火极痛）。 |
| `CoverShiftMinBlame` | `int32` (`>= 1`) | 是 | 顶班生效最低锅数，默认 `1`（安全区 `[1, 3]`）。 |
| `CoverShiftEffectType` | `EShiftCoverShiftEffectType` | 是 | 建议保持 3 人各司一职：小李 `ShieldLowKPIOvertime`、老张 `ModifyPlayerAttributes`、陈哥 `ShieldHighBlameScolding`。 |
| `CoverShiftBonus` | `FShiftStateAttribute` | 条件 | 仅 `ModifyPlayerAttributes` 生效（如老张 `{"KPI":0,"Energy":0,"Blame":-1}`）；其余填全 0。 |
| `DebuffType` | `EShiftColleagueDebuffType` | 是 | 甩锅给该同事后触发的怨念效果类型（`Li_DoubleEnergyLoss` / `Zhang_ReduceKPIGain` / `Chen_ExtraBlameGain`）。 |
| `DebuffTitle` | `FText` | 是 | 怨念短标题（如 `小李怨念`、`老张摆烂`、`陈哥小报告`）。 |
| `DebuffShortRule` | `FText` | 是 | 工位底栏徽章上的规则短签（如 `下次耗精翻倍`、`下次得KPI-1`、`下次背锅+1`）。 |
| `DebuffDesc` | `FText` | 是 | 鼠标悬停怨念徽章时的完整规则描述。 |
| `DebuffGrantToast` | `FText` | 是 | 甩锅生效附加怨念时的白板回显短提示。 |
| `DebuffCardHint` | `FText` | 是 | 悬停受影响手牌时的预警短句（如 `小李怨念:本牌耗精翻倍`）。 |

**标准参考 JSON 行示例**：
```json
{
  "rowName": "Li",
  "rowData": {
    "ColleagueId": "Li",
    "ShortName": "小李",
    "FullName": "实习生·小李",
    "BoomTitle": "整顿职场",
    "BoomDesc": "小李把聊天记录截屏发进全员大群并抄送劳动仲裁，直接把火烧回你头上：黑锅+2！",
    "CoverShiftDesc": "小李含泪通宵帮你补完收尾文档，成功免除今晚未满 KPI 的强制加班！",
    "BoomPunish": { "KPI": 0, "Energy": 0, "Blame": 2 },
    "bLeavesOnBoom": true,
    "CoverShiftMinBlame": 1,
    "CoverShiftEffectType": "ShieldLowKPIOvertime",
    "CoverShiftBonus": { "KPI": 0, "Energy": 0, "Blame": 0 }
  }
}
```

---

### 3.3 表 2：`DT_ShiftEvents`（阶段事件表）

- **RowStruct**：`/Script/shift.ShiftEventDefinition`
- **推荐规模**：**21 ~ 24 行**（建议 `TypeA`: 8~10 条、`TypeB`: 6~7 条、`TypeC`: 6~7 条）。
- **命名规范**：`RowName` 与 `EventId` 保持一致，推荐 `ev_a_01`、`ev_b_01`、`ev_c_01`...

| 字段名 | 类型 | 必填 | 约束与说明 |
|---|---|---|---|
| `EventId` | `FName` | 是 | 全局唯一逻辑 ID，与 `RowName` 一致。 |
| `EventType` | `EShiftEventType` | 是 | `"TypeA"` / `"TypeB"` / `"TypeC"`；三类均必须至少有 1 行（推荐各 ≥ 6 行）。 |
| `SpeakerName` | `FText` | 是 | 2–5 字说话人名（**驱动头像路由**，见第 4.1 节关键词表）。 |
| `SpeakerRole` | `FText` | 是 | 2–6 字职称，**不要自带前导 `"· "`**（UI 会自动拼成 `· 部门总监`）。 |
| `DialogueText` | `FText` | 是 | 18–48 字完整事件台词（点击气泡「展开原文 ▼」后以丝滑手风琴动画展示）。 |
| `ConciseText` | `FText` | 否 | 12–24 字折叠态默认精炼核心句；留空或与 `DialogueText` 相同时直接展示全文并自动隐藏「展开原文 ▼」。 |
| `RawPunish` | `FShiftStateAttribute` | 是 | 不出牌直接按 `[Space]` 硬扛摸鱼时的属性变化。 |
| `RawReplyText` | `FText` | 是 | 12–28 字硬扛后的吐槽反馈（显示在右下角 2.4 秒回显胶囊，单行不折行）。 |

**标准参考 JSON 行示例**：
```json
{
  "rowName": "ev_a_01",
  "rowData": {
    "EventId": "ev_a_01",
    "EventType": "TypeA",
    "SpeakerName": "王总监",
    "SpeakerRole": "部门总监",
    "DialogueText": "明天一早大老板要看核心模块演示，今晚下班前必须把主流程跑通上线！",
    "RawPunish": { "KPI": 1, "Energy": -1, "Blame": 1 },
    "RawReplyText": "闷头硬扛写完演示版：KPI+1，精力-1，黑锅+1。"
  }
}
```

---

### 3.4 表 3：`DT_ShiftCards`（双面手牌表）

- **RowStruct**：`/Script/shift.ShiftCardDefinition`
- **推荐规模**：**12 ~ 16 行**（保证每局 30 阶段组合丰富、有明显职能分工，且不稀释核心卡抽率）。
- **命名规范**：`RowName` 与 `CardId` 一致，推荐 `card_01` ~ `card_16`。

#### 外层字段

| 字段名 | 类型 | 必填 | 约束与说明 |
|---|---|---|---|
| `CardId` | `FName` | 是 | 全局唯一 ID，与 `RowName` 一致。 |
| `CardTitle` | `FText` | 是 | **4–7 汉字**（12pt 单行牌头）；UI 会自动剥离前导 `[...]` / `【...】`，**直接写纯牌名即可**（如 `排查线上告警`、`甩手需求评审`）。 |
| `FrontSide` | `FShiftCardSide` | 是 | **表·老实认怂面**（暖米工单卡底，蓝标签）。 |
| `BackSide` | `FShiftCardSide` | 是 | **里·腹黑甩锅面**（暗紫机密卡底，红标签）。 |
| `FitEventTypes` | `TArray<EShiftEventType>` | 是 | 适配的事件类型列表。**留空 `[]` 表示通用卡（任何事件都切题）**；非空可填 1～2 个类型（如 `["TypeA","TypeB"]`）。 |

#### 嵌套结构体 `FShiftCardSide`（`FrontSide` & `BackSide`）

| 字段名 | 类型 | 必填 | 约束与说明 |
|---|---|---|---|
| `CardAttribute` | `FShiftStateAttribute` | 是 | 打出此面立即结算的**一段属性变化**。 |
| `CardType` | `FText` | 是 | **2–4 汉字**态度短签（如 `认怂`、`自扛`、`摸鱼`、`画饼`、`甩锅`、`背刺`）；若写成 `甩锅·老张`，UI 会自动剥离 `·老张` 只显示 `甩锅`。 |
| `CardDesc` | `FText` | 是 | **10–24 汉字**玩家出牌完整话术。 |
| `ConciseDesc` | `FText` | 否 | **8–18 汉字**卡面悬停与拖拽虚影展示的精炼短句；留空时自动回退使用 `CardDesc`。 |
| `TargetColleagueId` | `EShiftColleagueId` | 是 | 一段甩锅目标（`"None"` / `"Li"` / `"Zhang"` / `"Chen"`）。 |
| `ColleagueBlame` | `int32` | 是 | 一段给该同事增加的锅数（`TargetColleagueId == "None"` 时填 `0`；否则通常为 `1` 或 `2`，也可做安抚牌填 `-1`）。 |
| `ReplyGroupId` | `FName` | 是 | **外键**：关联 `DT_ShiftReplies` 中同 `ReplyGroupId` 的回复分支池。推荐命名：`rg_{CardId}_front`、`rg_{CardId}_back`。 |

#### 推荐卡池配比矩阵（以 14 张卡为例）

| 维度 | 推荐分布 | 理由 |
|---|---|---|
| **事件适配分布 (`FitEventTypes`)** | 通用 `[]`：**3 张**<br>`[TypeA]` / `[TypeA, TypeB]`：**5 张**<br>`[TypeB]` / `[TypeB, TypeC]`：**3 张**<br>`[TypeC]` / `[TypeA, TypeC]`：**3 张** | 覆盖率：TypeA 约 10/14 (71%)、TypeB 约 8/14 (57%)、TypeC 约 7/14 (50%)，4 张手牌几乎不会“全手卡死”，但仍需策略取舍或硬扛过牌。 |
| **背面甩锅目标分布 (`BackSide.TargetColleagueId`)** | `Li`：**4 张**、`Zhang`：**4 张**、`Chen`：**4 张**、`None`（纯画饼/太极）：**2 张** | 3 位同事各有稳定喂锅渠道，便于维持 `[1, 3]` 顶班安全区。 |
| **正面安全面保障** | 至少 **12 张卡** 的 `FrontSide.TargetColleagueId == "None"` | 防止某同事爆煲离场后，手牌正反面全部锁死无法打出。 |

**标准参考 JSON 行示例**：
```json
{
  "rowName": "card_01",
  "rowData": {
    "CardId": "card_01",
    "CardTitle": "排查线上故障",
    "FitEventTypes": ["TypeA", "TypeB"],
    "FrontSide": {
      "CardAttribute": { "KPI": 1, "Energy": -1, "Blame": 0 },
      "CardType": "认怂",
      "CardDesc": "怪我没测全边界，今晚我通宵把日志查清修完！",
      "TargetColleagueId": "None",
      "ColleagueBlame": 0,
      "ReplyGroupId": "rg_card_01_front"
    },
    "BackSide": {
      "CardAttribute": { "KPI": 1, "Energy": 0, "Blame": -1 },
      "CardType": "甩锅",
      "CardDesc": "查到根因了，是老张上周留下的祖传接口埋的雷！",
      "TargetColleagueId": "Zhang",
      "ColleagueBlame": 1,
      "ReplyGroupId": "rg_card_01_back"
    }
  }
}
```

---

### 3.5 表 4：`DT_ShiftReplies`（二段交锋分支池）

- **RowStruct**：`/Script/shift.ShiftReplyBranch`
- **推荐规模**：每张卡有正反 2 个 `ReplyGroupId`，**每个 `ReplyGroupId` 至少配 2 条分支（正反最优解相反！）** → 14 张卡 × 2 面 × 2 分支 = **56 行**（核心卡可配 3 条分支，总量 56～72 行）。
- **命名规范**：`RowName` 全局唯一，如 `rg_card_01_front_01`、`rg_card_01_front_02`。

#### 外层字段

| 字段名 | 类型 | 必填 | 约束与说明 |
|---|---|---|---|
| `ReplyGroupId` | `FName` | 是 | 分组 ID，必须与某张卡 `FrontSide.ReplyGroupId` 或 `BackSide.ReplyGroupId` 严格一致；同组多行组成随机抽样池。 |
| `ResponderName` | `FText` | 是 | 2–6 字回话人称呼，**不要带结尾冒号 `：`**（UI 自动拼接）；须包含头像关键词（见 4.1 节）。 |
| `ReplyText` | `FText` | 是 | **18–48 汉字** NPC 回话台词；**必须清晰埋藏“该维持还是该变脸”的职场语境线索！** |
| `KeepOption` | `FShiftReplyChoice` | 是 | 按 `[Space]` 选择「维持原态度 / 顺着说」的结果。 |
| `ShiftOption` | `FShiftReplyChoice` | 是 | 按 `[Shift]` 选择「当场变脸 / 极限反转」的结果。 |

#### 嵌套结构体 `FShiftReplyChoice`（`KeepOption` & `ShiftOption`）

| 字段名 | 类型 | 必填 | 约束与说明 |
|---|---|---|---|
| `ChoiceLabel` | `FText` | 是 | **6–12 汉字**按钮顶部小胶囊标题（如 `顺着扛下 [Space]`、`SHIFT 甩锅老张`、`SHIFT 赔笑拆弹`）。 |
| `PlayerSay` | `FText` | 是 | **12–28 汉字**玩家台词；**不要自带外层 `「」`**（UI 自动包裹 `「...」`）。 |
| `ResultSummary` | `FText` | 是 | **14–36 汉字**喜剧结果旁白；UI 下方会自动生成彩色数值胶囊，因此旁白重在喜剧收尾，无需赘述数字。 |
| `ChoiceAttribute` | `FShiftStateAttribute` | 是 | 二段追加属性变化（**与一段累加**）。 |
| `ColleagueId` | `EShiftColleagueId` | 是 | 二段影响的同事 ID（无则填 `"None"`）。 |
| `ColleagueBlameChange` | `int32` | 是 | 同事锅槽增量：`+1`（追加甩锅/跨目标转移）、`-1`（赔笑安抚/拆弹救火）、`0`（无变化）。 |

#### 二段交锋设计的黄金法则（“察言观色”可玩性核心！）

二段界面中**不会展示选项数值**，玩家完全靠阅读 `ReplyText` 的态度、潜台词来判断是否按 `SHIFT` 当场变脸。因此每组 `ReplyGroupId` 至少配 2 条**决策方向相反**的分支：

| 分支套路 | `ReplyText` 线索特征 | 正确策略 | 错误策略后果 |
|---|---|---|---|
| **① 得寸进尺 / 顺杆加码** | 对方冷笑、加活、顺势扣绩效、让你背全责 | **选 `ShiftOption` 变脸反杀**（甩锅或反将一军，赚 KPI/消黑锅） | 选 `KeepOption` 吃哑巴亏（黑锅 `+1` 或精力 `-1`） |
| **② 钓鱼试探 / 赏识担当** | 对方明确表态“我最烦甩锅推诿的人”、“态度不错给加分” | **选 `KeepOption` 稳住拿赏**（KPI `+1~2` / 精力 `+1`） | 选 `ShiftOption` 撞枪口（黑锅 `+2`，精力 `-1`） |
| **③ 同事炸毛 / 证据反咬** | 被甩锅同事掏出 Git 记录 / 群聊截图当场暴怒 | **选 `ShiftOption` 光速滑跪安抚**（`ColleagueBlameChange: -1` 惊险拆弹，保住一段收益！） | 选 `KeepOption` 硬刚到底（自身黑锅 `+2` + 同事锅 `+1` 双输） |
| **④ 顺水推舟 / 情绪脆弱** | 同事委屈或装糊涂，或第三方顺口给你递台阶 | 按语境设计明确对立结果：要么顺手继续压榨换 KPI（加同事锅），要么慈祥导师安抚换口碑（消同事锅 + 回精力） | 选反则错失收益或反噬 |

**标准参考 JSON 双分支示例（同一 `ReplyGroupId` 相反最优解）**：
```json
[
  {
    "rowName": "rg_card_01_front_01",
    "rowData": {
      "ReplyGroupId": "rg_card_01_front",
      "ResponderName": "王总监",
      "ReplyText": "既然你亲口承认是你的疏漏，那这个季度的事故扣分就全记你账上了，没意见吧？",
      "KeepOption": {
        "ChoiceLabel": "忍气吞声 [Space]",
        "PlayerSay": "没意见领导，我深刻检讨，扣分我认了……",
        "ResultSummary": "总监满意地点头记了一笔，你白吃一个哑巴亏。",
        "ChoiceAttribute": { "KPI": 0, "Energy": 0, "Blame": 1 },
        "ColleagueId": "None",
        "ColleagueBlameChange": 0
      },
      "ShiftOption": {
        "ChoiceLabel": "SHIFT 反甩给老张",
        "PlayerSay": "等等总监！刚核对完报错栈，根因其实是老张底层库超时！",
        "ResultSummary": "欲擒故纵反杀成功！总监立刻拉老张进会议室复盘。",
        "ChoiceAttribute": { "KPI": 0, "Energy": 1, "Blame": -1 },
        "ColleagueId": "Zhang",
        "ColleagueBlameChange": 1
      }
    }
  },
  {
    "rowName": "rg_card_01_front_02",
    "rowData": {
      "ReplyGroupId": "rg_card_01_front",
      "ResponderName": "王总监",
      "ReplyText": "难得有人第一时间主动扛事！我平生最烦一出问题就往同事身上推的滑头。",
      "KeepOption": {
        "ChoiceLabel": "趁势表忠心 [Space]",
        "PlayerSay": "分内之事！保证今晚稳稳修好，绝不拖累团队进度！",
        "ResultSummary": "总监当场在群里点名表扬你的担当，士气大涨！",
        "ChoiceAttribute": { "KPI": 1, "Energy": 1, "Blame": 0 },
        "ColleagueId": "None",
        "ColleagueBlameChange": 0
      },
      "ShiftOption": {
        "ChoiceLabel": "SHIFT 反甩给老张",
        "PlayerSay": "其实细看下来，这坑主要是老张以前代码写得太糙……",
        "ResultSummary": "一头撞在枪口上！总监脸色铁青，批你出尔反尔。",
        "ChoiceAttribute": { "KPI": 0, "Energy": -1, "Blame": 2 },
        "ColleagueId": "None",
        "ColleagueBlameChange": 0
      }
    }
  }
]
```

---

### 3.6 新增 3 张内容配表（早会剧场 / 富文本词库 / 结局称号）

1. **`DT_ShiftMorningStory`（`/Script/shift.ShiftMorningLineDefinition`）**
   - 统一维护五天固定早会剧本（`TriggerType = ScheduledDay`，按 `DayIndex = 0..4` 与 `LineOrder` 升序播放）与昨日局势动态彩蛋（`DayIndex = -1` 表示周二~周五通用，按 `ReactivePriority` 升序匹配最高优 1 条自动插在主角收尾前）。
   - `TriggerType` 支持：`ScheduledDay`、`ColleaguesLeftMultiple`、`ColleagueNewlyLeft`、`YesterdayOvertime`、`HighPlayerBlame`、`YesterdayCoverShift`、`FridayBothColleaguesLeft`。
   - 角色已爆煲离场时自动使用 `FallbackSpeakerIfLeft` + `FallbackLineIfLeft` 防穿帮；主角行配置 `DarkThoughtText` 即可在早会中点亮 `[SHIFT]` 偷看内心 OS。

2. **`DT_ShiftRichKeywords`（`/Script/shift.ShiftRichKeywordRule`）**
   - 列：`Keyword`（关键词）、`StyleTag`（`kw` / `warn` / `col` / `dim`）、`SortOrder`（匹配优先级，长词建议靠前）。
   - 若台词中已手写 `<kw>词</>`、`<warn>词</>`、`<col>词</>` 或 `<dim>词</>`，UI 直接保留手写标记；未手写时自动按本表高亮最多 3 处。

3. **`DT_ShiftPlaystyleTitles`（`/Script/shift.ShiftPlaystyleTitleDefinition`）**
   - 列：`Priority`（升序命中第一条）、`OutcomeFilter`（`Any` / `VictoryOnly` / `DefeatOnly`）、`bRequireEnergyZero`、`bRequireNearLimitOrSecondWind`、数值门槛列（`MinTotalKPI`、`MinShiftCount`、`MinBlamePassCount`、`MaxBlamePassCount`、`MinSlackCount`、`MinCoverShiftCount`、`MinColleaguesLeft`、`MaxColleaguesLeft`，填 `-1` 表示不限制）、`TitleText`。

---

## 4. UI 渲染耦合与文案硬性规范（必读防踩坑！）

### 4.1 头像与相框自动关键词路由（精确代码优先级）

UI（`UShiftMainWidget::ResolveSpeakerAvatarTexture`）将 `SpeakerName + " " + SpeakerRole` 拼接后，按**以下严格顺序**做子串匹配决定头像和框色：

| 匹配优先级 | 关键词（命中即止） | 渲染头像 | 相框样式 | 适用角色 |
|---:|---|---|---|---|
| **1** | `小李`、`实习` | `T_Spr_Li` | 蓝钢框 (`Normal`) | 实习生·小李 |
| **2** | `老张`、`张哥`、`外包` | `T_Spr_Zhang` | 蓝钢框 (`Normal`) | 驻场外包·老张 |
| **3** | `陈哥`、`王哥`、`产品` | `T_Spr_Chen` | 蓝钢框 (`Normal`) | 甩手产品·陈哥 |
| **4** | `HR`、`人事`、`行政` | `T_Spr_HR` | 红警示框 (`Boss`) | HR姐姐 / 行政 |
| **5** | `老板`、`总监`、`主管`、`组长`、`领导` | `T_Spr_Boss` | 红警示框 (`Boss`) | 王总监 / 老板 |
| **回退** | 未命中任何关键词 | `TypeB`→陈哥、`TypeC`→HR、`TypeA`→老板 | 同上 | 尽量显式命中上述关键词 |

> **关键防碰撞陷阱（非常重要！）**：
> 在二段交锋中，UI 传给头像匹配函数的字符串是 **`ReplyBranch.ResponderName + " " + CurrentEvent.SpeakerRole`**！
> - 如果某条 `TypeB` 事件的 `SpeakerRole` 写了 `"产品经理"`（含 `"产品"`，优先级 3），而某条回复分支的 `ResponderName` 写了 `"王总监"`（含 `"总监"`，优先级 5），那么 `"产品"` 会抢先命中导致头像误显示成陈哥！
> - **配表规避规范**：
>   1. `DT_ShiftEvents` 中，`TypeB` 事件如非陈哥本人发言，不要在 `SpeakerRole` 写 `"产品"`；老板的 `SpeakerRole` 写 `"部门总监"` / `"大老板"`，HR 写 `"人事部"` / `"行政部"`，陈哥写 `"产品经理"` / `"需求方"`。
>   2. 面向 `TypeB`（常由陈哥发起）的卡牌回复分支，若想让**老板/HR**出来回话且保证头像匹配稳定，优先让 `ResponderName` 与当前事件角色一致，或明确对应具体同事（`小李`、`老张`、`陈哥` 优先级 1–3 最高，永远不会错配！）。
>   3. 同事发火弹窗头像匹配（`RebuildModalSprites`）检查 `FullName` 中是否含 `小李` / `老张` / `陈哥`，**严禁改动这 3 个核心称呼**。

### 4.2 字体与字符禁区

- 项目使用 **Zpix 像素中文字体（`Font_ShiftPixel`）**，**完全不支持彩色 Emoji 与特殊 Unicode 符号**（运行时会被 `SanitizePixelString` 剔除或显示豆腐块）。
- **允许字符**：简体中文、常见中文标点（`，。！？……·~「」：`）、英文与数字、基础 ASCII（`+ - / [ ] ( )`）。
- **严禁字符**：一切 Emoji（☕🔥💀💣😅⚡等）、特殊箭头（▶⏭⇄✓）、HTML/RichText 富文本标签（`<red>` 等，文本控件为普通 `UTextBlock` 非 RichText）。

### 4.3 UI 自动格式化规则（严禁表内重复添加）

| 字段 | UI 自动处理逻辑 | 表内正确写法 | 错误写法（会导致重复） |
|---|---|---|---|
| `Event.SpeakerRole` | 自动拼前导 `"· "` | `部门总监` | `· 部门总监` |
| `ReplyBranch.ResponderName` | 自动拼结尾 `"："` | `王总监` | `王总监：` |
| `ReplyChoice.PlayerSay` | 自动包裹 `「...」` | `没问题，我马上跟进！` | `「没问题，我马上跟进！」` |
| `Card.CardTitle` | 自动剥离前导 `[...]` / `【...】` | `排查线上故障` | `[业务卡] 排查线上故障` |
| `CardSide.CardType` | 自动剥离 `·小李/·老张/·陈哥` | `甩锅` 或 `认怂` | 冗长词如 `紧急甩锅给老张` |

### 4.4 各字段字数硬上限（基于 1920×1080 与 1280×720 像素排版实测）

| 表格与字段 | 推荐汉字数 | 绝对上限 | 对应控件与字号 |
|---|---:|---:|---|
| `Card.CardTitle` | 4 ~ 7 字 | **8 字** | `Txt_CardTitle` (12pt, 宽 ~136px, 单行省略) |
| `CardSide.CardType` | 2 ~ 3 字 | **4 字** | `Txt_SideTag` (9pt 胶囊) |
| `CardSide.CardDesc` | 12 ~ 20 字 | **24 字** | `Txt_Quote` (12pt, 卡片聊天气泡 2–3 行) |
| `Event.SpeakerName` | 2 ~ 4 字 | **6 字** | `Txt_EventSpeaker` (15pt) |
| `Event.SpeakerRole` | 3 ~ 5 字 | **6 字** | `Txt_EventSpeakerRole` (12pt) |
| `Event.DialogueText` | 18 ~ 38 字 | **48 字** | `Txt_EventDialogue` (15pt, 680×272 事件框 2–3 行) |
| `Event.RawReplyText` | 12 ~ 24 字 | **30 字** | `Txt_ActionEcho` (12pt 单行提示胶囊) |
| `ReplyBranch.ResponderName` | 2 ~ 5 字 | **6 字** | `Txt_ResponderName` (12pt) |
| `ReplyBranch.ReplyText` | 20 ~ 44 字 | **54 字** | `Txt_NpcReply` (15pt, 二段对话气泡 2–3 行) |
| `ReplyChoice.ChoiceLabel` | 6 ~ 10 字 | **13 字** | `Txt_KeepKeyTag` / `Txt_ShiftKeyTag` (9pt) |
| `ReplyChoice.PlayerSay` | 12 ~ 26 字 | **32 字** | `Txt_KeepOptionSay` / `Txt_ShiftOptionSay` (12pt, 2 行) |
| `ReplyChoice.ResultSummary` | 14 ~ 32 字 | **42 字** | `Txt_ResultDetail` (12pt, 2 行，下方另附数值胶囊) |
| `Colleague.BoomDesc` / `CoverShiftDesc` | 18 ~ 34 字 | **44 字** | `Txt_ModalBody` (12pt 弹窗段落) |

---

## 5. 世界观角色设定与喜剧调性指南

整体文风定位：**复古像素职场黑色幽默（类似《逆转裁判》式拍桌对峙 + 互联网大厂黑话反讽）**，节奏轻快、口语化、梗点密集但不低俗。

| 角色 | 身份 | 性格与说话口癖 | 游戏定位 |
|---|---|---|---|
| **你（主角）** | 基层社畜 | **表态**：卑微、懂事、情绪价值拉满；**里态**：老油条、甩锅大师、话术宗师、见风使舵。 | 玩家操作主体 |
| **王总监（老板）** | 部门总监 | 满嘴“抓手、闭环、赋能、对齐颗粒度”，画饼极快、追责极狠、最恨敷衍与被当面拆台。 | `TypeA` 核心施压者 |
| **HR 姐姐** | 人事部 / 行政 | 笑里藏刀，句尾带 `~` 和“哦”，擅长组织无意义团建、价值观考试、工位检查与考勤突击。 | `TypeC` 核心发难者 |
| **实习生·小李** | 实习生 | 刚入职、眼神清澈、容易委屈哭泣；一旦被压榨满 4 锅会觉醒“00 后整顿职场”截屏仲裁离场！ | 顶班：免未满 KPI 加班 |
| **驻场外包·老张** | 驻场外包 | 熬夜老哥、头发稀疏、守着祖传代码和 Git 记录；平时替你背锅消灾，满 4 锅直接删库跑路离场！ | 顶班：每日帮消 1 格黑锅 |
| **甩手产品·陈哥** | 产品经理 | 笑面虎、改需求狂魔、最会甩锅给研发；满 4 锅不会离职，但会直接**拉全员大群批斗**让你精力 `-2` 黑锅 `+1`（同时自己锅槽清零）。 | `TypeB` 核心发难者；顶班：免高黑锅老板训话 |

### 三类事件题材参考池
- **`TypeA`（稳步推进）**：核心版本提测、老板要看 Demo、季度 OKR 对齐、大客户上线倒计时、性能压测达标、周报亮点汇报、领导巡场查进度、架构评审过会。
- **`TypeB`（翻车倒后）**：线上核心接口 502、陈哥临上线大改需求、测试环境数据被清、老代码兼容性雪崩、客户演示现场蓝屏、灰度发布转化率暴跌、需求文档前后打架。
- **`TypeC`（飞来横事）**：HR 全员跨部门对齐大会、强制周末团建破冰、工位 6S 突击检查、企业文化闭卷考试、行政排查空调温度与考勤打卡、给兄弟部门义务救火、全员录祝福短视频。

---

## 6. Agent 配表端到端执行 SOP

### Step 1：先生成可读可审的本地源 JSON（推荐存放 `E:\SHIFT\DesignData\`）
在正式写入 UE 资产前，先输出 4 个 UTF-8（无 BOM）JSON 文件，格式直接对齐 MCP `datatable.edit_data_table` 的 `rows` 数组：
- `E:\SHIFT\DesignData\dt_shift_colleagues.json`
- `E:\SHIFT\DesignData\dt_shift_events.json`
- `E:\SHIFT\DesignData\dt_shift_cards.json`
- `E:\SHIFT\DesignData\dt_shift_replies.json`

每个文件顶层结构统一为：
```json
[
  { "rowName": "唯一行名", "rowData": { ... } }
]
```

### Step 2：运行自动化合法性校验（强烈建议执行！）
在导入 UE 前，用 Python 脚本对 4 个 JSON 执行以下 **10 项硬校验**，全部 PASS 才允许导入：
1. **同事完备性**：`Colleagues` 恰好 3 行，ID 严格为 `{Li, Zhang, Chen}`；`FullName` 分别包含 `小李`、`老张`、`陈哥`。
2. **事件全覆盖**：`TypeA`、`TypeB`、`TypeC` 各自 ≥ 6 条；`EventId` 唯一且等于 `rowName`。
3. **卡牌唯一性与防卡死**：`CardId` 唯一且等于 `rowName`；每张卡至少有一面 `TargetColleagueId == "None"` 或正反面目标不同；三类事件与通用卡覆盖达标。
4. **外键 100% 闭环**：每张卡的 `FrontSide.ReplyGroupId` 与 `BackSide.ReplyGroupId` 均非空，且在 `Replies` 中**至少匹配到 2 条分支**；同时 `Replies` 中无孤儿 `ReplyGroupId`。
5. **二段可博弈性**：每个 `ReplyGroupId` 下，不得所有分支都是纯 `KeepOption` 占优或纯 `ShiftOption` 占优（至少存在 1 条 `Keep` 更优与 1 条 `Shift` 更优，确保玩家真的要读台词做判断）。
6. **枚举与符号校验**：所有枚举值严格在白名单内；`Blame` 奖励为负、惩罚为正；`CoverShiftMinBlame` 在 `[1, 3]`。
7. **字数上限校验**：逐字段检查不超出第 4.4 节绝对上限。
8. **禁字符与防重复格式校验**：无 Emoji / 代理对 / 富文本标签；`SpeakerRole` 不以 `·` 开头、`ResponderName` 不以 `：` 结尾、`PlayerSay` 不含外层 `「」`。
9. **头像路由校验**：所有 `Event.SpeakerName + " " + Event.SpeakerRole` 与 `ReplyBranch.ResponderName` 均能命中预期角色头像，无 `TypeB` 职称 `"产品"` 误劫持老板/HR 头像的问题。
10. **数值经济模拟（可选加分）**：用 200 局蒙特卡洛模拟（随机策略 vs 懂话术策略），确认随机乱玩胜率 `< 20%`、懂话术策略胜率 `60% ~ 85%`。

### Step 3：通过 `unreal-shift` MCP 创建并导入 4 张 DataTable

确保仅打开**单个** Unreal Editor 实例且不在 PIE 状态，然后依次调用：

1. **创建空 DataTable（4 张各调用 1 次）**：
```json
{
  "operation": "execute",
  "tool": "manage_asset",
  "action": "edit_data_table",
  "capability": "datatable.edit_data_table",
  "params": {
    "edit": "create",
    "name": "DT_ShiftColleagues",
    "path": "/Game/Blueprint/Data",
    "rowStructPath": "/Script/shift.ShiftColleagueDefinition",
    "save": true
  }
}
```
其余 3 张对应替换：
- `DT_ShiftEvents` → `/Script/shift.ShiftEventDefinition`
- `DT_ShiftCards` → `/Script/shift.ShiftCardDefinition`
- `DT_ShiftReplies` → `/Script/shift.ShiftReplyBranch`

2. **批量导入行数据（每张表调用 1 次 `import_rows`）**：
```json
{
  "operation": "execute",
  "tool": "manage_asset",
  "action": "edit_data_table",
  "capability": "datatable.edit_data_table",
  "params": {
    "edit": "import_rows",
    "dataTablePath": "/Game/Blueprint/Data/DT_ShiftCards",
    "clearExisting": true,
    "save": true,
    "rows": [
      { "rowName": "card_01", "rowData": { "...": "..." } }
    ]
  }
}
```
> 导入后务必检查返回结果中的 `invalidRows` 为空，并可用 `datatable.inspect_data_table` 抽查行数与字段回读值。

### Step 4：挂载到 `DA_ShiftConfig` 并保存

使用 `inspect.set_property` 一次性绑定全部 4 张表到 `/Game/Blueprint/Data/DA_ShiftConfig.DA_ShiftConfig`：
```json
{
  "operation": "execute",
  "tool": "inspect",
  "action": "set_property",
  "capability": "inspect.set_property",
  "params": {
    "objectPath": "/Game/Blueprint/Data/DA_ShiftConfig.DA_ShiftConfig",
    "markDirty": true,
    "properties": {
      "ColleagueTable": "/Game/Blueprint/Data/DT_ShiftColleagues.DT_ShiftColleagues",
      "EventTable": "/Game/Blueprint/Data/DT_ShiftEvents.DT_ShiftEvents",
      "CardTable": "/Game/Blueprint/Data/DT_ShiftCards.DT_ShiftCards",
      "ReplyTable": "/Game/Blueprint/Data/DT_ShiftReplies.DT_ShiftReplies"
    }
  }
}
```

### Step 5：实机 PIE 验收清单

- [ ] 用 `inspect.get_property` 确认 `DA_ShiftConfig` 4 张表引用非空且 `saved: true`。
- [ ] 启动 PIE（`control_editor.play`），关闭引导弹窗进入 `HandReady`，确认事件框与手牌均为正式文案（不再出现 `[测试事件...]` / `[测试桩]` 字样）。
- [ ] 截图检查手牌 `WBP_Card`、事件框 `Panel_EventBox`、二段选择 `Panel_InteractionBox`（`ShiftChoosing` 与 `ShiftResult`）文本均无截断、无方块缺字、无重复引号/冒号。
- [ ] 验证至少 1 次切题出牌进入二段交锋（分别测试维持与变脸）、1 次不切题强扣、1 次硬扛摸鱼与跨天顶班结算，确保日志 0 Error / 0 Warning。
