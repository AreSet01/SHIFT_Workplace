# 03 · API 文档：`UI/` 2D 场景融合式组件化像素 HUD 架构规范 [V3]

> **文档版本**：V3（**场景融合式 Diegetic + 扁平组件化**重构目标规范；当前 `Source/shift/UI/` 仍为 V1 单体实现，后续将严格按本文档落地）。  
> **目录约定（扁平目录）**：
> - **C++ 源码**：全部平铺在 `Source/shift/UI/`（共 **15 组**文件：1 组主题数据资产 + 2 组样式/工具 + 1 组拖拽载荷 + 1 组薄外壳协调器 + 10 组独立子控件）
> - **UE5 资产**：全部平铺在 `Content/Blueprint/UI/`（共 **11 个 `WBP_*` 蓝图** + **1 个 `DA_ShiftUITheme` 数据资产**）
> - **像素贴图与字体**：`Content/UI/PixelArt/`（现有 56 张 2x 统一像素网格贴图 + V3 增量 3 张贴图）与 `Content/UI/Fonts/Font_ShiftPixel`

---

## 一、 V3 场景融合式架构设计思路与整屏构图

### 1.1 从 V1“悬浮遮挡”到 V3“工位沉浸式融合”

V3 彻底取消悬浮在屏幕正中央的大事件框与顶栏冗余块，把每条游戏信息放回办公室里最符合直觉的真实载体上：

```text
+-----------------------------------------------------------------------------+
| [左上: 个人状态条]                (顶部中/右彻底清空，完整透出窗户与海报)      |
|  精力 LED条 / 黑锅 LED条                                                     |
|                               +-------------------------------+             |
|                               |       3D 正中办公室白板       |   [漫画气泡] |
|                               |    周一 · 09:30 打卡          |  "埋点写反?"|
|                               |    ■ □ □ □ □ □ (6阶段灯)      |   /         |
|  +-----------------------+    |    今日 KPI ████░░░░ 4/10     | (陈哥2.5D)  |
|  | [桌面电脑职聊弹窗]    |    |    [表 · 老实认怂]            | [陈哥 ●●○○] |
|  | 王总监 · 部门总监     |    +-------------------------------+             |
|  | [稳步推进]            |      (小李 2.5D)              (老张 2.5D)         |
|  | > 今天必须把支付上线! |      [小李 ●○○○]              [老张 ●●●○]         |
|  +-----------V-----------+                                                   |
|     [左偏前 3D 显示器]                                                       |
|           [仅二段交锋时浮出：顺着说 [Space]  |  SHIFT 当场变脸!]             |
|              [手牌1]   [手牌2]   [手牌3]   [手牌4]     [摸鱼/下班打卡票]     |
| [SHIFT 机械键帽]    (前景 3D 键鼠区衬底)  [操作提示胶囊]       [ActionEcho]  |
+-----------------------------------------------------------------------------+
```

### 1.2 核心架构图与数据流

```mermaid
flowchart TD
    GS["UShiftGameSubsystem (唯一权威状态机)"]
    Theme["DA_ShiftUITheme (UShiftUIThemeDataAsset)"]
    Utils["ShiftPixelStyle + ShiftPixelWidgetUtils"]

    Stage["AShiftOfficeStageActor (3D 舞台 / 白板 / 电脑锚点)"]
    Spots["AShiftColleagueSpotActor x3 (立牌 / 铭牌与气泡锚点)"]
    WB["WBP_WhiteboardSchedule (3D World-Space 白板看板)"]

    Main["UShiftMainWidget / WBP_MainHUD (全屏透明薄壳协调器)"]
    Status["WBP_StatusBar (左上个人精力与黑锅)"]
    Badge["WBP_ColleagueBadge x3 (投影锚定于同事身前)"]
    Bubble["WBP_WorldSpeechBubble (在座同事漫画气泡)"]
    DeskIM["WBP_DesktopIM (不在座角色电脑职聊弹窗)"]
    Choice["WBP_ChoiceDeckBar (中下方二段抉择与揭晓)"]
    Hand["WBP_HandTray + WBP_Card (按 InstanceId 差量复用)"]
    Dock["WBP_BottomDock (SHIFT 键帽与回显)"]
    Modal["WBP_ModalOverlay (全屏模态弹窗)"]

    GS -->|"OnStateChanged / OnFaceModeChanged"| Stage
    Stage -->|"驱动 3D WidgetComponent"| WB
    GS -->|"OnStateChanged / OnFaceModeChanged / OnFeedbackTriggered"| Main
    Theme -->|"InitTheme 一次性注入"| Main
    Theme -->|"注入白板主题"| Stage

    Spots -.->|"3D 锚点每帧投影 ProjectWorldToScreen"| Main
    Stage -.->|"电脑屏幕锚点投影"| Main

    Main --> Status
    Main --> Badge
    Main -->|"在岗在座同事发言"| Bubble
    Main -->|"非在座高层或已离场同事发言"| DeskIM
    Main -->|"仅 ShiftChoosing / ShiftResult"| Choice
    Main --> Hand
    Main --> Dock
    Main -->|"仅 ModalPopup"| Modal

    Hand -.->|"OnCardHoverTargetChanged 冒泡"| Main
    Main -.->|"高亮对应同事铭牌"| Badge
    Utils -.-> Main
```

### 1.3 六条 V3 架构硬性契约

1. **信息归位（场景融合分工）**：
   - **玩家左偏前 3D 电脑屏幕 `WBP_StatusBar`**：`精力` 与 `黑锅` LED 仪表（`420×236` 2 行竖排，3x `21×27` LED 格 + `48×48` 图标）通过 World-Space `UWidgetComponent`（`AShiftOfficeStageActor::MonitorStatusWidgetComp`）直接贴合在玩家 3D 显示器玻璃面渲染，**整个屏幕顶部零 HUD 遮挡**。
   - **正中 3D 白板 `WBP_WhiteboardSchedule`**：承载 **星期与打卡时间 + 6 格阶段灯 + 当日 KPI 进度条 + 醒目操作回显横幅 `Border_EchoBanner`（V3.2 迁移自旧底部 ActionEcho，停留 `8.0s` 且确认结算后自动刷新续时；V3.3 订阅 `OnFeedbackCleared`，打出下张牌、点击下一阶段、跨天或新开局时立即清空零残留）**，通过 `UWidgetComponent`（`Space = World`）紧贴正中 `SM_Whiteboard` 表面，由 `AShiftOfficeStageActor` 直接驱动刷新。
   - **极简去标签与去教学提示规范（V3.1 / V3.2 / V3.3）**：已移除事件类型胶囊、白板表里态磁贴、手牌 `不切题!`/`认怂` 胶囊与全部常驻教学提示；手牌正文字幕 `Txt_Quote` 在气泡内水平与垂直双居中；场景气泡、职聊来信泡与二段单气泡均改用无内置尾巴 9-Slice（`T_UI_BubbleBoxLight` / `T_UI_BubbleBoxDark`）搭配单一精准指向尖角（`T_UI_BubbleTail_L/R` 或直指左上头像的 `T_UI_BubbleTail_TL`），彻底杜绝双尾巴与指向错位。
   - **独立不匹配反问气泡 `Border_MismatchPopup`（V3.2）**：打出不切题牌或目标同事已离场时，不再塞进对话气泡或职聊行内，而是在白板正下方中走廊单独弹出高对比红框漫画呼出框（`[发言人]：「你究竟有没有听我说话啊？！」`，停留 `5.5s`），白板同步记录惩罚摘要。
   - **角色随身铭牌 `WBP_ColleagueBadge`（×3）**：去掉重复小头像，仅展示 **姓名/顶班/离场状态 + 4 格迷你黑锅 + 瞄准/满锅危浮标**，按 3 位同事 `NameplateAnchor` 每帧 `ProjectWorldToScreen` 投影定位在立牌胸口下方/底座正前。
   - **双通道对话路由**（彻底取代正中大事件框）：
     - 发言人解析为 `Li / Zhang / Chen` **且该同事当前在岗（`!bIsLeaves`）** $\rightarrow$ 显示 **`WBP_WorldSpeechBubble`**，从该同事 `SpeechBubbleAnchor` 向屏幕内侧延伸带左/右指向尖角的漫画气泡（无重复大头像）。
     - 发言人为不在座角色（`王总监`、`刘主管`、`大老板`、`HR姐姐`）**或该同事已爆煲离场（`bIsLeaves == true`）** $\rightarrow$ 显示 **`WBP_DesktopIM`**，从左偏前 3D 电脑显示器 `MonitorPopupAnchor` 弹出像素职聊（飞书/钉钉风格）通知窗，显示对方头像、职级、消息流与回复泡泡。
   - **二段“单气泡 + 中央 SHIFT 反转”表现（V3.2）**：`ShiftChoosing` 期间自动折叠手牌区、`WBP_ChoiceDeckBar` 仅浮现**单一玩家原话对话气泡**（无二选一并排框），点击气泡或按 `Space` 直接确认发送原话；机械 `SHIFT` 键帽移至底部**正中央显眼位置**并在交锋期点亮为 **`SHIFT 反转回复!`**，点击或按 `Shift` 立刻变脸发送反转台词并结算进入 `ShiftResult`（带 `0.55s` 防连按误跳保护），点击 `继续` 确认后结果摘要继续在 3D 白板醒目保留 `8.0s`。
