// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ShiftPlayerController.generated.h"

/**
 * 
 */
class UInputMappingContext;
class UInputAction;
UCLASS()
class SHIFT_API AShiftPlayerController : public APlayerController
{
	GENERATED_BODY()
public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Input")
	TObjectPtr<UInputAction> ShiftInputAction;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|Input")
	TObjectPtr<UInputAction> ConfirmInputAction;
protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

private:
	void OnShiftKeyPressed();
	void OnConfirmKeyPressed();
};
