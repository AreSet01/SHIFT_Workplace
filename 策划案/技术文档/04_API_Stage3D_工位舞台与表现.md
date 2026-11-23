# 04 · API 文档：`Stage3D/` 2.5D 像素立牌、正中白板与 3D 工位舞台表现层 [V3]

> **覆盖文件**：
> 1. `Source/shift/Stage3D/ShiftOfficeStageActor.h/.cpp`（固定工位相机、前景键鼠/左偏前显示器与 `MonitorPopupAnchor`、正中 3D 白板 `WhiteboardWidgetComp`、冷白/暗红双光源、FOV 推近、时段日光与相机震屏）
> 2. `Source/shift/Stage3D/ShiftColleagueSpotActor.h/.cpp`（2.5D 像素立牌同事、`NameplateAnchor` / `SpeechBubbleAnchor` 投影锚点、接锅漫画挤压弹跳、爆煲倒伏离场、头顶 0~4 颗悬浮 3D 黑锅与预警晃动）
>
> **演进说明**：基础 2.5D 立牌与双光源/天光系统已在现行源码实现；标记为 **`[V3 增量]`** 的白板看板挂载、桌面显示器/键鼠重排与 3D 投影锚点将在 UI V3 场景融合重构（Step R0）中落地。

---

## 一、 设计思路（V3 场景融合：2D 与 3D 如何融为一体？）

1. **前景工位桌面重新分工（贴合玩家第一人称坐姿）**：
   - **近景下沿（`键鼠等` 区）**：机械键盘、鼠标、桌垫与咖啡杯移至更靠玩家身前的桌面近端，自然衬在屏幕底部 `WBP_HandTray` 手牌后方。
   - **左偏前抬高位（`屏幕` 区）**：玩家自己的 3D 显示器（`MonitorMesh`）移至桌面**左侧中前区**并适当垫高至底部手牌顶沿之上，微微朝向镜头；既不遮挡正中后景白板，又成为不在座角色（总监/主管/老板/HR）发来职聊消息的天然物理载体（通过 `MonitorPopupAnchor` 弹出锐利 2D `WBP_DesktopIM` 弹窗，平时屏幕表面也可通过 `MonitorScreenWidgetComp` 展示待机桌面）。
2. **中后景正中央：3D 白板看板（`SM_Whiteboard` + `WhiteboardWidgetComp`）**：
   - 白板挪至镜头**正中央后景**，正对摄像机；其表面紧贴一个 `Space = World` 的 `UWidgetComponent`，直接渲染 `WBP_WhiteboardSchedule`（**星期/打卡时间 + 6 格班次进度灯 + 当日 KPI 目标进度条 + 表/里态磁贴**），自然享有 3D 景深透视与办公室氛围光影。
3. **两翼错开的 2.5D 同事立牌 + 3D 锚点投影**：
   - 3 个 `AShiftColleagueSpotActor` 围绕正中白板错开摆放于左右两翼（保证白板主书写区 0 遮挡）。
   - 每个工位提供两个 `USceneComponent` 锚点：**`NameplateAnchor`**（底座前，锚定紧凑无头像铭牌 `WBP_ColleagueBadge`）与 **`SpeechBubbleAnchor`**（头侧嘴边，锚定漫画气泡 `WBP_WorldSpeechBubble`），由 2D HUD 每帧 `ProjectWorldToScreen` 精准贴合，实现“长在角色身上 + 100% 锐利像素字体 + 0 穿模”。

---

## 二、 `Stage3D/ShiftOfficeStageActor.h / .cpp` [Step 11A + V3 增量]

放置在关卡 `ShiftMap` 中的工位主控舞台 Actor（全关卡只放 1 个，`UCLASS(Blueprintable)`）。

### 2.1 完整类声明（Properties + Functions）

