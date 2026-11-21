# 03 · API 文档：`UI/` 2D 交互与 UMG 白盒基类 [Step 6 ~ Step 8]

> **覆盖文件及推荐编写顺序**：
> 1. `Source/shift/UI/ShiftCardDragDropOp.h/.cpp`（**Step 6** · 拖拽快递盒）
> 2. `Source/shift/UI/ShiftCardWidget.h/.cpp`（**Step 7** · 单张手牌控件）
> 3. `Source/shift/UI/ShiftMainWidget.h/.cpp`（**Step 8** · 全屏透明主界面）
>
> **白盒与演进约定**：所有交互逻辑（起拖、取消归位、Drop 出牌、右键翻面、按钮自动绑定）全写在 C++ 基类里；编辑器蓝图 `WBP_Card` 和 `WBP_MainHUD` **只需要摆控件并起对名字**，不用连蓝图逻辑线。

---

## 一、 【设计思路（新手必看：UMG 拖拽和绑定怎么玩）】

很多新手第一次用 UE5 UMG 做卡牌拖拽会晕，其实原理只有三步：
1. **点住手牌 (`ShiftCardWidget`)**：左键按住拖出几像素后，UE 会回调 `NativeOnDragDetected`。此时我们生成一个“快递盒”（`UShiftCardDragDropOp`），把这张牌是第几张（`HandIndex`）装进去，再把原手牌变半透明。
2. **拖到主界面 (`ShiftMainWidget`)**：主界面铺满全屏但中间透明。当鼠标拖过它上方时，C++ 算一下鼠标在不在 `Panel_EventBox`（中央事件框）的矩形范围内；如果在框内松手（`NativeOnDrop`），就拆开快递盒拿出 `HandIndex`，交给 `Subsystem->TryPlayCard(HandIndex)`；如果在框外松手，就恢复原手牌透明度（容错归位）。
3. **自动连接控件 (`meta = (BindWidgetOptional)`)**：只要你在蓝图设计器里把某个文本框起名叫 `Txt_Energy`，C++ 在运行时就会**自动帮你把蓝图控件指针塞进同名变量里**；加了 `Optional` 意味着哪怕你先漏摆了一个控件，程序也不会崩溃。

---

## 二、 `UI/ShiftCardDragDropOp.h / .cpp` [Step 6]

最轻量的纯数据载体，继承 `UDragDropOperation`，**只有 Properties，没有自定义 Function**。

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/DragDropOperation.h"
#include "ShiftCardDragDropOp.generated.h"

class UShiftCardWidget;

UCLASS()
class SHIFT_API UShiftCardDragDropOp : public UDragDropOperation
{
    GENERATED_BODY()

public:
    // --- Properties ---
    /** 被拖拽卡牌在 Subsystem::GetHandCards() 中的槽位索引 */
    UPROPERTY(BlueprintReadOnly, Category = "Shift|DragDrop")
    int32 HandIndex = INDEX_NONE;

    /** 卡牌唯一实例 ID（用于 Drop 时二次校对身份，防止拖拽途中数组变动错位） */
    UPROPERTY(BlueprintReadOnly, Category = "Shift|DragDrop")
    int32 CardInstanceId = 0;

