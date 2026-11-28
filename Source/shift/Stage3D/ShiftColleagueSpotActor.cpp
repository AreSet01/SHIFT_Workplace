#include "Stage3D/ShiftColleagueSpotActor.h"
#include "Core/ShiftGameSubsystem.h"
#include "Data/ShiftGameDataAsset.h"
#include "shift.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace ShiftSpotInternal
{
	static const TCHAR* GetDefaultSpritePath(EShiftColleagueId Id)
	{
		switch (Id)
		{
		case EShiftColleagueId::Li:    return TEXT("/Game/UI/PixelArt/T_Spr_Li.T_Spr_Li");
		case EShiftColleagueId::Zhang: return TEXT("/Game/UI/PixelArt/T_Spr_Zhang.T_Spr_Zhang");
		case EShiftColleagueId::Chen:  return TEXT("/Game/UI/PixelArt/T_Spr_Chen.T_Spr_Chen");
		default:                       return TEXT("/Game/UI/PixelArt/T_Spr_Li.T_Spr_Li");
		}
	}

	static const TCHAR* GetDefaultHighBlameSpritePath(EShiftColleagueId Id)
	{
		switch (Id)
		{
		case EShiftColleagueId::Li:    return TEXT("/Game/UI/PixelArt/T_Spr_Li_High.T_Spr_Li_High");
		case EShiftColleagueId::Zhang: return TEXT("/Game/UI/PixelArt/T_Spr_Zhang_High.T_Spr_Zhang_High");
		case EShiftColleagueId::Chen:  return TEXT("/Game/UI/PixelArt/T_Spr_Chen_High.T_Spr_Chen_High");
		default:                       return TEXT("/Game/UI/PixelArt/T_Spr_Li_High.T_Spr_Li_High");
		}
	}

	static constexpr const TCHAR* DefaultStandeeMaterialPath = TEXT("/Game/Art/Stage3D/Materials/M_ShiftPixelStandee.M_ShiftPixelStandee");
	static constexpr const TCHAR* DefaultPotMaterialPath = TEXT("/Game/Art/Stage3D/Materials/M_ShiftBlamePot.M_ShiftBlamePot");
}