```cpp
UCLASS(Blueprintable)
class SHIFT_API AShiftOfficeStageActor : public AActor
{
    GENERATED_BODY()

public:
    AShiftOfficeStageActor();

    // =========================================================================
    // 1. Properties：3D 组件树、V3 白板/电脑挂载与视觉可调参数
    // =========================================================================

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
    TObjectPtr<USceneComponent> StageRoot;

    /** 玩家工位固定第一人称摄像机（相对位置 0,0,134，俯角 -6.5°） */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
    TObjectPtr<UCameraComponent> DeskCamera;

    /** 玩家前景办公桌几何体（近端承托键鼠区，衬于底部手牌后方） */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
    TObjectPtr<UStaticMeshComponent> DeskMesh;

    /** 玩家桌面显示器（V3 移至左偏前抬高位，高于手牌顶沿、避开正中白板，作为远端职聊载体） */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
    TObjectPtr<UStaticMeshComponent> MonitorMesh;

    /** [V3 增量] 电脑职聊弹窗投影锚点（位于左偏前显示器屏幕上方，供 UShiftMainWidget 对齐 WBP_DesktopIM） */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Anchors")
    TObjectPtr<USceneComponent> MonitorPopupAnchor;

    /** [V3.1 增量] 玩家 3D 电脑显示器 World-Space 状态屏组件（承载精力/黑锅仪表 WBP_StatusBar，紧贴 MonitorMesh 玻璃面） */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Monitor")
    TObjectPtr<UWidgetComponent> MonitorStatusWidgetComp;

    /** [V3.1 增量] 电脑状态屏控件蓝图类（指定 WBP_StatusBar） */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Monitor")
    TSubclassOf<UShiftStatusBarWidget> MonitorStatusWidgetClass;

    /** [V3 增量] 正中后景 3D 白板 World-Space 日程/KPI 看板组件（紧贴关卡正中 SM_Whiteboard 书写面） */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Whiteboard")
    TObjectPtr<UWidgetComponent> WhiteboardWidgetComp;

    /** [V3 增量] 白板看板控件蓝图类（指定 WBP_WhiteboardSchedule） */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Whiteboard")
    TSubclassOf<UShiftWhiteboardWidget> WhiteboardWidgetClass;

    /** [V3 增量] 白板看板主题资产（指定 DA_ShiftUITheme，为空时自动回退加载） */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Whiteboard")
    TObjectPtr<UShiftUIThemeDataAsset> UIThemeAsset;

    /** [V3.2 增量] 白板操作回显横幅持续显示时长（秒，C++ 默认 6.5s，ShiftMap 实例配为 8.0s） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Whiteboard", meta = (ClampMin = "1.5", ClampMax = "20.0"))
    float WhiteboardEchoDuration = 6.5f;

    /** 主氛围点光源（Unitless）：随 Shift 变脸在冷白日常光与高对比暗红之间平滑插值 */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
    TObjectPtr<UPointLightComponent> OfficeMainLight;

    /** 中后场漫画轮廓补光（Unitless）：腹黑态亮起暗紫边光强化舞台戏剧感 */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
    TObjectPtr<UPointLightComponent> DarkFaceRimLight;

    // --- 灯光可调参数 ---
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting") FLinearColor NormalLightColor = FLinearColor(0.86f, 0.93f, 1.0f, 1.0f);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting") FLinearColor DarkFaceLightColor = FLinearColor(1.0f, 0.14f, 0.24f, 1.0f);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting") FLinearColor DarkRimLightColor = FLinearColor(0.66f, 0.14f, 0.96f, 1.0f);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting") float NormalLightIntensity = 3200.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting") float DarkLightIntensity = 5800.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting") float NormalRimIntensity = 600.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting") float DarkRimIntensity = 5200.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting", meta = (ClampMin = "1.0")) float VisualBlendSpeed = 12.0f;

    // --- 时段天光联动（清晨冷光 -> 午间亮白 -> 傍晚橘黄斜阳 -> 加班深蓝夜色） ---
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|TimeOfDay") TObjectPtr<ADirectionalLight> SunDirectionalLight;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|TimeOfDay") bool bDriveSunByShiftPhase = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|TimeOfDay", meta = (ClampMin = "0.05", ClampMax = "1.0")) float DarkModeSunDimMultiplier = 0.35f;

    // --- 相机 FOV 与震屏参数 ---
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Camera", meta = (ClampMin = "35.0", ClampMax = "95.0")) float NormalCameraFOV = 62.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Camera", meta = (ClampMin = "35.0", ClampMax = "95.0")) float DarkFaceCameraFOV = 58.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Shake", meta = (ClampMin = "0.05")) float ShakeDuration = 0.25f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Shake", meta = (ClampMin = "0.0")) float ShakeAmplitude = 3.5f;

    // =========================================================================
    // 2. Functions：生命周期、白板刷新、锚点查询与蓝图扩展钩子
    // =========================================================================

    virtual void Tick(float DeltaTime) override;

    UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D") void SetDarkFaceLighting(bool bIsDarkMode);
    UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D") void ApplyPhaseLighting(int32 PhaseIndex, int32 MaxPhases);
    UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D") void TriggerStageCameraShake();
    UFUNCTION(BlueprintPure, Category = "Shift|Stage3D") UCameraComponent* GetDeskCamera() const { return DeskCamera; }

    /** [V3 增量] 获取左偏前显示器职聊弹窗锚点世界坐标，供 UShiftMainWidget 屏幕投影对齐 WBP_DesktopIM */
    UFUNCTION(BlueprintPure, Category = "Shift|Stage3D") FVector GetMonitorPopupWorldLocation() const;

    UFUNCTION(BlueprintImplementableEvent, Category = "Shift|Stage3D") void BP_OnFaceModeVisualUpdated(bool bIsDarkMode, bool bIsInstantShift);
    UFUNCTION(BlueprintImplementableEvent, Category = "Shift|Stage3D") void BP_OnPhaseLightingUpdated(int32 PhaseIndex, float NormalizedDayProgress);
    UFUNCTION(BlueprintImplementableEvent, Category = "Shift|Stage3D") void BP_OnStageFeedbackTriggered(bool bTriggerShake, const FText& EchoText);

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
};
```

