#include "Stage3D/ShiftOfficeStageActor.h"
#include "Core/ShiftGameSubsystem.h"
#include "Core/ShiftLocalization.h"
#include "Data/ShiftGameDataAsset.h"
#include "UI/ShiftStatusBarWidget.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "UI/ShiftWhiteboardWidget.h"
#include "shift.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstance.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AShiftOfficeStageActor::AShiftOfficeStageActor()
{
	PrimaryActorTick.bCanEverTick = true;

	StageRoot = CreateDefaultSubobject<USceneComponent>(TEXT("StageRoot"));
	SetRootComponent(StageRoot);

	// 第一人称坐姿工位固定机位：略微俯视，将前景桌面框入底部手牌后方
	DeskCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("DeskCamera"));
	DeskCamera->SetupAttachment(StageRoot);
	DeskCamera->SetRelativeLocation(FVector(0.0f, 0.0f, 134.0f));
	DeskCamera->SetRelativeRotation(FRotator(-6.5f, 0.0f, 0.0f));
	DeskCamera->SetFieldOfView(NormalCameraFOV);
	DeskCamera->bConstrainAspectRatio = false;

	// 前景玩家办公桌白盒
	DeskMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DeskMesh"));
	DeskMesh->SetupAttachment(StageRoot);
	DeskMesh->SetRelativeLocation(FVector(66.0f, 0.0f, 74.0f));
	DeskMesh->SetRelativeScale3D(FVector(0.76f, 2.00f, 0.08f));
	DeskMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// 玩家桌面显示器白盒（V3 移至左偏前抬高位，高于手牌顶沿、避开正中白板）
	MonitorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MonitorMesh"));
	MonitorMesh->SetupAttachment(StageRoot);
	MonitorMesh->SetRelativeLocation(FVector(92.0f, -66.0f, 92.0f));
	MonitorMesh->SetRelativeRotation(FRotator(0.0f, 22.0f, 0.0f));
	MonitorMesh->SetRelativeScale3D(FVector(0.05f, 0.46f, 0.28f));
	MonitorMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// [V3 增量] 电脑职聊弹窗投影锚点（挂在 StageRoot 下保持 1:1 厘米坐标，位于左偏前显示器屏幕中心偏上方，可在关卡细节面板微调）
	MonitorPopupAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("MonitorPopupAnchor"));
	MonitorPopupAnchor->SetupAttachment(StageRoot);
	MonitorPopupAnchor->SetRelativeLocation(FVector(92.0f, -66.0f, 118.0f));

	// [V3.1 增量] 玩家电脑显示器 World-Space 状态屏组件（精力 / 黑锅直接显示在电脑屏幕上）
	MonitorStatusWidgetComp = CreateDefaultSubobject<UWidgetComponent>(TEXT("MonitorStatusWidgetComp"));
	MonitorStatusWidgetComp->SetupAttachment(StageRoot);
	MonitorStatusWidgetComp->SetRelativeLocation(FVector(132.0f, -66.0f, 102.0f));
	MonitorStatusWidgetComp->SetRelativeRotation(FRotator(0.0f, 158.0f, 0.0f));
	MonitorStatusWidgetComp->SetRelativeScale3D(FVector(0.115f, 0.115f, 0.115f));
	MonitorStatusWidgetComp->SetWidgetSpace(EWidgetSpace::World);
	MonitorStatusWidgetComp->SetDrawSize(FVector2D(420.0f, 236.0f));
	MonitorStatusWidgetComp->SetDrawAtDesiredSize(false);
	MonitorStatusWidgetComp->SetPivot(FVector2D(0.5f, 0.5f));
	MonitorStatusWidgetComp->SetBlendMode(EWidgetBlendMode::Transparent);
	MonitorStatusWidgetComp->SetBackgroundColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
	MonitorStatusWidgetComp->SetTwoSided(false);
	MonitorStatusWidgetComp->SetWindowFocusable(false);
	MonitorStatusWidgetComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MonitorStatusWidgetComp->SetGenerateOverlapEvents(false);
	MonitorStatusWidgetComp->SetCastShadow(false);
	MonitorStatusWidgetComp->SetManuallyRedraw(true);
	MonitorStatusWidgetComp->SetTickMode(ETickMode::Disabled);

	// [V3 增量] 正中后景 3D 白板 World-Space 日程/KPI 看板组件（紧贴正中 SM_Whiteboard 书写面，面向 -X 玩家相机，可在细节面板微调）
	WhiteboardWidgetComp = CreateDefaultSubobject<UWidgetComponent>(TEXT("WhiteboardWidgetComp"));
	WhiteboardWidgetComp->SetupAttachment(StageRoot);
	WhiteboardWidgetComp->SetRelativeLocation(FVector(460.0f, 0.0f, 156.0f));
	WhiteboardWidgetComp->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	WhiteboardWidgetComp->SetRelativeScale3D(FVector(0.32f, 0.32f, 0.32f));
	WhiteboardWidgetComp->SetWidgetSpace(EWidgetSpace::World);
	WhiteboardWidgetComp->SetDrawSize(FVector2D(520.0f, 300.0f));
	WhiteboardWidgetComp->SetDrawAtDesiredSize(false);
	WhiteboardWidgetComp->SetPivot(FVector2D(0.5f, 0.5f));
	WhiteboardWidgetComp->SetBlendMode(EWidgetBlendMode::Transparent);
	WhiteboardWidgetComp->SetBackgroundColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
	WhiteboardWidgetComp->SetTwoSided(false);
	WhiteboardWidgetComp->SetWindowFocusable(false);
	WhiteboardWidgetComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WhiteboardWidgetComp->SetGenerateOverlapEvents(false);
	WhiteboardWidgetComp->SetCastShadow(false);
	WhiteboardWidgetComp->SetManuallyRedraw(true);
	WhiteboardWidgetComp->SetTickMode(ETickMode::Disabled);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshFinder(TEXT("/Engine/BasicShapes/Cube"));
	if (CubeMeshFinder.Succeeded())
	{
		DeskMesh->SetStaticMesh(CubeMeshFinder.Object);
		MonitorMesh->SetStaticMesh(CubeMeshFinder.Object);
	}

	// 办公室中景柔和漫反射补光（低高度远离天花板、不投阴影，避免天花板光斑与桌面双影）
	OfficeMainLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("OfficeMainLight"));
	OfficeMainLight->SetupAttachment(StageRoot);
	OfficeMainLight->SetRelativeLocation(FVector(360.0f, 0.0f, 175.0f));
	OfficeMainLight->SetIntensityUnits(ELightUnits::Unitless);
	OfficeMainLight->SetAttenuationRadius(1200.0f);
	OfficeMainLight->SetSourceRadius(90.0f);
	OfficeMainLight->SetLightColor(NormalLightColor);
	OfficeMainLight->SetIntensity(NormalLightIntensity);
	OfficeMainLight->SetCastShadows(false);

	// 办公室中后场漫画轮廓补光（腹黑态高亮暗紫/暗红边光）
	DarkFaceRimLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("DarkFaceRimLight"));
	DarkFaceRimLight->SetupAttachment(StageRoot);
	DarkFaceRimLight->SetRelativeLocation(FVector(430.0f, 0.0f, 190.0f));
	DarkFaceRimLight->SetIntensityUnits(ELightUnits::Unitless);
	DarkFaceRimLight->SetAttenuationRadius(1400.0f);
	DarkFaceRimLight->SetSourceRadius(75.0f);
	DarkFaceRimLight->SetLightColor(NormalLightColor);
	DarkFaceRimLight->SetIntensity(NormalRimIntensity);
	DarkFaceRimLight->SetCastShadows(false);

	// 前排天花板条形灯盘向下矩形面光（紧贴 Office_CeilingLight_Front 下沿 Z=291，向下投射柔和单阴影）
	CeilingLightFront = CreateDefaultSubobject<URectLightComponent>(TEXT("CeilingLightFront"));
	CeilingLightFront->SetupAttachment(StageRoot);
	CeilingLightFront->SetRelativeLocation(FVector(270.0f, 0.0f, 291.0f));
	CeilingLightFront->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));
	CeilingLightFront->SetIntensityUnits(ELightUnits::Unitless);
	CeilingLightFront->SetSourceWidth(360.0f);
	CeilingLightFront->SetSourceHeight(26.0f);
	CeilingLightFront->SetBarnDoorAngle(78.0f);
	CeilingLightFront->SetBarnDoorLength(14.0f);
	CeilingLightFront->SetAttenuationRadius(1100.0f);
	CeilingLightFront->SetLightColor(NormalLightColor);
	CeilingLightFront->SetIntensity(CeilingRectNormalIntensity);
	CeilingLightFront->SetCastShadows(true);

	// 后排天花板条形灯盘向下矩形面光（紧贴 Office_CeilingLight_Back 下沿 Z=291，不投阴影防止双影）
	CeilingLightBack = CreateDefaultSubobject<URectLightComponent>(TEXT("CeilingLightBack"));
	CeilingLightBack->SetupAttachment(StageRoot);
	CeilingLightBack->SetRelativeLocation(FVector(540.0f, 0.0f, 291.0f));
	CeilingLightBack->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));
	CeilingLightBack->SetIntensityUnits(ELightUnits::Unitless);
	CeilingLightBack->SetSourceWidth(360.0f);
	CeilingLightBack->SetSourceHeight(26.0f);
	CeilingLightBack->SetBarnDoorAngle(78.0f);
	CeilingLightBack->SetBarnDoorLength(14.0f);
	CeilingLightBack->SetAttenuationRadius(1100.0f);
	CeilingLightBack->SetLightColor(NormalLightColor);
	CeilingLightBack->SetIntensity(CeilingRectNormalIntensity * 0.85f);
	CeilingLightBack->SetCastShadows(false);

	// 玩家桌面左侧台灯暖光聚光灯（位于 Prop_Player_DeskLamp 灯罩内侧，柔光照亮文件与键盘且不投第二道影子）
	DeskLampLight = CreateDefaultSubobject<USpotLightComponent>(TEXT("DeskLampLight"));
	DeskLampLight->SetupAttachment(StageRoot);
	DeskLampLight->SetRelativeLocation(FVector(133.0f, -90.0f, 108.0f));
	DeskLampLight->SetRelativeRotation(FRotator(-38.0f, 124.0f, 0.0f));
	DeskLampLight->SetIntensityUnits(ELightUnits::Unitless);
	DeskLampLight->SetInnerConeAngle(22.0f);
	DeskLampLight->SetOuterConeAngle(56.0f);
	DeskLampLight->SetAttenuationRadius(230.0f);
	DeskLampLight->SetSourceRadius(7.0f);
	DeskLampLight->SetLightColor(DeskLampColor);
	DeskLampLight->SetIntensity(DeskLampNormalIntensity);
	DeskLampLight->SetCastShadows(false);
}

void AShiftOfficeStageActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (WhiteboardWidgetComp && WhiteboardWidgetClass &&
		WhiteboardWidgetComp->GetWidgetClass().Get() != WhiteboardWidgetClass.Get())
	{
		WhiteboardWidgetComp->SetWidgetClass(WhiteboardWidgetClass.Get());
	}
	if (MonitorStatusWidgetComp && MonitorStatusWidgetClass &&
		MonitorStatusWidgetComp->GetWidgetClass().Get() != MonitorStatusWidgetClass.Get())
	{
		MonitorStatusWidgetComp->SetWidgetClass(MonitorStatusWidgetClass.Get());
	}
}

void AShiftOfficeStageActor::BeginPlay()
{
	Super::BeginPlay();

	if (DeskCamera)
	{
		InitialCameraRelativeLocation = DeskCamera->GetRelativeLocation();
		InitialCameraRelativeRotation = DeskCamera->GetRelativeRotation();
		DeskCamera->SetFieldOfView(NormalCameraFOV);
	}

	if (!SunDirectionalLight && bDriveSunByShiftPhase)
	{
		SunDirectionalLight = Cast<ADirectionalLight>(
			UGameplayStatics::GetActorOfClass(this, ADirectionalLight::StaticClass()));
	}

	// 统一室内单阴影主光规则：仅保留前排天花板矩形面光投射柔和主阴影，避免旧点光源照花天花板或与太阳光叠加双影
	if (OfficeMainLight)
	{
		OfficeMainLight->SetCastShadows(false);
		if (OfficeMainLight->GetRelativeLocation().Z > 220.0f)
		{
			OfficeMainLight->SetRelativeLocation(FVector(360.0f, 0.0f, 175.0f));
		}
	}
	if (DarkFaceRimLight)
	{
		DarkFaceRimLight->SetCastShadows(false);
	}
	if (CeilingLightFront)
	{
		CeilingLightFront->SetCastShadows(true);
	}
	if (CeilingLightBack)
	{
		CeilingLightBack->SetCastShadows(false);
	}
	if (DeskLampLight)
	{
		DeskLampLight->SetCastShadows(false);
	}
	if (SunDirectionalLight)
	{
		if (UDirectionalLightComponent* SunComp = Cast<UDirectionalLightComponent>(SunDirectionalLight->GetLightComponent()))
		{
			SunComp->SetCastShadows(false);
		}
	}

	// [V3 增量] 提前初始化 3D 白板与玩家电脑状态屏 World-Space 控件并注入主题资产
	EnsureWhiteboardWidgetReady();
	EnsureMonitorStatusWidgetReady();
	RefreshLocalizedStagePosters();

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UShiftGameSubsystem* GS = GI->GetSubsystem<UShiftGameSubsystem>())
		{
			GS->OnFaceModeChanged.AddDynamic(this, &AShiftOfficeStageActor::OnFaceModeChangedHandler);
			GS->OnFeedbackTriggered.AddDynamic(this, &AShiftOfficeStageActor::OnFeedbackTriggeredHandler);
			GS->OnFeedbackCueTriggered.AddDynamic(this, &AShiftOfficeStageActor::OnFeedbackCueTriggeredHandler);
			GS->OnFeedbackCleared.AddDynamic(this, &AShiftOfficeStageActor::OnFeedbackClearedHandler);
			GS->OnStateChanged.AddDynamic(this, &AShiftOfficeStageActor::OnStateChangedHandler);
			GS->OnSettingsChanged.AddDynamic(this, &AShiftOfficeStageActor::OnSettingsChangedHandler);
			TitleCameraBlendAlpha = (GS->GetFlowState() == EShiftFlowState::TitleScreen) ? 1.0f : 0.0f;
			SyncUserSettingsFromSubsystem();
			SyncAllFromSubsystem(true);
		}
	}
}

void AShiftOfficeStageActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(WhiteboardEchoTimerHandle);
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UShiftGameSubsystem* GS = GI->GetSubsystem<UShiftGameSubsystem>())
		{
			GS->OnFaceModeChanged.RemoveDynamic(this, &AShiftOfficeStageActor::OnFaceModeChangedHandler);
			GS->OnFeedbackTriggered.RemoveDynamic(this, &AShiftOfficeStageActor::OnFeedbackTriggeredHandler);
			GS->OnFeedbackCueTriggered.RemoveDynamic(this, &AShiftOfficeStageActor::OnFeedbackCueTriggeredHandler);
			GS->OnFeedbackCleared.RemoveDynamic(this, &AShiftOfficeStageActor::OnFeedbackClearedHandler);
			GS->OnStateChanged.RemoveDynamic(this, &AShiftOfficeStageActor::OnStateChangedHandler);
			GS->OnSettingsChanged.RemoveDynamic(this, &AShiftOfficeStageActor::OnSettingsChangedHandler);
		}
	}

	Super::EndPlay(EndPlayReason);
}

void AShiftOfficeStageActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// [V5] 拍桌顿帧（55ms / 30ms Hitstop）：在命中瞬间短暂定格冲击峰值，让玩家真切感到敲下去的“份量”
	if (HitstopRemaining > 0.0f)
	{
		HitstopRemaining = FMath::Max(0.0f, HitstopRemaining - DeltaTime);
		return;
	}

	// [V5] 二段 [SHIFT] 长按蓄力镜头推近与低幅震颤张力
	float TargetChargeTension = 0.0f;
	if (const UGameInstance* GI = GetGameInstance())
	{
		if (const UShiftGameSubsystem* GS = GI->GetSubsystem<UShiftGameSubsystem>())
		{
			if (GS->IsShiftCharging())
			{
				TargetChargeTension = FMath::Max(0.18f, GS->GetShiftChargeAlpha());
			}
		}
	}
	bool bNeedVisualRefresh = false;
	if (!FMath::IsNearlyEqual(ChargeTensionAlpha, TargetChargeTension, 0.002f))
	{
		ChargeTensionAlpha = FMath::FInterpTo(ChargeTensionAlpha, TargetChargeTension, DeltaTime, TargetChargeTension > ChargeTensionAlpha ? 14.0f : 18.0f);
		if (FMath::Abs(ChargeTensionAlpha - TargetChargeTension) < 0.004f)
		{
			ChargeTensionAlpha = TargetChargeTension;
		}
		bNeedVisualRefresh = true;
	}
	if (ChargeTensionAlpha > 0.01f)
	{
		ChargeTensionElapsed += DeltaTime;
	}

	// 1. 平滑过渡灯光色温、爆灯脉冲与 FOV 冲击回弹
	const float TargetAlpha = bTargetDarkMode ? 1.0f : 0.0f;
	if (!FMath::IsNearlyEqual(CurrentDarkAlpha, TargetAlpha, 0.001f))
	{
		CurrentDarkAlpha = FMath::FInterpTo(CurrentDarkAlpha, TargetAlpha, DeltaTime, VisualBlendSpeed);
		bNeedVisualRefresh = true;
	}

	if (FOVPunchHoldTime > 0.0f)
	{
		FOVPunchHoldTime = FMath::Max(0.0f, FOVPunchHoldTime - DeltaTime);
		bNeedVisualRefresh = true;
	}
	else if (!FMath::IsNearlyZero(CurrentFOVPunch, 0.02f))
	{
		CurrentFOVPunch = FMath::FInterpTo(CurrentFOVPunch, 0.0f, DeltaTime, FOVPunchRecoverSpeed);
		if (FMath::Abs(CurrentFOVPunch) < 0.03f) { CurrentFOVPunch = 0.0f; }
		bNeedVisualRefresh = true;
	}

	if (LightFlashAlpha > 0.0f)
	{
		LightFlashAlpha = FMath::Max(0.0f, LightFlashAlpha - DeltaTime * LightFlashDecayRate);
		bNeedVisualRefresh = true;
	}

	// 0. 开始标题大厅相机机位平滑过渡（TitleScreen <-> 第一人称工位落座约 0.55s）
	{
		const UGameInstance* GI = GetGameInstance();
		const UShiftGameSubsystem* GS = GI ? GI->GetSubsystem<UShiftGameSubsystem>() : nullptr;
		const float TargetTitleAlpha = (GS && GS->GetFlowState() == EShiftFlowState::TitleScreen) ? 1.0f : 0.0f;
		if (!FMath::IsNearlyEqual(TitleCameraBlendAlpha, TargetTitleAlpha, 0.001f))
		{
			TitleCameraBlendAlpha = FMath::FInterpTo(TitleCameraBlendAlpha, TargetTitleAlpha, DeltaTime, TitleCameraBlendSpeed);
			if (FMath::Abs(TitleCameraBlendAlpha - TargetTitleAlpha) < 0.002f)
			{
				TitleCameraBlendAlpha = TargetTitleAlpha;
			}
			bNeedVisualRefresh = true;
		}
		if (TitleCameraBlendAlpha > 0.001f)
		{
			TitleSwayElapsed += DeltaTime;
		}
	}

	if (bNeedVisualRefresh)
	{
		ApplyBlendedStageVisuals(CurrentDarkAlpha);
	}

	// Roll 倾斜 / Pitch 点头 / Yaw 偏头看同事 弹性回正
	if (RollPunchHoldTime > 0.0f)
	{
		RollPunchHoldTime = FMath::Max(0.0f, RollPunchHoldTime - DeltaTime);
	}
	else if (!FMath::IsNearlyZero(CurrentRollPunch, 0.02f))
	{
		CurrentRollPunch = FMath::FInterpTo(CurrentRollPunch, 0.0f, DeltaTime, 10.0f);
		if (FMath::Abs(CurrentRollPunch) < 0.03f) { CurrentRollPunch = 0.0f; }
	}
	if (!FMath::IsNearlyZero(CurrentPitchPunch, 0.02f))
	{
		CurrentPitchPunch = FMath::FInterpTo(CurrentPitchPunch, 0.0f, DeltaTime, 12.0f);
		if (FMath::Abs(CurrentPitchPunch) < 0.03f) { CurrentPitchPunch = 0.0f; }
	}
	if (!FMath::IsNearlyZero(CurrentYawImpulse, 0.02f))
	{
		CurrentYawImpulse = FMath::FInterpTo(CurrentYawImpulse, 0.0f, DeltaTime, 4.2f);
		if (FMath::Abs(CurrentYawImpulse) < 0.03f) { CurrentYawImpulse = 0.0f; }
	}

	// 2. RTS 式屏幕边缘巡视环顾（左右环顾 + 抬头低头）
	UpdateEdgeLookAround(DeltaTime);

	// 3. 分级阻尼相机震屏（全向重击 vs 纯横向摇头抖）+ 探身横向视差 + 旋转统一写回 DeskCamera
	FVector CurrentShakeOffset = FVector::ZeroVector;
	float HorizontalHeadShakeYaw = 0.0f;
	if (RemainingShakeTime > 0.0f)
	{
		RemainingShakeTime = FMath::Max(0.0f, RemainingShakeTime - DeltaTime);
		if (RemainingShakeTime > 0.0f)
		{
			const float SafeDur = FMath::Max(0.01f, ActiveShakeDuration);
			const float Decay = FMath::Clamp(RemainingShakeTime / SafeDur, 0.0f, 1.0f);
			if (bActiveShakeHorizontalOnly)
			{
				// 答非所问专用：清晰 3 拍横向摇头阻尼振荡（无上下乱跳）
				const float Elapsed = SafeDur - RemainingShakeTime;
				const float Wave = FMath::Sin(Elapsed * 56.0f);
				HorizontalHeadShakeYaw = Wave * 1.9f * Decay;
				CurrentShakeOffset = FVector(0.0f, Wave * ActiveShakeAmplitude * Decay, 0.0f);
			}
			else
			{
				const float CurrentAmp = ActiveShakeAmplitude * Decay * Decay;
				CurrentShakeOffset = FVector(
					0.0f,
					FMath::FRandRange(-CurrentAmp, CurrentAmp),
					FMath::FRandRange(-CurrentAmp * 0.75f, CurrentAmp * 0.75f));
			}
		}
	}

	if (DeskCamera)
	{
		const float MaxYawSpan = FMath::Max(1.0f, FMath::Max(MaxLookYawLeft, MaxLookYawRight));
		const float NormYaw = FMath::Clamp(CurrentLookYawOffset / MaxYawSpan, -1.0f, 1.0f);
		const FVector LookParallaxOffset(0.0f, NormYaw * LookParallaxShiftY, 0.0f);

		const float SmoothTitleAlpha = FMath::SmoothStep(0.0f, 1.0f, TitleCameraBlendAlpha);
		const FVector TitlePosOffset = TitleCameraLocationOffset * SmoothTitleAlpha;
		const float SwayYaw = FMath::Sin(TitleSwayElapsed * TitleCameraSwaySpeed) * TitleCameraSwayYawAmp * SmoothTitleAlpha;
		const float SwayPitch = FMath::Cos(TitleSwayElapsed * TitleCameraSwaySpeed * 0.72f) * TitleCameraSwayPitchAmp * SmoothTitleAlpha;

		const FVector ChargeJitterOffset = (ChargeTensionAlpha > 0.02f)
			? FVector(0.0f, FMath::Sin(ChargeTensionElapsed * 76.0f) * 0.65f * ChargeTensionAlpha, FMath::Cos(ChargeTensionElapsed * 62.0f) * 0.42f * ChargeTensionAlpha)
			: FVector::ZeroVector;
		const FVector TargetCamLoc = InitialCameraRelativeLocation + TitlePosOffset + LookParallaxOffset + CurrentShakeOffset + ChargeJitterOffset;
		const FRotator TargetCamRot(
			InitialCameraRelativeRotation.Pitch + TitleCameraRotationOffset.Pitch * SmoothTitleAlpha + SwayPitch + CurrentLookPitchOffset + CurrentPitchPunch,
			InitialCameraRelativeRotation.Yaw + TitleCameraRotationOffset.Yaw * SmoothTitleAlpha + SwayYaw + CurrentLookYawOffset + CurrentYawImpulse + HorizontalHeadShakeYaw,
			InitialCameraRelativeRotation.Roll + TitleCameraRotationOffset.Roll * SmoothTitleAlpha + CurrentRollPunch);

		if (!DeskCamera->GetRelativeLocation().Equals(TargetCamLoc, 0.01))
		{
			DeskCamera->SetRelativeLocation(TargetCamLoc);
		}
		if (!DeskCamera->GetRelativeRotation().Equals(TargetCamRot, 0.005))
		{
			DeskCamera->SetRelativeRotation(TargetCamRot);
		}
	}
}

