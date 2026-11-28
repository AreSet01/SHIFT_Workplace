#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ShiftPlayerController.generated.h"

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

	UFUNCTION(BlueprintCallable, Category = "Shift|Input")
	void ApplyViewportMouseLock();

	UFUNCTION(BlueprintCallable, Category = "Shift|Input")
	void ReleaseViewportMouseLock();

	// PresetIndex: 0 = 60 FPS + VSync, 1 = 120 FPS, 2 = uncapped
	UFUNCTION(BlueprintCallable, Category = "Shift|Settings")
	void ApplyFrameRatePreset(int32 PresetIndex, bool bShowFeedback = true);

	UFUNCTION(BlueprintCallable, Category = "Shift|Settings")
	void CycleFrameRatePreset();

	UFUNCTION(BlueprintPure, Category = "Shift|Settings")
	int32 GetCurrentFrameRatePresetIndex() const { return FrameRatePresetIndex; }

	UFUNCTION(BlueprintPure, Category = "Shift|Settings")
	FText GetCurrentFrameRatePresetLabel() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;

private:
	FDelegateHandle AppActivationHandle;
	int32 FrameRatePresetIndex = 0;

	bool bKeyboardShiftCharging = false;
	double KeyboardShiftDownRealTime = 0.0;

	void HandleApplicationActivationChanged(bool bIsActive);
	void OnShiftKeyPressed();
	void OnConfirmKeyPressed();
	bool ShouldLockMouseNow() const;

	UFUNCTION()
	void HandleSubsystemPolicyChanged();

	UFUNCTION()
	void HandlePauseStateChanged(bool bIsPaused);
};