### 2.2 核心行为说明
1. **委托订阅（`BeginPlay` / `EndPlay`）**：订阅 `OnFaceModeChanged`、`OnFeedbackTriggered` 与 `OnStateChanged`（三者均在 `EndPlay` 解绑）；初始化 `WhiteboardWidgetComp` 的 `UShiftWhiteboardWidget` 实例并注入 `UIThemeAsset`。
2. **白板实时同步与醒目回显（V3 / V3.2）**：每次 `SyncAllFromSubsystem()` 同步刷新 `WhiteboardWidget->RefreshFromSubsystem(GS)`（更新星期、时钟、6 格阶段灯、当日 KPI 进度，且不覆盖正在停留的回显横幅）；`OnFeedbackTriggeredHandler()` 收到非空 `EchoText` 时调用 `WhiteboardWidget->ShowActionEcho(EchoText, bTriggerShake)` 并重置 `WhiteboardEchoTimerHandle`（`ShiftMap` 实例配置 `8.0s`），到期自动隐藏。
3. **双模式灯光平滑插值与瞬间变脸冲击**：常态按 `Shift` 在 `Tick` 中用 `FInterpTo` 平滑过渡主光、暗紫轮廓光、日光压暗倍率与相机 FOV（`62°` $\leftrightarrow$ `58°`）；二段交锋当场变脸（`bIsInstantShift == true`）时瞬间置位并触发一次阻尼震屏。
4. **随班次推进的天光曲线（`ApplyPhaseLighting`）**：按 `PhaseIndex / (MaxPhases - 1)` 从清晨冷光 $\rightarrow$ 午间亮白 $\rightarrow$ 下午茶橘黄斜阳 $\rightarrow$ 加班深蓝夜色平滑推进。

---

## 三、 `Stage3D/ShiftColleagueSpotActor.h / .cpp` [Step 11B + V3 增量]

关卡中放置 **3 个实例**，分别绑定 `Li`、`Zhang`、`Chen`，围绕正中 3D 白板错开摆放在两侧工位，确保正中白板书写面无遮挡。

### 3.1 完整类声明（Properties + Functions）