void AShiftOfficeStageActor::SetDarkFaceLighting(bool bIsDarkMode)
{
	bTargetDarkMode = bIsDarkMode;
	ApplyBlendedStageVisuals(CurrentDarkAlpha);
}

void AShiftOfficeStageActor::ApplyPhaseLighting(int32 PhaseIndex, int32 MaxPhases)
{
	const int32 ClampedMax = FMath::Max(2, MaxPhases);
	const float Progress = FMath::Clamp(static_cast<float>(PhaseIndex) / static_cast<float>(ClampedMax - 1), 0.0f, 1.0f);

	// 从清晨冷光 -> 午间亮白 -> 下午茶橘黄斜阳 -> 加班深蓝夜色
	if (Progress < 0.35f)
	{
		const float Alpha = Progress / 0.35f;
		TargetSunColor = FMath::Lerp(FLinearColor(0.82f, 0.90f, 1.0f, 1.0f), FLinearColor(1.0f, 0.98f, 0.93f, 1.0f), Alpha);
		TargetSunIntensity = FMath::Lerp(4.2f, 5.5f, Alpha);
		TargetSunRotation = FMath::Lerp(FRotator(-22.0f, -35.0f, 0.0f), FRotator(-42.0f, -18.0f, 0.0f), Alpha);
	}
	else if (Progress < 0.75f)
	{
		const float Alpha = (Progress - 0.35f) / 0.40f;
		TargetSunColor = FMath::Lerp(FLinearColor(1.0f, 0.98f, 0.93f, 1.0f), FLinearColor(1.0f, 0.62f, 0.34f, 1.0f), Alpha);
		TargetSunIntensity = FMath::Lerp(5.5f, 3.6f, Alpha);
		TargetSunRotation = FMath::Lerp(FRotator(-42.0f, -18.0f, 0.0f), FRotator(-14.0f, 20.0f, 0.0f), Alpha);
	}
	else
	{
		const float Alpha = (Progress - 0.75f) / 0.25f;
		TargetSunColor = FMath::Lerp(FLinearColor(1.0f, 0.62f, 0.34f, 1.0f), FLinearColor(0.28f, 0.38f, 0.78f, 1.0f), Alpha);
		TargetSunIntensity = FMath::Lerp(3.6f, 1.2f, Alpha);
		TargetSunRotation = FMath::Lerp(FRotator(-14.0f, 20.0f, 0.0f), FRotator(-8.0f, 38.0f, 0.0f), Alpha);
	}

	ApplyBlendedStageVisuals(CurrentDarkAlpha);
	BP_OnPhaseLightingUpdated(PhaseIndex, Progress);
}

void AShiftOfficeStageActor::TriggerStageCameraShake()
{
	if (ShakeDuration <= 0.0f || ShakeAmplitude <= 0.0f)
	{
		return;
	}
	ActiveShakeDuration = ShakeDuration;
	ActiveShakeAmplitude = ShakeAmplitude;
	bActiveShakeHorizontalOnly = false;
	RemainingShakeTime = ShakeDuration;
}

void AShiftOfficeStageActor::TriggerCameraCue(const FShiftFeedbackCueData& CueData)
{
	switch (CueData.Cue)
	{
	case EShiftFeedbackCue::CardPlaySnap:
		// 切题命中出牌：干脆推镜 + 轻量桌面闪光 + 轻敲震感，立刻建立“切中要害”的击打感
		ResetLookAround(false);
		CurrentFOVPunch = -3.8f;
		FOVPunchHoldTime = 0.05f;
		FOVPunchRecoverSpeed = 14.0f;
		CurrentPitchPunch = -1.0f;
		ActiveShakeDuration = 0.12f;
		ActiveShakeAmplitude = 1.6f;
		bActiveShakeHorizontalOnly = false;
		RemainingShakeTime = ActiveShakeDuration;
		LightFlashColor = CueData.bIsDarkTarget
			? FLinearColor(0.95f, 0.32f, 0.65f, 1.0f)
			: FLinearColor(0.38f, 0.86f, 1.0f, 1.0f);
		LightFlashAlpha = 0.36f;
		LightFlashDecayRate = 6.2f;
		ApplyBlendedStageVisuals(CurrentDarkAlpha);
		break;

	case EShiftFeedbackCue::GlobalFaceFlip:
	{
		// 翻面洗牌：标题界面下触发戏剧化红紫爆灯 + FOV 冲刺微震，局内保持平滑切灯与轻量呼吸感
		ResetLookAround(false);
		const UGameInstance* GI = GetGameInstance();
		const UShiftGameSubsystem* GS = GI ? GI->GetSubsystem<UShiftGameSubsystem>() : nullptr;
		const bool bInTitle = (GS && GS->GetFlowState() == EShiftFlowState::TitleScreen);
		if (bInTitle)
		{
			CurrentFOVPunch = CueData.bIsDarkTarget ? -4.2f : 2.6f;
			FOVPunchHoldTime = 0.06f;
			FOVPunchRecoverSpeed = 10.0f;
			CurrentRollPunch = CueData.bIsDarkTarget ? -1.3f : 0.8f;
			RollPunchHoldTime = 0.06f;
			ActiveShakeDuration = 0.16f;
			ActiveShakeAmplitude = CueData.bIsDarkTarget ? 2.6f : 1.4f;
			bActiveShakeHorizontalOnly = false;
			RemainingShakeTime = ActiveShakeDuration;
			LightFlashColor = CueData.bIsDarkTarget
				? FLinearColor(1.0f, 0.16f, 0.30f, 1.0f)
				: FLinearColor(0.86f, 0.96f, 1.0f, 1.0f);
			LightFlashAlpha = CueData.bIsDarkTarget ? 0.72f : 0.36f;
			LightFlashDecayRate = 4.2f;
		}
		else
		{
			CurrentFOVPunch = CueData.bIsDarkTarget ? -1.8f : 1.5f;
			FOVPunchHoldTime = 0.02f;
			FOVPunchRecoverSpeed = 14.0f;
		}
		ApplyBlendedStageVisuals(CurrentDarkAlpha);
		break;
	}

	case EShiftFeedbackCue::KeepReplyCommit:
		// 事件回答结算：成功触发 30ms 微顿帧 + 昂扬推镜 + 上扬微倾 + 暖金翠绿喜庆爆灯 + 利落冲击微震；踩坑则走回缩红闪摇头
		ResetLookAround(false);
		ChargeTensionAlpha = 0.0f;
		HitstopRemaining = CueData.bIsBackfire ? 0.025f : 0.030f;
		if (!CueData.bIsBackfire)
		{
			const bool bBigSuccess = CueData.bIsDarkTarget;
			CurrentFOVPunch = bBigSuccess ? -10.0f : -7.2f;
			FOVPunchHoldTime = bBigSuccess ? 0.42f : 0.32f;
			FOVPunchRecoverSpeed = 5.5f;
			CurrentPitchPunch = bBigSuccess ? -2.6f : -2.0f;
			CurrentRollPunch = bBigSuccess ? 1.8f : 1.1f;
			RollPunchHoldTime = bBigSuccess ? 0.42f : 0.32f;
			ActiveShakeDuration = bBigSuccess ? 0.30f : 0.24f;
			ActiveShakeAmplitude = bBigSuccess ? 4.4f : 3.0f;
			bActiveShakeHorizontalOnly = false;
			RemainingShakeTime = ActiveShakeDuration;
			LightFlashColor = bBigSuccess
				? FLinearColor(1.0f, 0.92f, 0.34f, 1.0f)
				: FLinearColor(0.72f, 1.0f, 0.48f, 1.0f);
			LightFlashAlpha = bBigSuccess ? 0.94f : 0.78f;
			LightFlashDecayRate = 1.75f;
		}
		else
		{
			CurrentFOVPunch = 2.6f;
			FOVPunchHoldTime = 0.05f;
			FOVPunchRecoverSpeed = 10.0f;
			CurrentPitchPunch = -2.4f;
			ActiveShakeDuration = 0.24f;
			ActiveShakeAmplitude = 2.6f;
			bActiveShakeHorizontalOnly = true;
			RemainingShakeTime = ActiveShakeDuration;
			LightFlashColor = FLinearColor(1.0f, 0.16f, 0.24f, 1.0f);
			LightFlashAlpha = 0.58f;
			LightFlashDecayRate = 4.8f;
		}
		ApplyBlendedStageVisuals(CurrentDarkAlpha);
		break;

	case EShiftFeedbackCue::MismatchReject:
		// 答非所问（bIsBackfire=true）：强横向摇头急抖 + 轻微镜头顿挫 + 强暗红爆灯；轻拦截保持短微抖
		ResetLookAround(false);
		if (CueData.bIsBackfire)
		{
			CurrentFOVPunch = -4.5f;
			FOVPunchHoldTime = 0.10f;
			FOVPunchRecoverSpeed = 8.0f;
			ActiveShakeDuration = 0.34f;
			ActiveShakeAmplitude = 4.2f;
			bActiveShakeHorizontalOnly = true;
			RemainingShakeTime = ActiveShakeDuration;
			LightFlashColor = FLinearColor(1.0f, 0.10f, 0.20f, 1.0f);
			LightFlashAlpha = 0.82f;
			LightFlashDecayRate = 3.2f;
		}
		else
		{
			ActiveShakeDuration = 0.25f;
			ActiveShakeAmplitude = 2.4f;
			bActiveShakeHorizontalOnly = true;
			RemainingShakeTime = ActiveShakeDuration;
			LightFlashColor = FLinearColor(1.0f, 0.12f, 0.22f, 1.0f);
			LightFlashAlpha = 0.55f;
			LightFlashDecayRate = 4.8f;
		}
		ApplyBlendedStageVisuals(CurrentDarkAlpha);
		break;

	case EShiftFeedbackCue::ConfrontationShift:
	{
		// 二段 SHIFT 逆转裁判式高潮：55ms 拍桌顿帧 + 蓄力放大推镜 FOV + 微倾 + 暗红爆灯 + 重冲击震屏
		ResetLookAround(false);
		const float ChargeBoost = FMath::Clamp(CueData.ChargeAlpha, 0.0f, 1.0f);
		ChargeTensionAlpha = 0.0f;
		HitstopRemaining = 0.055f + 0.015f * ChargeBoost;
		CurrentDarkAlpha = 1.0f;
		bTargetDarkMode = true;
		CurrentFOVPunch = -13.0f - 5.2f * ChargeBoost;
		FOVPunchHoldTime = 0.42f + 0.08f * ChargeBoost;
		FOVPunchRecoverSpeed = 5.5f;
		CurrentRollPunch = -2.0f - 1.4f * ChargeBoost;
		RollPunchHoldTime = 0.42f;
		ActiveShakeDuration = 0.38f + 0.08f * ChargeBoost;
		ActiveShakeAmplitude = 6.2f + 3.4f * ChargeBoost;
		bActiveShakeHorizontalOnly = false;
		RemainingShakeTime = ActiveShakeDuration;
		LightFlashColor = FLinearColor(1.0f, 0.18f, 0.32f, 1.0f);
		LightFlashAlpha = 1.0f;
		LightFlashDecayRate = 2.0f;
		ApplyBlendedStageVisuals(CurrentDarkAlpha);
		break;
	}

	case EShiftFeedbackCue::BlameSpike:
		// 甩锅命中：镜头更明显地瞥向目标同事工位并柔和停留回正（小李在左，陈哥/老张在右）
		if (CueData.TargetColleague == EShiftColleagueId::Li)
		{
			CurrentYawImpulse = -4.2f;
		}
		else if (CueData.TargetColleague == EShiftColleagueId::Chen)
		{
			CurrentYawImpulse = 3.2f;
		}
		else if (CueData.TargetColleague == EShiftColleagueId::Zhang)
		{
			CurrentYawImpulse = 4.8f;
		}
		break;

	case EShiftFeedbackCue::ColleagueBoom:
		// 同事爆煲危机：低频重震 + 推镜 + 强红灯闪烁
		CurrentFOVPunch = -6.5f;
		FOVPunchHoldTime = 0.14f;
		FOVPunchRecoverSpeed = 7.5f;
		CurrentRollPunch = 1.6f;
		RollPunchHoldTime = 0.14f;
		ActiveShakeDuration = 0.42f;
		ActiveShakeAmplitude = 7.5f;
		bActiveShakeHorizontalOnly = false;
		RemainingShakeTime = ActiveShakeDuration;
		LightFlashColor = FLinearColor(1.0f, 0.08f, 0.14f, 1.0f);
		LightFlashAlpha = 1.0f;
		LightFlashDecayRate = 3.4f;
		ApplyBlendedStageVisuals(CurrentDarkAlpha);
		break;

	default:
		break;
	}
}

