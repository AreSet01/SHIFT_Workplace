#pragma once

#include "CoreMinimal.h"
#include "Core/ShiftTypes.h"
#include "Engine/TimerHandle.h"
#include "GameFramework/Actor.h"
#include "ShiftOfficeStageActor.generated.h"

class UCameraComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class URectLightComponent;
class USpotLightComponent;
class UWidgetComponent;
class UShiftStatusBarWidget;
class UShiftWhiteboardWidget;
class UShiftUIThemeDataAsset;
class ADirectionalLight;
class UMaterialInstanceDynamic;

/**
 * 3D 工位主控舞台 Actor（全关卡放置 1 个）：
 * 作为“哑巴观众”只读订阅 UShiftGameSubsystem 委托，负责固定工位相机视角、
 * Shift 变脸红白氛围灯 + FOV 微推近、受击/变脸相机震屏，以及随班次推进的窗外时段天光。
 */
UCLASS(Blueprintable)
class SHIFT_API AShiftOfficeStageActor : public AActor
{
	GENERATED_BODY()

public:
	AShiftOfficeStageActor();

	// =========================================================================
	// 1. Properties：3D 组件树与视觉可调参数
	// =========================================================================

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<USceneComponent> StageRoot;

	/** 玩家工位固定第一人称摄像机 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<UCameraComponent> DeskCamera;

	/** 玩家前景办公桌几何体（衬于底部手牌后方） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<UStaticMeshComponent> DeskMesh;

	/** 玩家桌面显示器占位（V3 移至左偏前抬高位，高于手牌顶沿、避开正中白板，作为远端职聊载体） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<UStaticMeshComponent> MonitorMesh;

	/** [V3 增量] 电脑职聊弹窗投影锚点（位于左偏前显示器屏幕中心偏上方，供 UShiftMainWidget 对齐 WBP_DesktopIM） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Anchors")
	TObjectPtr<USceneComponent> MonitorPopupAnchor;

	/** [V3.1 增量] 玩家 3D 电脑显示器 World-Space 状态屏组件（承载精力/黑锅仪表 WBP_StatusBar，紧贴 MonitorMesh 屏幕面） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Monitor")
	TObjectPtr<UWidgetComponent> MonitorStatusWidgetComp;

	/** [V3.1 增量] 电脑状态屏控件蓝图类（指定 WBP_StatusBar；为空时自动回退加载） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Monitor")
	TSubclassOf<UShiftStatusBarWidget> MonitorStatusWidgetClass;

	/** [V3 增量] 正中后景 3D 白板 World-Space 日程/KPI 看板组件（紧贴关卡正中 SM_Whiteboard 书写面，可在细节面板微调） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Whiteboard")
	TObjectPtr<UWidgetComponent> WhiteboardWidgetComp;

	/** [V3 增量] 白板看板控件蓝图类（指定 WBP_WhiteboardSchedule；为空时运行时自动回退加载） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Whiteboard")
	TSubclassOf<UShiftWhiteboardWidget> WhiteboardWidgetClass;

	/** [V3 增量] 白板看板主题资产（指定 DA_ShiftUITheme；为空时自动回退加载或构造临时默认主题） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Whiteboard")
	TObjectPtr<UShiftUIThemeDataAsset> UIThemeAsset;

	/** [V3.2 增量] 白板操作回显横幅持续显示时长（秒），醒目停留便于玩家阅读结算反馈 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Whiteboard", meta = (ClampMin = "1.5", ClampMax = "20.0"))
	float WhiteboardEchoDuration = 6.5f;

	/** 主氛围点光源：随 Shift 变脸在冷白日常光与高对比暗红之间切换 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<UPointLightComponent> OfficeMainLight;

	/** 后侧漫画轮廓补光：腹黑态亮起暗紫/深红边光强化舞台戏剧感 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<UPointLightComponent> DarkFaceRimLight;

	/** 前排天花板条形灯盘向下矩形面光（唯一主投阴影光源，彻底避免点光源反照天花板光斑与双影） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<URectLightComponent> CeilingLightFront;

	/** 后排天花板条形灯盘向下矩形面光（无阴影均匀补亮后场工位、白板与绿植） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<URectLightComponent> CeilingLightBack;

	/** 玩家桌面左侧台灯暖光聚光灯（柔和照亮左侧文件与键盘，不产生竞态双重阴影） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<USpotLightComponent> DeskLampLight;

	// --- 灯光可调参数 ---
	/** 老实认怂态灯光颜色（冷白日常光） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	FLinearColor NormalLightColor = FLinearColor(0.86f, 0.93f, 1.0f, 1.0f);

	/** 腹黑/变脸态主光颜色（高对比警示暗红） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	FLinearColor DarkFaceLightColor = FLinearColor(1.0f, 0.14f, 0.24f, 1.0f);

	/** 腹黑/变脸态后侧边缘光颜色（漫画深紫，对齐 shift_comic32 色盘） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	FLinearColor DarkRimLightColor = FLinearColor(0.66f, 0.14f, 0.96f, 1.0f);

	/** 常态室内环境漫反射补光强（Unitless，不投阴影且远离天花板防止光斑） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	float NormalLightIntensity = 360.0f;

	/** 腹黑态主补光强（Unitless） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	float DarkLightIntensity = 1800.0f;

	/** 常态后侧补光强 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	float NormalRimIntensity = 160.0f;

	/** 腹黑态后侧边光强 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	float DarkRimIntensity = 3600.0f;

	/** 天花板矩形灯盘常态强度（Unitless，单灯向下照亮办公室） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	float CeilingRectNormalIntensity = 2600.0f;

	/** 天花板矩形灯盘腹黑态强度（Unitless） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	float CeilingRectDarkIntensity = 1900.0f;

	/** 玩家台灯暖白光色（约 3000K） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	FLinearColor DeskLampColor = FLinearColor(1.0f, 0.84f, 0.58f, 1.0f);

	/** 玩家台灯常态亮度（Unitless） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	float DeskLampNormalIntensity = 1600.0f;

	/** 玩家台灯腹黑态压暗亮度（Unitless） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	float DeskLampDarkIntensity = 650.0f;

	/** 灯光与视角过渡速度 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting", meta = (ClampMin = "1.0"))
	float VisualBlendSpeed = 12.0f;

	// --- 时段天光联动（早会 -> 午后 -> 傍晚 -> 加班夜色） ---
	/** 可选指定关卡定向日光；为空时 BeginPlay 自动查找关卡中的首个 DirectionalLight */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|TimeOfDay")
	TObjectPtr<ADirectionalLight> SunDirectionalLight;

