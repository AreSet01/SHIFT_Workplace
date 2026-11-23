#include "UI/ShiftChoicePanelWidget.h"
#include "UI/ShiftPixelStyle.h"
#include "UI/ShiftPixelWidgetUtils.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
#include "Data/ShiftGameDataAsset.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/BorderSlot.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Framework/Text/TextLayout.h"
#include "Styling/SlateColor.h"

namespace ShiftChoicePanelInternal
{
	static FLinearColor ScaleRGBPreserveAlpha(const FLinearColor& Color, float Factor)
	{
		return FLinearColor(Color.R * Factor, Color.G * Factor, Color.B * Factor, Color.A);
	}
}

void UShiftChoicePanelWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_KeepOption)
	{
		Btn_KeepOption->OnClicked.AddUniqueDynamic(this, &UShiftChoicePanelWidget::OnKeepOptionClicked);
	}
	if (Btn_ShiftOption)
	{
		Btn_ShiftOption->OnClicked.AddUniqueDynamic(this, &UShiftChoicePanelWidget::OnShiftOptionClicked);
	}
	if (Btn_ConfirmResult)
	{
		Btn_ConfirmResult->OnClicked.AddUniqueDynamic(this, &UShiftChoicePanelWidget::OnConfirmResultClicked);
	}

	ApplyStaticChromeAndTypography();
}

void UShiftChoicePanelWidget::NativeDestruct()
{
	if (Btn_KeepOption)
	{
		Btn_KeepOption->OnClicked.RemoveDynamic(this, &UShiftChoicePanelWidget::OnKeepOptionClicked);
	}
	if (Btn_ShiftOption)
	{
		Btn_ShiftOption->OnClicked.RemoveDynamic(this, &UShiftChoicePanelWidget::OnShiftOptionClicked);
	}
	if (Btn_ConfirmResult)
	{
		Btn_ConfirmResult->OnClicked.RemoveDynamic(this, &UShiftChoicePanelWidget::OnConfirmResultClicked);
	}

	Super::NativeDestruct();
}

void UShiftChoicePanelWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	bool bDirty = false;

	// 1. 单一玩家回复气泡悬停/按压手感（图二）
	const bool bKeepActive = Panel_ChoiceButtons && Panel_ChoiceButtons->IsVisible()
		&& Btn_KeepOption && Btn_KeepOption->IsVisible() && Btn_KeepOption->GetIsEnabled();
	const bool bKeepPressed = bKeepActive && Btn_KeepOption->IsPressed();
	const float TargetKeep = (bKeepActive && Btn_KeepOption->IsHovered() && !bKeepPressed) ? 1.0f : 0.0f;
	if (bKeepPressed != bLastKeepPressed)
	{
		bLastKeepPressed = bKeepPressed;
		bDirty = true;
	}
	if (!FMath::IsNearlyEqual(KeepBubbleHoverAlpha, TargetKeep, 0.002f))
	{
		const float Speed = (TargetKeep > KeepBubbleHoverAlpha) ? 18.0f : 13.0f;
		KeepBubbleHoverAlpha = FMath::FInterpTo(KeepBubbleHoverAlpha, TargetKeep, InDeltaTime, Speed);
		if (FMath::Abs(KeepBubbleHoverAlpha - TargetKeep) < 0.004f)
		{
			KeepBubbleHoverAlpha = TargetKeep;
		}
		bDirty = true;
	}

	// 2. 结算“继续”黄铜确认键悬停/按压手感（图四）
	const bool bConfirmActive = Panel_ResultReveal && Panel_ResultReveal->IsVisible()
		&& Btn_ConfirmResult && Btn_ConfirmResult->IsVisible() && Btn_ConfirmResult->GetIsEnabled();
	const bool bConfirmPressed = bConfirmActive && Btn_ConfirmResult->IsPressed();
	const float TargetConfirm = (bConfirmActive && Btn_ConfirmResult->IsHovered() && !bConfirmPressed) ? 1.0f : 0.0f;
	if (bConfirmPressed != bLastConfirmPressed)
	{
		bLastConfirmPressed = bConfirmPressed;
		bDirty = true;
	}
	if (!FMath::IsNearlyEqual(ConfirmBtnHoverAlpha, TargetConfirm, 0.002f))
	{
		const float Speed = (TargetConfirm > ConfirmBtnHoverAlpha) ? 18.0f : 13.0f;
		ConfirmBtnHoverAlpha = FMath::FInterpTo(ConfirmBtnHoverAlpha, TargetConfirm, InDeltaTime, Speed);
		if (FMath::Abs(ConfirmBtnHoverAlpha - TargetConfirm) < 0.004f)
		{
			ConfirmBtnHoverAlpha = TargetConfirm;
		}
		bDirty = true;
	}

	if (bDirty)
	{
		UpdateHoverVisuals();
	}
}