void AShiftOfficeStageActor::ResetLookAround(bool bInstant)
{
	TargetLookYawOffset = 0.0f;
	TargetLookPitchOffset = 0.0f;
	EdgeHoverElapsed = 0.0f;
	bRecenteringLook = !bInstant;

	if (bInstant)
	{
		CurrentLookYawOffset = 0.0f;
		CurrentLookPitchOffset = 0.0f;
		CurrentLookAwayAlpha = 0.0f;
		bRecenteringLook = false;
	}
}

FVector AShiftOfficeStageActor::GetMonitorPopupWorldLocation() const
{
	if (MonitorPopupAnchor)
	{
		return MonitorPopupAnchor->GetComponentLocation();
	}
	if (MonitorMesh)
	{
		return MonitorMesh->GetComponentLocation() + FVector(0.0f, 0.0f, 26.0f);
	}
	return GetActorTransform().TransformPosition(FVector(92.0f, -66.0f, 118.0f));
}

UShiftUIThemeDataAsset* AShiftOfficeStageActor::ResolveUITheme()
{
	if (RuntimeUITheme)
	{
		return RuntimeUITheme;
	}

	if (UIThemeAsset)
	{
		UIThemeAsset->EnsureDefaultAssetsLoaded();
		RuntimeUITheme = UIThemeAsset;
		return RuntimeUITheme;
	}

	RuntimeUITheme = UShiftUIThemeDataAsset::LoadOrCreateDefaultTheme(this);
	return RuntimeUITheme;
}

UShiftWhiteboardWidget* AShiftOfficeStageActor::EnsureWhiteboardWidgetReady()
{
	if (!WhiteboardWidgetComp)
	{
		return nullptr;
	}

	UShiftUIThemeDataAsset* Theme = ResolveUITheme();

	if (WhiteboardWidgetClass &&
		WhiteboardWidgetComp->GetWidgetClass().Get() != WhiteboardWidgetClass.Get())
	{
		WhiteboardWidgetComp->SetWidgetClass(WhiteboardWidgetClass.Get());
	}
	else if (!WhiteboardWidgetComp->GetWidgetClass())
	{
		if (UClass* FallbackClass = LoadClass<UShiftWhiteboardWidget>(
			nullptr,
			TEXT("/Game/Blueprint/UI/WBP_WhiteboardSchedule.WBP_WhiteboardSchedule_C"),
			FStringView(),
			LOAD_NoWarn | LOAD_Quiet))
		{
			WhiteboardWidgetComp->SetWidgetClass(FallbackClass);
		}
	}

	UUserWidget* UserWidgetObj = WhiteboardWidgetComp->GetUserWidgetObject();
	if (!UserWidgetObj && WhiteboardWidgetComp->GetWidgetClass())
	{
		WhiteboardWidgetComp->InitWidget();
		UserWidgetObj = WhiteboardWidgetComp->GetUserWidgetObject();
	}

	UShiftWhiteboardWidget* Whiteboard = Cast<UShiftWhiteboardWidget>(UserWidgetObj);
	if (Whiteboard && CachedWhiteboardWidget.Get() != Whiteboard)
	{
		Whiteboard->InitBoard(Theme);
		CachedWhiteboardWidget = Whiteboard;
		WhiteboardWidgetComp->RequestRenderUpdate();
	}

	return Whiteboard;
}

UShiftStatusBarWidget* AShiftOfficeStageActor::EnsureMonitorStatusWidgetReady()
{
	if (!MonitorStatusWidgetComp)
	{
		return nullptr;
	}

	UShiftUIThemeDataAsset* Theme = ResolveUITheme();

	if (MonitorStatusWidgetClass &&
		MonitorStatusWidgetComp->GetWidgetClass().Get() != MonitorStatusWidgetClass.Get())
	{
		MonitorStatusWidgetComp->SetWidgetClass(MonitorStatusWidgetClass.Get());
	}
	else if (!MonitorStatusWidgetComp->GetWidgetClass())
	{
		if (UClass* FallbackClass = LoadClass<UShiftStatusBarWidget>(
			nullptr,
			TEXT("/Game/Blueprint/UI/WBP_StatusBar.WBP_StatusBar_C"),
			FStringView(),
			LOAD_NoWarn | LOAD_Quiet))
		{
			MonitorStatusWidgetComp->SetWidgetClass(FallbackClass);
		}
	}

	UUserWidget* UserWidgetObj = MonitorStatusWidgetComp->GetUserWidgetObject();
	if (!UserWidgetObj && MonitorStatusWidgetComp->GetWidgetClass())
	{
		MonitorStatusWidgetComp->InitWidget();
		UserWidgetObj = MonitorStatusWidgetComp->GetUserWidgetObject();
	}

	UShiftStatusBarWidget* StatusWidget = Cast<UShiftStatusBarWidget>(UserWidgetObj);
	if (StatusWidget && CachedMonitorStatusWidget.Get() != StatusWidget)
	{
		StatusWidget->InitPanel(Theme);
		CachedMonitorStatusWidget = StatusWidget;
		MonitorStatusWidgetComp->RequestRenderUpdate();
	}

	return StatusWidget;
}

