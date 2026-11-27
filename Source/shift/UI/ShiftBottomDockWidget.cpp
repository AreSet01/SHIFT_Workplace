#include "UI/ShiftBottomDockWidget.h"
#include "UI/ShiftPixelStyle.h"
#include "UI/ShiftPixelWidgetUtils.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Styling/SlateTypes.h"
#include "TimerManager.h"

void UShiftBottomDockWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_ShiftToggle)
	{
		Btn_ShiftToggle->OnClicked.AddUniqueDynamic(this, &UShiftBottomDockWidget::OnShiftToggleClicked);
	}

	ApplyStaticChromeAndTypography();
	ApplyTipsCopy();
	ClearActionEcho();
}

void UShiftBottomDockWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(EchoClearTimerHandle);
	}

	if (Btn_ShiftToggle)
	{
		Btn_ShiftToggle->OnClicked.RemoveDynamic(this, &UShiftBottomDockWidget::OnShiftToggleClicked);
	}

	Super::NativeDestruct();
}

void UShiftBottomDockWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const bool bKeyActive = Size_ShiftKeycap && Size_ShiftKeycap->IsVisible()
		&& Btn_ShiftToggle && Btn_ShiftToggle->GetIsEnabled();
	ShiftPixelWidgetUtils::TrackButtonHoverSFX(this, ThemeAsset.Get(), Btn_ShiftToggle, bKeyActive, 1.04f);
	const bool bKeyPressed = bKeyActive && Btn_ShiftToggle->IsPressed();
	const float TargetHover = (bKeyActive && Btn_ShiftToggle->IsHovered() && !bKeyPressed) ? 1.0f : 0.0f;

	bool bDirty = false;
	if (bKeyPressed != bLastShiftPressed)
	{
		bLastShiftPressed = bKeyPressed;
		bDirty = true;
	}
	if (!FMath::IsNearlyEqual(ShiftKeyHoverAlpha, TargetHover, 0.002f))
	{
		const float Speed = (TargetHover > ShiftKeyHoverAlpha) ? 18.0f : 13.0f;
		ShiftKeyHoverAlpha = FMath::FInterpTo(ShiftKeyHoverAlpha, TargetHover, InDeltaTime, Speed);
		if (FMath::Abs(ShiftKeyHoverAlpha - TargetHover) < 0.004f)
		{
			ShiftKeyHoverAlpha = TargetHover;
		}
		bDirty = true;
	}

	if (bDirty)
	{
		UpdateShiftKeyHoverVisuals();
	}
}

void UShiftBottomDockWidget::InitPanel(const UShiftUIThemeDataAsset* InTheme)
{
	ThemeAsset = InTheme;

	ApplyStaticChromeAndTypography();
	ApplyTipsCopy();
	RefreshDarkMode(bLastDarkMode, bLastCanInteract, bLastConfrontationFlipMode);
}

