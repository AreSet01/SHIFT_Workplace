#include "Core/ShiftGameMode.h"
#include "Core/ShiftGameSubsystem.h"
#include "Core/ShiftPlayerController.h"
#include "Data/ShiftGameDataAsset.h"
#include "Stage3D/ShiftOfficeStageActor.h"
#include "UI/ShiftMainWidget.h"
#include "shift.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"

AShiftGameMode::AShiftGameMode()
{
	DefaultPawnClass = nullptr;
	PlayerControllerClass = AShiftPlayerController::StaticClass();
}

void AShiftGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UShiftGameSubsystem* GS = GI->GetSubsystem<UShiftGameSubsystem>())
		{
			if (GameDataAsset)
			{
				GS->SetGameDataAsset(GameDataAsset);
			}
			else
			{
				GS->EnterTitleScreen();
			}
		}
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	ActiveStageActor = Cast<AShiftOfficeStageActor>(
		UGameplayStatics::GetActorOfClass(this, AShiftOfficeStageActor::StaticClass()));
	if (PC && ActiveStageActor)
	{
		PC->bAutoManageActiveCameraTarget = false;
		PC->SetViewTargetWithBlend(ActiveStageActor, 0.0f);
	}
	else if (!ActiveStageActor)
	{
		UE_LOG(LogShift, Warning, TEXT("AShiftGameMode::BeginPlay - 当前关卡未放置 AShiftOfficeStageActor，3D 工位相机未锁定。"));
	}

	if (MainWidgetClass && PC)
	{
		ActiveMainWidget = CreateWidget<UShiftMainWidget>(PC, MainWidgetClass);
		if (ActiveMainWidget)
		{
			ActiveMainWidget->AddToViewport(0);
		}
	}
	else if (!MainWidgetClass)
	{
		UE_LOG(LogShift, Warning, TEXT("AShiftGameMode::BeginPlay - MainWidgetClass 未配置，请在 BP_ShiftGameMode 中指定 WBP_MainHUD！"));
	}
}