	/** 是否随班次 PhaseIndex 自动调整日光角度与色温 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|TimeOfDay")
	bool bDriveSunByShiftPhase = true;

	/** 腹黑变脸态下日光压暗倍率（让室内暗红/暗紫氛围光更突出） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|TimeOfDay", meta = (ClampMin = "0.05", ClampMax = "1.0"))
	float DarkModeSunDimMultiplier = 0.35f;

	// --- 相机 FOV 与震屏可调参数 ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Camera", meta = (ClampMin = "35.0", ClampMax = "95.0"))
	float NormalCameraFOV = 62.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Camera", meta = (ClampMin = "35.0", ClampMax = "95.0"))
	float DarkFaceCameraFOV = 58.0f;

	/** 开始标题界面广角定场机位相对偏移（稍微拉远抬高，全景收入工位、白板与三位同事） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|TitleCamera")
	FVector TitleCameraLocationOffset = FVector(-36.0f, 0.0f, 15.0f);

	/** 开始标题界面相机俯仰微调（度） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|TitleCamera")
	FRotator TitleCameraRotationOffset = FRotator(1.8f, 0.0f, 0.0f);

	/** 开始标题界面 FOV 增量（度） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|TitleCamera")
	float TitleCameraFOVOffset = 5.5f;

	/** 开始标题界面镜头轻微呼吸摇移幅度（度） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|TitleCamera")
	float TitleCameraSwayYawAmp = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|TitleCamera")
	float TitleCameraSwayPitchAmp = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|TitleCamera")
	float TitleCameraSwaySpeed = 0.42f;

	/** 点击打卡上班后，从标题机位推镜落座到工位机位的插值速度（约 0.55s 完成） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|TitleCamera", meta = (ClampMin = "1.0", ClampMax = "20.0"))
	float TitleCameraBlendSpeed = 5.8f;

	/** 相机震屏持续时间（秒） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Shake", meta = (ClampMin = "0.05"))
	float ShakeDuration = 0.25f;

	/** 相机震屏最大位移幅度（cm） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Shake", meta = (ClampMin = "0.0"))
	float ShakeAmplitude = 3.5f;

	// --- RTS 式边缘巡视环顾参数（左右环顾 + 抬头低头，限定在工位室内安全视野内） ---
	/** 是否启用鼠标贴边 RTS 式场景巡视环顾 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround")
	bool bEnableEdgeLookAround = true;

	/** 向左环顾最大偏航角（度） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "0.0", ClampMax = "60.0"))
	float MaxLookYawLeft = 30.0f;

	/** 向右环顾最大偏航角（度） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "0.0", ClampMax = "60.0"))
	float MaxLookYawRight = 30.0f;

	/** 抬头最大仰角增量（度，叠加在基础俯角之上） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "0.0", ClampMax = "40.0"))
	float MaxLookPitchUp = 22.0f;

	/** 低头最大俯角增量（度，叠加在基础俯角之上） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "0.0", ClampMax = "30.0"))
	float MaxLookPitchDown = 16.0f;

	/** 左右屏幕边缘触发巡视的热区占比（0.02 ~ 0.20） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "0.02", ClampMax = "0.20"))
	float EdgePanZoneX = 0.065f;

	/** 上下屏幕边缘触发抬头/低头的热区占比（0.02 ~ 0.20） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "0.02", ClampMax = "0.20"))
	float EdgePanZoneY = 0.075f;

	/** 正视工位起步时需在屏幕边缘持续悬停的容错时长（秒），已偏离中心回看时免等待 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float EdgePanHoverDelay = 0.5f;

	/** 边缘最外侧时的水平环顾转速（度/秒） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "5.0", ClampMax = "180.0"))
	float EdgePanYawSpeed = 52.0f;

	/** 边缘最外侧时的抬头/低头转速（度/秒） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "5.0", ClampMax = "120.0"))
	float EdgePanPitchSpeed = 40.0f;

	/** 巡视视角平滑插值速度 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "1.0", ClampMax = "30.0"))
	float LookInterpSpeed = 8.5f;

	/** 触发一键回正时的归位速度 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "1.0", ClampMax = "30.0"))
	float LookRecenterInterpSpeed = 11.0f;

	/** 回滑至中心附近且鼠标离开边缘时的磁吸归零阈值（度） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float CenterSnapAngleDeg = 2.5f;

	/** UI 开始隐去/虚化的视角偏离起始角（度） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "0.2", ClampMax = "15.0"))
	float UIFadeStartAngleDeg = 1.5f;

	/** UI 完全隐藏对话并满虚化卡牌的视角偏离角（度） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "1.0", ClampMax = "30.0"))
	float UIFadeFullAngleDeg = 7.5f;

	/** 左右环顾时附带的轻微探身横向视差（cm） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "0.0", ClampMax = "25.0"))
	float LookParallaxShiftY = 8.0f;

	// =========================================================================
	// 2. Functions：生命周期、光照与震屏控制
	// =========================================================================

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaTime) override;

	/** 切换 3D 工位光照（冷白老实态 <-> 暗红腹黑态） */
	UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D")
	void SetDarkFaceLighting(bool bIsDarkMode);

