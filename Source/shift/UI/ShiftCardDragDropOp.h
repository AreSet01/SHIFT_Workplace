#pragma once

#include "CoreMinimal.h"
#include "Blueprint/DragDropOperation.h"
#include "ShiftCardDragDropOp.generated.h"

class UShiftCardWidget;

UCLASS()
class SHIFT_API UShiftCardDragDropOp : public UDragDropOperation
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, Category = "Shift|DragDrop")
	int32 HandIndex = INDEX_NONE;

	// Drop 时二次校验身份，防止拖拽途中手牌数组变动错位
	UPROPERTY(BlueprintReadOnly, Category = "Shift|DragDrop")
	int32 CardInstanceId = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Shift|DragDrop")
	TWeakObjectPtr<UShiftCardWidget> SourceCardWidget;

	UPROPERTY(BlueprintReadOnly, Category = "Shift|DragDrop")
	TWeakObjectPtr<UShiftCardWidget> DragVisualWidget;
};