void AShiftOfficeStageActor::UpdateEdgeLookAround(float DeltaTime)
{
	if (!bEnableEdgeLookAround)
	{
		ResetLookAround(false);
		CurrentLookYawOffset = FMath::FInterpTo(CurrentLookYawOffset, 0.0f, DeltaTime, LookRecenterInterpSpeed);
		CurrentLookPitchOffset = FMath::FInterpTo(CurrentLookPitchOffset, 0.0f, DeltaTime, LookRecenterInterpSpeed);
		CurrentLookAwayAlpha = FMath::FInterpTo(CurrentLookAwayAlpha, 0.0f, DeltaTime, 12.0f);
		return;
	}

	const UGameInstance* GI = GetGameInstance();
	const UShiftGameSubsystem* GS = GI ? GI->GetSubsystem<UShiftGameSubsystem>() : nullptr;
	// 仅在自由选牌态（HandReady）且未暂停时允许边缘环顾；进入标题/暂停/交锋/揭晓/弹窗/每日锦囊时自动平稳回正并锁定
	const bool bFlowBlocking = (GS && (GS->GetFlowState() != EShiftFlowState::HandReady || GS->IsGamePaused()));
	const bool bDraggingCard = bExternalDraggingCard || (FSlateApplication::IsInitialized() && FSlateApplication::Get().IsDragDropping());

	if (bFlowBlocking || bDraggingCard)
	{
		// 对话交锋、弹窗或拖牌出牌时自动平稳回正视角，确保事件投放区、SHIFT 按钮与弹窗立即可用
		TargetLookYawOffset = 0.0f;
		TargetLookPitchOffset = 0.0f;
		EdgeHoverElapsed = 0.0f;
		bRecenteringLook = true;
	}
	else if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		// 快捷键一键回正视角：鼠标中键 或 C 键
		if (PC->WasInputKeyJustPressed(EKeys::MiddleMouseButton) || PC->WasInputKeyJustPressed(EKeys::C))
		{
			ResetLookAround(false);
		}

		int32 ViewportW = 0;
		int32 ViewportH = 0;
		PC->GetViewportSize(ViewportW, ViewportH);

		float MouseX = 0.0f;
		float MouseY = 0.0f;
		const bool bHasMouse = (ViewportW > 0 && ViewportH > 0) && PC->GetMousePosition(MouseX, MouseY);

		bool bActiveEdgeInput = false;
		bool bPointerInEdgeZone = false;
		bool bPointerInBottomEdge = false;
		if (bHasMouse)
		{
			const float NormX = MouseX / static_cast<float>(ViewportW);
			const float NormY = MouseY / static_cast<float>(ViewportH);

			// 仅当指针位于游戏视口内时响应边缘巡视（防止移出 PIE 窗口去点编辑器面板时镜头乱飞）
			if (NormX >= 0.0f && NormX <= 1.0f && NormY >= 0.0f && NormY <= 1.0f)
			{
				const float SafeZoneX = FMath::Clamp(EdgePanZoneX, 0.01f, 0.25f);
				const float SafeZoneY = FMath::Clamp(EdgePanZoneY, 0.01f, 0.25f);
				bPointerInBottomEdge = (NormY > 1.0f - SafeZoneY);

				// 悬停在底部按钮/手牌等交互控件上时始终屏蔽边缘巡视
				if (!bEdgePanBlockedByUI)
				{
					float YawDir = 0.0f;
					if (NormX < SafeZoneX)
					{
						const float Strength = FMath::Pow(FMath::Clamp((SafeZoneX - NormX) / SafeZoneX, 0.0f, 1.0f), 1.35f);
						YawDir = -Strength;
					}
					else if (NormX > 1.0f - SafeZoneX)
					{
						const float Strength = FMath::Pow(FMath::Clamp((NormX - (1.0f - SafeZoneX)) / SafeZoneX, 0.0f, 1.0f), 1.35f);
						YawDir = Strength;
					}

					float PitchDir = 0.0f;
					if (NormY < SafeZoneY)
					{
						const float Strength = FMath::Pow(FMath::Clamp((SafeZoneY - NormY) / SafeZoneY, 0.0f, 1.0f), 1.35f);
						PitchDir = Strength; // 滑到顶部边缘 -> 抬头
					}
					else if (bPointerInBottomEdge)
					{
						const float Strength = FMath::Pow(FMath::Clamp((NormY - (1.0f - SafeZoneY)) / SafeZoneY, 0.0f, 1.0f), 1.35f);
						PitchDir = -Strength; // 滑到底部边缘 -> 低头
					}

					// 回正过程中先平稳归零，防止点完底部 SHIFT 后指针仍在下缘立刻又把镜头拽下去
					if (!FMath::IsNearlyZero(YawDir) || !FMath::IsNearlyZero(PitchDir))
					{
						bPointerInEdgeZone = true;
						if (!bRecenteringLook)
						{
							// 正视工位起步需持续悬停满 EdgePanHoverDelay（默认 0.5s）才开始转动；已偏离中心环顾时反方向回看免等待
							const bool bStartingFromCenter =
								!IsLookingAround() &&
								FMath::Abs(TargetLookYawOffset) <= 0.1f &&
								FMath::Abs(TargetLookPitchOffset) <= 0.1f;

							bool bCanPanNow = true;
							if (bStartingFromCenter && EdgePanHoverDelay > KINDA_SMALL_NUMBER)
							{
								EdgeHoverElapsed += DeltaTime;
								bCanPanNow = (EdgeHoverElapsed >= EdgePanHoverDelay);
							}

							if (bCanPanNow)
							{
								bActiveEdgeInput = true;
								TargetLookYawOffset = FMath::Clamp(
									TargetLookYawOffset + YawDir * EdgePanYawSpeed * DeltaTime,
									-MaxLookYawLeft,
									MaxLookYawRight);
								TargetLookPitchOffset = FMath::Clamp(
									TargetLookPitchOffset + PitchDir * EdgePanPitchSpeed * DeltaTime,
									-MaxLookPitchDown,
									MaxLookPitchUp);
							}
						}
					}
				}
			}
		}

		if (!bPointerInEdgeZone || bRecenteringLook)
		{
			EdgeHoverElapsed = 0.0f;
		}

		// 低头防卡死：只要鼠标离开屏幕底缘（或悬停回交互控件），下移的俯角立即自动平滑归零，无需手动按中键
		if ((!bPointerInBottomEdge || bEdgePanBlockedByUI) && TargetLookPitchOffset < 0.0f)
		{
			TargetLookPitchOffset = 0.0f;
		}

		// 磁吸回正死区：当玩家用 RTS 反向滑回中心附近且鼠标离开边缘时，自动温柔归零，不会卡在 1.8° 导致对话不出现
		if (!bActiveEdgeInput && !bRecenteringLook)
		{
			if (FMath::Abs(TargetLookYawOffset) <= CenterSnapAngleDeg &&
				FMath::Abs(TargetLookPitchOffset) <= CenterSnapAngleDeg)
			{
				TargetLookYawOffset = 0.0f;
				TargetLookPitchOffset = 0.0f;
			}
		}
	}

	const float ActiveInterpSpeed = bRecenteringLook ? LookRecenterInterpSpeed : LookInterpSpeed;
	CurrentLookYawOffset = FMath::FInterpTo(CurrentLookYawOffset, TargetLookYawOffset, DeltaTime, ActiveInterpSpeed);
	CurrentLookPitchOffset = FMath::FInterpTo(CurrentLookPitchOffset, TargetLookPitchOffset, DeltaTime, ActiveInterpSpeed);

	if (FMath::IsNearlyZero(TargetLookYawOffset) && FMath::Abs(CurrentLookYawOffset) < 0.05f)
	{
		CurrentLookYawOffset = 0.0f;
	}
	if (FMath::IsNearlyZero(TargetLookPitchOffset) && FMath::Abs(CurrentLookPitchOffset) < 0.05f)
	{
		CurrentLookPitchOffset = 0.0f;
	}
	if (bRecenteringLook && CurrentLookYawOffset == 0.0f && CurrentLookPitchOffset == 0.0f)
	{
		bRecenteringLook = false;
	}

	const float MaxAngleDeviation = FMath::Max(
		FMath::Abs(CurrentLookYawOffset),
		FMath::Abs(CurrentLookPitchOffset));
	const float RawLookAlpha = FMath::GetMappedRangeValueClamped(
		FVector2D(UIFadeStartAngleDeg, FMath::Max(UIFadeStartAngleDeg + 0.5f, UIFadeFullAngleDeg)),
		FVector2D(0.0f, 1.0f),
		MaxAngleDeviation);

	CurrentLookAwayAlpha = FMath::FInterpTo(CurrentLookAwayAlpha, RawLookAlpha, DeltaTime, 12.0f);
	if (RawLookAlpha <= KINDA_SMALL_NUMBER && CurrentLookAwayAlpha < 0.005f)
	{
		CurrentLookAwayAlpha = 0.0f;
	}
}

