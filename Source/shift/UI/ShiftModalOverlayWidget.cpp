#include "UI/ShiftModalOverlayWidget.h"
#include "UI/ShiftPixelStyle.h"
#include "UI/ShiftPixelWidgetUtils.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Framework/Text/TextLayout.h"
#include "Styling/SlateColor.h"

namespace ShiftModalOverlayInternal
{
	static FLinearColor ScaleRGBPreserveAlpha(const FLinearColor& Color, float Factor)
	{
		return FLinearColor(Color.R * Factor, Color.G * Factor, Color.B * Factor, Color.A);
	}
}

void UShiftModalOverlayWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_ModalConfirm)
	{
		Btn_ModalConfirm->OnClicked.AddUniqueDynamic(this, &UShiftModalOverlayWidget::OnModalConfirmClicked);
	}

	ApplyStaticChromeAndTypography();
}

void UShiftModalOverlayWidget::NativeDestruct()
{
	if (Btn_ModalConfirm)
	{
		Btn_ModalConfirm->OnClicked.RemoveDynamic(this, &UShiftModalOverlayWidget::OnModalConfirmClicked);
	}

	Super::NativeDestruct();
}

void UShiftModalOverlayWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const bool bBtnActive = IsVisible() && Btn_ModalConfirm && Btn_ModalConfirm->IsVisible() && Btn_ModalConfirm->GetIsEnabled();
	const bool bPressed = bBtnActive && Btn_ModalConfirm->IsPressed();
	const float TargetHover = (bBtnActive && Btn_ModalConfirm->IsHovered() && !bPressed) ? 1.0f : 0.0f;

	bool bDirty = false;
	if (bPressed != bLastConfirmPressed)
	{
		bLastConfirmPressed = bPressed;
		bDirty = true;
	}
	if (!FMath::IsNearlyEqual(ConfirmBtnHoverAlpha, TargetHover, 0.002f))
	{
		const float Speed = (TargetHover > ConfirmBtnHoverAlpha) ? 18.0f : 13.0f;
		ConfirmBtnHoverAlpha = FMath::FInterpTo(ConfirmBtnHoverAlpha, TargetHover, InDeltaTime, Speed);
		if (FMath::Abs(ConfirmBtnHoverAlpha - TargetHover) < 0.004f)
		{
			ConfirmBtnHoverAlpha = TargetHover;
		}
		bDirty = true;
	}

	if (bDirty)
	{
		UpdateConfirmHoverVisuals();
	}
}

void UShiftModalOverlayWidget::InitPanel(const UShiftUIThemeDataAsset* InTheme)
{
	ThemeAsset = InTheme;
	ApplyStaticChromeAndTypography();
}

