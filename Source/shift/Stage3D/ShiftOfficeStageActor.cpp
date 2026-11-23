#include "Stage3D/ShiftOfficeStageActor.h"
#include "Core/ShiftGameSubsystem.h"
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
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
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

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UShiftGameSubsystem* GS = GI->GetSubsystem<UShiftGameSubsystem>())
		{
			GS->OnFaceModeChanged.AddDynamic(this, &AShiftOfficeStageActor::OnFaceModeChangedHandler);
			GS->OnFeedbackTriggered.AddDynamic(this, &AShiftOfficeStageActor::OnFeedbackTriggeredHandler);
			GS->OnFeedbackCleared.AddDynamic(this, &AShiftOfficeStageActor::OnFeedbackClearedHandler);
			GS->OnStateChanged.AddDynamic(this, &AShiftOfficeStageActor::OnStateChangedHandler);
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
			GS->OnFeedbackCleared.RemoveDynamic(this, &AShiftOfficeStageActor::OnFeedbackClearedHandler);
			GS->OnStateChanged.RemoveDynamic(this, &AShiftOfficeStageActor::OnStateChangedHandler);
		}
	}

	Super::EndPlay(EndPlayReason);
}

void AShiftOfficeStageActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 1. 平滑过渡灯光色温与腹黑 FOV 压迫推近
	const float TargetAlpha = bTargetDarkMode ? 1.0f : 0.0f;
	if (!FMath::IsNearlyEqual(CurrentDarkAlpha, TargetAlpha, 0.001f))
	{
		CurrentDarkAlpha = FMath::FInterpTo(CurrentDarkAlpha, TargetAlpha, DeltaTime, VisualBlendSpeed);
		ApplyBlendedStageVisuals(CurrentDarkAlpha);
	}

	// 2. RTS 式屏幕边缘巡视环顾（左右环顾 + 抬头低头）
	UpdateEdgeLookAround(DeltaTime);

	// 3. 阻尼相机震屏 + 探身横向视差 + 旋转统一写回 DeskCamera
	FVector CurrentShakeOffset = FVector::ZeroVector;
	if (RemainingShakeTime > 0.0f)
	{
		RemainingShakeTime = FMath::Max(0.0f, RemainingShakeTime - DeltaTime);
		if (RemainingShakeTime > 0.0f)
		{
			const float Decay = FMath::Clamp(RemainingShakeTime / FMath::Max(0.01f, ShakeDuration), 0.0f, 1.0f);
			const float CurrentAmp = ShakeAmplitude * Decay;
			CurrentShakeOffset = FVector(
				0.0f,
				FMath::FRandRange(-CurrentAmp, CurrentAmp),
				FMath::FRandRange(-CurrentAmp * 0.75f, CurrentAmp * 0.75f));
		}
	}

	if (DeskCamera)
	{
		const float MaxYawSpan = FMath::Max(1.0f, FMath::Max(MaxLookYawLeft, MaxLookYawRight));
		const float NormYaw = FMath::Clamp(CurrentLookYawOffset / MaxYawSpan, -1.0f, 1.0f);
		const FVector LookParallaxOffset(0.0f, NormYaw * LookParallaxShiftY, 0.0f);

		DeskCamera->SetRelativeLocation(InitialCameraRelativeLocation + LookParallaxOffset + CurrentShakeOffset);
		DeskCamera->SetRelativeRotation(FRotator(
			InitialCameraRelativeRotation.Pitch + CurrentLookPitchOffset,
			InitialCameraRelativeRotation.Yaw + CurrentLookYawOffset,
			InitialCameraRelativeRotation.Roll));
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
	RemainingShakeTime = ShakeDuration;
}

