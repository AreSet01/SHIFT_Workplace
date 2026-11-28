#include "UI/ShiftBottomDockWidget.h"
#include "UI/ShiftPixelStyle.h"
#include "UI/ShiftPixelWidgetUtils.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
#include "Core/ShiftLocalization.h"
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
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Styling/SlateTypes.h"
#include "TimerManager.h"

void UShiftBottomDockWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_ShiftToggle)
	{
		Btn_ShiftToggle->OnClicked.AddUniqueDynamic(this, &UShiftBottomDockWidget::OnShiftToggleClicked);
		Btn_ShiftToggle->OnPressed.AddUniqueDynamic(this, &UShiftBottomDockWidget::OnShiftTogglePressed);
		Btn_ShiftToggle->OnReleased.AddUniqueDynamic(this, &UShiftBottomDockWidget::OnShiftToggleReleased);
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
		Btn_ShiftToggle->OnPressed.RemoveDynamic(this, &UShiftBottomDockWidget::OnShiftTogglePressed);
		Btn_ShiftToggle->OnReleased.RemoveDynamic(this, &UShiftBottomDockWidget::OnShiftToggleReleased);
	}

	Super::NativeDestruct();
}

void UShiftBottomDockWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const bool bKeyActive = Size_ShiftKeycap && Size_ShiftKeycap->IsVisible()
		&& Btn_ShiftToggle && Btn_ShiftToggle->GetIsEnabled();
	ShiftPixelWidgetUtils::TrackButtonHoverSFX(this, ThemeAsset.Get(), Btn_ShiftToggle, bKeyActive, 1.04f);

	UShiftGameSubsystem* Subsystem = nullptr;
	if (UGameInstance* GI = GetGameInstance())
	{
		Subsystem = GI->GetSubsystem<UShiftGameSubsystem>();
	}
	const APlayerController* OwningPC = GetOwningPlayer();

	// 鼠标长按二段 [SHIFT] 键帽蓄力驱动（右键可安全取消）
	if (bMouseShiftCharging)
	{
		const bool bStillValid = bKeyActive && bLastConfrontationFlipMode && Subsystem &&
			Subsystem->GetFlowState() == EShiftFlowState::ShiftChoosing && !Subsystem->IsGamePaused();
		const bool bCancelNow = OwningPC && OwningPC->WasInputKeyJustPressed(EKeys::RightMouseButton);
		if (!bStillValid || bCancelNow)
		{
			bMouseShiftCharging = false;
			bIgnoreNextShiftClick = bCancelNow;
			if (Subsystem) { Subsystem->SetShiftChargeState(false, 0.0f); }
		}
		else
		{
			const double HeldSec = FMath::Max(0.0, FPlatformTime::Seconds() - MouseShiftDownRealTime);
			const float ChargeAlpha = (HeldSec <= 0.14)
				? 0.0f
				: static_cast<float>(FMath::Clamp((HeldSec - 0.14) / 0.36, 0.0, 1.0));
			Subsystem->SetShiftChargeState(true, ChargeAlpha);
		}
	}

	// [V5] 键鼠统一物理下压与蓄力颤抖同步（键盘按住 Shift 与鼠标按住键帽呈现完全一致的下沉和回弹）
	const bool bPhysKeyboardShiftDown = bKeyActive && OwningPC &&
		(OwningPC->IsInputKeyDown(EKeys::LeftShift) || OwningPC->IsInputKeyDown(EKeys::RightShift));
	const bool bSubsystemCharging = bKeyActive && Subsystem && Subsystem->IsShiftCharging();
	const float NewChargeAlpha = bSubsystemCharging ? Subsystem->GetShiftChargeAlpha() : 0.0f;
	const bool bKeyPressed = bKeyActive && (Btn_ShiftToggle->IsPressed() || bPhysKeyboardShiftDown || bSubsystemCharging);
	const float TargetHover = (bKeyActive && Btn_ShiftToggle->IsHovered() && !bKeyPressed) ? 1.0f : 0.0f;

	bool bDirty = false;
	if (bKeyPressed != bLastShiftPressed)
	{
		if (bLastShiftPressed && !bKeyPressed)
		{
			// 松键机械回弹过冲（0.16s）
			KeycapReboundRemaining = 0.16f;
		}
		bLastShiftPressed = bKeyPressed;
		bDirty = true;
	}
	if (!FMath::IsNearlyEqual(ActiveChargeAlpha, NewChargeAlpha, 0.005f))
	{
		ActiveChargeAlpha = NewChargeAlpha;
		bDirty = true;
	}
	if (ActiveChargeAlpha > 0.01f)
	{
		ChargeTremorTime += InDeltaTime;
		bDirty = true;
	}
	if (KeycapReboundRemaining > 0.0f)
	{
		KeycapReboundRemaining = FMath::Max(0.0f, KeycapReboundRemaining - InDeltaTime);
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

	// 二段蓄力期动态键帽文案反馈（0=常态, 1=蓄力中, 2=满蓄力）
	if (bLastConfrontationFlipMode && Txt_ShiftKeycap)
	{
		const int32 DesiredStage = (ActiveChargeAlpha >= 0.86f) ? 2 : ((ActiveChargeAlpha > 0.04f) ? 1 : 0);
		if (DesiredStage != LastChargeLabelStage)
		{
			LastChargeLabelStage = DesiredStage;
			const TCHAR* DynamicLabel = (DesiredStage == 2)
				? ShiftLoc::Pick(TEXT("SLAM NOW!!"), TEXT("松手拍桌反杀!!"))
				: ((DesiredStage == 1)
					? ShiftLoc::Pick(TEXT("CHARGING..."), TEXT("蓄力压迫中..."))
					: ShiftLoc::Pick(TEXT("SHIFT FLIP!"), TEXT("SHIFT 反转回复!")));
			Txt_ShiftKeycap->SetText(FText::FromString(DynamicLabel));
		}
	}
	else
	{
		LastChargeLabelStage = -1;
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
			? ShiftLoc::Str(TEXT("SHIFT FLIP!"), TEXT("SHIFT 反转回复!"))
			: (bIsDarkMode
				? ShiftLoc::Str(TEXT("SHIFT SHADY"), TEXT("SHIFT 腹黑中"))
				: ShiftLoc::Str(TEXT("SHIFT FACE"), TEXT("SHIFT 变脸")));
		Txt_ShiftKeycap->SetText(FText::FromString(KeyLabel));
		Txt_ShiftKeycap->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::InkDark()));
		Txt_ShiftKeycap->SetJustification(ETextJustify::Center);
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_ShiftKeycap,
			ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr,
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

