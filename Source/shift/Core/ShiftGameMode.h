#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ShiftGameMode.generated.h"

class UShiftGameDataAsset;
class UShiftMainWidget;

/**
 * 关卡总装 GameMode：开局注入配表资产并创建挂载 2D 主界面 WBP_MainHUD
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

	UFUNCTION(BlueprintPure, Category = "Shift|UI")
	UShiftMainWidget* GetActiveMainWidget() const { return ActiveMainWidget; }

protected:
	virtual void BeginPlay() override;
};