2. **单向数据流（协调器单入口订阅）**：
   - 2D HUD 层 **仅 `UShiftMainWidget` 订阅 `UShiftGameSubsystem` 的 3 个委托**，按 `FlowState` 切换显隐并**只刷新可见/相关子面板**；3D 白板由 `AShiftOfficeStageActor` 订阅同一委托直接刷新。
   - 按钮操作（二段单气泡发送、确认结果、摸鱼/下一阶段、中央 SHIFT 键帽、弹窗确认）由所属子面板直接调 `UShiftGameSubsystem`，并统一调用 `ShiftPixelWidgetUtils::ReturnFocusToGameViewport()` 防吞键盘焦点。
3. **2D 投影保像素锐利 + 随相机震屏/FOV 同步**：
   - 同事铭牌、在座漫画气泡与电脑弹出职聊窗均渲染在全屏 2D `CanvasPanel` 上，并在 `UShiftMainWidget::NativeTick` 中通过 `ProjectWorldToScreen` 同步 3D 锚点位置与 `ViewportClamp` 边界防裁切：既完美跟随 `62°↔58°` FOV 推近与相机震屏，又保证 **Zpix 9/12/15/18pt 100% 像素锐利、0 穿模、0 透视压扁**。
4. **拖出阈值激活“打出状态” + 右下标红取消框（V3.2）**：
   - 拖起手牌时，`Border_DragDropCatcher`（`ZOrder = 0`）全程追踪指针；**未越过阈值（`StageDropThresholdY = 0.66` 且高于手牌区顶沿 `18px`）前不显示红框，松手直接归位**；
   - 一旦越过阈值即锁存进入 **`bDragPlayArmed`（打出状态）**：卡牌虚影轻微放大（`1.06x`）、右侧标红取消框 `Border_DragCancelZone`（`ZOrder = 9`）显现且对话热区高亮——**此时拖入红框松手取消并归位，在红框外任意空白处或对话处松手即直接打出**。
5. **彻底轻量化（零 `FindWidget` + 单层九宫格 + 统一主题资产）**：
   - 严禁使用 `WidgetTree->FindWidget(...)` 魔法字符串，全部控件走 `BindWidgetOptional`。
   - 废除 V1 白盒 `Shadow -> Frame -> Bg` 三层嵌套与 `Txt_EndPhaseIcon` / `Txt_EffectLine` 双轨冗余，改为单层 9-Slice `UBorder` / `UButton`（空贴图时自动纯色兜底）。
   - 全部像素贴图（56 张存量 + 3 张 V3 增量）与字体统一由 `DA_ShiftUITheme`（`UShiftUIThemeDataAsset`）托管并带自动路径回退。
6. **手牌按 `CardInstanceId` 差量复用**：
   - `UShiftHandTrayWidget` 按 `CardInstanceId` 原地复用 `WBP_Card`，不因翻面/刷新销毁重建，触发 `BP_OnCardFlipped` 支持平滑动效。

---

## 二、 完整文件清单与编译安全依赖顺序

全部源码平铺于 `Source/shift/UI/`，按自底向上顺序编写可保证每步单独编译通过：

| 顺序 | C++ 文件 (`Source/shift/UI/`) | 对应 UE5 资产 (`Content/Blueprint/UI/`) | 核心职责与依赖 |
| :---: | :--- | :--- | :--- |
| **U1** | `ShiftPixelStyle.h` | — | 纯色板（V2 48 色）、4 档清晰字号与标准 9-Slice `FMargin` 常量。无项目内部依赖。 |
| **U2** | `ShiftUIThemeDataAsset.h/.cpp` | `DA_ShiftUITheme` | 集中托管 59 张像素贴图（56 存量 + 3 增量）与字体，提供路径回退与发言人/同事身份解析。依赖 `ShiftTypes.h`。 |
| **U3** | `ShiftPixelWidgetUtils.h/.cpp` | — | 非 inline 通用样式/九宫格/胶囊/LED 像素条/文本清洗/视口投影 Clamp/焦点归还工具库。依赖 `U1~U2`。 |
| **U4** | `ShiftCardDragDropOp.h/.cpp` | — | 拖拽载荷（`HandIndex`、`CardInstanceId`、`SourceCardWidget`）。无业务逻辑依赖。 |
| **U5** | `ShiftCardWidget.h/.cpp` | `WBP_Card` | 单张手牌控件（起拖虚影、右键/双击翻面、悬停上浮、动态数值胶囊、目标同事冒泡、`BP_OnCardFlipped`）。依赖 `U2~U4`。 |
| **U6** | `ShiftColleagueBadgeWidget.h/.cpp` | `WBP_ColleagueBadge` | 角色随身紧凑铭牌（去头像，留姓名/状态 + 4 格迷你黑锅 + 瞄准/满锅危浮标）。依赖 `U2~U3`。 |
| **U7** | `ShiftStatusBarWidget.h/.cpp` | `WBP_StatusBar` | 左上角精简个人状态条（精力 + 黑锅 LED 仪表）。依赖 `U2~U3`。 |
| **U8** | `ShiftWhiteboardWidget.h/.cpp` | `WBP_WhiteboardSchedule` | 3D 正中白板日程看板（日期/时钟 + 6 格阶段灯 + **当日 KPI 进度条** + 表/里态磁贴）。依赖 `U2~U3`。 |
| **U9** | `ShiftSpeechBubbleWidget.h/.cpp` | `WBP_WorldSpeechBubble` | 在座同事延伸漫画气泡（左/右尖角切换、无重复头像、常态与二段回应对白、投放高亮）。依赖 `U2~U3`。 |
| **U10** | `ShiftDesktopIMWidget.h/.cpp` | `WBP_DesktopIM` | 玩家电脑职聊弹窗（不在座高层/HR/离场同事消息、追加生气反馈与玩家回信气泡、投放高亮）。依赖 `U2~U3`。 |
| **U11** | `ShiftChoicePanelWidget.h/.cpp` | `WBP_ChoiceDeckBar` | 中下方二段交锋抉择双按钮（Keep/SHIFT）+ 结果揭晓条（玩家头像、台词、动态数值胶囊、确认键）。依赖 `U2~U3`。 |
| **U12** | `ShiftHandTrayWidget.h/.cpp` | `WBP_HandTray` | 底部手牌区（按 `InstanceId` 差量复用 `WBP_Card`）+ 右侧摸鱼/下班打卡票。依赖 `U2~U3`、`U5`。 |
| **U13** | `ShiftBottomDockWidget.h/.cpp` | `WBP_BottomDock` | 左下角机械 `SHIFT` 键帽 + 操作提示胶囊 + `ActionEcho` 回显定时胶囊。依赖 `U2~U3`。 |
| **U14** | `ShiftModalOverlayWidget.h/.cpp` | `WBP_ModalOverlay` | 全屏模态弹窗遮罩、通告横幅、动态 128×128 角色立绘列与黄铜确认按钮。依赖 `U2~U3`。 |
| **U15** | `ShiftMainWidget.h/.cpp` | `WBP_MainHUD` | 全屏透明薄壳协调器：注入 Theme、唯一订阅 Subsystem、双通道路由、3D 锚点投影同步、宽容双热区拖拽、震屏与暗角。依赖 `U2~U14` + `Stage3D`。 |