AShiftColleagueSpotActor::AShiftColleagueSpotActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;

	SpotRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SpotRoot"));
	SetRootComponent(SpotRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneFinder(TEXT("/Engine/BasicShapes/Plane"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder"));

	// 工位桌面白盒（底面贴合 Z=0 地板，桌面高度 76cm）
	SpotDeskMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SpotDeskMesh"));
	SpotDeskMesh->SetupAttachment(SpotRoot);
	SpotDeskMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 38.0f));
	SpotDeskMesh->SetRelativeScale3D(FVector(0.72f, 1.38f, 0.76f));
	SpotDeskMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CubeFinder.Succeeded())
	{
		SpotDeskMesh->SetStaticMesh(CubeFinder.Object);
	}

	// 同事工位显示器白盒（放在桌面一侧，露出同事 2.5D 立牌正面）
	SpotMonitorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SpotMonitorMesh"));
	SpotMonitorMesh->SetupAttachment(SpotRoot);
	SpotMonitorMesh->SetRelativeLocation(FVector(-12.0f, 44.0f, 94.0f));
	SpotMonitorMesh->SetRelativeRotation(FRotator(0.0f, -24.0f, 0.0f));
	SpotMonitorMesh->SetRelativeScale3D(FVector(0.05f, 0.44f, 0.28f));
	SpotMonitorMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CubeFinder.Succeeded())
	{
		SpotMonitorMesh->SetStaticMesh(CubeFinder.Object);
	}

	// 办公椅靠背白盒（立牌正后方增加纵深感）
	SpotChairMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SpotChairMesh"));
	SpotChairMesh->SetupAttachment(SpotRoot);
	SpotChairMesh->SetRelativeLocation(FVector(46.0f, 0.0f, 56.0f));
	SpotChairMesh->SetRelativeScale3D(FVector(0.12f, 0.54f, 0.96f));
	SpotChairMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CubeFinder.Succeeded())
	{
		SpotChairMesh->SetStaticMesh(CubeFinder.Object);
	}

	// 2.5D 像素立牌底座
	StandeeBaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StandeeBaseMesh"));
	StandeeBaseMesh->SetupAttachment(SpotRoot);
	StandeeBaseMesh->SetRelativeLocation(FVector(18.0f, 0.0f, 78.5f));
	StandeeBaseMesh->SetRelativeScale3D(FVector(0.16f, 0.62f, 0.05f));
	StandeeBaseMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CubeFinder.Succeeded())
	{
		StandeeBaseMesh->SetStaticMesh(CubeFinder.Object);
	}

	// 2.5D 像素立牌主体（BasicShapes/Plane 按 Pitch=0, Yaw=90, Roll=90 竖立且 UV 正向朝向 -X 玩家方向）
	ColleagueBodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ColleagueBodyMesh"));
	ColleagueBodyMesh->SetupAttachment(SpotRoot);
	ColleagueBodyMesh->SetRelativeLocation(FVector(18.0f, 0.0f, 118.0f));
	ColleagueBodyMesh->SetRelativeRotation(FRotator(0.0f, 90.0f, 90.0f));
	ColleagueBodyMesh->SetRelativeScale3D(FVector(0.76f, 0.76f, 1.0f));
	ColleagueBodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (PlaneFinder.Succeeded())
	{
		ColleagueBodyMesh->SetStaticMesh(PlaneFinder.Object);
	}
	else if (CylinderFinder.Succeeded())
	{
		ColleagueBodyMesh->SetStaticMesh(CylinderFinder.Object);
	}

	// 头顶 4 颗 3D 锅块白盒（阶段 2 将直接替换为 Blender 铸铁黑锅 SM_BlamePot）
	PotPipMeshes.Reserve(MaxPotSlotCount);
	PotPopTimers.Init(0.0f, MaxPotSlotCount);
	for (int32 i = 0; i < MaxPotSlotCount; ++i)
	{
		const FName PipName(*FString::Printf(TEXT("PotPip_%d"), i));
		UStaticMeshComponent* Pip = CreateDefaultSubobject<UStaticMeshComponent>(PipName);
		Pip->SetupAttachment(SpotRoot);
		Pip->SetRelativeLocation(FVector(18.0f, (i - 1.5f) * PotSpacing, PotBaseHeight));
		Pip->SetRelativeScale3D(PotBaseScale);
		Pip->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Pip->SetVisibility(false);
		if (CylinderFinder.Succeeded())
		{
			Pip->SetStaticMesh(CylinderFinder.Object);
		}
		else if (CubeFinder.Succeeded())
		{
			Pip->SetStaticMesh(CubeFinder.Object);
		}
		PotPipMeshes.Add(Pip);
	}

	// [V3 增量] 2D HUD 投影锚点：铭牌锚定在立牌底座前/胸口下方，漫画气泡锚定在头部嘴侧（均可按关卡实例微调）
	NameplateAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("NameplateAnchor"));
	NameplateAnchor->SetupAttachment(SpotRoot);
	NameplateAnchor->SetRelativeLocation(FVector(-14.0f, 0.0f, 84.0f));

	SpeechBubbleAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("SpeechBubbleAnchor"));
	SpeechBubbleAnchor->SetupAttachment(SpotRoot);
	SpeechBubbleAnchor->SetRelativeLocation(FVector(18.0f, 0.0f, 160.0f));

	// 被甩锅命中后的局部 3D 高亮补光（置立牌正前方，不投阴影，常态熄灭）
	BlameHighlightLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BlameHighlightLight"));
	BlameHighlightLight->SetupAttachment(SpotRoot);
	BlameHighlightLight->SetRelativeLocation(FVector(-26.0f, 0.0f, 124.0f));
	BlameHighlightLight->SetIntensityUnits(ELightUnits::Unitless);
	BlameHighlightLight->SetAttenuationRadius(190.0f);
	BlameHighlightLight->SetSourceRadius(20.0f);
	BlameHighlightLight->SetLightColor(FLinearColor(1.0f, 0.32f, 0.22f, 1.0f));
	BlameHighlightLight->SetIntensity(0.0f);
	BlameHighlightLight->SetCastShadows(false);
}

void AShiftColleagueSpotActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	ApplyStandeeMaterial();

	// 仅在编辑期非运行态响应预览参数，方便直接核对锅块高度、表情切换与构图
	if (!HasActorBegunPlay())
	{
		DisplayedBlame = FMath::Clamp(EditorPreviewBlame, 0, MaxPotSlotCount);
		bDisplayedLeaves = false;
		UpdateStandeeExpressionTexture(DisplayedBlame >= HighBlameExpressionThreshold);
		LayoutPotPips(DisplayedBlame, 0.0f, DisplayedBlame >= CachedMaxBlame - 1);
	}
}

void AShiftColleagueSpotActor::BeginPlay()
{
	Super::BeginPlay();

	if (ColleagueBodyMesh)
	{
		InitialStandeeLocation = ColleagueBodyMesh->GetRelativeLocation();
		InitialStandeeRotation = ColleagueBodyMesh->GetRelativeRotation();
		InitialStandeeScale = ColleagueBodyMesh->GetRelativeScale3D();
	}

	ApplyStandeeMaterial();

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UShiftGameSubsystem* GS = GI->GetSubsystem<UShiftGameSubsystem>())
		{
			CachedMaxBlame = FMath::Clamp(GS->GetEffectiveMaxColleagueBlame(), 1, MaxPotSlotCount);
			GS->OnColleagueUpdated.AddDynamic(this, &AShiftColleagueSpotActor::OnColleagueUpdatedHandler);
			GS->OnFeedbackCueTriggered.AddDynamic(this, &AShiftColleagueSpotActor::OnFeedbackCueTriggeredHandler);
			GS->OnStateChanged.AddDynamic(this, &AShiftColleagueSpotActor::OnStateChangedHandler);
			OnStateChangedHandler();
		}
	}
}

void AShiftColleagueSpotActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UShiftGameSubsystem* GS = GI->GetSubsystem<UShiftGameSubsystem>())
		{
			GS->OnColleagueUpdated.RemoveDynamic(this, &AShiftColleagueSpotActor::OnColleagueUpdatedHandler);
			GS->OnFeedbackCueTriggered.RemoveDynamic(this, &AShiftColleagueSpotActor::OnFeedbackCueTriggeredHandler);
			GS->OnStateChanged.RemoveDynamic(this, &AShiftColleagueSpotActor::OnStateChangedHandler);
		}
	}

	Super::EndPlay(EndPlayReason);
}

void AShiftColleagueSpotActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	AnimElapsed += DeltaTime;

	// 1. 2.5D 像素立牌呼吸起伏 / 接锅受惊弹跳 / 爆煲离场倒伏（运行时水平对齐相机平面，移动视角始终保持正向不歪斜）
	float ActiveCameraYaw = 0.0f;
	bool bUseCameraFacing = false;
	if (bBillboardFaceCamera && HasActorBegunPlay())
	{
		if (const APlayerCameraManager* CamMgr = UGameplayStatics::GetPlayerCameraManager(this, 0))
		{
			ActiveCameraYaw = CamMgr->GetCameraRotation().Yaw;
			bUseCameraFacing = true;
		}
	}

	if (StandeeBaseMesh && bUseCameraFacing)
	{
		const FRotator TargetBaseRot(0.0f, ActiveCameraYaw, 0.0f);
		if (!StandeeBaseMesh->GetComponentRotation().Equals(TargetBaseRot, 0.02))
		{
			StandeeBaseMesh->SetWorldRotation(TargetBaseRot);
		}
	}

	if (BlameHighlightRemaining > 0.0f)
	{
		BlameHighlightRemaining = FMath::Max(0.0f, BlameHighlightRemaining - DeltaTime);
	}
	const float TargetAimAlpha = (!bDisplayedLeaves && bIsAimedTarget) ? 1.0f : 0.0f;
	if (!FMath::IsNearlyEqual(AimedRampAlpha, TargetAimAlpha, 0.002f))
	{
		AimedRampAlpha = FMath::FInterpTo(AimedRampAlpha, TargetAimAlpha, DeltaTime, TargetAimAlpha > AimedRampAlpha ? 15.0f : 11.0f);
		if (FMath::Abs(AimedRampAlpha - TargetAimAlpha) < 0.005f)
		{
			AimedRampAlpha = TargetAimAlpha;
		}
	}

	// 前 2.5s 满亮度脉冲锁定被甩锅角色，末尾 1.1s 平滑淡出；被卡牌瞄准期间叠加受惊警示脉冲
	const float HighlightAlpha = bDisplayedLeaves ? 0.0f : FMath::Clamp(BlameHighlightRemaining / 1.1f, 0.0f, 1.0f);
	const float HighlightPulse = (HighlightAlpha > KINDA_SMALL_NUMBER) ? (0.76f + 0.24f * FMath::Sin(AnimElapsed * 14.0f)) : 0.0f;
	const float AimedPulse = (AimedRampAlpha > KINDA_SMALL_NUMBER) ? (AimedRampAlpha * (0.42f + 0.18f * FMath::Sin(AnimElapsed * 18.0f))) : 0.0f;
	const float ActiveHighlightStrength = FMath::Max(HighlightAlpha * HighlightPulse, AimedPulse);

	if (BlameHighlightLight)
	{
		const float TargetIntensity = (ActiveHighlightStrength > KINDA_SMALL_NUMBER)
			? (BlameHighlightLightIntensity * ActiveHighlightStrength)
			: 0.0f;
		if (!FMath::IsNearlyEqual(LastAppliedHighlightIntensity, TargetIntensity, 0.01f))
		{
			LastAppliedHighlightIntensity = TargetIntensity;
			if (TargetIntensity > 0.0f)
			{
				BlameHighlightLight->SetLightColor(GetColleagueHighlightColor());
			}
			BlameHighlightLight->SetIntensity(TargetIntensity);
		}
	}

	if (StandeeMID && !FMath::IsNearlyEqual(LastAppliedHighlightStrength, ActiveHighlightStrength, 0.002f))
	{
		LastAppliedHighlightStrength = ActiveHighlightStrength;
		StandeeMID->SetScalarParameterValue(TEXT("HighlightAlpha"), ActiveHighlightStrength);
		StandeeMID->SetVectorParameterValue(TEXT("HighlightColor"), GetColleagueHighlightColor());
	}

	if (ColleagueBodyMesh)
	{
		if (bDisplayedLeaves)
		{
			if (LeaveFallAlpha < 1.0f)
			{
				LeaveFallAlpha = FMath::Min(1.0f, LeaveFallAlpha + DeltaTime * 5.0f);
				const float FallRollOffset = FMath::Lerp(0.0f, -88.0f, LeaveFallAlpha * LeaveFallAlpha);
				if (bUseCameraFacing)
				{
					ColleagueBodyMesh->SetWorldRotation(FRotator(0.0f, ActiveCameraYaw + 90.0f, 90.0f + FallRollOffset));
				}
				else
				{
					FRotator FallRot = InitialStandeeRotation;
					FallRot.Roll += FallRollOffset;
					ColleagueBodyMesh->SetRelativeRotation(FallRot);
				}
			}
			const bool bWantVisible = (LeaveFallAlpha < 0.99f);
			if (ColleagueBodyMesh->IsVisible() != bWantVisible)
			{
				ColleagueBodyMesh->SetVisibility(bWantVisible);
			}
		}
		else
		{
			LeaveFallAlpha = 0.0f;
			if (!ColleagueBodyMesh->IsVisible())
			{
				ColleagueBodyMesh->SetVisibility(true);
			}

			// 静态待机保持严格 1.0 比例；接锅受惊与持续高亮期间触发漫画弹跳/呼吸放大突出该角色
			float ScaleXMul = 1.0f;
			float ScaleYMul = 1.0f;
			FVector PosOffset = FVector::ZeroVector;

			if (BounceRemaining > 0.0f)
			{
				BounceRemaining = FMath::Max(0.0f, BounceRemaining - DeltaTime);
				const float Norm = FMath::Clamp(BounceRemaining / 0.56f, 0.0f, 1.0f);
				const float Wave = FMath::Sin(Norm * PI * 3.0f) * Norm;
				ScaleXMul += 0.14f * Wave;
				ScaleYMul += -0.14f * Wave;
				PosOffset.Y = FMath::Sin(Norm * PI * 6.0f) * 4.5f * Norm;
			}
			else if (ActiveHighlightStrength > KINDA_SMALL_NUMBER)
			{
				const float HighlightScaleBoost = 0.075f * ActiveHighlightStrength;
				ScaleXMul += HighlightScaleBoost;
				ScaleYMul += HighlightScaleBoost;
				PosOffset.Z = 3.2f * ActiveHighlightStrength;
			}

			// [V5] 被甩锅牌瞄准时的实时高频受惊颤抖与缩脖惊慌
			if (AimedRampAlpha > 0.02f)
			{
				PosOffset.Y += FMath::Sin(AnimElapsed * 56.0f) * 2.4f * AimedRampAlpha;
				PosOffset.Z += FMath::Abs(FMath::Sin(AnimElapsed * 28.0f)) * 1.4f * AimedRampAlpha;
				ScaleXMul += 0.032f * AimedRampAlpha;
				ScaleYMul -= 0.024f * AimedRampAlpha;
			}

			// [V5] 低锅 -> 高锅破防变脸瞬间的短促受惊抖动与轻微腾空
			if (ExpressionShakeRemaining > 0.0f)
			{
				ExpressionShakeRemaining = FMath::Max(0.0f, ExpressionShakeRemaining - DeltaTime);
				const float ShakeNorm = FMath::Clamp(ExpressionShakeRemaining / 0.36f, 0.0f, 1.0f);
				PosOffset.Y += FMath::Sin(AnimElapsed * 58.0f) * 3.8f * ShakeNorm;
				PosOffset.Z += FMath::Sin((1.0f - ShakeNorm) * PI) * 5.0f;
			}

			const FVector TargetBodyLoc = InitialStandeeLocation + PosOffset;
			if (!ColleagueBodyMesh->GetRelativeLocation().Equals(TargetBodyLoc, 0.01))
			{
				ColleagueBodyMesh->SetRelativeLocation(TargetBodyLoc);
			}
			if (bUseCameraFacing)
			{
				// 圆柱体水平屏幕对齐：平面法线严格反向于当前镜头水平前向，无论视角左右环顾多少度，立牌始终保持端正不歪斜
				const FRotator TargetBodyRot(0.0f, ActiveCameraYaw + 90.0f, 90.0f);
				if (!ColleagueBodyMesh->GetComponentRotation().Equals(TargetBodyRot, 0.02))
				{
					ColleagueBodyMesh->SetWorldRotation(TargetBodyRot);
				}
			}
			else if (!ColleagueBodyMesh->GetRelativeRotation().Equals(InitialStandeeRotation, 0.02))
			{
				ColleagueBodyMesh->SetRelativeRotation(InitialStandeeRotation);
			}
			const FVector TargetBodyScale(
				InitialStandeeScale.X * ScaleXMul,
				InitialStandeeScale.Y * ScaleYMul,
				InitialStandeeScale.Z);
			if (!ColleagueBodyMesh->GetRelativeScale3D().Equals(TargetBodyScale, 0.001))
			{
				ColleagueBodyMesh->SetRelativeScale3D(TargetBodyScale);
			}
		}
	}

	// 2. 更新锅块弹出动画与悬浮晃动（被甩锅高亮期间锅块同步闪红加速旋转）
	for (int32 i = 0; i < PotPopTimers.Num(); ++i)
	{
		if (PotPopTimers[i] > 0.0f)
		{
			PotPopTimers[i] = FMath::Max(0.0f, PotPopTimers[i] - DeltaTime);
		}
	}

	const int32 ActivePots = bDisplayedLeaves ? 0 : FMath::Clamp(DisplayedBlame, 0, PotPipMeshes.Num());
	if (ActivePots > 0 || LastLaidOutActivePots != 0)
	{
		LastLaidOutActivePots = ActivePots;
		const bool bWarning = !bDisplayedLeaves && (ActivePots >= FMath::Max(1, CachedMaxBlame - 1) || ActiveHighlightStrength > 0.05f);
		LayoutPotPips(ActivePots, AnimElapsed, bWarning);
	}
}

