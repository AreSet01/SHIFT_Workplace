# 04 · API 文档：`Stage3D/` 3D 工位舞台与表现层 [Step 11]

> **覆盖文件及推荐编写顺序**：
> 1. `Source/shift/Stage3D/ShiftOfficeStageActor.h/.cpp`（**Step 11A** · 工位相机、变脸红白灯光、震屏）
> 2. `Source/shift/Stage3D/ShiftColleagueSpotActor.h/.cpp`（**Step 11B** · 同事 3D 白盒占位与头顶锅块）
>
> **设计定位**：实现 **“2D + 些许 3D”** 中的 3D 白盒部分。本目录全部类都是**“哑巴观众”**——只读订阅 `UShiftGameSubsystem` 的委托广播，绝不修改玩法数值。可以在 Day 5 纯 2D 闭环跑通后再于 Day 6 接入，以后也能直接替换为精模场景和角色模型。

---

## 一、 【设计思路（新手必看：2D 和 3D 怎么合到一起？）】

1. **为什么 2D 界面后能看到 3D 场景？**  
   在 UE5 里，屏幕上画出的画面 = **当前相机拍到的 3D 世界** + **叠加在最顶层的 2D UMG 控件**。只要 `WBP_MainHUD` 中间留空透明，玩家就能直接看到后面 3D 世界里的办公桌和同事！
2. **相机怎么对准工位？**  
   不需要给玩家生成第三人称走路小人，也不需要写 WASD 移动。我们在关卡里摆一个 `AShiftOfficeStageActor`，它自带一台固定机位的 `UCameraComponent`。开局时 `ShiftGameMode` 调一句 `PlayerController->SetViewTarget(StageActor)`，屏幕视角就稳稳坐在工位上了。
3. **3D 怎么跟 `Shift` 变脸同步？**  
   `ShiftOfficeStageActor` 在 `BeginPlay()` 里向 `UShiftGameSubsystem` 订阅 `OnFaceModeChanged` 和 `OnFeedbackTriggered`。以后每次你按 `Shift` 键或扣血时，大脑一广播，3D 灯光立刻变暗红、相机立刻抖一下。

---

## 二、 `Stage3D/ShiftOfficeStageActor.h / .cpp` [Step 11A]

放置在关卡 `ShiftMap` 中的工位主控舞台 Actor（全关卡只放 1 个）。

### 2.1 完整类声明（Properties + Functions）
```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShiftOfficeStageActor.generated.h"

class UCameraComponent;
class UStaticMeshComponent;
class UPointLightComponent;

UCLASS()
class SHIFT_API AShiftOfficeStageActor : public AActor
{
    GENERATED_BODY()

public:
    AShiftOfficeStageActor();

    // =========================================================================
    // 1. Properties：3D 组件指针、视觉可调参数与内部震屏状态
    // =========================================================================

    // --- 3D 舞台组件 (VisibleAnywhere 只读组件树，可在蓝图微调位置) ---
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
    TObjectPtr<USceneComponent> StageRoot;

    /** 玩家工位固定第一人称摄像机 */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
    TObjectPtr<UCameraComponent> DeskCamera;

    /** 办公桌白盒几何体（默认加载引擎 Cube 缩放成桌面） */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
    TObjectPtr<UStaticMeshComponent> DeskMesh;

    /** 桌面显示屏白盒占位（正对镜头，位于 2D 事件框后方景深处） */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
    TObjectPtr<UStaticMeshComponent> MonitorMesh;

    /** 主氛围点光源：随 Shift 变脸在冷白与暗红之间切换 */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
    TObjectPtr<UPointLightComponent> OfficeMainLight;

    // --- 灯光与震屏可调参数 (EditAnywhere 关卡实例可直接调整) ---
    /** 老实认怂态灯光颜色（冷白日常光） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
    FLinearColor NormalLightColor = FLinearColor(0.85f, 0.92f, 1.0f, 1.0f);

    /** 腹黑/变脸态灯光颜色（高对比警示暗红） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
    FLinearColor DarkFaceLightColor = FLinearColor(1.0f, 0.16f, 0.24f, 1.0f);

    /** 常态光强 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
    float NormalLightIntensity = 3000.0f;

    /** 腹黑态光强 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
    float DarkLightIntensity = 5000.0f;

    /** 相机震屏持续时间（秒） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Shake")
    float ShakeDuration = 0.25f;

    /** 相机震屏最大位移幅度（cm） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Shake")
    float ShakeAmplitude = 3.5f;

    // =========================================================================
    // 2. Functions：生命周期、灯光与震屏控制
    // =========================================================================

    virtual void Tick(float DeltaTime) override;

    /** 切换 3D 工位光照（冷白老实态 <-> 暗红腹黑态） */
    UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D")
    void SetDarkFaceLighting(bool bIsDarkMode);

    /** 触发一次工位相机抖动 */
    UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D")
    void TriggerStageCameraShake();

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    // --- 内部状态属性 ---
    /** 记录相机初始相对位置，震屏结束后精确复位 */
    FVector InitialCameraRelativeLocation = FVector::ZeroVector;
    /** 剩余震屏时间（<= 0 时停止抖动） */
    float RemainingShakeTime = 0.0f;

    // --- Subsystem 委托回调 ---
    UFUNCTION()
    void OnFaceModeChangedHandler(bool bIsDarkMode, bool bIsInstantShift);

    UFUNCTION()
    void OnFeedbackTriggeredHandler(bool bTriggerShake, const FText& EchoText);
};
```