void UShiftModalOverlayWidget::RefreshFromSubsystem(const UShiftGameSubsystem* Subsystem)
{
	if (!Subsystem)
	{
		return;
	}

	ApplyStaticChromeAndTypography();

	const FShiftModalData& Modal = Subsystem->GetModalData();
	const bool bDangerModal = (
		Modal.ModalType == EShiftModalType::GameOver_Dismissal ||
		Modal.ModalType == EShiftModalType::GameOver_Overwork ||
		Modal.ModalType == EShiftModalType::ColleagueBoom);

	// 1. 单层 9-Slice 弹窗主体外壳
	if (Border_ModalFrame)
	{
		UTexture2D* ModalFrameTex = nullptr;
		if (ThemeAsset)
		{
			ModalFrameTex = (bDangerModal && ThemeAsset->UI_DialogFrame_Dark)
				? ThemeAsset->UI_DialogFrame_Dark.Get()
				: ThemeAsset->UI_DialogFrame.Get();
		}
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_ModalFrame,
			ModalFrameTex,
			ShiftSliceMargins::DialogFrame,
			ShiftPixelStyle::PanelBg(),
			FLinearColor::White,
			1.0f);
		Border_ModalFrame->SetPadding(FMargin(22.0f, 18.0f, 24.0f, 20.0f));
	}

	// 2. 顶部职场通告横幅（常规钢蓝 / 警示绯红）
	if (Border_ModalHeader)
	{
		UTexture2D* HeaderTex = ThemeAsset
			? (bDangerModal ? ThemeAsset->UI_ModalHeader_Danger.Get() : ThemeAsset->UI_ModalHeader.Get())
			: nullptr;
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_ModalHeader,
			HeaderTex,
			ShiftSliceMargins::ModalHeader,
			bDangerModal ? ShiftPixelStyle::TargetedBadgeBg() : ShiftPixelStyle::PanelMid(),
			FLinearColor::White,
			1.0f);
		Border_ModalHeader->SetPadding(FMargin(24.0f, 10.0f, 24.0f, 12.0f));
	}

	// 3. 标题文案与语义配色
	if (Txt_ModalTitle)
	{
		Txt_ModalTitle->SetText(FText::FromString(
			ShiftPixelWidgetUtils::SanitizePixelString(Modal.Title.ToString())));

		FLinearColor ModalTitleColor = ShiftPixelStyle::BrassHighlight();
		if (Modal.ModalType == EShiftModalType::GameOver_Dismissal ||
			Modal.ModalType == EShiftModalType::GameOver_Overwork)
		{
			ModalTitleColor = ShiftPixelStyle::PureWhite();
		}
		else if (Modal.ModalType == EShiftModalType::ColleagueBoom)
		{
			ModalTitleColor = ShiftPixelStyle::BrassHighlight();
		}
		else if (Modal.ModalType == EShiftModalType::Victory)
		{
			ModalTitleColor = ShiftPixelStyle::Lime();
		}
		Txt_ModalTitle->SetColorAndOpacity(FSlateColor(ModalTitleColor));
	}

	// 4. 动态 128x128 角色立绘列
	RebuildModalSprites(Subsystem, Modal);

	// 5. 多段正文拼接
	if (Txt_ModalBody)
	{
		TArray<FString> Lines;
		Lines.Reserve(Modal.BodyText.Num());
		for (const FText& Line : Modal.BodyText)
		{
			Lines.Add(ShiftPixelWidgetUtils::SanitizePixelString(Line.ToString()));
		}
		Txt_ModalBody->SetText(FText::FromString(FString::Join(Lines, TEXT("\n\n"))));
		Txt_ModalBody->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PaperCream()));
	}

	// 6. 底部黄铜确认键文案（清洗前导 '>' 符号）
	if (Txt_ModalFooter)
	{
		FString FooterClean = ShiftPixelWidgetUtils::SanitizePixelString(Modal.FooterPrompt.ToString());
		FooterClean.TrimStartAndEndInline();
		while (FooterClean.StartsWith(TEXT(">")))
		{
			FooterClean.RightChopInline(1, EAllowShrinking::No);
			FooterClean.TrimStartInline();
		}
		const FString FooterText = FooterClean.IsEmpty()
			? FString(TEXT("按 SHIFT 或点击继续"))
			: FooterClean;
		Txt_ModalFooter->SetText(FText::FromString(FooterText));
		Txt_ModalFooter->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::InkDark()));
		Txt_ModalFooter->SetJustification(ETextJustify::Center);
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_ModalFooter,
			ThemeAsset ? ThemeAsset->PixelFontAsset.Get() : nullptr,
			ShiftPixelStyle::FontSizeSM,
			FVector2D::ZeroVector);
	}

	ConfirmBtnHoverAlpha = 0.0f;
	bLastConfirmPressed = false;
	UpdateConfirmHoverVisuals();

	BP_OnModalOpened(Modal.ModalType, bDangerModal);
}