    /** 原始手牌控件弱引用（取消拖拽时用来恢复透明度） */
    UPROPERTY(BlueprintReadOnly, Category = "Shift|DragDrop")
    TWeakObjectPtr<UShiftCardWidget> SourceCardWidget;
};
```

---

## 三、 `UI/ShiftCardWidget.h / .cpp` [Step 7]

继承自 `UUserWidget`，代表底部手牌区的单张白盒手牌。

### 3.1 完整类声明（Properties + Functions）
```cpp
UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftCardWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // =========================================================================
    // 1. Properties：蓝图白盒自动绑定控件与内部状态
    // =========================================================================

    /** 卡牌标题文本框（WBP_Card 中同名控件自动绑定） */
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI")
    TObjectPtr<UTextBlock> Txt_CardTitle;

    /** 牌面台词文本框 */
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI")
    TObjectPtr<UTextBlock> Txt_Quote;

    /** 态度标签文本（显示 "认怂" 或 "甩锅"） */
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI")
    TObjectPtr<UTextBlock> Txt_SideTag;

    /** 目标同事文本（显示 "@小李" 等，无目标时隐藏或留空） */
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI")
    TObjectPtr<UTextBlock> Txt_TargetName;

    /** 适配标签文本（显示 "通用" 或 "推进/翻车"） */
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI")
    TObjectPtr<UTextBlock> Txt_FitTag;

    /** 白盒背景色块（可在 C++ 或蓝图事件中按正反面切换蓝灰/暗紫红底） */
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI")
    TObjectPtr<UBorder> Border_CardBg;

    // =========================================================================
    // 2. Functions：公开调用与虚函数重写
    // =========================================================================

    /** 由 ShiftMainWidget 重建手牌时调用，注入槽位索引与当前正反面内容 */
    UFUNCTION(BlueprintCallable, Category = "Shift|UI")
    void SetupCardView(int32 InHandIndex, const FShiftHandCardInstance& InInstance, const FShiftCardDefinition& InDef, bool bInCanPlay, bool bInIsRelevant, bool bInIsDragVisual = false);

    /** 拖拽取消或失败时恢复原控件透明度 */
    UFUNCTION(BlueprintCallable, Category = "Shift|UI")
    void RestoreFromDrag();

    int32 GetHandIndex() const { return HandIndex; }
    int32 GetCardInstanceId() const { return CardInstanceId; }

protected:
    // --- UMG 鼠标与拖拽事件重写 ---
    virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
    virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
    virtual void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;
    virtual void NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

    /** 蓝图样式刷新钩子（后续加翻牌动效或换美图时在蓝图里重写） */
    UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI")
    void BP_OnCardRefreshed(bool bIsBackSide, bool bIsPlayable, bool bIsRelevant);

