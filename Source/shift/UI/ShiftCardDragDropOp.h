#pragma once

#include "CoreMinimal.h"
#include "Blueprint/DragDropOperation.h"
#include "ShiftCardDragDropOp.generated.h"

class UShiftCardWidget;

/**
 * 手牌拖拽载荷：仅携带槽位索引、卡牌唯一实例 ID 与原手牌控件弱引用
 */
UCLASS()
class SHIFT_API UShiftCardDragDropOp : public UDragDropOperation
{
	GENERATED_BODY()

public:
	/** 被拖拽卡牌在 Subsystem::GetHandCards() 中的槽位索引 */
	UPROPERTY(BlueprintReadOnly, Category = "Shift|DragDrop")
	int32 HandIndex = INDEX_NONE;

	/** 卡牌唯一实例 ID（用于 Drop 时二次校对身份，防止拖拽途中数组变动错位） */
	UPROPERTY(BlueprintReadOnly, Category = "Shift|DragDrop")
	int32 CardInstanceId = 0;

	/** 原始手牌控件弱引用（取消拖拽或落在无效区时用来恢复透明度） */
	UPROPERTY(BlueprintReadOnly, Category = "Shift|DragDrop")
	TWeakObjectPtr<UShiftCardWidget> SourceCardWidget;

	/** [V5] 跟随光标的拖拽卡牌视觉体弱引用（供拖拽弹性倾斜与空中 SHIFT 翻面实时刷新） */
	UPROPERTY(BlueprintReadOnly, Category = "Shift|DragDrop")
	TWeakObjectPtr<UShiftCardWidget> DragVisualWidget;
};