void UShiftBottomDockWidget::RefreshDarkMode(bool bIsDarkMode, bool bCanInteract, bool bConfrontationFlipMode, bool bVisible)
{
	bLastDarkMode = bIsDarkMode;
	bLastCanInteract = bCanInteract;
	bLastConfrontationFlipMode = bConfrontationFlipMode;

	const bool bUseDarkVisual = bIsDarkMode || bConfrontationFlipMode;

	if (Size_ShiftKeycap)
	{
		Size_ShiftKeycap->SetWidthOverride(bConfrontationFlipMode ? 256.0f : 224.0f);
		Size_ShiftKeycap->SetHeightOverride(bConfrontationFlipMode ? 50.0f : 48.0f);
		Size_ShiftKeycap->SetVisibility(bVisible ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		Size_ShiftKeycap->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	}

	// 1. 中央显眼机械 SHIFT 键帽单层 9-Slice（T_UI_KeycapNormal / T_UI_KeycapDark，含状态 LED 灯珠 + 高对比悬停）
	if (Btn_ShiftToggle)
	{
		Btn_ShiftToggle->SetIsEnabled(bCanInteract);

		UTexture2D* ActiveKeycapTex = ThemeAsset
			? (bUseDarkVisual ? ThemeAsset->UI_KeycapDark.Get() : ThemeAsset->UI_KeycapNormal.Get())
			: nullptr;
		const FLinearColor FallbackNormal = bUseDarkVisual ? ShiftPixelStyle::BrassGold() : ShiftPixelStyle::PaperCream();

		ShiftPixelWidgetUtils::ApplyNineSliceButton(
			Btn_ShiftToggle,
			ActiveKeycapTex,
			ShiftSliceMargins::Keycap,
			FallbackNormal,
			ShiftPixelStyle::BrassHighlight(),
			ShiftPixelStyle::Muted(),
			1.0f);

		if (ActiveKeycapTex)
		{
			// V3.4：奶白键帽悬停泛暖金、黄红反转键帽悬停泛高光金红辉光，配合微浮缩放与手型指针
			ShiftPixelWidgetUtils::OverrideButtonStateTints(
				Btn_ShiftToggle,
				FLinearColor::White,
				bUseDarkVisual
					? FLinearColor(1.36f, 1.58f, 2.05f, 1.0f)
					: ShiftPixelStyle::FromHex(TEXT("#FFE07A")),
				FLinearColor(0.76f, 0.72f, 0.68f, 1.0f));
		}

		FButtonStyle KeyStyle = Btn_ShiftToggle->GetStyle();
		KeyStyle.SetNormalPadding(FMargin(16.0f, bUseDarkVisual ? 7.0f : 6.0f, 30.0f, bUseDarkVisual ? 9.0f : 10.0f));
		KeyStyle.SetPressedPadding(FMargin(16.0f, bUseDarkVisual ? 9.0f : 8.0f, 30.0f, bUseDarkVisual ? 7.0f : 8.0f));
		Btn_ShiftToggle->SetStyle(KeyStyle);

		if (UButtonSlot* KeyBtnSlot = Cast<UButtonSlot>(Btn_ShiftToggle->GetContentSlot()))
		{
			KeyBtnSlot->SetHorizontalAlignment(HAlign_Center);
			KeyBtnSlot->SetVerticalAlignment(VAlign_Center);
			KeyBtnSlot->SetPadding(FMargin(0.0f));
		}
	}

	if (!bVisible || !bCanInteract)
	{
		ShiftKeyHoverAlpha = 0.0f;
		bLastShiftPressed = false;
	}
	UpdateShiftKeyHoverVisuals();

	// 2. 键帽内嵌像素箭头与标签（按字号等比匹配图标尺寸：15pt 变脸用 22x22，12pt 常规用 18x18，并对齐同一水平中轴线）
	if (Img_ShiftArrow)
	{
		const float ArrowPx = bConfrontationFlipMode ? 22.0f : 18.0f;
		ShiftPixelWidgetUtils::ApplyCrispImage(
			Img_ShiftArrow,
			ThemeAsset ? ThemeAsset->Icon_ShiftArrow.Get() : nullptr,
			FVector2D(ArrowPx, ArrowPx));
		if (UHorizontalBoxSlot* ArrowSlot = Cast<UHorizontalBoxSlot>(Img_ShiftArrow->Slot))
		{
			ArrowSlot->SetVerticalAlignment(VAlign_Center);
			// 实测线性插值：15pt 态 Top=1.0f / 12pt 态 Top=0.5f，令图标与文字中轴线误差 <= 0.3px
			ArrowSlot->SetPadding(FMargin(0.0f, bConfrontationFlipMode ? 1.0f : 0.5f, 0.0f, 0.0f));
		}
	}

	if (Txt_ShiftKeycap)
	{
		const FString KeyLabel = bConfrontationFlipMode
			? FString(TEXT("SHIFT 反转回复!"))
			: (bIsDarkMode ? FString(TEXT("SHIFT 腹黑中")) : FString(TEXT("SHIFT 变脸")));
		Txt_ShiftKeycap->SetText(FText::FromString(KeyLabel));
		Txt_ShiftKeycap->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::InkDark()));
		Txt_ShiftKeycap->SetJustification(ETextJustify::Center);
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_ShiftKeycap,
			ThemeAsset ? ThemeAsset->PixelFontAsset.Get() : nullptr,
			bConfrontationFlipMode ? ShiftPixelStyle::FontSizeMD : ShiftPixelStyle::FontSizeSM,
			FVector2D::ZeroVector);
		if (UHorizontalBoxSlot* KeyTxtSlot = Cast<UHorizontalBoxSlot>(Txt_ShiftKeycap->Slot))
		{
			KeyTxtSlot->SetVerticalAlignment(VAlign_Center);
			KeyTxtSlot->SetPadding(FMargin(bConfrontationFlipMode ? 6.0f : 6.0f, 0.0f, 0.0f, 0.0f));
		}
	}

	BP_OnShiftKeyModeChanged(bIsDarkMode, bCanInteract);
}