void UShiftChoicePanelWidget::InitPanel(const UShiftUIThemeDataAsset* InTheme)
{
	ThemeAsset = InTheme;
	ApplyStaticChromeAndTypography();
}

void UShiftChoicePanelWidget::RefreshFromSubsystem(const UShiftGameSubsystem* Subsystem)
{
	if (!Subsystem)
	{
		return;
	}

	ApplyStaticChromeAndTypography();

	const EShiftFlowState FlowState = Subsystem->GetFlowState();
	const FShiftChoiceTimeInteraction& Inter = Subsystem->GetActiveInteraction();
	const bool bIsChoosing = (FlowState == EShiftFlowState::ShiftChoosing);
	const bool bIsResult = (FlowState == EShiftFlowState::ShiftResult);

	// V3.2：ShiftChoosing 期间隐藏厚重外框，让单一玩家对话气泡直接浮现在中央 SHIFT 键帽上方；
	// ShiftResult 期间恢复漫画结算框包裹头像与结果胶囊
	if (Border_DeckFrame)
	{
		if (bIsChoosing)
		{
			ShiftPixelWidgetUtils::ApplyNineSliceBorder(
				Border_DeckFrame,
				nullptr,
				FMargin(0.0f),
				FLinearColor::Transparent,
				FLinearColor::Transparent,
				1.0f);
			Border_DeckFrame->SetPadding(FMargin(0.0f));
		}
		else
		{
			UTexture2D* DeckFrameTex = ThemeAsset
				? (ThemeAsset->UI_DialogFrame_Dark ? ThemeAsset->UI_DialogFrame_Dark.Get() : ThemeAsset->UI_DialogFrame.Get())
				: nullptr;
			ShiftPixelWidgetUtils::ApplyNineSliceBorder(
				Border_DeckFrame,
				DeckFrameTex,
				ShiftSliceMargins::DialogFrame,
				ShiftPixelStyle::PanelBg(),
				FLinearColor::White,
				1.0f);
			Border_DeckFrame->SetPadding(FMargin(16.0f, 12.0f, 18.0f, 14.0f));
		}
	}

	// ==================== 1. ShiftChoosing：单一玩家对话气泡（点击或 Space 发送原话，按中央 SHIFT 立刻反转发送） ====================
	if (Txt_ChoiceHint)
	{
		Txt_ChoiceHint->SetText(FText::GetEmpty());
		Txt_ChoiceHint->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (Panel_ChoiceButtons)
	{
		Panel_ChoiceButtons->SetVisibility(bIsChoosing
			? ESlateVisibility::SelfHitTestInvisible
			: ESlateVisibility::Collapsed);
	}

	if (Btn_ShiftOption)
	{
		// V3.2：取消二选一并排右侧按钮，改为仅展示原计划单气泡 + 中央显眼 SHIFT 直接反转发送
		Btn_ShiftOption->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (bIsChoosing)
	{
		const FShiftReplyChoice& KeepOpt = Inter.CurrentBranch.KeepOption;
		const FString KeepSayClean = ShiftPixelWidgetUtils::SanitizePixelString(KeepOpt.PlayerSay.ToString());
		const FString FallbackLabel = ShiftPixelWidgetUtils::SanitizePixelString(KeepOpt.ChoiceLabel.ToString());
		const bool bDarkPlannedBubble = Inter.bPlayedBackSide;

		if (Border_KeepKeyChip)
		{
			Border_KeepKeyChip->SetVisibility(ESlateVisibility::Collapsed);
		}
		if (Txt_KeepKeyTag)
		{
			Txt_KeepKeyTag->SetText(FText::GetEmpty());
			Txt_KeepKeyTag->SetVisibility(ESlateVisibility::Collapsed);
		}

		if (Btn_KeepOption)
		{
			Btn_KeepOption->SetVisibility(ESlateVisibility::Visible);
			UTexture2D* BubbleTex = ThemeAsset
				? (bDarkPlannedBubble
					? (ThemeAsset->UI_BubbleBoxDark ? ThemeAsset->UI_BubbleBoxDark.Get() : ThemeAsset->UI_BubbleDark.Get())
					: (ThemeAsset->UI_BubbleBoxLight ? ThemeAsset->UI_BubbleBoxLight.Get() : ThemeAsset->UI_BubbleLight.Get()))
				: nullptr;
			const bool bUsingBox = ThemeAsset && (bDarkPlannedBubble ? (ThemeAsset->UI_BubbleBoxDark != nullptr) : (ThemeAsset->UI_BubbleBoxLight != nullptr));
			const FLinearColor NormalTint = BubbleTex
				? FLinearColor::White
				: (bDarkPlannedBubble ? ShiftPixelStyle::BubbleBackBg() : ShiftPixelStyle::BubbleFrontBg());
			const FLinearColor HoverTint = bDarkPlannedBubble
				? FLinearColor(1.18f, 0.96f, 1.12f, 1.0f)
				: ShiftPixelStyle::BrassHighlight();
			const FLinearColor PressTint = bDarkPlannedBubble
				? FLinearColor(0.84f, 0.72f, 0.84f, 1.0f)
				: ShiftPixelStyle::PaperShade();

			ShiftPixelWidgetUtils::ApplyNineSliceButton(
				Btn_KeepOption,
				BubbleTex,
				bUsingBox ? ShiftSliceMargins::BubbleBox : ShiftSliceMargins::SpeechBubble,
				NormalTint,
				HoverTint,
				PressTint,
				1.0f);
			if (BubbleTex)
			{
				// V3.4：强化可点击感知——浅米气泡悬停泛暖金高亮、暗紫气泡悬停泛绯红辉光
				ShiftPixelWidgetUtils::OverrideButtonStateTints(
					Btn_KeepOption,
					FLinearColor::White,
					bDarkPlannedBubble
						? FLinearColor(1.55f, 1.05f, 1.38f, 1.0f)
						: ShiftPixelStyle::FromHex(TEXT("#FFE07A")),
					bDarkPlannedBubble
						? FLinearColor(0.80f, 0.68f, 0.80f, 1.0f)
						: ShiftPixelStyle::FromHex(TEXT("#E2C058")));
			}
			Btn_KeepOption->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
			ShiftPixelWidgetUtils::SetButtonContentPadding(
				Btn_KeepOption,
				bUsingBox ? FMargin(24.0f, 14.0f, 24.0f, 14.0f) : FMargin(24.0f, 14.0f, 24.0f, 22.0f),
				2.0f);
			if (UButtonSlot* KeepSlot = Cast<UButtonSlot>(Btn_KeepOption->GetContentSlot()))
			{
				KeepSlot->SetPadding(FMargin(0.0f));
				KeepSlot->SetHorizontalAlignment(HAlign_Center);
				KeepSlot->SetVerticalAlignment(VAlign_Center);
			}
			if (UHorizontalBoxSlot* KeepHSlot = Cast<UHorizontalBoxSlot>(Btn_KeepOption->Slot))
			{
				KeepHSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
				KeepHSlot->SetHorizontalAlignment(HAlign_Center);
				KeepHSlot->SetVerticalAlignment(VAlign_Center);
			}
		}

		if (Txt_KeepOptionSay)
		{
			const FString KeepSayLine = !KeepSayClean.IsEmpty()
				? FString::Printf(TEXT("「%s」"), *KeepSayClean)
				: FallbackLabel;
			Txt_KeepOptionSay->SetText(FText::FromString(KeepSayLine));
			Txt_KeepOptionSay->SetColorAndOpacity(FSlateColor(
				bDarkPlannedBubble ? ShiftPixelStyle::QuotePink() : ShiftPixelStyle::BubbleInk()));
			Txt_KeepOptionSay->SetJustification(ETextJustify::Center);
			Txt_KeepOptionSay->SetLineHeightPercentage(1.32f);
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(
				Txt_KeepOptionSay,
				ThemeAsset ? ThemeAsset->PixelFontAsset.Get() : nullptr,
				ShiftPixelStyle::FontSizeMD,
				bDarkPlannedBubble ? FVector2D(1.0f, 1.0f) : FVector2D::ZeroVector);
		}
	}

	// ==================== 2. ShiftResult：揭晓条（玩家头像 + 数值胶囊 + 台词旁白 + 确认键） ====================
	if (Panel_ResultReveal)
	{
		Panel_ResultReveal->SetVisibility(bIsResult
			? ESlateVisibility::SelfHitTestInvisible
			: ESlateVisibility::Collapsed);
	}

	if (bIsResult)
	{
		const FShiftReplyChoice& Chosen = Inter.ChosenResult;
		const bool bShifted = Inter.bChoseShiftFace;

		// 玩家表/里态 128x128（2x 严格整数倍率）头像与相框
		if (Border_PlayerAvatarFrame)
		{
			if (UHorizontalBoxSlot* AvatarHSlot = Cast<UHorizontalBoxSlot>(Border_PlayerAvatarFrame->Slot))
			{
				AvatarHSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
				AvatarHSlot->SetHorizontalAlignment(HAlign_Left);
				AvatarHSlot->SetVerticalAlignment(VAlign_Center);
			}

			UTexture2D* PortraitBoxTex = ThemeAsset
				? (bShifted ? ThemeAsset->UI_PortraitBox_Dark.Get() : ThemeAsset->UI_PortraitBox_Normal.Get())
				: nullptr;
			ShiftPixelWidgetUtils::ApplyNineSliceBorder(
				Border_PlayerAvatarFrame,
				PortraitBoxTex,
				ShiftSliceMargins::PortraitBox,
				bShifted ? ShiftPixelStyle::CardBackBg() : ShiftPixelStyle::SlotDarkBg(),
				FLinearColor::White,
				1.0f);
			Border_PlayerAvatarFrame->SetPadding(FMargin(6.0f));
		}

		ShiftPixelWidgetUtils::ApplyCrispImage(
			Img_PlayerAvatar,
			ThemeAsset ? (bShifted ? ThemeAsset->Spr_MeDark.Get() : ThemeAsset->Spr_Me.Get()) : nullptr,
			FVector2D(128.0f, 128.0f));
		if (Img_PlayerAvatar)
		{
			if (UBorderSlot* ImgBorderSlot = Cast<UBorderSlot>(Img_PlayerAvatar->Slot))
			{
				ImgBorderSlot->SetPadding(FMargin(0.0f));
				ImgBorderSlot->SetHorizontalAlignment(HAlign_Center);
				ImgBorderSlot->SetVerticalAlignment(VAlign_Center);
			}
		}

		// 揭晓台词气泡（无底尾表态暖米白 / 变脸暗紫红，贴合左侧玩家头像自然对齐）
		if (Border_RevealBubble)
		{
			UTexture2D* BubbleTex = ThemeAsset
				? (bShifted
					? (ThemeAsset->UI_BubbleBoxDark ? ThemeAsset->UI_BubbleBoxDark.Get() : ThemeAsset->UI_BubbleDark.Get())
					: (ThemeAsset->UI_BubbleBoxLight ? ThemeAsset->UI_BubbleBoxLight.Get() : ThemeAsset->UI_BubbleLight.Get()))
				: nullptr;
			const bool bUsingBox = ThemeAsset && (bShifted ? (ThemeAsset->UI_BubbleBoxDark != nullptr) : (ThemeAsset->UI_BubbleBoxLight != nullptr));
			ShiftPixelWidgetUtils::ApplyNineSliceBorder(
				Border_RevealBubble,
				BubbleTex,
				bUsingBox ? ShiftSliceMargins::BubbleBox : ShiftSliceMargins::SpeechBubble,
				bShifted ? ShiftPixelStyle::BubbleBackBg() : ShiftPixelStyle::BubbleFrontBg(),
				FLinearColor::White,
				1.0f);
			Border_RevealBubble->SetPadding(bUsingBox ? FMargin(12.0f, 10.0f, 12.0f, 10.0f) : FMargin(10.0f, 8.0f, 10.0f, 14.0f));
		}

		// 动态构建属性与同事黑锅变化像素胶囊列
		RebuildResultDeltaChips(Subsystem, Chosen);

		if (Txt_ResultDetail)
		{
			const FString ChosenSayClean = ShiftPixelWidgetUtils::SanitizePixelString(Chosen.PlayerSay.ToString());
			const FString ChosenResClean = ShiftPixelWidgetUtils::SanitizePixelString(Chosen.ResultSummary.ToString());
			const FString DetailStr = FString::Printf(
				TEXT("你（%s）：「%s」\n%s"),
				bShifted ? TEXT("当场变脸!") : TEXT("顺着说"),
				*ChosenSayClean,
				*ChosenResClean);
			Txt_ResultDetail->SetText(FText::FromString(DetailStr));

			if (Border_RevealBubble)
			{
				Txt_ResultDetail->SetColorAndOpacity(FSlateColor(
					bShifted ? ShiftPixelStyle::QuotePink() : ShiftPixelStyle::BubbleInk()));
				ShiftPixelWidgetUtils::ApplyPixelTextStyle(
					Txt_ResultDetail,
					ThemeAsset ? ThemeAsset->PixelFontAsset.Get() : nullptr,
					ShiftPixelStyle::FontSizeSM,
					bShifted ? FVector2D(1.0f, 1.0f) : FVector2D::ZeroVector);
			}
			else
			{
				Txt_ResultDetail->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PaperCream()));
				ShiftPixelWidgetUtils::ApplyPixelTextStyle(
					Txt_ResultDetail,
					ThemeAsset ? ThemeAsset->PixelFontAsset.Get() : nullptr,
					ShiftPixelStyle::FontSizeSM,
					FVector2D(1.0f, 1.0f));
			}
			Txt_ResultDetail->SetLineHeightPercentage(1.30f);
		}

		if (Txt_ResultContinueHint)
		{
			Txt_ResultContinueHint->SetText(FText::FromString(TEXT("继续")));
			Txt_ResultContinueHint->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::InkDark()));
			Txt_ResultContinueHint->SetJustification(ETextJustify::Center);
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(
				Txt_ResultContinueHint,
				ThemeAsset ? ThemeAsset->PixelFontAsset.Get() : nullptr,
				ShiftPixelStyle::FontSizeMD,
				FVector2D::ZeroVector);
		}
	}

	KeepBubbleHoverAlpha = 0.0f;
	ConfirmBtnHoverAlpha = 0.0f;
	bLastKeepPressed = false;
	bLastConfirmPressed = false;
	UpdateHoverVisuals();

	BP_OnChoicePhaseChanged(FlowState, Inter.bChoseShiftFace);
}