void AShiftColleagueSpotActor::RefreshSpotVisual(int32 CurrentBlame, bool bIsLeaves)
{
	const int32 ClampedBlame = FMath::Clamp(CurrentBlame, 0, PotPipMeshes.Num());
	const bool bBlameIncreased = !bIsLeaves && ClampedBlame > DisplayedBlame;
	const bool bWantHighBlame = bIsLeaves || (ClampedBlame >= HighBlameExpressionThreshold);
	const bool bCrossedToHighBlame = (!bIsLeaves && !bShowingHighBlameTexture && bWantHighBlame);

	if (bBlameIncreased)
	{
		BounceRemaining = FMath::Max(BounceRemaining, bCrossedToHighBlame ? 0.56f : 0.48f);
		TriggerBlameHighlight();
		for (int32 i = DisplayedBlame; i < ClampedBlame && i < PotPopTimers.Num(); ++i)
		{
			PotPopTimers[i] = 0.42f;
		}
	}
	if (bCrossedToHighBlame)
	{
		BounceRemaining = FMath::Max(BounceRemaining, 0.56f);
		ExpressionShakeRemaining = 0.36f;
	}
	if (bIsLeaves)
	{
		BlameHighlightRemaining = 0.0f;
		ExpressionShakeRemaining = 0.0f;
	}

	DisplayedBlame = ClampedBlame;
	bDisplayedLeaves = bIsLeaves;
	if (bIsLeaves)
	{
		bIsAimedTarget = false;
		AimedRampAlpha = 0.0f;
	}
	UpdateStandeeExpressionTexture(bWantHighBlame || (!bIsLeaves && bIsAimedTarget));

	if (!bIsLeaves && ColleagueBodyMesh)
	{
		ColleagueBodyMesh->SetVisibility(true);
	}

	if (StandeeBaseMesh)
	{
		StandeeBaseMesh->SetVisibility(!bIsLeaves);
	}

	const int32 ActivePots = bIsLeaves ? 0 : ClampedBlame;
	const bool bWarning = !bIsLeaves && ActivePots >= FMath::Max(1, CachedMaxBlame - 1);
	LayoutPotPips(ActivePots, AnimElapsed, bWarning);

	BP_OnSpotVisualRefreshed(ClampedBlame, bIsLeaves);
}