---

## 三、 基础设施层：样式、主题资产与工具库 [U1 ~ U3]

### 3.1 `UI/ShiftPixelStyle.h` [U1]

仅保留零状态常量，不含贴图加载或 UMG 控件操作：
- **48 色主色板**（`FromHex` 与 `BgDark`、`PanelBg`、`PaperCream`、`BrassGold`、`Red`、`Lime`、`CrimsonTag`、`OceanBlue`、`PillGreen`~`PillSlate` 等，与 `shift_comic48.pal` 1:1 同步）。
- **清晰字号常量**：`FontSizeXS = 9.0f`、`FontSizeSM = 12.0f`、`FontSizeMD = 15.0f`、`FontSizeLG = 18.0f`。
- **标准 9-Slice `FMargin` 常量命名空间 `ShiftSliceMargins`**：集中声明各套件九宫格切片比例（含 `DialogFrame`、`PortraitBox`、`SpeechBubble`、`DesktopIMFrame`、`CardFrame`、`ChipPill`、`ConfirmBtn`、`Keycap`、`Badge`、`DarkVignette`）。

---

### 3.2 `UI/ShiftUIThemeDataAsset.h / .cpp` [U2] $\rightarrow$ `DA_ShiftUITheme`

继承 `UPrimaryDataAsset`，集中托管全项目 **59 张像素贴图（现有 56 张 + V3 增量 3 张）** 与像素字体，提供路径回退兜底和发言人身份解析：

```cpp
UCLASS(BlueprintType)
class SHIFT_API UShiftUIThemeDataAsset : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    // --- 1. 字体 ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Font")
    TObjectPtr<UObject> PixelFontAsset; // 默认回退 /Game/UI/Fonts/Font_ShiftPixel

    // --- 2. 角色头像 (7 张) ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters") TObjectPtr<UTexture2D> Spr_Me;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters") TObjectPtr<UTexture2D> Spr_MeDark;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters") TObjectPtr<UTexture2D> Spr_Li;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters") TObjectPtr<UTexture2D> Spr_Zhang;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters") TObjectPtr<UTexture2D> Spr_Chen;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters") TObjectPtr<UTexture2D> Spr_Boss;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Characters") TObjectPtr<UTexture2D> Spr_HR;

    // --- 3. 语义图标 (9 张) ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Icons") TObjectPtr<UTexture2D> Icon_San;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Icons") TObjectPtr<UTexture2D> Icon_Blame;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Icons") TObjectPtr<UTexture2D> Icon_KPI;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Icons") TObjectPtr<UTexture2D> Icon_ShiftArrow;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Icons") TObjectPtr<UTexture2D> Icon_Slacking;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Icons") TObjectPtr<UTexture2D> Icon_ClockOut;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Icons") TObjectPtr<UTexture2D> Icon_TargetCrosshair;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Icons") TObjectPtr<UTexture2D> Icon_BoomWarn;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Icons") TObjectPtr<UTexture2D> Icon_CursorDown;

    // --- 4. 面板外壳与暗角 (9 张存量 + 1 张 V3 电脑职聊窗) ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Frames") TObjectPtr<UTexture2D> UI_HUDStripTop;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Frames") TObjectPtr<UTexture2D> UI_GaugeTrack;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Frames") TObjectPtr<UTexture2D> UI_ClockHousing;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Frames") TObjectPtr<UTexture2D> UI_DialogFrame;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Frames") TObjectPtr<UTexture2D> UI_DialogFrame_Dark;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Frames") TObjectPtr<UTexture2D> UI_DialogFrame_Drop;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Frames") TObjectPtr<UTexture2D> UI_ModalHeader;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Frames") TObjectPtr<UTexture2D> UI_ModalHeader_Danger;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Frames") TObjectPtr<UTexture2D> UI_DarkVignetteCorner;
    /** [V3 新增] 玩家桌面电脑职聊弹窗外壳 9-Slice（空时回退 UI_DialogFrame） */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Frames") TObjectPtr<UTexture2D> UI_DesktopIMFrame;

    // --- 5. 相框、对白气泡与指向尖角 (5 张存量 + 2 张 V3 尖角) ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Dialogue") TObjectPtr<UTexture2D> UI_PortraitBox_Normal;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Dialogue") TObjectPtr<UTexture2D> UI_PortraitBox_Boss;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Dialogue") TObjectPtr<UTexture2D> UI_PortraitBox_Dark;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Dialogue") TObjectPtr<UTexture2D> UI_BubbleLight;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Dialogue") TObjectPtr<UTexture2D> UI_BubbleDark;
    /** [V3 新增] 漫画气泡左下指向尖角（左侧同事向右延展时显示） */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Dialogue") TObjectPtr<UTexture2D> UI_BubbleTail_Left;
    /** [V3 新增] 漫画气泡右下指向尖角（右侧同事向左延展时显示） */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Dialogue") TObjectPtr<UTexture2D> UI_BubbleTail_Right;

    // --- 6. 卡牌与打卡票 (6 张) ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Cards") TObjectPtr<UTexture2D> UI_CardFront;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Cards") TObjectPtr<UTexture2D> UI_CardFront_Hover;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Cards") TObjectPtr<UTexture2D> UI_CardBack;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Cards") TObjectPtr<UTexture2D> UI_CardBack_Hover;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Cards") TObjectPtr<UTexture2D> UI_EndCard;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Cards") TObjectPtr<UTexture2D> UI_EndCardSafe;

    // --- 7. 按钮、键帽、工牌与胶囊 (9 张) ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Controls") TObjectPtr<UTexture2D> UI_ChoiceKeep;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Controls") TObjectPtr<UTexture2D> UI_ChoiceShift;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Controls") TObjectPtr<UTexture2D> UI_BtnConfirm;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Controls") TObjectPtr<UTexture2D> UI_KeycapNormal;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Controls") TObjectPtr<UTexture2D> UI_KeycapDark;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Controls") TObjectPtr<UTexture2D> UI_BadgeNormal;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Controls") TObjectPtr<UTexture2D> UI_BadgeTarget;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Controls") TObjectPtr<UTexture2D> UI_ChipPill;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Controls") TObjectPtr<UTexture2D> UI_DividerDashed;

    // --- 8. LED 仪表格、阶段灯与迷你黑锅 (11 张) ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Meters") TObjectPtr<UTexture2D> UI_Pip_Energy;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Meters") TObjectPtr<UTexture2D> UI_Pip_Blame;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Meters") TObjectPtr<UTexture2D> UI_Pip_BlameCrit;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Meters") TObjectPtr<UTexture2D> UI_Pip_KPI;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Meters") TObjectPtr<UTexture2D> UI_Pip_Empty;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Meters") TObjectPtr<UTexture2D> UI_PhaseDot_Done;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Meters") TObjectPtr<UTexture2D> UI_PhaseDot_Now;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Meters") TObjectPtr<UTexture2D> UI_PhaseDot_Todo;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Meters") TObjectPtr<UTexture2D> UI_MiniPot_On;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Meters") TObjectPtr<UTexture2D> UI_MiniPot_Warn;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Theme|Meters") TObjectPtr<UTexture2D> UI_MiniPot_Empty;

    // --- 9. 兜底加载与发言人解析 API ---
    UFUNCTION(BlueprintCallable, Category = "Shift|Theme")
    void EnsureDefaultAssetsLoaded();

    /** [V3 核心] 从发言人姓名/职级解析其对应的在座同事 ID（非在座角色返回 EShiftColleagueId::None） */
    UFUNCTION(BlueprintPure, Category = "Shift|Theme")
    EShiftColleagueId ResolveSpeakerColleagueId(const FString& SpeakerName, const FString& SpeakerRole) const;

    UFUNCTION(BlueprintPure, Category = "Shift|Theme")
    UTexture2D* GetColleagueAvatar(EShiftColleagueId ColleagueId) const;

    UFUNCTION(BlueprintPure, Category = "Shift|Theme")
    UTexture2D* ResolveSpeakerAvatar(const FString& SpeakerName, const FString& SpeakerRole, EShiftEventType FallbackType) const;

    UFUNCTION(BlueprintPure, Category = "Shift|Theme")
    UTexture2D* ResolveSpeakerPortraitFrame(const FString& SpeakerName, const FString& SpeakerRole, EShiftEventType FallbackType, const UTexture2D* AvatarTex) const;
};
```