void UShiftBottomDockWidget::ShowActionEcho(const FText& EchoText, bool bIsWarning, float DurationSeconds)
{
	// V3.2 迁移：ActionEcho 已整体迁移至 3D 正中白板醒目横幅（WBP_WhiteboardSchedule），底部胶囊保持隐藏
	ClearActionEcho();
}

void UShiftBottomDockWidget::ClearActionEcho()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(EchoClearTimerHandle);
	}

	if (Txt_ActionEcho)
	{
		Txt_ActionEcho->SetText(FText::GetEmpty());
	}

	if (Border_ActionEchoPill)
	{
		Border_ActionEchoPill->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UShiftBottomDockWidget::SetInspectTipActive(bool bShowInspectTip)
{
	if (bShowingInspectTip == bShowInspectTip)
	{
		return;
	}
	bShowingInspectTip = bShowInspectTip;
	ApplyTipsCopy();
}

bool UShiftBottomDockWidget::IsShiftButtonHovered() const
{
	return Btn_ShiftToggle && Btn_ShiftToggle->IsHovered();
}

void UShiftBottomDockWidget::OnShiftToggleClicked()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UShiftGameSubsystem* Subsystem = GI->GetSubsystem<UShiftGameSubsystem>())
		{
			Subsystem->HandleSmartShiftInput();
		}
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftBottomDockWidget::ApplyStaticChromeAndTypography()
{
	const UObject* FontAsset = ThemeAsset ? ThemeAsset->PixelFontAsset.Get() : nullptr;
	const FVector2D SmShadow(1.0f, 1.0f);

	if (Size_ShiftKeycap)
	{
		Size_ShiftKeycap->SetWidthOverride(224.0f);
		Size_ShiftKeycap->SetHeightOverride(48.0f);
	}

	ShiftPixelWidgetUtils::ApplyCrispImage(
		Img_ShiftArrow,
		ThemeAsset ? ThemeAsset->Icon_ShiftArrow.Get() : nullptr,
		FVector2D(18.0f, 18.0f));

	// V3.2 精简：去除底部常驻教学提示胶囊，后续由独立新手教程系统承接
	if (Border_TipsPill)
	{
		Border_TipsPill->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (Txt_BotTips)
	{
		Txt_BotTips->SetVisibility(ESlateVisibility::Collapsed);
	}

	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_ShiftKeycap, FontAsset, ShiftPixelStyle::FontSizeSM, FVector2D::ZeroVector);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_BotTips, FontAsset, ShiftPixelStyle::FontSizeXS, SmShadow);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_ActionEcho, FontAsset, ShiftPixelStyle::FontSizeSM, SmShadow);
}

void UShiftBottomDockWidget::ApplyTipsCopy()
{
	// V3.2 精简：去除底部教学提示文本
	if (Border_TipsPill)
	{
		Border_TipsPill->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (Txt_BotTips)
	{
		Txt_BotTips->SetText(FText::GetEmpty());
		Txt_BotTips->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UShiftBottomDockWidget::UpdateShiftKeyHoverVisuals()
{
	const double BaseY = bLastConfrontationFlipMode ? -6.0 : 0.0;
	if (Size_ShiftKeycap)
	{
		if (bLastShiftPressed)
		{
			Size_ShiftKeycap->SetRenderTranslation(FVector2D(0.0, BaseY + 2.0));
			Size_ShiftKeycap->SetRenderScale(FVector2D(0.97, 0.97));
		}
		else
		{
			const float Scale = FMath::Lerp(1.0f, 1.06f, ShiftKeyHoverAlpha);
			Size_ShiftKeycap->SetRenderTranslation(FVector2D(0.0, BaseY - 4.0 * ShiftKeyHoverAlpha));
			Size_ShiftKeycap->SetRenderScale(FVector2D(Scale, Scale));
		}
	}

	if (Img_ShiftArrow)
	{
		Img_ShiftArrow->SetRenderTranslation(bLastShiftPressed
			? FVector2D::ZeroVector
			: FVector2D(0.0, -2.0 * ShiftKeyHoverAlpha));
	}
}