void AShiftOfficeStageActor::ApplyBlendedStageVisuals(float DarkAlpha)
{
	const float ClampedAlpha = FMath::Clamp(DarkAlpha, 0.0f, 1.0f);
	const FLinearColor BlendedMainColor = FMath::Lerp(NormalLightColor, DarkFaceLightColor, ClampedAlpha);

	const float FlashBoost = FMath::Clamp(LightFlashAlpha, 0.0f, 1.0f);
	const FLinearColor EffectiveMainColor = FMath::Lerp(BlendedMainColor, LightFlashColor, FlashBoost * 0.72f);

	if (OfficeMainLight)
	{
		OfficeMainLight->SetLightColor(EffectiveMainColor);
		OfficeMainLight->SetIntensity(FMath::Lerp(NormalLightIntensity, DarkLightIntensity, ClampedAlpha) * (1.0f + FlashBoost * 1.45f));
	}

	if (DarkFaceRimLight)
	{
		const float RimChargeBoost = 1.0f + ChargeTensionAlpha * 0.85f;
		DarkFaceRimLight->SetLightColor(FMath::Lerp(
			FMath::Lerp(NormalLightColor, DarkRimLightColor, FMath::Max(ClampedAlpha, ChargeTensionAlpha * 0.85f)),
			LightFlashColor,
			FlashBoost * 0.60f));
		DarkFaceRimLight->SetIntensity(FMath::Lerp(NormalRimIntensity, DarkRimIntensity, FMath::Max(ClampedAlpha, ChargeTensionAlpha * 0.85f)) * (1.0f + FlashBoost * 1.65f) * RimChargeBoost);
	}

	if (CeilingLightFront)
	{
		CeilingLightFront->SetLightColor(BlendedMainColor);
		CeilingLightFront->SetIntensity(FMath::Lerp(CeilingRectNormalIntensity, CeilingRectDarkIntensity, ClampedAlpha));
	}

	if (CeilingLightBack)
	{
		CeilingLightBack->SetLightColor(FMath::Lerp(NormalLightColor, DarkRimLightColor, ClampedAlpha * 0.55f));
		CeilingLightBack->SetIntensity(FMath::Lerp(CeilingRectNormalIntensity * 0.85f, CeilingRectDarkIntensity * 0.75f, ClampedAlpha));
	}

	if (DeskLampLight)
	{
		DeskLampLight->SetLightColor(FMath::Lerp(DeskLampColor, FLinearColor(1.0f, 0.48f, 0.36f, 1.0f), ClampedAlpha * 0.65f));
		DeskLampLight->SetIntensity(FMath::Lerp(DeskLampNormalIntensity, DeskLampDarkIntensity, ClampedAlpha));
	}

	if (DeskCamera)
	{
		const float SmoothTitleAlpha = FMath::SmoothStep(0.0f, 1.0f, TitleCameraBlendAlpha);
		const float BaseFOV = FMath::Lerp(NormalCameraFOV, DarkFaceCameraFOV, ClampedAlpha) + TitleCameraFOVOffset * SmoothTitleAlpha;
		const float ChargeFOVOffset = -6.0f * FMath::Clamp(ChargeTensionAlpha, 0.0f, 1.0f);
		DeskCamera->SetFieldOfView(FMath::Clamp(BaseFOV + CurrentFOVPunch + ChargeFOVOffset, 35.0f, 95.0f));
	}

	if (bDriveSunByShiftPhase && SunDirectionalLight)
	{
		SunDirectionalLight->SetActorRotation(TargetSunRotation);
		if (UDirectionalLightComponent* SunComp = Cast<UDirectionalLightComponent>(SunDirectionalLight->GetLightComponent()))
		{
			SunComp->SetCastShadows(false);
			const float DimFactor = FMath::Lerp(1.0f, DarkModeSunDimMultiplier, ClampedAlpha);
			const FLinearColor BlendedSunColor = FMath::Lerp(TargetSunColor, FLinearColor(0.45f, 0.14f, 0.25f, 1.0f), ClampedAlpha * 0.65f);
			SunComp->SetLightColor(BlendedSunColor);
			SunComp->SetIntensity(TargetSunIntensity * DimFactor);
		}
	}
}

void AShiftOfficeStageActor::ScanAndCacheStagePosters()
{
	CachedPosterMIDs.Reset();
	bPostersScanned = true;

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const UMaterialInterface* AlignMI = LoadObject<UMaterialInterface>(
		nullptr, TEXT("/Game/Art/Stage3D/Materials/MI_Poster_Align.MI_Poster_Align"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	const UMaterialInterface* KPIMI = LoadObject<UMaterialInterface>(
		nullptr, TEXT("/Game/Art/Stage3D/Materials/MI_Poster_KPI.MI_Poster_KPI"), nullptr, LOAD_NoWarn | LOAD_Quiet);

	static const FName NameAlign(TEXT("MI_Poster_Align"));
	static const FName NameKPI(TEXT("MI_Poster_KPI"));

	auto DetectPosterKind = [AlignMI, KPIMI](const UMaterialInterface* Mat, EShiftPosterKind& OutKind) -> bool
	{
		const UMaterialInterface* Cur = Mat;
		for (int32 Depth = 0; Cur && Depth < 8; ++Depth)
		{
			if ((AlignMI && Cur == AlignMI) || Cur->GetFName() == NameAlign)
			{
				OutKind = EShiftPosterKind::Align;
				return true;
			}
			if ((KPIMI && Cur == KPIMI) || Cur->GetFName() == NameKPI)
			{
				OutKind = EShiftPosterKind::KPI;
				return true;
			}
			const UMaterialInstance* MI = Cast<UMaterialInstance>(Cur);
			Cur = MI ? MI->Parent.Get() : nullptr;
		}
		return false;
	};

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		if (!IsValid(Actor))
		{
			continue;
		}
		TInlineComponentArray<UStaticMeshComponent*> MeshComps;
		Actor->GetComponents<UStaticMeshComponent>(MeshComps);
		for (UStaticMeshComponent* MeshComp : MeshComps)
		{
			if (!IsValid(MeshComp))
			{
				continue;
			}
			const int32 NumMats = MeshComp->GetNumMaterials();
			for (int32 MatIdx = 0; MatIdx < NumMats; ++MatIdx)
			{
				UMaterialInterface* Mat = MeshComp->GetMaterial(MatIdx);
				EShiftPosterKind Kind = EShiftPosterKind::Align;
				if (!DetectPosterKind(Mat, Kind))
				{
					continue;
				}
				UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Mat);
				if (!MID)
				{
					MID = MeshComp->CreateDynamicMaterialInstance(MatIdx, Mat);
				}
				if (MID)
				{
					FCachedPosterMID Entry;
					Entry.MID = MID;
					Entry.Kind = Kind;
					CachedPosterMIDs.Add(MoveTemp(Entry));
				}
			}
		}
	}
}