---

### 3.3 `UI/ShiftPixelWidgetUtils.h / .cpp` [U3]

集中放全部无状态非 inline 工具函数（`.cpp` 实现，隔离 Slate 依赖）：
- **画刷与单层容器样式**：`MakeNineSliceBrush`、`ApplyNineSliceBorder`、`ApplyNineSliceButton`、`ApplyChipPill`、`ApplyBrassDivider`、`ApplyCrispImage`、`ApplyPixelTextStyle`。
- **动态子树与像素条/胶囊**：`DestroyDynamicWidgetSubtree`、`ClearDynamicBoxChildren`、`PopulatePixelSpriteBar`、`AppendPixelChipPill`。
- **领域文案与扇形姿态**：`SanitizePixelString`、`StripLeadingBracketPrefix`、`GetEventTypeShortTag`、`GetEventTypeCompactTag`、`GetColleagueFallbackShortName`、`FormatSideEffectPreview`、`ComputeCardFanPose`。
- **V3 投影定位与焦点归还**：
  - `ProjectWorldToCanvasPosition(APlayerController* PC, const FVector& WorldPos, FVector2D& OutCanvasPos)`（自动除以 Viewport DPI Scale，直接用于 `UCanvasPanelSlot::SetPosition`）
  - `ClampCanvasPositionToSafeZone(const FVector2D& RawPos, const FVector2D& WidgetSize, const FVector2D& ViewportLocalSize, const FMargin& SafeMargin)`（确保漫画气泡与电脑弹窗 100% 不裁出视口边缘）
  - `ReturnFocusToGameViewport()`

---

## 四、 原子与复用控件层 [U4 ~ U6]

### 4.1 `UI/ShiftCardDragDropOp.h / .cpp` [U4]
保持 3 属性纯数据载荷：`HandIndex`、`CardInstanceId`、`SourceCardWidget`。

---

### 4.2 `UI/ShiftCardWidget.h / .cpp` [U5] $\rightarrow$ `WBP_Card`

精简单层 9-Slice 结构，统一通过 `InitTheme(Theme)` 获取卡面/气泡/头像框与字体，支持按 `CardInstanceId` 原地复用并触发 `BP_OnCardFlipped`。

```cpp
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnShiftCardHoverTargetChanged, EShiftColleagueId /*TargetColleague*/, bool /*bIsHovered*/);

UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftCardWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card") TObjectPtr<UImage> Img_HoverArrow;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card") TObjectPtr<UBorder> Border_CardFace;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card") TObjectPtr<UTextBlock> Txt_CardTitle;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card") TObjectPtr<UBorder> Border_FitChip;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card") TObjectPtr<UTextBlock> Txt_FitTag;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card") TObjectPtr<UBorder> Border_Bubble;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card") TObjectPtr<UTextBlock> Txt_Quote;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card") TObjectPtr<UHorizontalBox> Box_EffectChips;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card") TObjectPtr<USizeBox> Size_CardFooter;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card") TObjectPtr<UBorder> Border_SideChip;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card") TObjectPtr<UTextBlock> Txt_SideTag;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card") TObjectPtr<UTextBlock> Txt_TargetWarning;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card") TObjectPtr<UBorder> Border_AvatarFrame;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Card") TObjectPtr<UImage> Img_CardAvatar;

    FOnShiftCardHoverTargetChanged OnCardHoverTargetChanged;

    UFUNCTION(BlueprintCallable, Category = "Shift|UI|Card") void InitTheme(const UShiftUIThemeDataAsset* InTheme);
    UFUNCTION(BlueprintCallable, Category = "Shift|UI|Card") void SetupCardView(int32 InHandIndex, int32 InTotalHandCount, const FShiftHandCardInstance& InInstance, const FShiftCardDefinition& InDef, bool bInCanPlay, bool bInIsRelevant, bool bInIsDragVisual = false);
    UFUNCTION(BlueprintCallable, Category = "Shift|UI|Card") void RestoreFromDrag();
    UFUNCTION(BlueprintPure, Category = "Shift|UI|Card") EShiftColleagueId GetTargetColleagueId() const { return ActiveTargetColleagueId; }
    int32 GetHandIndex() const { return HandIndex; }
    int32 GetCardInstanceId() const { return CardInstanceId; }

protected:
    virtual void NativeDestruct() override;
    virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
    virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
    virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
    virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
    virtual void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;
    virtual void NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

    UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|Card") void BP_OnCardRefreshed(bool bIsBackSide, bool bIsPlayable, bool bIsRelevant);
    UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|Card") void BP_OnCardFlipped(bool bNewIsBackSide);

private:
    UPROPERTY(Transient) TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;
    int32 HandIndex = INDEX_NONE;
    int32 TotalHandCount = 0;
    int32 CardInstanceId = 0;
    bool bHasInitializedOnce = false;
    bool bIsFlipped = false;
    bool bCanPlay = true;
    bool bCardRelevant = true;
    bool bIsDragVisual = false;
    bool bIsCardHovered = false;
    bool bIsDraggingCard = false;
    bool bTargetHighlightActive = false;
    EShiftColleagueId ActiveTargetColleagueId = EShiftColleagueId::None;
};
```

---

### 4.3 `UI/ShiftColleagueBadgeWidget.h / .cpp` [U6] $\rightarrow$ `WBP_ColleagueBadge`

**V3 变更**：不再放在顶栏右上角，而是由 `UShiftMainWidget` 创建/挂载 3 个实例（`Li` / `Zhang` / `Chen`），通过 `AShiftColleagueSpotActor::GetNameplateWorldLocation()` 实时投影贴合在同事 2.5D 立牌的**底座/胸口下方前侧**！由于角色立牌本人就在正上方，**移除重复小头像**，成为极度精致的工位桌面铭牌。

```cpp
UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftColleagueBadgeWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|UI|Badge")
    EShiftColleagueId ColleagueId = EShiftColleagueId::Li;

    // --- BindWidgetOptional（V3 紧凑无头像工位铭牌） ---
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Badge") TObjectPtr<UBorder> Border_BadgeBg;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Badge") TObjectPtr<UTextBlock> Txt_Name;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Badge") TObjectPtr<UHorizontalBox> Box_Pots;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Badge") TObjectPtr<UBorder> Border_StatusTag;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Badge") TObjectPtr<UImage> Img_StatusIcon;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Badge") TObjectPtr<UTextBlock> Txt_StatusTag;

    UFUNCTION(BlueprintCallable, Category = "Shift|UI|Badge")
    void InitBadge(EShiftColleagueId InColleagueId, const UShiftUIThemeDataAsset* InTheme);

    UFUNCTION(BlueprintCallable, Category = "Shift|UI|Badge")
    void RefreshBadge(const UShiftGameSubsystem* Subsystem, bool bInIsTargeted);

protected:
    UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|Badge")
    void BP_OnBadgeRefreshed(int32 CurrentBlame, bool bIsLeaves, bool bIsTargeted, bool bIsBoomWarn);

private:
    UPROPERTY(Transient) TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;
    void ApplyTypography();
};
```

---

## 五、 场景融合与功能面板层 [U7 ~ U14]

### 5.1 `UI/ShiftStatusBarWidget.h / .cpp` [U7] $\rightarrow$ `WBP_StatusBar`

**V3 瘦身**：原顶栏中岛打卡钟移入 3D 白板、原右岛 3 个同事工牌移至角色身上，左上角仅保留玩家的 **个人状态 LED 仪表（精力 + 黑锅）**，顶部中右侧彻底清空。