```cpp
UCLASS(Blueprintable)
class SHIFT_API AShiftColleagueSpotActor : public AActor
{
    GENERATED_BODY()

public:
    AShiftColleagueSpotActor();

    static constexpr int32 MaxPotSlotCount = 4;

    // =========================================================================
    // 1. Properties：工位绑定、2.5D 立牌配置、V3 投影锚点与组件树
    // =========================================================================

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Config")
    EShiftColleagueId BoundColleagueId = EShiftColleagueId::Li;

    /** [V3 增量] 气泡延展偏好方向：true 表示位于舞台左侧（漫画气泡向右上方延展、左尖角），false 表示右侧（向左上方延展、右尖角） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Config")
    bool bBubbleExtendsRight = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Visuals") TObjectPtr<UTexture2D> ColleagueSpriteTexture;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Visuals") TObjectPtr<UMaterialInterface> StandeeBaseMaterial;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Visuals") TObjectPtr<UMaterialInterface> PotBaseMaterial;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Debug", meta = (ClampMin = "0", ClampMax = "4")) int32 EditorPreviewBlame = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Visuals") FLinearColor PotNormalColor = FLinearColor(0.08f, 0.09f, 0.14f, 1.0f);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Visuals") FLinearColor PotWarningColor = FLinearColor(0.92f, 0.18f, 0.28f, 1.0f);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Layout", meta = (ClampMin = "10.0")) float PotSpacing = 30.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Layout", meta = (ClampMin = "80.0")) float PotBaseHeight = 172.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Layout") FVector PotBaseScale = FVector(0.22f, 0.22f, 0.16f);

    // --- 3D 组件树 ---
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components") TObjectPtr<USceneComponent> SpotRoot;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components") TObjectPtr<UStaticMeshComponent> SpotDeskMesh;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components") TObjectPtr<UStaticMeshComponent> SpotMonitorMesh;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components") TObjectPtr<UStaticMeshComponent> SpotChairMesh;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components") TObjectPtr<UStaticMeshComponent> StandeeBaseMesh;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components") TObjectPtr<UStaticMeshComponent> ColleagueBodyMesh;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components") TArray<TObjectPtr<UStaticMeshComponent>> PotPipMeshes;

    // --- [V3 增量] 2D HUD 投影锚点（可在关卡细节面板微调相对偏移） ---
    /** 角色随身铭牌锚点（默认置于立牌底座前/胸口下方，承载 WBP_ColleagueBadge） */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Anchors")
    TObjectPtr<USceneComponent> NameplateAnchor;

    /** 在座同事漫画气泡锚点（默认置于立牌头部嘴侧，承载 WBP_WorldSpeechBubble） */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Anchors")
    TObjectPtr<USceneComponent> SpeechBubbleAnchor;

    // =========================================================================
    // 2. Functions：视觉刷新、锚点查询与蓝图钩子
    // =========================================================================

    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void Tick(float DeltaTime) override;

    UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D") void RefreshSpotVisual(int32 CurrentBlame, bool bIsLeaves);
    UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D") void ApplyStandeeMaterial();

    /** [V3 增量] 供 UShiftMainWidget 获取铭牌与气泡的世界坐标锚点 */
    UFUNCTION(BlueprintPure, Category = "Shift|Stage3D") FVector GetNameplateWorldLocation() const;
    UFUNCTION(BlueprintPure, Category = "Shift|Stage3D") FVector GetSpeechBubbleWorldLocation() const;
    UFUNCTION(BlueprintPure, Category = "Shift|Stage3D") bool ShouldBubbleExtendRight() const { return bBubbleExtendsRight; }

    UFUNCTION(BlueprintImplementableEvent, Category = "Shift|Stage3D") void BP_OnSpotVisualRefreshed(int32 CurrentBlame, bool bIsLeaves);

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
};
```

### 3.2 核心行为与 V3 构图规范
1. **编辑期所见即所得（`OnConstruction`）**：在编辑器视口即可直接预览 2.5D 立牌材质、4 槽锅块高度（`EditorPreviewBlame`）以及两个 V3 投影锚点位置。
2. **动态表现（`Tick` + `RefreshSpotVisual`）**：
   - 待机严格锁定 `1.0` 比例杜绝 `TF_Nearest` 像素纹理锯齿闪烁；
   - 接锅瞬间触发 `0.35s` 漫画挤压弹跳 + 新增锅块 `0.30s` 弹性过冲弹出（`0 -> 1.28 -> 1.0`）；
   - 临近爆煲（`CurrentBlame >= CachedMaxBlame - 1`）时锅块切 `PotWarningColor` 警示红并高频晃动；
   - 爆煲离场（`bIsLeaves == true`）时隐藏底座与锅块，立牌本体前倾倒伏 `-88°` 后隐藏（此后若该同事再有事件台词，将自动路由至左偏前电脑显示器职聊窗）。
3. **V3 关卡摆放构图规范 (`Content/ShiftMap.umap`)**：
   - **正中后景**：`SM_Whiteboard` 正对 `DeskCamera` 居中，挂载 `WhiteboardWidgetComp`（建议 `DrawSize = 520×300`），上方留白透出窗外城市夜景与天光。
   - **前景玩家桌面**：键鼠垫、机械键盘、鼠标、水杯移至靠玩家近端（`键鼠等` 红框区）；`MonitorMesh` 移至桌面左偏前抬高位（`屏幕` 红框区），确保底部高度略高于手牌顶沿、偏左不挡正中白板。
   - **两翼 3 位同事**：小李（左翼，`bBubbleExtendsRight = true`）、老张（右前翼，`bBubbleExtendsRight = false`）、陈哥（右后/侧翼，`bBubbleExtendsRight = false`），保证正中白板书写区与左侧电脑显示器均完整露出、无遮挡。
