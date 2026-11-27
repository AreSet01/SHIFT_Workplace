// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/ShiftPlayerController.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Core/ShiftGameSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerInput.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "UnrealClient.h"
#include "Widgets/SViewport.h"

void AShiftPlayerController::BeginPlay()
{
	Super::BeginPlay();

#if !UE_BUILD_SHIPPING
	// 屏蔽 UE 5.9 BaseInput.ini 占用 LeftShift / RightShift / F9 的 DebugExecBindings（避免拦截变脸与帧率切换键）
	if (PlayerInput)
	{
		PlayerInput->DebugExecBindings.RemoveAll([](const FKeyBind& Bind)
		{
			return Bind.Key == EKeys::LeftShift || Bind.Key == EKeys::RightShift || Bind.Key == EKeys::F9;
		});
	}
#endif

	// [4A-1] 开局默认应用轻量清晰画质与 60 FPS 节能限帧（含 VSync），避免默认按 3A 最高档拉满低配机 CPU/内存
	if (GEngine)
	{
		if (UGameUserSettings* UserSettings = GEngine->GetGameUserSettings())
		{
			UserSettings->SetViewDistanceQuality(1);
			UserSettings->SetShadowQuality(1);
			UserSettings->SetGlobalIlluminationQuality(0);
			UserSettings->SetReflectionQuality(0);
			UserSettings->SetPostProcessingQuality(1);
			UserSettings->SetAntiAliasingQuality(2);
			UserSettings->SetTextureQuality(2);
			UserSettings->SetVisualEffectQuality(1);
			UserSettings->SetFoliageQuality(0);
			UserSettings->SetShadingQuality(1);
		}
	}
	ApplyFrameRatePreset(0, false);

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UShiftGameSubsystem* GS = GI->GetSubsystem<UShiftGameSubsystem>())
		{
			GS->OnStateChanged.AddUniqueDynamic(this, &AShiftPlayerController::HandleSubsystemPolicyChanged);
			GS->OnSettingsChanged.AddUniqueDynamic(this, &AShiftPlayerController::HandleSubsystemPolicyChanged);
			GS->OnPauseStateChanged.AddUniqueDynamic(this, &AShiftPlayerController::HandlePauseStateChanged);
		}
	}

	ApplyViewportMouseLock();

	if (FSlateApplication::IsInitialized())
	{
		AppActivationHandle = FSlateApplication::Get().OnApplicationActivationStateChanged().AddUObject(
			this, &AShiftPlayerController::HandleApplicationActivationChanged);
	}

	if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		if (DefaultMappingContext)
			InputSubsystem->AddMappingContext(DefaultMappingContext, 0);
	}
}

void AShiftPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UShiftGameSubsystem* GS = GI->GetSubsystem<UShiftGameSubsystem>())
		{
			GS->OnStateChanged.RemoveDynamic(this, &AShiftPlayerController::HandleSubsystemPolicyChanged);
			GS->OnSettingsChanged.RemoveDynamic(this, &AShiftPlayerController::HandleSubsystemPolicyChanged);
			GS->OnPauseStateChanged.RemoveDynamic(this, &AShiftPlayerController::HandlePauseStateChanged);
		}
	}

	if (AppActivationHandle.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().OnApplicationActivationStateChanged().Remove(AppActivationHandle);
	}
	AppActivationHandle.Reset();

	Super::EndPlay(EndPlayReason);
}

bool AShiftPlayerController::ShouldLockMouseNow() const
{
	if (const UGameInstance* GI = GetGameInstance())
	{
		if (const UShiftGameSubsystem* GS = GI->GetSubsystem<UShiftGameSubsystem>())
		{
			if (!GS->GetUserSettings().bLockMouseToViewport)
			{
				return false;
			}
			if (GS->GetFlowState() == EShiftFlowState::TitleScreen || GS->IsGamePaused())
			{
				return false;
			}
		}
	}
	return true;
}

void AShiftPlayerController::ApplyViewportMouseLock()
{
	if (!ShouldLockMouseNow())
	{
		ReleaseViewportMouseLock();
		return;
	}

	bShowMouseCursor = true;

	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
	InputMode.SetHideCursorDuringCapture(false);

	if (UWorld* World = GetWorld())
	{
		if (UGameViewportClient* ViewportClient = World->GetGameViewport())
		{
			if (TSharedPtr<SViewport> ViewportWidget = ViewportClient->GetGameViewportWidget())
			{
				InputMode.SetWidgetToFocus(ViewportWidget);
			}
			SetInputMode(InputMode);
			ViewportClient->SetMouseLockMode(EMouseLockMode::LockAlways);
			return;
		}
	}

	SetInputMode(InputMode);
}

void AShiftPlayerController::ReleaseViewportMouseLock()
{
	bShowMouseCursor = true;

	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);

	if (UWorld* World = GetWorld())
	{
		if (UGameViewportClient* ViewportClient = World->GetGameViewport())
		{
			if (TSharedPtr<SViewport> ViewportWidget = ViewportClient->GetGameViewportWidget())
			{
				InputMode.SetWidgetToFocus(ViewportWidget);
			}
			SetInputMode(InputMode);
			ViewportClient->SetMouseLockMode(EMouseLockMode::DoNotLock);
			return;
		}
	}

	SetInputMode(InputMode);
}

void AShiftPlayerController::HandleSubsystemPolicyChanged()
{
	ApplyViewportMouseLock();
}

void AShiftPlayerController::HandlePauseStateChanged(bool /*bIsPaused*/)
{
	ApplyViewportMouseLock();
}