void AShiftColleagueSpotActor::TriggerTalkBounce()
{
	if (!bDisplayedLeaves)
	{
		BounceRemaining = FMath::Max(BounceRemaining, 0.28f);
	}
}

void AShiftColleagueSpotActor::TriggerBlameHighlight(float DurationSeconds)
{
	if (bDisplayedLeaves)
	{
		return;
	}
	const float DefaultDur = FMath::Max(BlameHighlightDuration, 3.6f);
	const float Dur = (DurationSeconds > 0.0f) ? DurationSeconds : DefaultDur;
	BlameHighlightRemaining = FMath::Max(BlameHighlightRemaining, FMath::Max(0.2f, Dur));
	BounceRemaining = FMath::Max(BounceRemaining, 0.48f);
}

void AShiftColleagueSpotActor::SetAimedTarget(bool bInAimed)
{
	const bool bEffective = bInAimed && !bDisplayedLeaves;
	if (bIsAimedTarget == bEffective)
	{
		return;
	}
	bIsAimedTarget = bEffective;
	const bool bWantHighBlame = bDisplayedLeaves || (DisplayedBlame >= HighBlameExpressionThreshold) || bIsAimedTarget;
	UpdateStandeeExpressionTexture(bWantHighBlame);
}

FLinearColor AShiftColleagueSpotActor::GetColleagueHighlightColor() const
{
	switch (BoundColleagueId)
	{
	case EShiftColleagueId::Li:    return FLinearColor(1.0f, 0.28f, 0.24f, 1.0f);
	case EShiftColleagueId::Zhang: return FLinearColor(1.0f, 0.56f, 0.14f, 1.0f);
	case EShiftColleagueId::Chen:  return FLinearColor(0.95f, 0.20f, 0.62f, 1.0f);
	default:                       return FLinearColor(1.0f, 0.32f, 0.22f, 1.0f);
	}
}

