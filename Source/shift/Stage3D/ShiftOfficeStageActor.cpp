#include "Stage3D/ShiftOfficeStageActor.h"
#include "Core/ShiftGameSubsystem.h"
#include "Data/ShiftGameDataAsset.h"
#include "shift.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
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

	// 玩家桌面偏侧显示器白盒（避开屏幕正中央事件框与左翼小李工位）
	MonitorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MonitorMesh"));
	MonitorMesh->SetupAttachment(StageRoot);
	MonitorMesh->SetRelativeLocation(FVector(92.0f, -66.0f, 92.0f));
	MonitorMesh->SetRelativeRotation(FRotator(0.0f, 22.0f, 0.0f));
	MonitorMesh->SetRelativeScale3D(FVector(0.05f, 0.46f, 0.28f));
	MonitorMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshFinder(TEXT("/Engine/BasicShapes/Cube"));
	if (CubeMeshFinder.Succeeded())
	{
		DeskMesh->SetStaticMesh(CubeMeshFinder.Object);
		MonitorMesh->SetStaticMesh(CubeMeshFinder.Object);
	}

	// 办公室主氛围灯（显式使用 Unitless 单位，使 3200 / 5800 强度参数直观可控）
	OfficeMainLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("OfficeMainLight"));
	OfficeMainLight->SetupAttachment(StageRoot);
	OfficeMainLight->SetRelativeLocation(FVector(190.0f, 0.0f, 255.0f));
	OfficeMainLight->SetIntensityUnits(ELightUnits::Unitless);
	OfficeMainLight->SetAttenuationRadius(1500.0f);
	OfficeMainLight->SetSourceRadius(35.0f);
	OfficeMainLight->SetLightColor(NormalLightColor);
	OfficeMainLight->SetIntensity(NormalLightIntensity);
	OfficeMainLight->SetCastShadows(true);

	// 办公室中后场漫画轮廓补光（腹黑态高亮暗紫/暗红边光）
	DarkFaceRimLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("DarkFaceRimLight"));
	DarkFaceRimLight->SetupAttachment(StageRoot);
	DarkFaceRimLight->SetRelativeLocation(FVector(360.0f, 0.0f, 225.0f));
	DarkFaceRimLight->SetIntensityUnits(ELightUnits::Unitless);
	DarkFaceRimLight->SetAttenuationRadius(1600.0f);
	DarkFaceRimLight->SetSourceRadius(40.0f);
	DarkFaceRimLight->SetLightColor(NormalLightColor);
	DarkFaceRimLight->SetIntensity(NormalRimIntensity);
	DarkFaceRimLight->SetCastShadows(false);
}

void AShiftOfficeStageActor::BeginPlay()
{
	Super::BeginPlay();

	if (DeskCamera)
	{
		InitialCameraRelativeLocation = DeskCamera->GetRelativeLocation();
		DeskCamera->SetFieldOfView(NormalCameraFOV);
	}

	if (!SunDirectionalLight && bDriveSunByShiftPhase)
	{
		SunDirectionalLight = Cast<ADirectionalLight>(
			UGameplayStatics::GetActorOfClass(this, ADirectionalLight::StaticClass()));
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UShiftGameSubsystem* GS = GI->GetSubsystem<UShiftGameSubsystem>())
		{
			GS->OnFaceModeChanged.AddDynamic(this, &AShiftOfficeStageActor::OnFaceModeChangedHandler);
			GS->OnFeedbackTriggered.AddDynamic(this, &AShiftOfficeStageActor::OnFeedbackTriggeredHandler);
			GS->OnStateChanged.AddDynamic(this, &AShiftOfficeStageActor::OnStateChangedHandler);
			SyncAllFromSubsystem(true);
		}
	}
}

void AShiftOfficeStageActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UShiftGameSubsystem* GS = GI->GetSubsystem<UShiftGameSubsystem>())
		{
			GS->OnFaceModeChanged.RemoveDynamic(this, &AShiftOfficeStageActor::OnFaceModeChangedHandler);
			GS->OnFeedbackTriggered.RemoveDynamic(this, &AShiftOfficeStageActor::OnFeedbackTriggeredHandler);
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

	// 2. 阻尼相机震屏与精确复位
	if (RemainingShakeTime > 0.0f && DeskCamera)
	{
		RemainingShakeTime = FMath::Max(0.0f, RemainingShakeTime - DeltaTime);
		if (RemainingShakeTime <= 0.0f)
		{
			DeskCamera->SetRelativeLocation(InitialCameraRelativeLocation);
		}
		else
		{
			const float Decay = FMath::Clamp(RemainingShakeTime / FMath::Max(0.01f, ShakeDuration), 0.0f, 1.0f);
			const float CurrentAmp = ShakeAmplitude * Decay;
			const FVector Offset(
				0.0f,
				FMath::FRandRange(-CurrentAmp, CurrentAmp),
				FMath::FRandRange(-CurrentAmp * 0.75f, CurrentAmp * 0.75f));
			DeskCamera->SetRelativeLocation(InitialCameraRelativeLocation + Offset);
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
	RemainingShakeTime = ShakeDuration;
}

void AShiftOfficeStageActor::ApplyBlendedStageVisuals(float DarkAlpha)
{
	const float ClampedAlpha = FMath::Clamp(DarkAlpha, 0.0f, 1.0f);

	if (OfficeMainLight)
	{
		OfficeMainLight->SetLightColor(FMath::Lerp(NormalLightColor, DarkFaceLightColor, ClampedAlpha));
		OfficeMainLight->SetIntensity(FMath::Lerp(NormalLightIntensity, DarkLightIntensity, ClampedAlpha));
	}

	if (DarkFaceRimLight)
	{
		DarkFaceRimLight->SetLightColor(FMath::Lerp(NormalLightColor, DarkRimLightColor, ClampedAlpha));
		DarkFaceRimLight->SetIntensity(FMath::Lerp(NormalRimIntensity, DarkRimIntensity, ClampedAlpha));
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
	BP_OnFaceModeVisualUpdated(bIsDarkMode, bIsInstantShift);
}

void AShiftOfficeStageActor::OnFeedbackTriggeredHandler(bool bTriggerShake, const FText& EchoText)
{
	if (bTriggerShake)
	{
		TriggerStageCameraShake();
	}
	BP_OnStageFeedbackTriggered(bTriggerShake, EchoText);
}

void AShiftOfficeStageActor::OnStateChangedHandler()
{
	SyncAllFromSubsystem(false);
}