```cpp
UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftStatusBarWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|StatusBar") TObjectPtr<UBorder> Border_StatusIsland;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|StatusBar") TObjectPtr<UImage> Img_IconEnergy;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|StatusBar") TObjectPtr<UTextBlock> Txt_Energy;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|StatusBar") TObjectPtr<UBorder> Border_EnergyTrack;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|StatusBar") TObjectPtr<UHorizontalBox> Box_EnergyBar;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|StatusBar") TObjectPtr<UImage> Img_IconBlame;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|StatusBar") TObjectPtr<UTextBlock> Txt_Blame;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|StatusBar") TObjectPtr<UBorder> Border_BlameTrack;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|StatusBar") TObjectPtr<UHorizontalBox> Box_BlameBar;

    UFUNCTION(BlueprintCallable, Category = "Shift|UI|StatusBar") void InitPanel(const UShiftUIThemeDataAsset* InTheme);
    UFUNCTION(BlueprintCallable, Category = "Shift|UI|StatusBar") void RefreshFromSubsystem(const UShiftGameSubsystem* Subsystem);

protected:
    UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|StatusBar")
    void BP_OnPlayerStatusRefreshed(int32 Energy, int32 Blame, bool bLowEnergy, bool bHighBlame);

private:
    UPROPERTY(Transient) TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;
    void ApplyStaticChromeAndTypography();
};
```

---

### 5.2 `UI/ShiftWhiteboardWidget.h / .cpp` [U8] $\rightarrow$ `WBP_WhiteboardSchedule`

**V3 新增**：挂载于正中后景 3D 白板的 World-Space `UWidgetComponent`（`AShiftOfficeStageActor::WhiteboardWidgetComp`），集中展示 **星期/打卡时段 + 6 格阶段灯 + 当日 KPI 目标进度条 + 表/里态磁贴**，让白板成为办公室天然的视觉中心与进度看板。

```cpp
UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftWhiteboardWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Whiteboard") TObjectPtr<UTextBlock> Txt_ShiftClock;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Whiteboard") TObjectPtr<UHorizontalBox> Box_PhaseDots;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Whiteboard") TObjectPtr<UImage> Img_IconKPI;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Whiteboard") TObjectPtr<UTextBlock> Txt_KPIProgress;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Whiteboard") TObjectPtr<UBorder> Border_KPITrack;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Whiteboard") TObjectPtr<UHorizontalBox> Box_KPIBar;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Whiteboard") TObjectPtr<UBorder> Border_AttitudeMagnet;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Whiteboard") TObjectPtr<UTextBlock> Txt_AttitudeState;

    UFUNCTION(BlueprintCallable, Category = "Shift|UI|Whiteboard") void InitBoard(const UShiftUIThemeDataAsset* InTheme);
    UFUNCTION(BlueprintCallable, Category = "Shift|UI|Whiteboard") void RefreshFromSubsystem(const UShiftGameSubsystem* Subsystem);
    UFUNCTION(BlueprintCallable, Category = "Shift|UI|Whiteboard") void RefreshDarkModeMagnet(bool bIsDarkMode);

protected:
    UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|Whiteboard")
    void BP_OnWhiteboardUpdated(int32 DayIndex, int32 PhaseIndex, int32 KPI, int32 MaxKPI, bool bIsDarkMode);

private:
    UPROPERTY(Transient) TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;
    void ApplyTypography();
};
```

> **白板配色提示**：白板书写底面为浅白/暖米色，因此 `Txt_ShiftClock`、`Txt_KPIProgress` 采用深靛墨色（`ShiftPixelStyle::InkDark()`）无重黑阴影，保证在白板上像白板笔字迹一样清晰醒目；`Border_AttitudeMagnet` 则保留高对比海蓝/绯红磁贴胶囊。

---

### 5.3 `UI/ShiftSpeechBubbleWidget.h / .cpp` [U9] $\rightarrow$ `WBP_WorldSpeechBubble`

**V3 新增（通道 A：在岗在座同事延伸气泡）**：当 `小李` / `老张` / `陈哥` 在岗发言（包含常态事件 `HandReady` 与二段交锋 NPC 回应 `ShiftChoosing`/`ShiftResult`）时显示，锚定在对应角色 `SpeechBubbleAnchor` 上方向屏幕内侧展开，**不画重复头像**。

```cpp
UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftSpeechBubbleWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Bubble") TObjectPtr<UBorder> Border_BubbleFrame;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Bubble") TObjectPtr<UBorder> Border_EventTypeTag;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Bubble") TObjectPtr<UTextBlock> Txt_EventType;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Bubble") TObjectPtr<UTextBlock> Txt_SpeakerName;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Bubble") TObjectPtr<UTextBlock> Txt_SpeakerRole;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Bubble") TObjectPtr<UTextBlock> Txt_DialogueBody;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Bubble") TObjectPtr<UTextBlock> Txt_ReactionLine;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Bubble") TObjectPtr<UTextBlock> Txt_StatusHint;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Bubble") TObjectPtr<UImage> Img_TailLeft;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Bubble") TObjectPtr<UImage> Img_TailRight;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Bubble") TObjectPtr<UBorder> Border_DropBadge;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Bubble") TObjectPtr<UTextBlock> Txt_DropBadge;

    UFUNCTION(BlueprintCallable, Category = "Shift|UI|Bubble") void InitPanel(const UShiftUIThemeDataAsset* InTheme);

    /** 刷新常态事件台词（HandReady） */
    UFUNCTION(BlueprintCallable, Category = "Shift|UI|Bubble") void ShowEventDialogue(const UShiftGameSubsystem* Subsystem, bool bPointTailLeft);

    /** 刷新二段交锋中在座同事的反驳/回应台词（ShiftChoosing / ShiftResult） */
    UFUNCTION(BlueprintCallable, Category = "Shift|UI|Bubble") void ShowInteractionReply(const UShiftGameSubsystem* Subsystem, bool bPointTailLeft);

    UFUNCTION(BlueprintCallable, Category = "Shift|UI|Bubble") void SetDropHighlight(bool bIsHovered);
    UFUNCTION(BlueprintPure, Category = "Shift|UI|Bubble") bool IsScreenPositionInside(const FVector2D& ScreenSpacePos) const;

protected:
    UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|Bubble") void BP_OnBubblePopped(bool bIsInteractionMode);
    UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|Bubble") void BP_OnDropZoneHoverChanged(bool bIsHovered);

private:
    UPROPERTY(Transient) TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;
    bool bDropHighlighted = false;
    bool bInteractionVisualMode = false;

    void ApplyTailDirection(bool bPointTailLeft);
    void ApplyTypography();
};
```

---

### 5.4 `UI/ShiftDesktopIMWidget.h / .cpp` [U10] $\rightarrow$ `WBP_DesktopIM`

**V3 新增（通道 B：玩家桌面电脑职聊弹窗）**：当发言人为不在座角色（`王总监`、`刘主管`、`大老板`、`HR姐姐`）或已爆煲离场的同事时，锚定于玩家左偏前 3D 显示器的 `MonitorPopupAnchor` 清晰弹出（仿飞书/钉钉桌面端弹窗），展示对方头像、昵称/职级、消息内容、答非所问追加回复，以及 `ShiftResult` 态下玩家发出去的简短回复泡泡！