void AShiftColleagueSpotActor::ApplyStandeeMaterial()
{
	EnsureDefaultVisualAssets();

	if (ColleagueBodyMesh && StandeeBaseMaterial)
	{
		StandeeMID = UMaterialInstanceDynamic::Create(StandeeBaseMaterial, this);
		if (StandeeMID)
		{
			const bool bWantHigh = bDisplayedLeaves || (DisplayedBlame >= HighBlameExpressionThreshold);
			UpdateStandeeExpressionTexture(bWantHigh);
			ColleagueBodyMesh->SetMaterial(0, StandeeMID);
		}
	}

	if (PotBaseMaterial)
	{
		PotMIDs.SetNum(PotPipMeshes.Num());
		for (int32 i = 0; i < PotPipMeshes.Num(); ++i)
		{
			if (PotPipMeshes[i])
			{
				PotMIDs[i] = UMaterialInstanceDynamic::Create(PotBaseMaterial, this);
				if (PotMIDs[i])
				{
					PotMIDs[i]->SetVectorParameterValue(TEXT("TintColor"), PotNormalColor);
					PotPipMeshes[i]->SetMaterial(0, PotMIDs[i]);
				}
			}
		}
	}
}

FVector AShiftColleagueSpotActor::GetNameplateWorldLocation() const
{
	if (NameplateAnchor)
	{
		return NameplateAnchor->GetComponentLocation();
	}
	return GetActorTransform().TransformPosition(FVector(-14.0f, 0.0f, 84.0f));
}

FVector AShiftColleagueSpotActor::GetSpeechBubbleWorldLocation() const
{
	if (SpeechBubbleAnchor)
	{
		return SpeechBubbleAnchor->GetComponentLocation();
	}
	return GetActorTransform().TransformPosition(FVector(18.0f, 0.0f, 152.0f));
}

