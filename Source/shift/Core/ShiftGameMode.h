#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ShiftGameMode.generated.h"

class UShiftGameDataAsset;
class UShiftMainWidget;
class AShiftOfficeStageActor;

/**
 * 关卡总装 GameMode：开局注入配表资产、锁定 3D 工位主控相机并创建挂载 2D 主界面 WBP_MainHUD
 */
UCLASS()
class SHIFT_API AShiftGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AShiftGameMode();

	/** 可选：若指定了配表资产（如 DA_ShiftConfig），开局时覆盖测试桩 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Config")
	TObjectPtr<UShiftGameDataAsset> GameDataAsset;

	/** 必填：2D 主界面控件蓝图类（在 BP_ShiftGameMode 中指定 WBP_MainHUD） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Config")
	TSubclassOf<UShiftMainWidget> MainWidgetClass;

	/** 运行时持有的主界面实例，防止被 GC 回收 */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Shift|UI")
	TObjectPtr<UShiftMainWidget> ActiveMainWidget;

	/** 运行时缓存的 3D 工位舞台 Actor */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Shift|Stage3D")
	TObjectPtr<AShiftOfficeStageActor> ActiveStageActor;

	UFUNCTION(BlueprintPure, Category = "Shift|UI")
	UShiftMainWidget* GetActiveMainWidget() const { return ActiveMainWidget; }

	UFUNCTION(BlueprintPure, Category = "Shift|Stage3D")
	AShiftOfficeStageActor* GetActiveStageActor() const { return ActiveStageActor; }

protected:
	virtual void BeginPlay() override;
};
