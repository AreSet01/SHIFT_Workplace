#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShiftOfficeStageActor.generated.h"

class UCameraComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class ADirectionalLight;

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

	/** 玩家桌面显示器占位（偏侧摆放，避开屏幕中央事件框） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<UStaticMeshComponent> MonitorMesh;

	/** 主氛围点光源：随 Shift 变脸在冷白日常光与高对比暗红之间切换 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<UPointLightComponent> OfficeMainLight;

	/** 后侧漫画轮廓补光：腹黑态亮起暗紫/深红边光强化舞台戏剧感 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<UPointLightComponent> DarkFaceRimLight;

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

	/** 常态主光强（Unitless） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	float NormalLightIntensity = 3200.0f;

	/** 腹黑态主光强（Unitless） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	float DarkLightIntensity = 5800.0f;

	/** 常态后侧补光强 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	float NormalRimIntensity = 600.0f;

	/** 腹黑态后侧边光强 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	float DarkRimIntensity = 5200.0f;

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

	/** 相机震屏持续时间（秒） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Shake", meta = (ClampMin = "0.05"))
	float ShakeDuration = 0.25f;

	/** 相机震屏最大位移幅度（cm） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Shake", meta = (ClampMin = "0.0"))
	float ShakeAmplitude = 3.5f;

	// =========================================================================
	// 2. Functions：生命周期、光照与震屏控制
	// =========================================================================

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

	/** 获取固定工位相机组件 */
	UFUNCTION(BlueprintPure, Category = "Shift|Stage3D")
	UCameraComponent* GetDeskCamera() const { return DeskCamera; }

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
	float RemainingShakeTime = 0.0f;

	bool bTargetDarkMode = false;
	float CurrentDarkAlpha = 0.0f;

	int32 CachedPhaseIndex = -1;
	float TargetSunIntensity = 4.0f;
	FLinearColor TargetSunColor = FLinearColor(0.95f, 0.96f, 1.0f, 1.0f);
	FRotator TargetSunRotation = FRotator(-24.0f, -25.0f, 0.0f);

	void ApplyBlendedStageVisuals(float DarkAlpha);
	void SyncAllFromSubsystem(bool bSnapLighting);

	UFUNCTION()
	void OnFaceModeChangedHandler(bool bIsDarkMode, bool bIsInstantShift);

	UFUNCTION()
	void OnFeedbackTriggeredHandler(bool bTriggerShake, const FText& EchoText);

	UFUNCTION()
	void OnStateChangedHandler();
};
