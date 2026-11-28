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

	/** 根据当前流状态、暂停状态与玩家工位设置同步视口鼠标锁定策略 */
	UFUNCTION(BlueprintCallable, Category = "Shift|Input")
	void ApplyViewportMouseLock();

	/** 显式释放视口鼠标锁定（保持光标可见） */
	UFUNCTION(BlueprintCallable, Category = "Shift|Input")
	void ReleaseViewportMouseLock();

	/** [4A-1] 应用帧率预设（0 = 60 FPS 节能+VSync开，1 = 120 FPS 流畅，2 = 不限帧），供 F9 与后续设置界面复用 */
	UFUNCTION(BlueprintCallable, Category = "Shift|Settings")
	void ApplyFrameRatePreset(int32 PresetIndex, bool bShowFeedback = true);

	/** [4A-1] 在 60 / 120 / 不限帧 三档之间循环切换（默认快捷键 F9） */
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

	// [V5] 二段交锋键盘 [SHIFT] 长按蓄力状态（短点 <0.14s 秒发，长按 0.14~0.50s 蓄力松手拍桌，右键/ESC 取消）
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
