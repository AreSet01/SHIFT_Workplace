#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ShiftGameMode.generated.h"

class UShiftGameDataAsset;
class UShiftMainWidget;
class AShiftOfficeStageActor;

UCLASS()
class SHIFT_API AShiftGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AShiftGameMode();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Config")
	TObjectPtr<UShiftGameDataAsset> GameDataAsset;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Config")
	TSubclassOf<UShiftMainWidget> MainWidgetClass;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Shift|UI")
	TObjectPtr<UShiftMainWidget> ActiveMainWidget;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Shift|Stage3D")
	TObjectPtr<AShiftOfficeStageActor> ActiveStageActor;

	UFUNCTION(BlueprintPure, Category = "Shift|UI")
	UShiftMainWidget* GetActiveMainWidget() const { return ActiveMainWidget; }

	UFUNCTION(BlueprintPure, Category = "Shift|Stage3D")
	AShiftOfficeStageActor* GetActiveStageActor() const { return ActiveStageActor; }

protected:
	virtual void BeginPlay() override;
};