void AShiftPlayerController::HandleApplicationActivationChanged(bool bIsActive)
{
	if (!bIsActive)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (UGameViewportClient* ViewportClient = World->GetGameViewport())
		{
			// 切窗回来时自动补锁鼠标（编辑器 PIE 仅在游戏视口自身获焦时补锁，避免抢占编辑器面板焦点）
			const bool bShouldRelock = !World->IsPlayInEditor() || (ViewportClient->Viewport && ViewportClient->Viewport->HasFocus());
			if (bShouldRelock)
			{
				ApplyViewportMouseLock();
			}
		}
	}
}

void AShiftPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if(UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent))
	{
		if(ShiftInputAction)
			EnhancedInput->BindAction(ShiftInputAction, ETriggerEvent::Started, this, &AShiftPlayerController::OnShiftKeyPressed);
		if(ConfirmInputAction)
			EnhancedInput->BindAction(ConfirmInputAction, ETriggerEvent::Started, this, &AShiftPlayerController::OnConfirmKeyPressed);

	}
}

void AShiftPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	// [4A-1] F9 快捷循环切换 60 FPS (节能+VSync) / 120 FPS / 不限帧
	if (WasInputKeyJustPressed(EKeys::F9))
	{
		CycleFrameRatePreset();
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UShiftGameSubsystem* GS = GI->GetSubsystem<UShiftGameSubsystem>())
		{
			// 打包/独立运行下 ESC 开关局内暂停菜单（编辑器 PIE 避让 Stop-PIE，使用右上角菜单键或 P 键）
			const UWorld* World = GetWorld();
			const bool bIsPIE = World && World->IsPlayInEditor();
			if (GS->GetFlowState() != EShiftFlowState::TitleScreen)
			{
				const bool bPauseKeyPressed = (!bIsPIE && WasInputKeyJustPressed(EKeys::Escape)) || WasInputKeyJustPressed(EKeys::P);
				if (bPauseKeyPressed)
				{
					GS->ToggleGamePaused();
					return;
				}
			}

			// 每日锦囊 3 选 1 界面支持数字键 1 / 2 / 3 快捷点选（Shift / Space 刻意不自动选中以防误触）
			if (!GS->IsGamePaused() && GS->GetFlowState() == EShiftFlowState::DailyDraft)
			{
				if (WasInputKeyJustPressed(EKeys::One) || WasInputKeyJustPressed(EKeys::NumPadOne))
				{
					GS->HandleDraftKeyInput(0);
				}
				else if (WasInputKeyJustPressed(EKeys::Two) || WasInputKeyJustPressed(EKeys::NumPadTwo))
				{
					GS->HandleDraftKeyInput(1);
				}
				else if (WasInputKeyJustPressed(EKeys::Three) || WasInputKeyJustPressed(EKeys::NumPadThree))
				{
					GS->HandleDraftKeyInput(2);
				}
			}
		}
	}
}

void AShiftPlayerController::OnShiftKeyPressed()
{
	if(UGameInstance* GI = GetGameInstance())
	{
		UShiftGameSubsystem* GS = GI->GetSubsystem<UShiftGameSubsystem>();
		if (GS)
		{
			GS->HandleSmartShiftInput();
		}
	}
}

void AShiftPlayerController::OnConfirmKeyPressed()
{

	if (UGameInstance* GI = GetGameInstance())
	{
		UShiftGameSubsystem* GS = GI->GetSubsystem<UShiftGameSubsystem>();
		if (GS)
		{
			GS->HandleSmartConfirmInput();
		}
	}
}

void AShiftPlayerController::ApplyFrameRatePreset(int32 PresetIndex, bool bShowFeedback)
{
	FrameRatePresetIndex = ((PresetIndex % 3) + 3) % 3;

	float TargetFPS = 60.0f;
	bool bEnableVSync = true;
	switch (FrameRatePresetIndex)
	{
	case 0:
		TargetFPS = 60.0f;
		bEnableVSync = true;
		break;
	case 1:
		TargetFPS = 120.0f;
		bEnableVSync = false;
		break;
	case 2:
	default:
		TargetFPS = 0.0f;
		bEnableVSync = false;
		break;
	}

	if (GEngine)
	{
		if (UGameUserSettings* UserSettings = GEngine->GetGameUserSettings())
		{
			UserSettings->SetVSyncEnabled(bEnableVSync);
			UserSettings->SetFrameRateLimit(TargetFPS);
			UserSettings->ApplyNonResolutionSettings();
		}
		GEngine->SetMaxFPS(TargetFPS);
	}

	if (IConsoleVariable* VSyncCVar = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VSync")))
	{
		VSyncCVar->Set(bEnableVSync ? 1 : 0, ECVF_SetByCode);
	}

	if (bShowFeedback)
	{
		const FText Label = GetCurrentFrameRatePresetLabel();
		const FText Notice = FText::Format(FText::FromString(TEXT("帧率档位切换：{0}（按 F9 循环）")), Label);
		if (UGameInstance* GI = GetGameInstance())
		{
			if (UShiftGameSubsystem* GS = GI->GetSubsystem<UShiftGameSubsystem>())
			{
				GS->OnFeedbackTriggered.Broadcast(false, Notice);
			}
		}
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(9090, 2.2f, FColor(255, 224, 120), Notice.ToString());
		}
	}
}

void AShiftPlayerController::CycleFrameRatePreset()
{
	ApplyFrameRatePreset(FrameRatePresetIndex + 1, true);
}

FText AShiftPlayerController::GetCurrentFrameRatePresetLabel() const
{
	switch (FrameRatePresetIndex)
	{
	case 0:  return FText::FromString(TEXT("60 FPS · 节能"));
	case 1:  return FText::FromString(TEXT("120 FPS · 流畅"));
	default: return FText::FromString(TEXT("不限帧 · 满血"));
	}
}