void AShiftOfficeStageActor::RefreshLocalizedStagePosters()
{
	if (!bPostersScanned || CachedPosterMIDs.IsEmpty())
	{
		ScanAndCacheStagePosters();
	}

	if (CachedPosterMIDs.IsEmpty())
	{
		return;
	}

	UShiftUIThemeDataAsset* Theme = ResolveUITheme();
	if (!Theme)
	{
		return;
	}

	const bool bIsEN = ShiftLoc::IsEN();
	UTexture2D* AlignTex = bIsEN
		? (Theme->Poster_Align_EN ? Theme->Poster_Align_EN.Get() : Theme->Poster_Align_ZH.Get())
		: (Theme->Poster_Align_ZH ? Theme->Poster_Align_ZH.Get() : Theme->Poster_Align_EN.Get());
	UTexture2D* KPITex = bIsEN
		? (Theme->Poster_KPI_EN ? Theme->Poster_KPI_EN.Get() : Theme->Poster_KPI_ZH.Get())
		: (Theme->Poster_KPI_ZH ? Theme->Poster_KPI_ZH.Get() : Theme->Poster_KPI_EN.Get());

	static const FName PosterTexParam(TEXT("PosterTex"));
	for (const FCachedPosterMID& Entry : CachedPosterMIDs)
	{
		if (UMaterialInstanceDynamic* MID = Entry.MID.Get())
		{
			UTexture2D* TargetTex = (Entry.Kind == EShiftPosterKind::Align) ? AlignTex : KPITex;
			if (TargetTex)
			{
				MID->SetTextureParameterValue(PosterTexParam, TargetTex);
			}
		}
	}
}

void AShiftOfficeStageActor::SyncAllFromSubsystem(bool bSnapLighting)
{
	UGameInstance* GI = GetGameInstance();
	UShiftGameSubsystem* GS = GI ? GI->GetSubsystem<UShiftGameSubsystem>() : nullptr;
	if (!GS)
	{
		return;
	}

	RefreshLocalizedStagePosters();

	bTargetDarkMode = GS->IsDarkFaceMode() ||
		(GS->GetFlowState() == EShiftFlowState::MorningStory && GS->IsMorningDarkThoughtActive());
	if (bSnapLighting)
	{
		CurrentDarkAlpha = bTargetDarkMode ? 1.0f : 0.0f;
	}

	const int32 PhaseIdx = GS->GetPhaseIndex();
	const int32 MaxPhases = GS->GetGameData() ? GS->GetGameData()->MaxPhaseOneDay : 6;
	if (PhaseIdx != CachedPhaseIndex || bSnapLighting)
	{
		CachedPhaseIndex = PhaseIdx;
		ApplyPhaseLighting(PhaseIdx, MaxPhases);
	}
	else
	{
		ApplyBlendedStageVisuals(CurrentDarkAlpha);
	}

	if (UShiftWhiteboardWidget* Whiteboard = EnsureWhiteboardWidgetReady())
	{
		Whiteboard->RefreshFromSubsystem(GS);
		Whiteboard->RefreshDarkModeMagnet(bTargetDarkMode);
		if (WhiteboardWidgetComp)
		{
			WhiteboardWidgetComp->RequestRenderUpdate();
		}
	}

	if (UShiftStatusBarWidget* MonitorStatus = EnsureMonitorStatusWidgetReady())
	{
		MonitorStatus->RefreshFromSubsystem(GS);
		if (MonitorStatusWidgetComp)
		{
			MonitorStatusWidgetComp->RequestRenderUpdate();
		}
	}
}

void AShiftOfficeStageActor::OnFaceModeChangedHandler(bool bIsDarkMode, bool bIsInstantShift)
{
	ResetLookAround(false);
	bTargetDarkMode = bIsDarkMode;
	if (bIsInstantShift)
	{
		// 二段交锋当场变脸时瞬间拉满暗黑态基色（强推镜与震屏统一由 OnFeedbackCueTriggeredHandler 精确编排）
		CurrentDarkAlpha = bIsDarkMode ? 1.0f : 0.0f;
	}
	ApplyBlendedStageVisuals(CurrentDarkAlpha);

	if (UShiftWhiteboardWidget* Whiteboard = EnsureWhiteboardWidgetReady())
	{
		if (const UGameInstance* GI = GetGameInstance())
		{
			if (const UShiftGameSubsystem* GS = GI->GetSubsystem<UShiftGameSubsystem>();
				GS && GS->GetFlowState() == EShiftFlowState::TitleScreen)
			{
				Whiteboard->RefreshFromSubsystem(GS);
			}
		}
		Whiteboard->RefreshDarkModeMagnet(bIsDarkMode);
		if (WhiteboardWidgetComp)
		{
			WhiteboardWidgetComp->RequestRenderUpdate();
		}
	}

	BP_OnFaceModeVisualUpdated(bIsDarkMode, bIsInstantShift);
}

void AShiftOfficeStageActor::SyncUserSettingsFromSubsystem()
{
	if (const UGameInstance* GI = GetGameInstance())
	{
		if (const UShiftGameSubsystem* GS = GI->GetSubsystem<UShiftGameSubsystem>())
		{
			const float DelaySetting = GS->GetUserSettings().EdgePanHoverDelay;
			if (DelaySetting < 0.0f)
			{
				bEnableEdgeLookAround = false;
				ResetLookAround(false);
			}
			else
			{
				bEnableEdgeLookAround = true;
				EdgePanHoverDelay = FMath::Clamp(DelaySetting, 0.0f, 2.0f);
			}
		}
	}
}

void AShiftOfficeStageActor::OnSettingsChangedHandler()
{
	SyncUserSettingsFromSubsystem();
	RefreshLocalizedStagePosters();

	if (const UGameInstance* GI = GetGameInstance())
	{
		if (const UShiftGameSubsystem* GS = GI->GetSubsystem<UShiftGameSubsystem>())
		{
			if (UShiftWhiteboardWidget* Whiteboard = EnsureWhiteboardWidgetReady())
			{
				Whiteboard->RefreshFromSubsystem(GS);
				const bool bDarkNow = GS->IsDarkFaceMode() ||
					(GS->GetFlowState() == EShiftFlowState::MorningStory && GS->IsMorningDarkThoughtActive());
				Whiteboard->RefreshDarkModeMagnet(bDarkNow);
				if (WhiteboardWidgetComp)
				{
					WhiteboardWidgetComp->RequestRenderUpdate();
				}
			}

			if (UShiftStatusBarWidget* MonitorStatus = EnsureMonitorStatusWidgetReady())
			{
				MonitorStatus->RefreshFromSubsystem(GS);
				if (MonitorStatusWidgetComp)
				{
					MonitorStatusWidgetComp->RequestRenderUpdate();
				}
			}
		}
	}
}

void AShiftOfficeStageActor::ClearWhiteboardEcho()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(WhiteboardEchoTimerHandle);
	}

	if (UShiftWhiteboardWidget* Whiteboard = EnsureWhiteboardWidgetReady())
	{
		Whiteboard->ClearActionEcho();
		if (WhiteboardWidgetComp)
		{
			WhiteboardWidgetComp->RequestRenderUpdate();
		}
	}
}

void AShiftOfficeStageActor::OnFeedbackTriggeredHandler(bool bTriggerShake, const FText& EchoText)
{
	// [V3.6] 相机震屏已升级交由 OnFeedbackCueTriggeredHandler 分级执行，此处专职白板回显横幅与警示色
	if (!EchoText.IsEmpty())
	{
		if (UShiftWhiteboardWidget* Whiteboard = EnsureWhiteboardWidgetReady())
		{
			Whiteboard->ShowActionEcho(EchoText, bTriggerShake);
			if (WhiteboardWidgetComp)
			{
				WhiteboardWidgetComp->RequestRenderUpdate();
			}
		}

		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(WhiteboardEchoTimerHandle);
			const UGameInstance* GI = GetGameInstance();
			const UShiftGameSubsystem* GS = GI ? GI->GetSubsystem<UShiftGameSubsystem>() : nullptr;
			// 二段结果揭晓期间（ShiftResult）白板专职展示结果旁白，保持常亮直至玩家点击继续切阶段
			const bool bHoldDuringShiftResult = (GS && GS->GetFlowState() == EShiftFlowState::ShiftResult);
			if (!bHoldDuringShiftResult)
			{
				World->GetTimerManager().SetTimer(
					WhiteboardEchoTimerHandle,
					this,
					&AShiftOfficeStageActor::ClearWhiteboardEcho,
					FMath::Max(1.5f, WhiteboardEchoDuration),
					false);
			}
		}
	}

	BP_OnStageFeedbackTriggered(bTriggerShake, EchoText);
}

void AShiftOfficeStageActor::OnFeedbackCueTriggeredHandler(const FShiftFeedbackCueData& CueData)
{
	TriggerCameraCue(CueData);
}

void AShiftOfficeStageActor::OnFeedbackClearedHandler()
{
	ClearWhiteboardEcho();
}

void AShiftOfficeStageActor::OnStateChangedHandler()
{
	SyncAllFromSubsystem(false);
}