bool UShiftChoicePanelWidget::IsPointerHoveringControls() const
{
	return (Btn_KeepOption && Btn_KeepOption->IsHovered()) ||
		(Btn_ShiftOption && Btn_ShiftOption->IsHovered()) ||
		(Btn_ConfirmResult && Btn_ConfirmResult->IsHovered());
}

void UShiftChoicePanelWidget::OnKeepOptionClicked()
{
	if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		Subsystem->ResolveDialogueChoice(false);
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftChoicePanelWidget::OnShiftOptionClicked()
{
	if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		Subsystem->ResolveDialogueChoice(true);
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftChoicePanelWidget::OnConfirmResultClicked()
{
	if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		Subsystem->ConfirmDialogueResult();
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

UShiftGameSubsystem* UShiftChoicePanelWidget::GetShiftSubsystem() const
{
	if (UGameInstance* GI = GetGameInstance())
	{
		return GI->GetSubsystem<UShiftGameSubsystem>();
	}
	return nullptr;
}

void UShiftChoicePanelWidget::ApplyStaticChromeAndTypography()
{
	using namespace ShiftChoicePanelInternal;

	const UObject* FontAsset = ThemeAsset ? ThemeAsset->PixelFontAsset.Get() : nullptr;
	const FVector2D SmShadow(1.0f, 1.0f);

	// 1. 面板主外框（单层 9-Slice T_UI_DialogFrame_Dark，缺失时回退 T_UI_DialogFrame 或纯色）
	if (Border_DeckFrame)
	{
		UTexture2D* DeckFrameTex = ThemeAsset
			? (ThemeAsset->UI_DialogFrame_Dark ? ThemeAsset->UI_DialogFrame_Dark.Get() : ThemeAsset->UI_DialogFrame.Get())
			: nullptr;
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_DeckFrame,
			DeckFrameTex,
			ShiftSliceMargins::DialogFrame,
			ShiftPixelStyle::PanelBg(),
			FLinearColor::White,
			1.0f);
		Border_DeckFrame->SetPadding(FMargin(16.0f, 12.0f, 18.0f, 14.0f));
	}

	// 2. 二段抉择双大按钮（单层 9-Slice T_UI_ChoiceKeep & T_UI_ChoiceShift）
	if (Btn_KeepOption)
	{
		const FLinearColor KeepBase = ShiftPixelStyle::KeepOptBg();
		ShiftPixelWidgetUtils::ApplyNineSliceButton(
			Btn_KeepOption,
			ThemeAsset ? ThemeAsset->UI_ChoiceKeep.Get() : nullptr,
			ShiftSliceMargins::ChoiceBtn,
			KeepBase,
			ScaleRGBPreserveAlpha(KeepBase, 1.18f),
			ScaleRGBPreserveAlpha(KeepBase, 0.85f),
			1.0f);
		ShiftPixelWidgetUtils::SetButtonContentPadding(Btn_KeepOption, FMargin(16.0f, 12.0f, 18.0f, 14.0f), 1.0f);
		if (UButtonSlot* KeepSlot = Cast<UButtonSlot>(Btn_KeepOption->GetContentSlot()))
		{
			KeepSlot->SetPadding(FMargin(0.0f));
			KeepSlot->SetVerticalAlignment(VAlign_Center);
		}
	}

	if (Btn_ShiftOption)
	{
		const FLinearColor ShiftBase = ShiftPixelStyle::ShiftOptBg();
		ShiftPixelWidgetUtils::ApplyNineSliceButton(
			Btn_ShiftOption,
			ThemeAsset ? ThemeAsset->UI_ChoiceShift.Get() : nullptr,
			ShiftSliceMargins::ChoiceBtn,
			ShiftBase,
			ScaleRGBPreserveAlpha(ShiftBase, 1.18f),
			ScaleRGBPreserveAlpha(ShiftBase, 0.85f),
			1.0f);
		ShiftPixelWidgetUtils::SetButtonContentPadding(Btn_ShiftOption, FMargin(16.0f, 12.0f, 18.0f, 14.0f), 1.0f);
		if (UButtonSlot* ShiftSlot = Cast<UButtonSlot>(Btn_ShiftOption->GetContentSlot()))
		{
			ShiftSlot->SetPadding(FMargin(0.0f));
			ShiftSlot->SetVerticalAlignment(VAlign_Center);
		}
	}

	if (Border_KeepKeyChip)
	{
		ShiftPixelWidgetUtils::ApplyChipPill(
			Border_KeepKeyChip,
			ThemeAsset.Get(),
			ShiftPixelStyle::OceanBlue(),
			FMargin(8.0f, 2.0f, 8.0f, 2.0f));
	}

	if (Border_ShiftKeyChip)
	{
		ShiftPixelWidgetUtils::ApplyChipPill(
			Border_ShiftKeyChip,
			ThemeAsset.Get(),
			ShiftPixelStyle::CrimsonTag(),
			FMargin(8.0f, 2.0f, 8.0f, 2.0f));
	}

	// 3. 结算确认黄铜按钮（单层 9-Slice T_UI_BtnConfirm + 高对比金光悬停）
	if (Btn_ConfirmResult)
	{
		const FLinearColor ConfirmBase = ShiftPixelStyle::BrassGold();
		UTexture2D* ConfirmTex = ThemeAsset ? ThemeAsset->UI_BtnConfirm.Get() : nullptr;
		ShiftPixelWidgetUtils::ApplyNineSliceButton(
			Btn_ConfirmResult,
			ConfirmTex,
			ShiftSliceMargins::ConfirmBtn,
			ConfirmBase,
			ScaleRGBPreserveAlpha(ConfirmBase, 1.24f),
			ScaleRGBPreserveAlpha(ConfirmBase, 0.80f),
			1.0f);
		if (ConfirmTex)
		{
			ShiftPixelWidgetUtils::OverrideButtonStateTints(
				Btn_ConfirmResult,
				FLinearColor::White,
				FLinearColor(1.38f, 1.62f, 2.20f, 1.0f),
				FLinearColor(0.76f, 0.70f, 0.64f, 1.0f));
		}
		Btn_ConfirmResult->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		ShiftPixelWidgetUtils::SetButtonContentPadding(Btn_ConfirmResult, FMargin(24.0f, 10.0f, 24.0f, 16.0f), 2.0f);
		if (UButtonSlot* ConfirmSlot = Cast<UButtonSlot>(Btn_ConfirmResult->GetContentSlot()))
		{
			ConfirmSlot->SetPadding(FMargin(0.0f));
			ConfirmSlot->SetHorizontalAlignment(HAlign_Center);
			ConfirmSlot->SetVerticalAlignment(VAlign_Center);
		}
	}

	// 4. Zpix 清晰字号栅格
	if (Txt_ChoiceHint)
	{
		Txt_ChoiceHint->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (Btn_ShiftOption)
	{
		Btn_ShiftOption->SetVisibility(ESlateVisibility::Collapsed);
	}
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_ChoiceHint, FontAsset, ShiftPixelStyle::FontSizeXS, SmShadow);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_KeepKeyTag, FontAsset, ShiftPixelStyle::FontSizeXS, SmShadow);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_KeepOptionSay, FontAsset, ShiftPixelStyle::FontSizeMD, FVector2D::ZeroVector);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_ShiftKeyTag, FontAsset, ShiftPixelStyle::FontSizeXS, SmShadow);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_ShiftOptionSay, FontAsset, ShiftPixelStyle::FontSizeSM, SmShadow);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_ResultDetail, FontAsset, ShiftPixelStyle::FontSizeSM, FVector2D::ZeroVector);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_ResultContinueHint, FontAsset, ShiftPixelStyle::FontSizeMD, FVector2D::ZeroVector);

	if (Txt_KeepOptionSay)
	{
		Txt_KeepOptionSay->SetLineHeightPercentage(1.30f);
	}
	if (Txt_ShiftOptionSay)
	{
		Txt_ShiftOptionSay->SetLineHeightPercentage(1.30f);
	}
	if (Txt_ResultDetail)
	{
		Txt_ResultDetail->SetLineHeightPercentage(1.30f);
	}
	if (Txt_ResultContinueHint)
	{
		Txt_ResultContinueHint->SetJustification(ETextJustify::Center);
	}
}