	/** 根据当前班次阶段推进窗外日光与色温 */
	UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D")
	void ApplyPhaseLighting(int32 PhaseIndex, int32 MaxPhases);

	/** 触发一次工位相机阻尼震屏 */
	UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D")
	void TriggerStageCameraShake();

	/** [V3.6] 按交互反馈分级触发差异化 3D 镜头推拉、倾角、横向摇头、定向偏头与爆灯脉冲 */
	UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D")
	void TriggerCameraCue(const FShiftFeedbackCueData& CueData);

	/** 平滑回正工位巡视视角至默认正前方 */
	UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D|LookAround")
	void ResetLookAround(bool bInstant = false);

	/** 由 UI 告知当前鼠标是否悬停在交互控件上（仅在中心视角生效，防止选牌/点摸鱼时误触边缘巡视） */
	void SetEdgePanBlockedByUI(bool bBlocked) { bEdgePanBlockedByUI = bBlocked; }

	/** 由 UI 告知当前是否正在拖拽手牌（拖拽期间锁定正视角防止误触边缘巡视） */
	void SetDraggingCard(bool bDragging) { bExternalDraggingCard = bDragging; }

	/** 当前巡视偏离度（0 = 正对工位，1 = 已移开视角应隐藏中央对话并虚化底部卡牌/摸鱼卡） */
	UFUNCTION(BlueprintPure, Category = "Shift|Stage3D|LookAround")
	float GetLookAroundAlpha() const { return CurrentLookAwayAlpha; }

	/** 当前是否处于偏离中心的场景巡视状态 */
	UFUNCTION(BlueprintPure, Category = "Shift|Stage3D|LookAround")
	bool IsLookingAround() const { return CurrentLookAwayAlpha > 0.05f; }

	/** 获取当前视角偏移量（X = Yaw 偏移度，Y = Pitch 偏移度） */
	UFUNCTION(BlueprintPure, Category = "Shift|Stage3D|LookAround")
	FVector2D GetCurrentLookOffset() const { return FVector2D(CurrentLookYawOffset, CurrentLookPitchOffset); }

	/** 获取固定工位相机组件 */
	UFUNCTION(BlueprintPure, Category = "Shift|Stage3D")
	UCameraComponent* GetDeskCamera() const { return DeskCamera; }

	/** [V3 增量] 获取左偏前显示器职聊弹窗锚点世界坐标，供 UShiftMainWidget 屏幕投影对齐 WBP_DesktopIM */
	UFUNCTION(BlueprintPure, Category = "Shift|Stage3D")
	FVector GetMonitorPopupWorldLocation() const;