```cpp
UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftDesktopIMWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM") TObjectPtr<UBorder> Border_IMWindow;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM") TObjectPtr<UTextBlock> Txt_WindowTitle;   // 如 "职场通 · 新消息"
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM") TObjectPtr<UBorder> Border_EventTypeTag;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM") TObjectPtr<UTextBlock> Txt_EventType;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM") TObjectPtr<UBorder> Border_SenderAvatarFrame;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM") TObjectPtr<UImage> Img_SenderAvatar;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM") TObjectPtr<UTextBlock> Txt_SenderName;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM") TObjectPtr<UTextBlock> Txt_SenderRole;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM") TObjectPtr<UBorder> Border_IncomingBubble;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM") TObjectPtr<UTextBlock> Txt_IncomingMsg;
    /** 追加消息泡（答非所问生气回复，或 ShiftResult 下玩家发出的简短回复气泡） */
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM") TObjectPtr<UBorder> Border_FollowupBubble;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM") TObjectPtr<UTextBlock> Txt_FollowupMsg;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM") TObjectPtr<UTextBlock> Txt_StatusHint;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM") TObjectPtr<UBorder> Border_DropBadge;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|DesktopIM") TObjectPtr<UTextBlock> Txt_DropBadge;

    UFUNCTION(BlueprintCallable, Category = "Shift|UI|DesktopIM") void InitPanel(const UShiftUIThemeDataAsset* InTheme);
    UFUNCTION(BlueprintCallable, Category = "Shift|UI|DesktopIM") void ShowEventMessage(const UShiftGameSubsystem* Subsystem);
    UFUNCTION(BlueprintCallable, Category = "Shift|UI|DesktopIM") void ShowInteractionMessage(const UShiftGameSubsystem* Subsystem);
    UFUNCTION(BlueprintCallable, Category = "Shift|UI|DesktopIM") void SetDropHighlight(bool bIsHovered);
    UFUNCTION(BlueprintPure, Category = "Shift|UI|DesktopIM") bool IsScreenPositionInside(const FVector2D& ScreenSpacePos) const;

protected:
    UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|DesktopIM") void BP_OnMessageArrived(bool bIsUrgentReply);
    UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|DesktopIM") void BP_OnDropZoneHoverChanged(bool bIsHovered);

private:
    UPROPERTY(Transient) TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;
    bool bDropHighlighted = false;
    bool bUrgentMode = false;

    void ApplyTypography();
};
```

---

### 5.5 `UI/ShiftChoicePanelWidget.h / .cpp` [U11] $\rightarrow$ `WBP_ChoiceDeckBar`

**V3 瘦身**：对方回应对白已统一交由 `WBP_WorldSpeechBubble`（在座同事）或 `WBP_DesktopIM`（桌面电脑职聊）展示；本面板只聚焦屏幕**中下方（手牌区上方）**的玩家抉择双按钮与结果揭晓条，既保留宽裕排版又 0 遮挡白板和同事立牌。

```cpp
UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftChoicePanelWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice") TObjectPtr<UBorder> Border_DeckFrame;

    // --- 抉择双卡片（ShiftChoosing 显示） ---
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice") TObjectPtr<UTextBlock> Txt_ChoiceHint;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice") TObjectPtr<UWidget> Panel_ChoiceButtons;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice") TObjectPtr<UButton> Btn_KeepOption;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice") TObjectPtr<UBorder> Border_KeepKeyChip;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice") TObjectPtr<UTextBlock> Txt_KeepKeyTag;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice") TObjectPtr<UTextBlock> Txt_KeepOptionSay;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice") TObjectPtr<UButton> Btn_ShiftOption;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice") TObjectPtr<UBorder> Border_ShiftKeyChip;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice") TObjectPtr<UTextBlock> Txt_ShiftKeyTag;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice") TObjectPtr<UTextBlock> Txt_ShiftOptionSay;

    // --- 结果揭晓条（ShiftResult 显示） ---
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice") TObjectPtr<UWidget> Panel_ResultReveal;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice") TObjectPtr<UBorder> Border_PlayerAvatarFrame;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice") TObjectPtr<UImage> Img_PlayerAvatar;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice") TObjectPtr<UBorder> Border_RevealBubble;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice") TObjectPtr<UHorizontalBox> Box_ResultChips;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice") TObjectPtr<UTextBlock> Txt_ResultDetail;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice") TObjectPtr<UButton> Btn_ConfirmResult;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Choice") TObjectPtr<UTextBlock> Txt_ResultContinueHint;

    UFUNCTION(BlueprintCallable, Category = "Shift|UI|Choice") void InitPanel(const UShiftUIThemeDataAsset* InTheme);
    UFUNCTION(BlueprintCallable, Category = "Shift|UI|Choice") void RefreshFromSubsystem(const UShiftGameSubsystem* Subsystem);

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    UFUNCTION() void OnKeepOptionClicked();
    UFUNCTION() void OnShiftOptionClicked();
    UFUNCTION() void OnConfirmResultClicked();

    UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|Choice")
    void BP_OnChoicePhaseChanged(EShiftFlowState FlowState, bool bChoseShiftFace);

private:
    UPROPERTY(Transient) TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;
    void ApplyStaticChromeAndTypography();
    void RebuildResultDeltaChips(const UShiftGameSubsystem* Subsystem, const FShiftReplyChoice& Chosen);
};
```

---

### 5.6 `UI/ShiftHandTrayWidget.h / .cpp` [U12] $\rightarrow$ `WBP_HandTray`
- 维护 `TMap<int32, TObjectPtr<UShiftCardWidget>> ActiveCardWidgets`，按 `CardInstanceId` 差量复用手牌（移除消失卡、原地更新保留卡触发 `BP_OnCardFlipped`、仅创建新抽卡）。
- 向上冒泡 `FOnShiftCardHoverTargetChanged OnCardHoverTargetChanged` 给 `UShiftMainWidget` 高亮对应同事随身铭牌。
- 封装右侧摸鱼/下班打卡票行动卡（`Btn_EndPhase` + `Border_EndCardBg` + `Txt_EndPhaseHeader` + `Img_EndPhaseIcon` + `Txt_EndPhaseLabel` + `Txt_EndPhaseSub`）。

### 5.7 `UI/ShiftBottomDockWidget.h / .cpp` [U13] $\rightarrow$ `WBP_BottomDock`
- 封装左下角机械 `SHIFT` 键帽（`Size_ShiftKeycap`、`Btn_ShiftToggle`、`Img_ShiftArrow`、`Txt_ShiftKeycap`）、底部操作提示胶囊（`Border_TipsPill`、`Txt_BotTips`）与 `ActionEcho` 回显胶囊及自动清除定时器。

### 5.8 `UI/ShiftModalOverlayWidget.h / .cpp` [U14] $\rightarrow$ `WBP_ModalOverlay`
- 封装全屏半透明遮罩、通告横幅（`Border_ModalHeader`）、动态 128×128 角色立绘列（`Box_ModalSprites`）、黄铜分隔条、正文与黄铜确认按钮（`Btn_ModalConfirm`）。

---

## 六、 主控薄壳：`UI/ShiftMainWidget.h / .cpp` [U15] $\rightarrow$ `WBP_MainHUD`

`UShiftMainWidget` 负责：
1. 加载/兜底构建 `ThemeAsset` 并注入全部子控件；查找并弱引用缓存场景中 1 个 `AShiftOfficeStageActor` 与 3 个 `AShiftColleagueSpotActor`；
2. 唯一订阅 `UShiftGameSubsystem` 3 个委托；
3. **双通道对话路由**：解析当前发话人/回应人是否对应在岗同事（`ResolveSpeakerColleagueId` + `!State.bIsLeaves`）$\rightarrow$ 互斥显隐 `Panel_SpeechBubble` 与 `Panel_DesktopIM`；
4. **3D 锚点投影同步（`NativeTick`）**：仅执行 4~5 次轻量 `ProjectWorldToCanvasPosition` + `ClampCanvasPositionToSafeZone`，将 3 个 `WBP_ColleagueBadge`、活跃 `WBP_WorldSpeechBubble` 及 `WBP_DesktopIM` 精准锁死在 3D 角色与电脑显示器上方（随 FOV 推近与相机震屏同步无飘移）；
5. **宽容双热区拖拽路由**：`IsPointerInPlayDropZone()` 判定“落在活跃对话载体矩形内 **OR** 屏幕纵坐标高于手牌区阈值 `StageDropThresholdY`（默认 `0.62f`）”，统一触发当前活跃气泡或电脑职聊窗的金框高亮与松手出牌；
6. 驱动全屏暗角红框 `Border_DarkModeFrame` 与 UI 轻微反馈震动。

