// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Core/ShiftTypes.h"
#include "ShiftGameDataAsset.generated.h"

/**
 * 
 */
UCLASS(BlueprintType)
class SHIFT_API UShiftGameDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()
	
public:

	UShiftGameDataAsset();
	// 游戏属性设置 //

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules")
	FShiftStateAttribute MaxAttributes;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules", meta = (ClampMin = "1"))
	int32 MaxHandSize = 4;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules", meta = (ClampMin = "1"))
	int32 MaxColleagueBlame = 4;

	// 用的时候记得-1 Or 不等于
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules", meta = (ClampMin = "1"))
	int32 MaxPhaseOneDay = 6;
	// 用的时候记得-1 Or 不等于
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules", meta = (ClampMin = "1"))
	int32 WorkDaysInWeek = 5;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules")
	FShiftStateAttribute ReplyTypeErrorPunish;

	// 日终未满 KPI 时的强制加班惩罚（可被 ShieldLowKPIOvertime 顶班同事抵挡）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules")
	FShiftStateAttribute LowKPIOvertimePunish;

	// 日终触发高黑锅训话的阈值（默认 Blame >= 4）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules", meta = (ClampMin = "1"))
	int32 HighBlameScoldingThreshold = 4;

	// 日终高黑锅训话惩罚（可被 ShieldHighBlameScolding 顶班同事抵挡）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|Rules")
	FShiftStateAttribute HighBlameScoldingPunish;

	// 配表 //

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|DataTables")
	TObjectPtr<UDataTable> ColleagueTable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|DataTables")
	TObjectPtr<UDataTable> ReplyTable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|DataTables")
	TObjectPtr<UDataTable> CardTable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shift|DataTables")
	TObjectPtr<UDataTable> EventTable;

	// 运行时缓冲 //
	// 从表中读取出来然后游戏时存储
	UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category = "Shift|RunTimeCache")
	TArray<FShiftColleagueDefinition> Colleagues;


	UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category = "Shift|RunTimeCache")
	TArray<FShiftCardDefinition> Cards;

	UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category = "Shift|RunTimeCache")
	TArray<FShiftEventDefinition> Events;

	// 对应的卡牌
	TMap<FName, TArray<FShiftReplyBranch>> ReplyGroups;

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Shift|Data")
	void LoadOrInitData();

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Shift|Data")
	void InitMinimalTestStubData();
	// 查询卡牌的定义
	UFUNCTION(BlueprintPure, Category = "Shift|Data")
	bool GetCardDefinition(FName CardId, FShiftCardDefinition& OutDef) const;
	// 查询同事的定义
	UFUNCTION(BlueprintPure, Category = "Shift|Data")
	bool GetColleagueDefinition(EShiftColleagueId ColleagueId, FShiftColleagueDefinition& OutDef) const;
	// 查询事件类型
	void GetEventsByType(EShiftEventType Type, TArray<FShiftEventDefinition>& OutEvents) const;
	// 查询回复的分支池
	void GetReplyBranchesByGroup(FName ReplyGroupId, TArray<FShiftReplyBranch>& OutBranches) const;
};