	/** 蓝图扩展钩子：变脸态切换 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|Stage3D")
	void BP_OnFaceModeVisualUpdated(bool bIsDarkMode, bool bIsInstantShift);

	/** 蓝图扩展钩子：班次天光变化 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|Stage3D")
	void BP_OnPhaseLightingUpdated(int32 PhaseIndex, float NormalizedDayProgress);

	/** 蓝图扩展钩子：受击/反馈触发 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|Stage3D")
	void BP_OnStageFeedbackTriggered(bool bTriggerShake, const FText& EchoText);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	FVector InitialCameraRelativeLocation = FVector::ZeroVector;
	FRotator InitialCameraRelativeRotation = FRotator(-6.5f, 0.0f, 0.0f);
	float RemainingShakeTime = 0.0f;
	float ActiveShakeDuration = 0.25f;
	float ActiveShakeAmplitude = 3.5f;
	bool bActiveShakeHorizontalOnly = false;

	// [V3.6] 分级镜头冲击叠加通道（FOV 推镜 / Roll 倾斜 / Pitch 点头 / Yaw 偏头看同事 / 爆灯闪白）
	float CurrentFOVPunch = 0.0f;
	float FOVPunchHoldTime = 0.0f;
	float FOVPunchRecoverSpeed = 10.0f;
	float CurrentRollPunch = 0.0f;
	float RollPunchHoldTime = 0.0f;
	float CurrentPitchPunch = 0.0f;
	float CurrentYawImpulse = 0.0f;
	float LightFlashAlpha = 0.0f;
	float LightFlashDecayRate = 6.0f;
	FLinearColor LightFlashColor = FLinearColor(1.0f, 0.20f, 0.30f, 1.0f);

	// [V5] 二段 [SHIFT] 蓄力推镜张力 + 拍桌顿帧（Hitstop）
	float ChargeTensionAlpha = 0.0f;
	float ChargeTensionElapsed = 0.0f;
	float HitstopRemaining = 0.0f;

	float TargetLookYawOffset = 0.0f;
	float TargetLookPitchOffset = 0.0f;
	float CurrentLookYawOffset = 0.0f;
	float CurrentLookPitchOffset = 0.0f;
	float CurrentLookAwayAlpha = 0.0f;
	float EdgeHoverElapsed = 0.0f;
	bool bRecenteringLook = false;
	bool bEdgePanBlockedByUI = false;
	bool bExternalDraggingCard = false;

	bool bTargetDarkMode = false;
	float CurrentDarkAlpha = 0.0f;
	float TitleCameraBlendAlpha = 0.0f;
	float TitleSwayElapsed = 0.0f;

	int32 CachedPhaseIndex = -1;
	float TargetSunIntensity = 4.0f;
	FLinearColor TargetSunColor = FLinearColor(0.95f, 0.96f, 1.0f, 1.0f);
	FRotator TargetSunRotation = FRotator(-24.0f, -25.0f, 0.0f);

	UPROPERTY(Transient)
	TObjectPtr<UShiftUIThemeDataAsset> RuntimeUITheme;

	TWeakObjectPtr<UShiftWhiteboardWidget> CachedWhiteboardWidget;
	TWeakObjectPtr<UShiftStatusBarWidget> CachedMonitorStatusWidget;
	FTimerHandle WhiteboardEchoTimerHandle;

	enum class EShiftPosterKind : uint8
	{
		Align = 0,
		KPI
	};

	struct FCachedPosterMID
	{
		TWeakObjectPtr<UMaterialInstanceDynamic> MID;
		EShiftPosterKind Kind = EShiftPosterKind::Align;
	};

	TArray<FCachedPosterMID> CachedPosterMIDs;
	bool bPostersScanned = false;

	void ScanAndCacheStagePosters();
	void RefreshLocalizedStagePosters();

	UShiftUIThemeDataAsset* ResolveUITheme();
	UShiftWhiteboardWidget* EnsureWhiteboardWidgetReady();
	UShiftStatusBarWidget* EnsureMonitorStatusWidgetReady();
	void ClearWhiteboardEcho();
	void UpdateEdgeLookAround(float DeltaTime);
	void ApplyBlendedStageVisuals(float DarkAlpha);
	void SyncAllFromSubsystem(bool bSnapLighting);
	void SyncUserSettingsFromSubsystem();

	UFUNCTION()
	void OnSettingsChangedHandler();

	UFUNCTION()
	void OnFaceModeChangedHandler(bool bIsDarkMode, bool bIsInstantShift);

	UFUNCTION()
	void OnFeedbackTriggeredHandler(bool bTriggerShake, const FText& EchoText);

	UFUNCTION()
	void OnFeedbackCueTriggeredHandler(const FShiftFeedbackCueData& CueData);

	UFUNCTION()
	void OnFeedbackClearedHandler();

	UFUNCTION()
	void OnStateChangedHandler();
};
