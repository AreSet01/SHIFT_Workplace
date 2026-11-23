#include "Stage3D/ShiftColleagueSpotActor.h"
#include "Core/ShiftGameSubsystem.h"
#include "Data/ShiftGameDataAsset.h"
#include "shift.h"
#include "Camera/PlayerCameraManager.h"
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
	SpeechBubbleAnchor->SetRelativeLocation(FVector(18.0f, 0.0f, 152.0f));
}

void AShiftColleagueSpotActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	ApplyStandeeMaterial();

	// 仅在编辑期非运行态响应预览参数，方便直接核对锅块高度与构图
	if (!HasActorBegunPlay())
	{
		DisplayedBlame = FMath::Clamp(EditorPreviewBlame, 0, MaxPotSlotCount);
		bDisplayedLeaves = false;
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
			if (const UShiftGameDataAsset* Data = GS->GetGameData())
			{
				CachedMaxBlame = FMath::Clamp(Data->MaxColleagueBlame, 1, MaxPotSlotCount);
			}
			GS->OnColleagueUpdated.AddDynamic(this, &AShiftColleagueSpotActor::OnColleagueUpdatedHandler);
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
		StandeeBaseMesh->SetWorldRotation(FRotator(0.0f, ActiveCameraYaw, 0.0f));
	}

	if (ColleagueBodyMesh)
	{
		if (bDisplayedLeaves)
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
			ColleagueBodyMesh->SetVisibility(LeaveFallAlpha < 0.99f);
		}
		else
		{
			LeaveFallAlpha = 0.0f;
			ColleagueBodyMesh->SetVisibility(true);

			// 静态待机保持严格 1.0 比例（避免 64x64 TF_Nearest 像素立牌逐帧亚像素缩放产生锯齿闪烁），仅在接锅瞬间触发漫画挤压弹跳
			float ScaleXMul = 1.0f;
			float ScaleYMul = 1.0f;
			FVector PosOffset = FVector::ZeroVector;

			if (BounceRemaining > 0.0f)
			{
				BounceRemaining = FMath::Max(0.0f, BounceRemaining - DeltaTime);
				const float Norm = BounceRemaining / 0.35f;
				const float Wave = FMath::Sin(Norm * PI * 3.0f) * Norm;
				ScaleXMul += 0.14f * Wave;
				ScaleYMul += -0.14f * Wave;
				PosOffset.Y = FMath::Sin(Norm * PI * 6.0f) * 4.5f * Norm;
			}

			ColleagueBodyMesh->SetRelativeLocation(InitialStandeeLocation + PosOffset);
			if (bUseCameraFacing)
			{
				// 圆柱体水平屏幕对齐：平面法线严格反向于当前镜头水平前向，无论视角左右环顾多少度，立牌始终保持端正不歪斜
				ColleagueBodyMesh->SetWorldRotation(FRotator(0.0f, ActiveCameraYaw + 90.0f, 90.0f));
			}
			else
			{
				ColleagueBodyMesh->SetRelativeRotation(InitialStandeeRotation);
			}
			ColleagueBodyMesh->SetRelativeScale3D(FVector(
				InitialStandeeScale.X * ScaleXMul,
				InitialStandeeScale.Y * ScaleYMul,
				InitialStandeeScale.Z));
		}
	}

	// 2. 更新锅块弹出动画与悬浮晃动
	for (int32 i = 0; i < PotPopTimers.Num(); ++i)
	{
		if (PotPopTimers[i] > 0.0f)
		{
			PotPopTimers[i] = FMath::Max(0.0f, PotPopTimers[i] - DeltaTime);
		}
	}

	const int32 ActivePots = bDisplayedLeaves ? 0 : FMath::Clamp(DisplayedBlame, 0, PotPipMeshes.Num());
	const bool bWarning = !bDisplayedLeaves && ActivePots >= FMath::Max(1, CachedMaxBlame - 1);
	LayoutPotPips(ActivePots, AnimElapsed, bWarning);
}

void AShiftColleagueSpotActor::RefreshSpotVisual(int32 CurrentBlame, bool bIsLeaves)
{
	const int32 ClampedBlame = FMath::Clamp(CurrentBlame, 0, PotPipMeshes.Num());
	const bool bBlameIncreased = !bIsLeaves && ClampedBlame > DisplayedBlame;

	if (bBlameIncreased)
	{
		BounceRemaining = 0.35f;
		for (int32 i = DisplayedBlame; i < ClampedBlame && i < PotPopTimers.Num(); ++i)
		{
			PotPopTimers[i] = 0.30f;
		}
	}

	DisplayedBlame = ClampedBlame;
	bDisplayedLeaves = bIsLeaves;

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

void AShiftColleagueSpotActor::ApplyStandeeMaterial()
{
	EnsureDefaultVisualAssets();

	if (ColleagueBodyMesh && StandeeBaseMaterial)
	{
		StandeeMID = UMaterialInstanceDynamic::Create(StandeeBaseMaterial, this);
		if (StandeeMID)
		{
			if (ColleagueSpriteTexture)
			{
				StandeeMID->SetTextureParameterValue(TEXT("SpriteTex"), ColleagueSpriteTexture);
			}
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
		ColleagueSpriteTexture = LoadObject<UTexture2D>(nullptr, ShiftSpotInternal::GetDefaultSpritePath(BoundColleagueId));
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

void AShiftColleagueSpotActor::OnStateChangedHandler()
{
	UGameInstance* GI = GetGameInstance();
	UShiftGameSubsystem* GS = GI ? GI->GetSubsystem<UShiftGameSubsystem>() : nullptr;
	if (!GS)
	{
		return;
	}

	if (const UShiftGameDataAsset* Data = GS->GetGameData())
	{
		CachedMaxBlame = FMath::Clamp(Data->MaxColleagueBlame, 1, MaxPotSlotCount);
	}

	const FShiftColleagueRunTime State = GS->GetColleagueState(BoundColleagueId);
	RefreshSpotVisual(State.CurrentBlame, State.bIsLeaves);
}