void UShiftBottomDockWidget::OnShiftTogglePressed()
{
	if (!bLastConfrontationFlipMode)
	{
		return;
	}
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UShiftGameSubsystem* Subsystem = GI->GetSubsystem<UShiftGameSubsystem>())
		{
			if (Subsystem->GetFlowState() == EShiftFlowState::ShiftChoosing && !Subsystem->IsGamePaused())
			{
				bMouseShiftCharging = true;
				bIgnoreNextShiftClick = false;
				MouseShiftDownRealTime = FPlatformTime::Seconds();
				Subsystem->SetShiftChargeState(true, 0.0f);
			}
		}
	}
}

void UShiftBottomDockWidget::OnShiftToggleReleased()
{
	if (!bMouseShiftCharging)
	{
		return;
	}
	bMouseShiftCharging = false;
	bIgnoreNextShiftClick = true;

	const double HeldSec = FMath::Max(0.0, FPlatformTime::Seconds() - MouseShiftDownRealTime);
	const float FinalCharge = (HeldSec <= 0.14)
		? 0.0f
		: static_cast<float>(FMath::Clamp((HeldSec - 0.14) / 0.36, 0.0, 1.0));

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UShiftGameSubsystem* Subsystem = GI->GetSubsystem<UShiftGameSubsystem>())
		{
			Subsystem->SetShiftChargeState(false, 0.0f);
			if (Subsystem->GetFlowState() == EShiftFlowState::ShiftChoosing && !Subsystem->IsGamePaused())
			{
				Subsystem->ResolveDialogueChoiceWithCharge(true, FinalCharge);
			}
		}
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftBottomDockWidget::OnShiftToggleClicked()
{
	if (bIgnoreNextShiftClick)
	{
		bIgnoreNextShiftClick = false;
		ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
		return;
	}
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
	const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;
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
			const float Charge = FMath::Clamp(ActiveChargeAlpha, 0.0f, 1.0f);
			const double TremorX = (Charge > 0.02f) ? static_cast<double>(FMath::Sin(ChargeTremorTime * 88.0f) * 3.8f * Charge) : 0.0;
			const double TremorY = (Charge > 0.02f) ? static_cast<double>(FMath::Cos(ChargeTremorTime * 74.0f) * 1.8f * Charge) : 0.0;
			const float PressScale = FMath::Lerp(0.96f, 0.91f, Charge);
			Size_ShiftKeycap->SetRenderTranslation(FVector2D(TremorX, BaseY + 3.0 + static_cast<double>(Charge * 2.5f) + TremorY));
			Size_ShiftKeycap->SetRenderScale(FVector2D(PressScale, PressScale));
		}
		else
		{
			float ReboundBoost = 0.0f;
			if (KeycapReboundRemaining > 0.0f)
			{
				const float Norm = 1.0f - FMath::Clamp(KeycapReboundRemaining / 0.16f, 0.0f, 1.0f);
				ReboundBoost = FMath::Sin(Norm * PI) * 0.09f;
			}
			const float Scale = FMath::Lerp(1.0f, 1.06f, ShiftKeyHoverAlpha) + ReboundBoost;
			Size_ShiftKeycap->SetRenderTranslation(FVector2D(0.0, BaseY - 4.0 * ShiftKeyHoverAlpha - static_cast<double>(ReboundBoost * 24.0f)));
			Size_ShiftKeycap->SetRenderScale(FVector2D(Scale, Scale));
		}
	}

	if (Btn_ShiftToggle)
	{
		if (ActiveChargeAlpha > 0.02f)
		{
			const float Glow = 0.5f + 0.5f * FMath::Sin(ChargeTremorTime * 28.0f);
			Btn_ShiftToggle->SetBackgroundColor(FLinearColor(
				1.0f + ActiveChargeAlpha * (0.45f + 0.35f * Glow),
				1.0f - ActiveChargeAlpha * 0.25f,
				1.0f - ActiveChargeAlpha * 0.35f,
				1.0f));
		}
		else
		{
			Btn_ShiftToggle->SetBackgroundColor(FLinearColor::White);
		}
	}

	if (Img_ShiftArrow)
	{
		Img_ShiftArrow->SetRenderTranslation(bLastShiftPressed
			? FVector2D(0.0, static_cast<double>(ActiveChargeAlpha * 2.0f))
			: FVector2D(0.0, -2.0 * ShiftKeyHoverAlpha));
	}
}