```cpp
UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftMainWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI")
    TObjectPtr<UShiftUIThemeDataAsset> ThemeAsset;

    /** 宽容双热区纵向阈值（屏幕上方 0 ~ 62% 区域即触发活跃对话高亮，松手即可出牌；拖回下方手牌区取消归位） */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|DragDrop", meta = (ClampMin = "0.35", ClampMax = "0.80"))
    float StageDropThresholdY = 0.62f;

    // --- 固定布局层槽位 ---
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Layout") TObjectPtr<UBorder> Border_DarkModeFrame;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Layout") TObjectPtr<UShiftStatusBarWidget> Panel_StatusBar;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Layout") TObjectPtr<UShiftChoicePanelWidget> Panel_ChoiceDeck;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Layout") TObjectPtr<UShiftHandTrayWidget> Panel_HandTray;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Layout") TObjectPtr<UShiftBottomDockWidget> Panel_BottomDock;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Layout") TObjectPtr<UShiftModalOverlayWidget> Panel_ModalOverlay;

    // --- 3D 投影锚定层槽位（挂在主 CanvasPanel 内，NativeTick 动态对齐 3D 坐标） ---
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|WorldAnchored") TObjectPtr<UShiftColleagueBadgeWidget> Badge_Li;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|WorldAnchored") TObjectPtr<UShiftColleagueBadgeWidget> Badge_Zhang;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|WorldAnchored") TObjectPtr<UShiftColleagueBadgeWidget> Badge_Chen;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|WorldAnchored") TObjectPtr<UShiftSpeechBubbleWidget> Panel_SpeechBubble;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|WorldAnchored") TObjectPtr<UShiftDesktopIMWidget> Panel_DesktopIM;

    UFUNCTION(BlueprintCallable, Category = "Shift|UI")
    void RefreshAllUI();

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

    virtual bool NativeOnDragOver(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
    virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
    virtual void NativeOnDragLeave(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

    UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI") void BP_OnDropZoneHoverChanged(bool bIsHovered);
    UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI") void BP_OnFaceModeChanged(bool bIsDarkMode, bool bIsInstantShift);
    UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI") void BP_OnFeedbackTriggered(bool bShake, const FText& EchoText);

private:
    UPROPERTY(Transient) TObjectPtr<UShiftUIThemeDataAsset> RuntimeTheme;

    TWeakObjectPtr<AShiftOfficeStageActor> CachedStageActor;
    TMap<EShiftColleagueId, TWeakObjectPtr<AShiftColleagueSpotActor>> CachedColleagueSpots;

    EShiftColleagueId ActiveBubbleSpeakerId = EShiftColleagueId::None; // None 表示当前走电脑职聊通道
    bool bIsDropZoneHovered = false;
    EShiftColleagueId HoveredCardTargetColleague = EShiftColleagueId::None;
    EShiftColleagueId DraggedCardTargetColleague = EShiftColleagueId::None;

    void ResolveAndInjectTheme();
    void CacheSceneStageActors();
    void UpdateWorldProjectedWidgets();
    void RefreshDialogueChannel(const UShiftGameSubsystem* Subsystem);
    void RefreshAllColleagueBadges(const UShiftGameSubsystem* Subsystem);
    bool IsPointerInPlayDropZone(const FDragDropEvent& InDragDropEvent) const;
    void SetActiveDropHighlight(bool bIsHovered);
};
```

---

## 七、 编辑器 11 个 `WBP_*` 精简控件树规范

> 全部平铺于 `Content/Blueprint/UI/`，除 `WBP_ModalOverlay` 外均保持透明背景，严格单层 9-Slice `UBorder`，零冗余 `Shadow/OuterFrame` 嵌套。

### 7.1 `WBP_MainHUD`（父类：`UShiftMainWidget`）
```text
WBP_MainHUD (Class Defaults: ThemeAsset = DA_ShiftUITheme, StageDropThresholdY = 0.62)
└── CanvasPanel (全屏透明)
    ├── Border_DarkModeFrame [Border] (全屏拉伸, HitTestInvisible, ZOrder=1, 默认 Collapsed)
    ├── [3D 投影层: Anchors 0,0, Alignment 0.5,0.5 或 0.5,1.0, AutoSize=true]
    │   ├── Badge_Li    [WBP_ColleagueBadge] (ZOrder=2)
    │   ├── Badge_Zhang [WBP_ColleagueBadge] (ZOrder=2)
    │   ├── Badge_Chen  [WBP_ColleagueBadge] (ZOrder=2)
    │   ├── Panel_SpeechBubble [WBP_WorldSpeechBubble] (ZOrder=3, 默认 Collapsed)
    │   └── Panel_DesktopIM    [WBP_DesktopIM]         (ZOrder=3, 默认 Collapsed)
    ├── Panel_StatusBar  [WBP_StatusBar]     (左上锚点 Padding 16,12, AutoSize, ZOrder=4)
    ├── Panel_ChoiceDeck [WBP_ChoiceDeckBar] (底部居中偏上, 位于手牌区上方, ZOrder=5, 默认 Collapsed)
    ├── Panel_HandTray   [WBP_HandTray]      (底部居中, 位于 BottomDock 上方, ZOrder=6)
    ├── Panel_BottomDock [WBP_BottomDock]    (底部横向拉伸, ZOrder=7)
    └── Panel_ModalOverlay [WBP_ModalOverlay] (全屏拉伸, ZOrder=10, 默认 Collapsed)
```

### 7.2 `WBP_StatusBar`（父类：`UShiftStatusBarWidget`）
```text
WBP_StatusBar
└── Border_StatusIsland [Border] (承载 T_UI_HUDStripTop)
    └── HorizontalBox (仅个人精力 + 黑锅，KPI 已移至正中 3D 白板)
        ├── [精力组] Img_IconEnergy [Image 32x32] + VerticalBox(Txt_Energy, Border_EnergyTrack -> Box_EnergyBar)
        └── [黑锅组] Img_IconBlame  [Image 32x32] + VerticalBox(Txt_Blame,  Border_BlameTrack  -> Box_BlameBar)
```

### 7.3 `WBP_WhiteboardSchedule`（父类：`UShiftWhiteboardWidget`，挂 3D 白板 `WidgetComponent`）
```text
WBP_WhiteboardSchedule (设计分辨率建议 520x300，贴合 3D 白板书写区)
└── VerticalBox (透明底直接透出白板表面与便利贴，Padding 16)
    ├── Txt_ShiftClock [TextBlock 18pt InkDark] (如 "周一 · 09:30 打卡")
    ├── Box_PhaseDots [HorizontalBox] (6 格阶段灯 20x14)
    ├── HorizontalBox (当日 KPI 目标进度行)
    │   ├── Img_IconKPI [Image 32x32]
    │   └── VerticalBox
    │       ├── Txt_KPIProgress [TextBlock 12pt InkDark] (如 "今日 KPI 4/10")
    │       └── Border_KPITrack [Border] -> Box_KPIBar [HorizontalBox]
    └── Border_AttitudeMagnet [Border] (磁贴胶囊: 表·老实认怂 / 里·腹黑甩锅)
        └── Txt_AttitudeState [TextBlock 12pt PureWhite]
```

### 7.4 `WBP_ColleagueBadge`（父类：`UShiftColleagueBadgeWidget`）
```text
WBP_ColleagueBadge (紧凑桌面铭牌，无重复头像)
└── Overlay
    ├── Border_BadgeBg [Border] (承载 T_UI_BadgeNormal / T_UI_BadgeTarget)
    │   └── VerticalBox (居中)
    │       ├── Txt_Name [TextBlock 12pt]
    │       └── Box_Pots [HorizontalBox] (4 格 16x16 迷你黑锅)
    └── Border_StatusTag [Border] (顶部右上浮标胶囊, 默认 Collapsed)
        └── HorizontalBox
            ├── Img_StatusIcon [Image 16x16]
            └── Txt_StatusTag [TextBlock 9pt]
```