private:
    // --- 内部运行时状态属性 ---
    int32 HandIndex = INDEX_NONE;
    int32 CardInstanceId = 0;
    bool bIsFlipped = false;
    bool bCanPlay = true;
    bool bIsRelevant = true;
    /** 标记当前实例是否为“拖拽鼠标跟随虚影”（虚影禁止响应二次点击） */
    bool bIsDragVisual = false;
};
```

### 3.2 `.cpp` 编写顺序（4 步搞定）
1. **`SetupCardView(...)`**：保存 6 个私有状态字段；用 `InDef` 和 `InInstance.bIsFlipped` 算出当前 `FShiftCardSide`（`bIsFlipped ? InDef.BackSide : InDef.FrontSide`），把文字写进 `Txt_CardTitle`、`Txt_Quote`（读 `Side.CardDesc`）、`Txt_SideTag`、`Txt_TargetName`（读 `Side.TargetColleagueId`）、`Txt_FitTag`；设置不可出牌时的暗淡透明度；最后调用 `BP_OnCardRefreshed(...)`。
2. **`RestoreFromDrag()`**：`SetRenderOpacity(bCanPlay ? 1.0f : 0.45f);`。
3. **`NativeOnMouseButtonDown` & `NativeOnMouseButtonDoubleClick`**：
   - 若 `bIsDragVisual` 或 `Subsystem->GetFlowState() != HandReady`，直接放行 `FReply::Unhandled()`。
   - 右键单击 / 左键双击 $\rightarrow$ `Subsystem->FlipSingleHandCard(HandIndex)`。
   - 左键按下 $\rightarrow$ `UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton)`。
4. **`NativeOnDragDetected` & `NativeOnDragCancelled`**：
   - 创建 `UShiftCardDragDropOp`，填入 `HandIndex`, `CardInstanceId`, `SourceCardWidget = this`。
   - 用 `CreateWidget<UShiftCardWidget>(GetOwningPlayer(), GetClass())` 创建只读跟随虚影（`bInIsDragVisual = true`）并设 `SetVisibility(ESlateVisibility::HitTestInvisible)` 赋给 `Op->DefaultDragVisual`；原控件 `SetRenderOpacity(0.25f)`。
   - `NativeOnDragCancelled` 里调用 `RestoreFromDrag()`。

---

## 四、 `UI/ShiftMainWidget.h / .cpp` [Step 8]

继承自 `UUserWidget`，为全屏 2D 主界面基类（中央背景透明，以透出 Day 6 接入的 3D 工位）。

### 4.1 完整类声明（Properties + Functions）
```cpp
UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftMainWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // =========================================================================
    // 1. Properties：配置属性、白盒控件绑定槽位与内部状态
    // =========================================================================

    /** 手牌子控件蓝图类（在 WBP_MainHUD 详情面板中指定 WBP_Card） */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI")
    TSubclassOf<UShiftCardWidget> CardWidgetClass;

    // --- 顶栏与状态回显 BindWidgetOptional 槽位 ---
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar") TObjectPtr<UTextBlock> Txt_Energy;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar") TObjectPtr<UTextBlock> Txt_Blame;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar") TObjectPtr<UTextBlock> Txt_KPI;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar") TObjectPtr<UTextBlock> Txt_ShiftClock;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar") TObjectPtr<UTextBlock> Txt_ColleagueLi;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar") TObjectPtr<UTextBlock> Txt_ColleagueZhang;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar") TObjectPtr<UTextBlock> Txt_ColleagueChen;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|BotBar") TObjectPtr<UTextBlock> Txt_ActionEcho;

    // --- 中央舞台：常态事件框 (兼拖拽投放热区) ---
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Stage") TObjectPtr<UWidget> Panel_EventBox;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Stage") TObjectPtr<UTextBlock> Txt_EventType;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Stage") TObjectPtr<UTextBlock> Txt_EventSpeaker;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Stage") TObjectPtr<UTextBlock> Txt_EventDialogue;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Stage") TObjectPtr<UTextBlock> Txt_EventReaction; // 显示离场拦截或答非所问生气提示
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Stage") TObjectPtr<UTextBlock> Txt_EventStatus;

    // --- 中央舞台：二段交锋抉择与揭晓面板 ---
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction") TObjectPtr<UWidget> Panel_InteractionBox;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction") TObjectPtr<UTextBlock> Txt_ResponderName;  // 优先显示 CurrentBranch.ResponderName，空则用事件发起人
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction") TObjectPtr<UTextBlock> Txt_NpcReply;       // 显示 CurrentBranch.ReplyText
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction") TObjectPtr<UWidget> Panel_ChoiceButtons;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction") TObjectPtr<UButton> Btn_KeepOption;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction") TObjectPtr<UTextBlock> Txt_KeepOptionSay;  // 优先显示 ChoiceLabel
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction") TObjectPtr<UButton> Btn_ShiftOption;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction") TObjectPtr<UTextBlock> Txt_ShiftOptionSay; // 优先显示 ChoiceLabel
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction") TObjectPtr<UWidget> Panel_ResultReveal;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction") TObjectPtr<UButton> Btn_ConfirmResult;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction") TObjectPtr<UTextBlock> Txt_ResultDetail;   // 展示 PlayerSay + ResultSummary + 数值变化

    // --- 底部手牌区与底栏按钮 ---
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Hand") TObjectPtr<UPanelWidget> Box_HandArea; // 建议 HorizontalBox
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Hand") TObjectPtr<UButton> Btn_EndPhase;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Hand") TObjectPtr<UTextBlock> Txt_EndPhaseLabel; // "下一阶段" / "硬扛摸鱼"
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|BotBar") TObjectPtr<UButton> Btn_ShiftToggle;

    // --- 模态弹窗层 ---
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Modal") TObjectPtr<UWidget> Panel_ModalOverlay;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Modal") TObjectPtr<UTextBlock> Txt_ModalTitle;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Modal") TObjectPtr<UTextBlock> Txt_ModalBody;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Modal") TObjectPtr<UTextBlock> Txt_ModalFooter;
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Modal") TObjectPtr<UButton> Btn_ModalConfirm;

    // =========================================================================
    // 2. Functions：刷新、拖拽投放与按钮回调
    // =========================================================================

    /** 从 Subsystem 拉取最新状态并全量刷新 UI */
    UFUNCTION(BlueprintCallable, Category = "Shift|UI")
    void RefreshAllUI();

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    // --- 中央事件区 Drop 接收重写 ---
    virtual bool NativeOnDragOver(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
    virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
    virtual void NativeOnDragLeave(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

    // --- 供按钮 OnClicked 自动绑定的方法 ---
    UFUNCTION() void OnKeepOptionClicked();
    UFUNCTION() void OnShiftOptionClicked();
    UFUNCTION() void OnConfirmResultClicked();
    UFUNCTION() void OnEndPhaseClicked();
    UFUNCTION() void OnShiftButtonClicked();
    UFUNCTION() void OnModalConfirmClicked();

    // --- 蓝图动画/样式扩展钩子 ---
    UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI") void BP_OnDropZoneHoverChanged(bool bIsHovered);
    UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI") void BP_OnFaceModeChanged(bool bIsDarkMode, bool bIsInstantShift);
    UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI") void BP_OnFeedbackTriggered(bool bShake, const FText& EchoText);

private:
    // --- 内部运行时状态与定时器 ---
    /** 记录上次拖拽是否悬停在事件框上，避免每帧重复触发 BP_OnDropZoneHoverChanged */
    bool bIsDropZoneHovered = false;
    /** 底栏回显文字自动消失定时器（1秒后清空 Txt_ActionEcho） */
    FTimerHandle EchoClearTimerHandle;

    // --- Subsystem 委托回调 ---
    UFUNCTION() void HandleSubsystemStateChanged();
    UFUNCTION() void HandleSubsystemFaceModeChanged(bool bIsDarkMode, bool bIsInstantShift);
    UFUNCTION() void HandleSubsystemFeedback(bool bShake, const FText& EchoText);

    /** 判断屏幕坐标是否落在 Panel_EventBox 的几何包围盒内 */
    bool IsPointerOverEventBox(const FDragDropEvent& InDragDropEvent) const;
};
```

### 4.2 `.cpp` 编写顺序（4 步搞定）
1. **`NativeConstruct()` & `NativeDestruct()`**：
   - 在 `NativeConstruct()` 中获取 `UShiftGameSubsystem`，用 `AddDynamic` 订阅 `OnStateChanged`, `OnFaceModeChanged`, `OnFeedbackTriggered`；同时判空并绑定 6 个 `UButton` 的 `OnClicked` 事件；最后主动调一次 `RefreshAllUI()`。
   - 在 `NativeDestruct()` 中清理定时器 `EchoClearTimerHandle` 并全部 `RemoveDynamic` 解绑。
2. **`RefreshAllUI()`（照着状态机填控件）**：
   - **顶栏**：读取 `GetPlayerAttributes()` 格式化写出精力 `Energy/Max`、黑锅 `Blame/Max`、KPI `KPI/Max`、班次钟及 3 位同事 `CurrentBlame` 文本。
   - **中央舞台显隐切换**：根据 `Subsystem->GetFlowState()` 互斥控制 `Panel_EventBox`（`HandReady` 显示）、`Panel_InteractionBox`（`ShiftChoosing` / `ShiftResult` 显示，内部再切换 `Panel_ChoiceButtons` 与 `Panel_ResultReveal`）、`Panel_ModalOverlay`（`ModalPopup` 显示，正文拼接 `ModalData.BodyText`）。
   - **手牌区重建**：先 `Box_HandArea->ClearChildren()`，再遍历 `Subsystem->GetHandCards()` 创建 `CardWidgetClass` 实例并调用 `SetupCardView(...)` 加入 `Box_HandArea`。
3. **拖拽投放 (`NativeOnDragOver` / `NativeOnDrop` / `NativeOnDragLeave`)**：
   - 用 `Panel_EventBox->GetCachedGeometry().IsUnderLocation(InDragDropEvent.GetScreenSpacePosition())` 判断鼠标是否在事件框内。
   - 仅当 `bIsHovered != bIsDropZoneHovered` 时更新并调用 `BP_OnDropZoneHoverChanged(bIsHovered)`。
   - `NativeOnDrop` 里校验 `Op->CardInstanceId` 与 `HandCards[Op->HandIndex]` 一致后调 `TryPlayCard(Op->HandIndex)`；在框外松手则调 `Op->SourceCardWidget->RestoreFromDrag()` 返回 `false`。
4. **防卡死安全处理 (`HandleSubsystemStateChanged`)**：
   - 若 `FlowState != HandReady && FSlateApplication::Get().IsDragDropping()`，调 `FSlateApplication::Get().CancelDragDrop()` 立即撤销拖拽虚影，再刷新界面。

---

## 五、 【新手必看：编辑器白盒 UMG 控件树结构图】 [Step 10]

在编辑器创建 `WBP_Card` 和 `WBP_MainHUD` 时，直接按下面树状结构拖控件、改对名字即可（**千万不要把全屏画布底色涂实**）：

```text
WBP_Card (父类选 UShiftCardWidget)
└── Border_CardBg [Border] (尺寸建议 180 x 230)
    └── VerticalBox
        ├── Txt_CardTitle [TextBlock]
        ├── Txt_FitTag [TextBlock]       // 显示 [通用] / [冲刺·翻车]
        ├── Txt_Quote [TextBlock]        // 开启 AutoWrapText 自动换行
        └── HorizontalBox
            ├── Txt_SideTag [TextBlock]  // "认怂" / "甩锅"
            └── Txt_TargetName [TextBlock]
```

```text
WBP_MainHUD (父类选 UShiftMainWidget，根 CanvasPanel 保持透明无背景！)
└── CanvasPanel
    ├── [顶部条] HorizontalBox (锚点：顶部横向拉伸，高约 70)
    │   ├── Txt_Energy / Txt_Blame / Txt_KPI [TextBlock]
    │   ├── Txt_ShiftClock [TextBlock]
    │   └── Txt_ColleagueLi / Txt_ColleagueZhang / Txt_ColleagueChen [TextBlock]
    │
    ├── [中央常态框] Panel_EventBox [Border] (锚点：正中偏上，半透明深色底)
    │   └── VerticalBox
    │       ├── Txt_EventType / Txt_EventSpeaker [TextBlock]
    │       ├── Txt_EventDialogue [TextBlock]
    │       ├── Txt_EventReaction [TextBlock]
    │       └── Txt_EventStatus [TextBlock]
    │
    ├── [中央交锋框] Panel_InteractionBox [Border] (锚点：正中偏上，默认 Collapsed)
    │   └── VerticalBox
    │       ├── Txt_ResponderName / Txt_NpcReply [TextBlock]
    │       ├── Panel_ChoiceButtons [HorizontalBox]
    │       │   ├── Btn_KeepOption [Button] -> 内嵌 Txt_KeepOptionSay [TextBlock]
    │       │   └── Btn_ShiftOption [Button] -> 内嵌 Txt_ShiftOptionSay [TextBlock]
    │       └── Panel_ResultReveal [VerticalBox]
    │           ├── Txt_ResultDetail [TextBlock]
    │           └── Btn_ConfirmResult [Button]
    │
    ├── [底部手牌区] HorizontalBox (锚点：底部居中)
    │   ├── Box_HandArea [HorizontalBox] (动态生成 WBP_Card)
    │   └── Btn_EndPhase [Button] -> 内嵌 Txt_EndPhaseLabel [TextBlock]
    │
    ├── [最底操作条] HorizontalBox (锚点：底部贴边)
    │   ├── Btn_ShiftToggle [Button]
    │   └── Txt_ActionEcho [TextBlock]
    │
    └── [模态弹窗遮罩] Panel_ModalOverlay [Border] (锚点：全屏拉伸，半透明黑底，ZOrder 最高)
        └── VerticalBox (居中)
            ├── Txt_ModalTitle [TextBlock]
            ├── Txt_ModalBody [TextBlock]
            ├── Txt_ModalFooter [TextBlock]
            └── Btn_ModalConfirm [Button]
```