void AShiftOfficeStageActor::ResetLookAround(bool bInstant)
{
	TargetLookYawOffset = 0.0f;
	TargetLookPitchOffset = 0.0f;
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
	const bool bModalBlocking = (GS && GS->GetFlowState() == EShiftFlowState::ModalPopup);
	const bool bDraggingCard = bExternalDraggingCard || (FSlateApplication::IsInitialized() && FSlateApplication::Get().IsDragDropping());

	if (bModalBlocking || bDraggingCard)
	{
		// 弹窗或拖牌出牌时自动平稳回正视角，确保事件投放区与弹窗立即可用
		TargetLookYawOffset = 0.0f;
		TargetLookPitchOffset = 0.0f;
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
		if (bHasMouse)
		{
			const float NormX = MouseX / static_cast<float>(ViewportW);
			const float NormY = MouseY / static_cast<float>(ViewportH);

			// 仅当指针位于游戏视口内时响应边缘巡视（防止移出 PIE 窗口去点编辑器面板时镜头乱飞）
			if (NormX >= 0.0f && NormX <= 1.0f && NormY >= 0.0f && NormY <= 1.0f)
			{
				const bool bAllowEdgePanNow = !bEdgePanBlockedByUI || (CurrentLookAwayAlpha >= 0.08f);
				if (bAllowEdgePanNow)
				{
					const float SafeZoneX = FMath::Clamp(EdgePanZoneX, 0.01f, 0.25f);
					const float SafeZoneY = FMath::Clamp(EdgePanZoneY, 0.01f, 0.25f);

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
					else if (NormY > 1.0f - SafeZoneY)
					{
						const float Strength = FMath::Pow(FMath::Clamp((NormY - (1.0f - SafeZoneY)) / SafeZoneY, 0.0f, 1.0f), 1.35f);
						PitchDir = -Strength; // 滑到底部边缘 -> 低头
					}

					// 正在一键回正途中若玩家主动把鼠标划回边缘，且离中心已够近或反向拖拽，允许立即接管巡视
					if (!FMath::IsNearlyZero(YawDir) || !FMath::IsNearlyZero(PitchDir))
					{
						if (!bRecenteringLook || (FMath::Abs(CurrentLookYawOffset) < 1.0f && FMath::Abs(CurrentLookPitchOffset) < 1.0f))
						{
							bRecenteringLook = false;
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

	if (OfficeMainLight)
	{
		OfficeMainLight->SetLightColor(BlendedMainColor);
		OfficeMainLight->SetIntensity(FMath::Lerp(NormalLightIntensity, DarkLightIntensity, ClampedAlpha));
	}

	if (DarkFaceRimLight)
	{
		DarkFaceRimLight->SetLightColor(FMath::Lerp(NormalLightColor, DarkRimLightColor, ClampedAlpha));
		DarkFaceRimLight->SetIntensity(FMath::Lerp(NormalRimIntensity, DarkRimIntensity, ClampedAlpha));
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
		DeskCamera->SetFieldOfView(FMath::Lerp(NormalCameraFOV, DarkFaceCameraFOV, ClampedAlpha));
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

void AShiftOfficeStageActor::SyncAllFromSubsystem(bool bSnapLighting)
{
	UGameInstance* GI = GetGameInstance();
	UShiftGameSubsystem* GS = GI ? GI->GetSubsystem<UShiftGameSubsystem>() : nullptr;
	if (!GS)
	{
		return;
	}

	bTargetDarkMode = GS->IsDarkFaceMode();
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
	bTargetDarkMode = bIsDarkMode;
	if (bIsInstantShift)
	{
		// 二段交锋当场变脸时瞬间切换强冲击氛围光并触发震屏
		CurrentDarkAlpha = bIsDarkMode ? 1.0f : 0.0f;
		TriggerStageCameraShake();
	}
	ApplyBlendedStageVisuals(CurrentDarkAlpha);

	if (UShiftWhiteboardWidget* Whiteboard = EnsureWhiteboardWidgetReady())
	{
		Whiteboard->RefreshDarkModeMagnet(bIsDarkMode);
		if (WhiteboardWidgetComp)
		{
			WhiteboardWidgetComp->RequestRenderUpdate();
		}
	}

	BP_OnFaceModeVisualUpdated(bIsDarkMode, bIsInstantShift);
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
	if (bTriggerShake)
	{
		TriggerStageCameraShake();
	}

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
			World->GetTimerManager().SetTimer(
				WhiteboardEchoTimerHandle,
				this,
				&AShiftOfficeStageActor::ClearWhiteboardEcho,
				FMath::Max(1.5f, WhiteboardEchoDuration),
				false);
		}
	}

	BP_OnStageFeedbackTriggered(bTriggerShake, EchoText);
}

void AShiftOfficeStageActor::OnFeedbackClearedHandler()
{
	ClearWhiteboardEcho();
}

void AShiftOfficeStageActor::OnStateChangedHandler()
{
	SyncAllFromSubsystem(false);
}