void UShiftModalOverlayWidget::OnModalConfirmClicked()
{
	if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		Subsystem->ConfirmModal();
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

UShiftGameSubsystem* UShiftModalOverlayWidget::GetShiftSubsystem() const
{
	if (UGameInstance* GI = GetGameInstance())
	{
		return GI->GetSubsystem<UShiftGameSubsystem>();
	}
	return nullptr;
}

void UShiftModalOverlayWidget::ApplyStaticChromeAndTypography()
{
	using namespace ShiftModalOverlayInternal;

	const UObject* FontAsset = ThemeAsset ? ThemeAsset->PixelFontAsset.Get() : nullptr;

	if (Size_ModalBox)
	{
		Size_ModalBox->SetWidthOverride(700.0f);
	}

	ShiftPixelWidgetUtils::ApplyBrassDivider(Border_ModalDivider, ThemeAsset.Get());

	if (Btn_ModalConfirm)
	{
		const FLinearColor ConfirmBase = ShiftPixelStyle::BrassGold();
		UTexture2D* ConfirmTex = ThemeAsset ? ThemeAsset->UI_BtnConfirm.Get() : nullptr;
		ShiftPixelWidgetUtils::ApplyNineSliceButton(
			Btn_ModalConfirm,
			ConfirmTex,
			ShiftSliceMargins::ConfirmBtn,
			ConfirmBase,
			ScaleRGBPreserveAlpha(ConfirmBase, 1.24f),
			ScaleRGBPreserveAlpha(ConfirmBase, 0.80f),
			1.0f);
		if (ConfirmTex)
		{
			ShiftPixelWidgetUtils::OverrideButtonStateTints(
				Btn_ModalConfirm,
				FLinearColor::White,
				FLinearColor(1.38f, 1.62f, 2.20f, 1.0f),
				FLinearColor(0.76f, 0.70f, 0.64f, 1.0f));
		}
		Btn_ModalConfirm->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		ShiftPixelWidgetUtils::SetButtonContentPadding(Btn_ModalConfirm, FMargin(30.0f, 10.0f, 30.0f, 16.0f), 2.0f);
		if (UButtonSlot* ConfirmSlot = Cast<UButtonSlot>(Btn_ModalConfirm->GetContentSlot()))
		{
			ConfirmSlot->SetPadding(FMargin(0.0f));
			ConfirmSlot->SetHorizontalAlignment(HAlign_Center);
			ConfirmSlot->SetVerticalAlignment(VAlign_Center);
		}
	}

	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_ModalTitle, FontAsset, ShiftPixelStyle::FontSizeLG, FVector2D(2.0f, 2.0f));
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_ModalBody, FontAsset, ShiftPixelStyle::FontSizeSM, FVector2D(1.0f, 1.0f));
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_ModalFooter, FontAsset, ShiftPixelStyle::FontSizeSM, FVector2D::ZeroVector);

	if (Txt_ModalBody)
	{
		Txt_ModalBody->SetLineHeightPercentage(1.30f);
	}
	if (Txt_ModalFooter)
	{
		Txt_ModalFooter->SetJustification(ETextJustify::Center);
	}
}

void UShiftModalOverlayWidget::UpdateConfirmHoverVisuals()
{
	if (!Btn_ModalConfirm)
	{
		return;
	}
	if (bLastConfirmPressed)
	{
		Btn_ModalConfirm->SetRenderTranslation(FVector2D(0.0, 2.0));
		Btn_ModalConfirm->SetRenderScale(FVector2D(0.97, 0.97));
	}
	else
	{
		const float Scale = FMath::Lerp(1.0f, 1.06f, ConfirmBtnHoverAlpha);
		Btn_ModalConfirm->SetRenderTranslation(FVector2D(0.0, -4.0 * ConfirmBtnHoverAlpha));
		Btn_ModalConfirm->SetRenderScale(FVector2D(Scale, Scale));
	}
}

