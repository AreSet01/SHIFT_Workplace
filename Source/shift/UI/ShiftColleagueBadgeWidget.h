#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/ShiftTypes.h"
#include "ShiftColleagueBadgeWidget.generated.h"

class UBorder;
class UHorizontalBox;
class UImage;
class UShiftGameSubsystem;
class UShiftUIThemeDataAsset;
class UTextBlock;

UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftColleagueBadgeWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shift|UI|Badge")
	EShiftColleagueId ColleagueId = EShiftColleagueId::Li;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Badge")
	TObjectPtr<UBorder> Border_BadgeBg;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Badge")
	TObjectPtr<UTextBlock> Txt_Name;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Badge")
	TObjectPtr<UHorizontalBox> Box_Pots;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Badge")
	TObjectPtr<UBorder> Border_StatusTag;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Badge")
	TObjectPtr<UImage> Img_StatusIcon;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Badge")
	TObjectPtr<UTextBlock> Txt_StatusTag;

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Badge")
	void InitBadge(EShiftColleagueId InColleagueId, const UShiftUIThemeDataAsset* InTheme);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Badge")
	void RefreshBadge(const UShiftGameSubsystem* Subsystem, bool bInIsTargeted);

	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Badge")
	void TriggerBlamePop();

	// 聚光态下自动隐藏闲置无锅铭牌，被瞄准/有锅/发言时恢复可见
	UFUNCTION(BlueprintCallable, Category = "Shift|UI|Badge")
	void SetSpotlightContext(bool bInSpotlightActive, bool bInIsCurrentSpeaker);

	UFUNCTION(BlueprintPure, Category = "Shift|UI|Badge")
	EShiftColleagueId GetColleagueId() const { return ColleagueId; }

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI|Badge")
	void BP_OnBadgeRefreshed(int32 CurrentBlame, bool bIsLeaves, bool bIsTargeted, bool bIsBoomWarn);

private:
	UPROPERTY(Transient)
	TObjectPtr<const UShiftUIThemeDataAsset> ThemeAsset;

	bool bLastTargeted = false;
	bool bLastHasActiveDebuff = false;
	bool bLastIsGone = false;
	int32 LastCurrentBlame = 0;
	bool bSpotlightFocusActive = false;
	bool bIsCurrentSpeaker = false;
	float CurrentSpotlightVisAlpha = 1.0f;
	float BlamePopRemaining = 0.0f;
	float BlameHighlightRemaining = 0.0f;
	static constexpr float BlamePopDuration = 0.36f;
	static constexpr float BlameHighlightDuration = 2.2f;

	void ApplyTypography();
	void UpdateBlamePopTransform();
	float ComputeDesiredBadgeOpacity() const;
	FString GetCompactDebuffTagText(bool bJustBlamed) const;
};