void UShiftChoicePanelWidget::UpdateHoverVisuals()
{
	if (Btn_KeepOption)
	{
		if (bLastKeepPressed)
		{
			Btn_KeepOption->SetRenderTranslation(FVector2D(0.0, 2.0));
			Btn_KeepOption->SetRenderScale(FVector2D(0.985, 0.985));
		}
		else
		{
			const float Scale = FMath::Lerp(1.0f, 1.035f, KeepBubbleHoverAlpha);
			Btn_KeepOption->SetRenderTranslation(FVector2D(0.0, -5.0 * KeepBubbleHoverAlpha));
			Btn_KeepOption->SetRenderScale(FVector2D(Scale, Scale));
		}
	}

	if (Btn_ConfirmResult)
	{
		if (bLastConfirmPressed)
		{
			Btn_ConfirmResult->SetRenderTranslation(FVector2D(0.0, 2.0));
			Btn_ConfirmResult->SetRenderScale(FVector2D(0.97, 0.97));
		}
		else
		{
			const float Scale = FMath::Lerp(1.0f, 1.07f, ConfirmBtnHoverAlpha);
			Btn_ConfirmResult->SetRenderTranslation(FVector2D(0.0, -4.0 * ConfirmBtnHoverAlpha));
			Btn_ConfirmResult->SetRenderScale(FVector2D(Scale, Scale));
		}
	}
}