void UShiftModalOverlayWidget::RebuildModalSprites(
	const UShiftGameSubsystem* Subsystem,
	const FShiftModalData& Modal)
{
	if (!Box_ModalSprites || !WidgetTree)
	{
		return;
	}

	ShiftPixelWidgetUtils::ClearDynamicBoxChildren(WidgetTree, Box_ModalSprites);

	if (!ThemeAsset)
	{
		Box_ModalSprites->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	const FLinearColor GraySpriteTint(0.42f, 0.44f, 0.48f, 0.72f);

	auto AppendModalSprite = [this](
		UTexture2D* SpriteTex,
		UTexture2D* PortraitBoxTex,
		const FLinearColor& FallbackBoxColor,
		const FLinearColor& Tint = FLinearColor::White)
	{
		if (!SpriteTex)
		{
			return;
		}

		UBorder* PortraitFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		USizeBox* SpriteSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		UImage* SpriteImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		if (!PortraitFrame || !SpriteSizeBox || !SpriteImage)
		{
			return;
		}

		// 弹窗立绘严格采用 2x 整数倍率 128x128（4 角色并排总宽 <= 640px，完美容纳于 700px 弹窗内）
		const FVector2D ModalMugshotSize(128.0f, 128.0f);
		SpriteSizeBox->SetWidthOverride(128.0f);
		SpriteSizeBox->SetHeightOverride(128.0f);
		ShiftPixelWidgetUtils::ApplyCrispImage(SpriteImage, SpriteTex, ModalMugshotSize, Tint);
		SpriteSizeBox->SetContent(SpriteImage);

		UTexture2D* EffectiveFrameTex = PortraitBoxTex
			? PortraitBoxTex
			: ThemeAsset->UI_PortraitBox_Normal.Get();
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			PortraitFrame,
			EffectiveFrameTex,
			ShiftSliceMargins::PortraitBox,
			FallbackBoxColor,
			FLinearColor::White,
			1.0f);
		PortraitFrame->SetPadding(FMargin(6.0f));
		PortraitFrame->SetContent(SpriteSizeBox);

		if (UHorizontalBoxSlot* HSlot = Box_ModalSprites->AddChildToHorizontalBox(PortraitFrame))
		{
			HSlot->SetPadding(FMargin(8.0f, 0.0f));
			HSlot->SetHorizontalAlignment(HAlign_Center);
			HSlot->SetVerticalAlignment(VAlign_Center);
		}
	};

	auto GetColleagueTint = [Subsystem, &GraySpriteTint](EShiftColleagueId ColId) -> FLinearColor
	{
		if (Subsystem && Subsystem->GetColleagueState(ColId).bIsLeaves)
		{
			return GraySpriteTint;
		}
		return FLinearColor::White;
	};

	UTexture2D* PortraitNormal = ThemeAsset->UI_PortraitBox_Normal.Get();
	UTexture2D* PortraitDark   = ThemeAsset->UI_PortraitBox_Dark.Get();
	UTexture2D* PortraitBoss   = ThemeAsset->UI_PortraitBox_Boss.Get();

	switch (Modal.ModalType)
	{
	case EShiftModalType::GameIntro:
		AppendModalSprite(ThemeAsset->Spr_Me.Get(), PortraitNormal, ShiftPixelStyle::SlotDarkBg());
		AppendModalSprite(ThemeAsset->Spr_MeDark.Get(), PortraitDark, ShiftPixelStyle::CardBackBg());
		AppendModalSprite(ThemeAsset->Spr_Boss.Get(), PortraitBoss, ShiftPixelStyle::TargetedBadgeBg());
		break;

	case EShiftModalType::ColleagueBoom:
	{
		const FString TitleStr = Modal.Title.ToString();
		bool bMatchedSingle = false;
		if (TitleStr.Contains(TEXT("小李")))
		{
			AppendModalSprite(ThemeAsset->Spr_Li.Get(), PortraitBoss, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Li));
			bMatchedSingle = true;
		}
		else if (TitleStr.Contains(TEXT("老张")))
		{
			AppendModalSprite(ThemeAsset->Spr_Zhang.Get(), PortraitBoss, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Zhang));
			bMatchedSingle = true;
		}
		else if (TitleStr.Contains(TEXT("陈哥")) || TitleStr.Contains(TEXT("王哥")))
		{
			AppendModalSprite(ThemeAsset->Spr_Chen.Get(), PortraitBoss, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Chen));
			bMatchedSingle = true;
		}

		if (!bMatchedSingle)
		{
			AppendModalSprite(ThemeAsset->Spr_Li.Get(), PortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Li));
			AppendModalSprite(ThemeAsset->Spr_Zhang.Get(), PortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Zhang));
			AppendModalSprite(ThemeAsset->Spr_Chen.Get(), PortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Chen));
		}
		break;
	}

	case EShiftModalType::GameOver_Overwork:
	case EShiftModalType::GameOver_Dismissal:
		AppendModalSprite(ThemeAsset->Spr_Me.Get(), PortraitNormal, ShiftPixelStyle::SlotDarkBg(), GraySpriteTint);
		AppendModalSprite(ThemeAsset->Spr_Boss.Get(), PortraitBoss, ShiftPixelStyle::TargetedBadgeBg());
		break;

	case EShiftModalType::Victory:
	case EShiftModalType::DaySummary:
		AppendModalSprite(ThemeAsset->Spr_Me.Get(), PortraitNormal, ShiftPixelStyle::SlotDarkBg());
		AppendModalSprite(ThemeAsset->Spr_Li.Get(), PortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Li));
		AppendModalSprite(ThemeAsset->Spr_Zhang.Get(), PortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Zhang));
		AppendModalSprite(ThemeAsset->Spr_Chen.Get(), PortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Chen));
		break;

	default:
		break;
	}

	Box_ModalSprites->SetVisibility(Box_ModalSprites->GetChildrenCount() > 0
		? ESlateVisibility::SelfHitTestInvisible
		: ESlateVisibility::Collapsed);
}