### 7.5 `WBP_WorldSpeechBubble`（父类：`UShiftSpeechBubbleWidget`）
```text
WBP_WorldSpeechBubble (宽约 360~420px，AutoHeight，无重复大头像)
└── VerticalBox
    ├── Overlay
    │   ├── Border_BubbleFrame [Border] (承载 T_UI_BubbleLight / Dark / Drop 金框)
    │   │   └── VerticalBox
    │   │       ├── HorizontalBox (顶栏: 发话人 + 职级 + 事件类型胶囊)
    │   │       │   ├── Txt_SpeakerName [TextBlock 15pt]
    │   │       │   ├── Txt_SpeakerRole [TextBlock 9pt]
    │   │       │   ├── Spacer (Fill)
    │   │       │   └── Border_EventTypeTag [Border] -> Txt_EventType [TextBlock 9pt]
    │   │       ├── Txt_DialogueBody [TextBlock 15pt AutoWrap]
    │   │       ├── Txt_ReactionLine [TextBlock 12pt AutoWrap, 默认 Collapsed]
    │   │       └── Txt_StatusHint   [TextBlock 9pt]
    │   └── Border_DropBadge [Border] (顶部居中黄铜角标 "松手回复 ▲", 默认 Collapsed)
    │       └── Txt_DropBadge [TextBlock 12pt]
    └── HorizontalBox (气泡底边指向尖角行，左右互斥显隐)
        ├── Img_TailLeft  [Image 24x16] (左对齐，左侧同事气泡用)
        ├── Spacer (Fill)
        └── Img_TailRight [Image 24x16] (右对齐，右侧同事气泡用)
```

### 7.6 `WBP_DesktopIM`（父类：`UShiftDesktopIMWidget`）
```text
WBP_DesktopIM (宽约 380px，锚定在左侧 3D 显示器上方，仿飞书/钉钉像素职聊弹窗)
└── Overlay
    ├── Border_IMWindow [Border] (承载 T_UI_DesktopIMFrame / Drop 金框)
    │   └── VerticalBox
    │       ├── HorizontalBox (职聊顶栏)
    │       │   ├── Txt_WindowTitle [TextBlock 9pt]
    │       │   ├── Spacer (Fill)
    │       │   └── Border_EventTypeTag [Border] -> Txt_EventType [TextBlock 9pt]
    │       ├── HorizontalBox (发送者行)
    │       │   ├── Border_SenderAvatarFrame [Border] -> Img_SenderAvatar [Image 64x64]
    │       │   └── VerticalBox (居中)
    │       │       ├── Txt_SenderName [TextBlock 15pt]
    │       │       └── Txt_SenderRole [TextBlock 9pt]
    │       ├── Border_IncomingBubble [Border] (对方消息泡)
    │       │   └── Txt_IncomingMsg [TextBlock 12pt AutoWrap]
    │       ├── Border_FollowupBubble [Border, 默认 Collapsed] (追加生气回复 / 玩家回复泡)
    │       │   └── Txt_FollowupMsg [TextBlock 12pt AutoWrap]
    │       └── Txt_StatusHint [TextBlock 9pt]
    └── Border_DropBadge [Border] (顶部居中黄铜角标 "松手回复 ▲", 默认 Collapsed)
        └── Txt_DropBadge [TextBlock 12pt]
```

### 7.7 `WBP_ChoiceDeckBar`（父类：`UShiftChoicePanelWidget`）
```text
WBP_ChoiceDeckBar (宽度约 760px，锚定底部居中、悬浮于压暗的手牌区上方)
└── Border_DeckFrame [Border] (承载 T_UI_DialogFrame_Dark)
    └── VerticalBox
        ├── Txt_ChoiceHint [TextBlock 9pt] (仅 ShiftChoosing 显示)
        ├── Panel_ChoiceButtons [HorizontalBox] (仅 ShiftChoosing 显示)
        │   ├── Btn_KeepOption [Button] -> VerticalBox(Border_KeepKeyChip(Txt_KeepKeyTag), Txt_KeepOptionSay)
        │   └── Btn_ShiftOption [Button] -> VerticalBox(Border_ShiftKeyChip(Txt_ShiftKeyTag), Txt_ShiftOptionSay)
        └── Panel_ResultReveal [VerticalBox] (仅 ShiftResult 显示)
            ├── HorizontalBox
            │   ├── Border_PlayerAvatarFrame [Border] -> Img_PlayerAvatar [Image 96x96 或 128x128]
            │   └── Border_RevealBubble [Border, Fill]
            │       └── VerticalBox(Box_ResultChips, Txt_ResultDetail)
            └── Btn_ConfirmResult [Button] -> Txt_ResultContinueHint [TextBlock 12pt]
```

### 7.8 `WBP_HandTray` / `WBP_Card` / `WBP_BottomDock` / `WBP_ModalOverlay`
- **`WBP_HandTray`**（`UShiftHandTrayWidget`）：`HorizontalBox(Box_HandArea, Btn_EndPhase -> Border_EndCardBg -> VerticalBox(Txt_EndPhaseHeader, Img_EndPhaseIcon, Txt_EndPhaseLabel, Txt_EndPhaseSub))`。
- **`WBP_Card`**（`UShiftCardWidget`）：`VerticalBox(Img_HoverArrow, Border_CardFace -> VerticalBox(Title+FitChip, Border_Bubble(Txt_Quote, Box_EffectChips), Size_CardFooter(SideChip, Txt_TargetWarning, AvatarFrame->Img_CardAvatar)))`。
- **`WBP_BottomDock`**（`UShiftBottomDockWidget`）：`HorizontalBox(Size_ShiftKeycap->Btn_ShiftToggle(Img_ShiftArrow, Txt_ShiftKeycap), Spacer, Border_TipsPill(Txt_BotTips), Spacer, Border_ActionEchoPill(Txt_ActionEcho))`。
- **`WBP_ModalOverlay`**（`UShiftModalOverlayWidget`）：全屏遮罩 `Border -> Size_ModalBox(700) -> Border_ModalFrame -> VerticalBox(Border_ModalHeader(Txt_ModalTitle), Box_ModalSprites, Border_ModalDivider, Txt_ModalBody, Btn_ModalConfirm(Txt_ModalFooter))`。

---

## 八、 V1 $\rightarrow$ V3 场景融合组件化实施顺序

| 阶段 | 核心交付 | 验收标准 |
| :---: | :--- | :--- |
| **R0 增量美术与 3D 摆位** | 补画 3 张 Aseprite 贴图（`T_UI_DesktopIMFrame`、`T_UI_BubbleTail_L/R`）；在 `ShiftMap` 调整白板居中、3 同事错开两侧、玩家桌面键鼠靠前 + 显示器置左偏前；在 `Stage3D` 新增白板 `WidgetComponent` 与 3D 锚点 | 镜头透视下正中白板完整无遮挡、左侧显示器高于手牌顶沿、3 名同事立牌与锅块清晰可见 |
| **R1 公共底座** | 精简 `ShiftPixelStyle.h`，新增 `ShiftUIThemeDataAsset`（`DA_ShiftUITheme`）与 `ShiftPixelWidgetUtils`（含 3D 投影与安全区 Clamp） | C++ 编译零报错，旧 HUD 仍可运行 |
| **R2 原子与白板/状态** | 重构 `ShiftCardWidget` (`WBP_Card`)，新增 `ShiftColleagueBadgeWidget` (`WBP_ColleagueBadge`)、`ShiftStatusBarWidget` (`WBP_StatusBar`)、`ShiftWhiteboardWidget` (`WBP_WhiteboardSchedule`) | 白板在 3D 场景中正确显示日期、6 阶段灯、当日 KPI 与表里态磁贴 |
| **R3 双通道对话与抉择** | 新增 `ShiftSpeechBubbleWidget` (`WBP_WorldSpeechBubble`)、`ShiftDesktopIMWidget` (`WBP_DesktopIM`)、`ShiftChoicePanelWidget` (`WBP_ChoiceDeckBar`) | 独立控件编译零 Warning，绑定 100% 对齐 |
| **R4 手牌/底栏/弹窗** | 新增 `ShiftHandTrayWidget` (`WBP_HandTray`, 按 `InstanceId` 差量复用)、`ShiftBottomDockWidget` (`WBP_BottomDock`)、`ShiftModalOverlayWidget` (`WBP_ModalOverlay`) | 翻牌原地刷新不闪烁，`BP_OnCardFlipped` 正常触发 |
| **R5 主壳切换与回归** | 精简 `ShiftMainWidget` 与 `WBP_MainHUD`，接入 3D 锚点投影、在座/电脑双通道路由、宽容双热区出牌，完成全流程 QA 验收 | 全局 0 `FindWidget`；1280×720 与 1920×1080 下清晰锐利、0 穿模、0 裁切、全周闭环打通 |