void AShiftColleagueSpotActor::EnsureDefaultVisualAssets()
{
	if (!ColleagueSpriteTexture)
	{
		ColleagueSpriteTexture = LoadObject<UTexture2D>(nullptr, ShiftSpotInternal::GetDefaultSpritePath(BoundColleagueId), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}

	if (!ColleagueHighBlameTexture)
	{
		ColleagueHighBlameTexture = LoadObject<UTexture2D>(nullptr, ShiftSpotInternal::GetDefaultHighBlameSpritePath(BoundColleagueId), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}

	if (!StandeeBaseMaterial)
	{
		StandeeBaseMaterial = LoadObject<UMaterialInterface>(nullptr, ShiftSpotInternal::DefaultStandeeMaterialPath);
	}

	if (!PotBaseMaterial)
	{
		PotBaseMaterial = LoadObject<UMaterialInterface>(nullptr, ShiftSpotInternal::DefaultPotMaterialPath);
	}
}

void AShiftColleagueSpotActor::UpdateStandeeExpressionTexture(bool bHighBlame)
{
	bShowingHighBlameTexture = bHighBlame;
	if (!StandeeMID)
	{
		return;
	}

	UTexture2D* TargetTex = (bHighBlame && ColleagueHighBlameTexture)
		? ColleagueHighBlameTexture.Get()
		: ColleagueSpriteTexture.Get();
	if (TargetTex)
	{
		StandeeMID->SetTextureParameterValue(TEXT("SpriteTex"), TargetTex);
	}
}

void AShiftColleagueSpotActor::LayoutPotPips(int32 VisibleCount, float TimeSec, bool bWarningMode)
{
	const float Speed = bWarningMode ? 6.5f : 2.6f;
	const float BobAmp = bWarningMode ? 5.5f : 3.5f;
	const FLinearColor PotTint = bWarningMode ? PotWarningColor : PotNormalColor;

	for (int32 i = 0; i < PotPipMeshes.Num(); ++i)
	{
		UStaticMeshComponent* Pip = PotPipMeshes[i];
		if (!Pip)
		{
			continue;
		}

		const bool bShow = (i < VisibleCount);
		Pip->SetVisibility(bShow);
		if (!bShow)
		{
			continue;
		}

		const float CenterOffset = (static_cast<float>(i) - 0.5f * static_cast<float>(VisibleCount - 1)) * PotSpacing;
		const float BobZ = FMath::Sin(TimeSec * Speed + i * 1.15f) * BobAmp;

		float PopScaleMul = 1.0f;
		if (PotPopTimers.IsValidIndex(i) && PotPopTimers[i] > 0.0f)
		{
			const float T = 1.0f - (PotPopTimers[i] / 0.30f);
			// 弹性过冲：0 -> 1.28 -> 1.0
			PopScaleMul = FMath::Sin(T * PI * 0.65f) * 1.28f;
			PopScaleMul = FMath::Clamp(PopScaleMul, 0.1f, 1.32f);
		}

		const float WarnRoll = bWarningMode ? FMath::Sin(TimeSec * 14.0f + i * 1.7f) * 12.0f : 0.0f;
		const float IdleYaw = TimeSec * (bWarningMode ? 75.0f : 28.0f) + i * 40.0f;

		Pip->SetRelativeLocation(FVector(18.0f, CenterOffset, PotBaseHeight + BobZ));
		Pip->SetRelativeRotation(FRotator(0.0f, IdleYaw, WarnRoll));
		Pip->SetRelativeScale3D(PotBaseScale * PopScaleMul);

		if (PotMIDs.IsValidIndex(i) && PotMIDs[i])
		{
			PotMIDs[i]->SetVectorParameterValue(TEXT("TintColor"), PotTint);
		}
	}
}

void AShiftColleagueSpotActor::OnColleagueUpdatedHandler(EShiftColleagueId ColleagueId, int32 NewBlame, bool bIsLeave)
{
	if (ColleagueId != BoundColleagueId)
	{
		return;
	}
	RefreshSpotVisual(NewBlame, bIsLeave);
}

void AShiftColleagueSpotActor::OnFeedbackCueTriggeredHandler(const FShiftFeedbackCueData& CueData)
{
	if (CueData.Cue == EShiftFeedbackCue::BlameSpike && CueData.TargetColleague == BoundColleagueId)
	{
		TriggerBlameHighlight();
	}
}

void AShiftColleagueSpotActor::OnStateChangedHandler()
{
	UGameInstance* GI = GetGameInstance();
	UShiftGameSubsystem* GS = GI ? GI->GetSubsystem<UShiftGameSubsystem>() : nullptr;
	if (!GS)
	{
		return;
	}

	CachedMaxBlame = FMath::Clamp(GS->GetEffectiveMaxColleagueBlame(), 1, MaxPotSlotCount);

	const FShiftColleagueRunTime State = GS->GetColleagueState(BoundColleagueId);
	RefreshSpotVisual(State.CurrentBlame, State.bIsLeaves);
}
