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

UCLASS(Blueprintable)
class SHIFT_API AShiftOfficeStageActor : public AActor
{
	GENERATED_BODY()

public:
	AShiftOfficeStageActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<USceneComponent> StageRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<UCameraComponent> DeskCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<UStaticMeshComponent> DeskMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<UStaticMeshComponent> MonitorMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Anchors")
	TObjectPtr<USceneComponent> MonitorPopupAnchor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Monitor")
	TObjectPtr<UWidgetComponent> MonitorStatusWidgetComp;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Monitor")
	TSubclassOf<UShiftStatusBarWidget> MonitorStatusWidgetClass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Whiteboard")
	TObjectPtr<UWidgetComponent> WhiteboardWidgetComp;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Whiteboard")
	TSubclassOf<UShiftWhiteboardWidget> WhiteboardWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Whiteboard")
	TObjectPtr<UShiftUIThemeDataAsset> UIThemeAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Whiteboard", meta = (ClampMin = "1.5", ClampMax = "20.0"))
	float WhiteboardEchoDuration = 6.5f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<UPointLightComponent> OfficeMainLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<UPointLightComponent> DarkFaceRimLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<URectLightComponent> CeilingLightFront;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<URectLightComponent> CeilingLightBack;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Stage3D|Components")
	TObjectPtr<USpotLightComponent> DeskLampLight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	FLinearColor NormalLightColor = FLinearColor(0.86f, 0.93f, 1.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	FLinearColor DarkFaceLightColor = FLinearColor(1.0f, 0.14f, 0.24f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	FLinearColor DarkRimLightColor = FLinearColor(0.66f, 0.14f, 0.96f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	float NormalLightIntensity = 360.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	float DarkLightIntensity = 1800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	float NormalRimIntensity = 160.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	float DarkRimIntensity = 3600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	float CeilingRectNormalIntensity = 2600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	float CeilingRectDarkIntensity = 1900.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	FLinearColor DeskLampColor = FLinearColor(1.0f, 0.84f, 0.58f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	float DeskLampNormalIntensity = 1600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting")
	float DeskLampDarkIntensity = 650.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Lighting", meta = (ClampMin = "1.0"))
	float VisualBlendSpeed = 12.0f;

	// 为空时 BeginPlay 自动查找关卡首个 DirectionalLight
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|TimeOfDay")
	TObjectPtr<ADirectionalLight> SunDirectionalLight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|TimeOfDay")
	bool bDriveSunByShiftPhase = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|TimeOfDay", meta = (ClampMin = "0.05", ClampMax = "1.0"))
	float DarkModeSunDimMultiplier = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Camera", meta = (ClampMin = "35.0", ClampMax = "95.0"))
	float NormalCameraFOV = 62.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Camera", meta = (ClampMin = "35.0", ClampMax = "95.0"))
	float DarkFaceCameraFOV = 58.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|TitleCamera")
	FVector TitleCameraLocationOffset = FVector(-36.0f, 0.0f, 15.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|TitleCamera")
	FRotator TitleCameraRotationOffset = FRotator(1.8f, 0.0f, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|TitleCamera")
	float TitleCameraFOVOffset = 5.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|TitleCamera")
	float TitleCameraSwayYawAmp = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|TitleCamera")
	float TitleCameraSwayPitchAmp = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|TitleCamera")
	float TitleCameraSwaySpeed = 0.42f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|TitleCamera", meta = (ClampMin = "1.0", ClampMax = "20.0"))
	float TitleCameraBlendSpeed = 5.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Shake", meta = (ClampMin = "0.05"))
	float ShakeDuration = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|Shake", meta = (ClampMin = "0.0"))
	float ShakeAmplitude = 3.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround")
	bool bEnableEdgeLookAround = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "0.0", ClampMax = "60.0"))
	float MaxLookYawLeft = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "0.0", ClampMax = "60.0"))
	float MaxLookYawRight = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "0.0", ClampMax = "40.0"))
	float MaxLookPitchUp = 22.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "0.0", ClampMax = "30.0"))
	float MaxLookPitchDown = 16.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "0.02", ClampMax = "0.20"))
	float EdgePanZoneX = 0.065f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "0.02", ClampMax = "0.20"))
	float EdgePanZoneY = 0.075f;

	// 仅正视中心起步时生效，已偏离视角回看免等待
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float EdgePanHoverDelay = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "5.0", ClampMax = "180.0"))
	float EdgePanYawSpeed = 52.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "5.0", ClampMax = "120.0"))
	float EdgePanPitchSpeed = 40.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "1.0", ClampMax = "30.0"))
	float LookInterpSpeed = 8.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "1.0", ClampMax = "30.0"))
	float LookRecenterInterpSpeed = 11.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float CenterSnapAngleDeg = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "0.2", ClampMax = "15.0"))
	float UIFadeStartAngleDeg = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "1.0", ClampMax = "30.0"))
	float UIFadeFullAngleDeg = 7.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|Stage3D|LookAround", meta = (ClampMin = "0.0", ClampMax = "25.0"))
	float LookParallaxShiftY = 8.0f;

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D")
	void SetDarkFaceLighting(bool bIsDarkMode);

	UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D")
	void ApplyPhaseLighting(int32 PhaseIndex, int32 MaxPhases);

	UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D")
	void TriggerStageCameraShake();

	UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D")
	void TriggerCameraCue(const FShiftFeedbackCueData& CueData);

	UFUNCTION(BlueprintCallable, Category = "Shift|Stage3D|LookAround")
	void ResetLookAround(bool bInstant = false);

	// 防止悬停底部手牌/按钮时误触边缘巡视
	void SetEdgePanBlockedByUI(bool bBlocked) { bEdgePanBlockedByUI = bBlocked; }

	void SetDraggingCard(bool bDragging) { bExternalDraggingCard = bDragging; }

	// 0 = 正对工位，1 = 已移开视角（用于淡出对话与虚化手牌）
	UFUNCTION(BlueprintPure, Category = "Shift|Stage3D|LookAround")
	float GetLookAroundAlpha() const { return CurrentLookAwayAlpha; }

	UFUNCTION(BlueprintPure, Category = "Shift|Stage3D|LookAround")
	bool IsLookingAround() const { return CurrentLookAwayAlpha > 0.05f; }

	// X = Yaw 偏移，Y = Pitch 偏移（度）
	UFUNCTION(BlueprintPure, Category = "Shift|Stage3D|LookAround")
	FVector2D GetCurrentLookOffset() const { return FVector2D(CurrentLookYawOffset, CurrentLookPitchOffset); }

	UFUNCTION(BlueprintPure, Category = "Shift|Stage3D")
	UCameraComponent* GetDeskCamera() const { return DeskCamera; }

	UFUNCTION(BlueprintPure, Category = "Shift|Stage3D")
	FVector GetMonitorPopupWorldLocation() const;

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|Stage3D")
	void BP_OnFaceModeVisualUpdated(bool bIsDarkMode, bool bIsInstantShift);

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|Stage3D")
	void BP_OnPhaseLightingUpdated(int32 PhaseIndex, float NormalizedDayProgress);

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