void UShiftChoicePanelWidget::RebuildResultDeltaChips(
	const UShiftGameSubsystem* Subsystem,
	const FShiftReplyChoice& Chosen)
{
	if (!Box_ResultChips || !WidgetTree)
	{
		return;
	}

	ShiftPixelWidgetUtils::ClearDynamicBoxChildren(WidgetTree, Box_ResultChips);

	const FMargin ChipPadding(8.0f, 2.0f, 8.0f, 2.0f);
	constexpr float ChipGap = 6.0f;

	int32 BuiltCount = 0;
	const FShiftStateAttribute& Delta = Chosen.ChoiceAttribute;

	if (Delta.KPI != 0)
	{
		ShiftPixelWidgetUtils::AppendPixelChipPill(
			WidgetTree,
			Box_ResultChips,
			ThemeAsset.Get(),
			FString::Printf(TEXT("KPI%+d"), Delta.KPI),
			Delta.KPI > 0 ? ShiftPixelStyle::PillGreen() : ShiftPixelStyle::PillRed(),
			ChipPadding,
			ChipGap,
			ShiftPixelStyle::FontSizeXS,
			ShiftPixelStyle::PureWhite());
		++BuiltCount;
	}

	if (Delta.Energy != 0)
	{
		ShiftPixelWidgetUtils::AppendPixelChipPill(
			WidgetTree,
			Box_ResultChips,
			ThemeAsset.Get(),
			FString::Printf(TEXT("精力%+d"), Delta.Energy),
			Delta.Energy > 0 ? ShiftPixelStyle::PillSky() : ShiftPixelStyle::PillOrange(),
			ChipPadding,
			ChipGap,
			ShiftPixelStyle::FontSizeXS,
			ShiftPixelStyle::PureWhite());
		++BuiltCount;
	}

	if (Delta.Blame != 0)
	{
		ShiftPixelWidgetUtils::AppendPixelChipPill(
			WidgetTree,
			Box_ResultChips,
			ThemeAsset.Get(),
			FString::Printf(TEXT("黑锅%+d"), Delta.Blame),
			Delta.Blame < 0 ? ShiftPixelStyle::PillGreen() : ShiftPixelStyle::PillRed(),
			ChipPadding,
			ChipGap,
			ShiftPixelStyle::FontSizeXS,
			ShiftPixelStyle::PureWhite());
		++BuiltCount;
	}

	if (Chosen.ColleagueId != EShiftColleagueId::None && Chosen.ColleagueBlameChange != 0)
	{
		const UShiftGameDataAsset* GameData = Subsystem ? Subsystem->GetGameData() : nullptr;
		FShiftColleagueDefinition ColDef;
		FString ColName;
		if (GameData && GameData->GetColleagueDefinition(Chosen.ColleagueId, ColDef) && !ColDef.ShortName.IsEmpty())
		{
			ColName = ColDef.ShortName.ToString();
		}
		else
		{
			ColName = ShiftPixelWidgetUtils::GetColleagueFallbackShortName(Chosen.ColleagueId);
			if (ColName.IsEmpty())
			{
				ColName = TEXT("同事");
			}
		}

		ShiftPixelWidgetUtils::AppendPixelChipPill(
			WidgetTree,
			Box_ResultChips,
			ThemeAsset.Get(),
			FString::Printf(TEXT("%s锅%+d"), *ColName, Chosen.ColleagueBlameChange),
			ShiftPixelStyle::PillPurple(),
			ChipPadding,
			ChipGap,
			ShiftPixelStyle::FontSizeXS,
			ShiftPixelStyle::PureWhite());
		++BuiltCount;
	}

	if (BuiltCount == 0)
	{
		ShiftPixelWidgetUtils::AppendPixelChipPill(
			WidgetTree,
			Box_ResultChips,
			ThemeAsset.Get(),
			TEXT("平稳无损"),
			ShiftPixelStyle::Dim(),
			ChipPadding,
			ChipGap,
			ShiftPixelStyle::FontSizeXS,
			ShiftPixelStyle::PureWhite());
	}
}
