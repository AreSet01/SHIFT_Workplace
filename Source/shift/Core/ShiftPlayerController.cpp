// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/ShiftPlayerController.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Core/ShiftGameSubsystem.h"

void AShiftPlayerController::BeginPlay()
{
	Super::BeginPlay();

	bShowMouseCursor = true;

	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	SetInputMode(InputMode);

	if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		if (DefaultMappingContext)
			InputSubsystem->AddMappingContext(DefaultMappingContext, 0);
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