### 2.2 `.cpp` 编写顺序
1. **构造函数 `AShiftOfficeStageActor()`**：开启 `PrimaryActorTick.bCanEverTick = true;`，创建 5 个组件并挂接层级（`StageRoot` $\rightarrow$ `DeskCamera`, `DeskMesh`, `MonitorMesh`, `OfficeMainLight`），用 `ConstructorHelpers::FObjectFinder<UStaticMesh>(TEXT("/Engine/BasicShapes/Cube"))` 给桌面和显示器挂上基础 Cube 占位。
2. **`BeginPlay()` & `EndPlay()`**：记录 `InitialCameraRelativeLocation = DeskCamera->GetRelativeLocation();`；订阅 `UShiftGameSubsystem` 的 `OnFaceModeChanged` 和 `OnFeedbackTriggered` 并同步一次初始灯光；`EndPlay()` 中解绑委托。
3. **`SetDarkFaceLighting` & `TriggerStageCameraShake`**：设置光源颜色与强度，或重置 `RemainingShakeTime = ShakeDuration;`。
4. **`Tick(float DeltaTime)`**：若 `RemainingShakeTime > 0`，`RemainingShakeTime -= DeltaTime;` 并对 `DeskCamera` 施加随机小偏移；归零后还原 `InitialCameraRelativeLocation`。

---

## 三、 `Stage3D/ShiftColleagueSpotActor.h / .cpp` [Step 11B]

场景中放置 **3 个实例**，在 Details 面板中将 `BoundColleagueId` 分别设为 `Li`（左前工位）、`Zhang`（右前工位）、`Chen`（中远工位）。

### 3.1 完整类声明（Properties + Functions）
```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/ShiftTypes.h"
#include "ShiftColleagueSpotActor.generated.h"

class UStaticMeshComponent;

UCLASS()
class SHIFT_API AShiftColleagueSpotActor : public AActor
{
    GENERATED_BODY()

public:
    AShiftColleagueSpotActor();

    // =========================================================================
    // 1. Properties：工位绑定标识与 3D 白盒组件
    // =========================================================================

    /** 该工位绑定的替罪羊同事（在关卡细节面板分别设为 Li / Zhang / Chen） */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Config")
    EShiftColleagueId BoundColleagueId = EShiftColleagueId::Li;

    /** 根节点 */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
    TObjectPtr<USceneComponent> SpotRoot;

    /** 同事工位桌面几何体占位 */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
    TObjectPtr<UStaticMeshComponent> SpotDeskMesh;

    /** 同事身体占位白盒（默认使用引擎 Cylinder，发火离场时隐藏） */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
    TObjectPtr<UStaticMeshComponent> ColleagueBodyMesh;

    /** 同事头顶悬浮的 3 颗 3D 锅块白盒（长度固定为 3，按 CurrentBlame 显隐） */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
    TArray<TObjectPtr<UStaticMeshComponent>> PotPipMeshes;

    // =========================================================================
    // 2. Functions：视觉刷新与委托监听
    // =========================================================================

    /** 刷新当前工位的 3D 表现（同事在岗显隐 + 头顶 0~3 颗锅块显隐） */
    UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D")
    void RefreshSpotVisual(int32 CurrentBlame, bool bIsLeaves);

    /** 蓝图扩展钩子（后续可在此挂载受惊动画、材质变红警告或爆煲粒子） */
    UFUNCTION(BlueprintImplementableEvent, Category = "Shift|Stage3D")
    void BP_OnSpotVisualRefreshed(int32 CurrentBlame, bool bIsLeaves);

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    UFUNCTION()
    void OnColleagueUpdatedHandler(EShiftColleagueId ColleagueId, int32 NewBlame, bool bIsLeave);

    UFUNCTION()
    void OnStateChangedHandler();
};
```

### 3.2 `.cpp` 编写顺序与镜头摆放建议
1. **构造函数 `AShiftColleagueSpotActor()`**：创建 `SpotRoot`、`SpotDeskMesh`、`ColleagueBodyMesh`（加载 `/Engine/BasicShapes/Cylinder`），并用循环创建 3 个 `PotPipMeshes[0..2]`（加载 `/Engine/BasicShapes/Cube`，缩放 `0.25`，沿 Y 轴居中横排在身体上方 `Z = 140` 处），默认 `SetVisibility(false)`。
2. **`BeginPlay()` & `EndPlay()`**：订阅 `OnColleagueUpdated` 和 `OnStateChanged`（保证开局重开或跨天消锅时也能同步），并立即调用一次 `OnStateChangedHandler()` 初始化当前显隐；`EndPlay()` 中解绑。
3. **`RefreshSpotVisual(int32 CurrentBlame, bool bIsLeaves)`**：
   - `ColleagueBodyMesh->SetVisibility(!bIsLeaves);`
   - 对 `i = 0..2`：`PotPipMeshes[i]->SetVisibility(!bIsLeaves && i < CurrentBlame);`
   - 调用 `BP_OnSpotVisualRefreshed(CurrentBlame, bIsLeaves);`。
4. **关卡摆放构图建议 (`ShiftMap.umap`)**：
   - `DeskCamera` 略微向下俯角约 `-8°`：3D 办公桌贴屏幕下沿（刚好衬在底部手牌背后）；3 个 `ShiftColleagueSpotActor` 分别摆放在相机前方 **左侧（小李）、右侧（老张）、中远偏左或偏右（陈哥）**，避开屏幕正中央 `Panel_EventBox` 的遮挡区。
