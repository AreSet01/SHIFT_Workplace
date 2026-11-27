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
#include "Components/PanelWidget.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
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
	if (Btn_ReturnToTitle)
	{
		Btn_ReturnToTitle->OnClicked.RemoveDynamic(this, &UShiftModalOverlayWidget::OnReturnToTitleClicked);
	}

	Super::NativeDestruct();
}

void UShiftModalOverlayWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const bool bBtnActive = IsVisible() && Btn_ModalConfirm && Btn_ModalConfirm->IsVisible() && Btn_ModalConfirm->GetIsEnabled();
	ShiftPixelWidgetUtils::TrackButtonHoverSFX(this, ThemeAsset.Get(), Btn_ModalConfirm, bBtnActive, 1.06f);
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

	const bool bRetActive = IsVisible() && Btn_ReturnToTitle && Btn_ReturnToTitle->IsVisible() && Btn_ReturnToTitle->GetIsEnabled();
	ShiftPixelWidgetUtils::TrackButtonHoverSFX(this, ThemeAsset.Get(), Btn_ReturnToTitle, bRetActive, 0.92f);
	const bool bRetPressed = bRetActive && Btn_ReturnToTitle->IsPressed();
	const float TargetRetHover = (bRetActive && Btn_ReturnToTitle->IsHovered() && !bRetPressed) ? 1.0f : 0.0f;
	if (bRetPressed != bLastReturnPressed)
	{
		bLastReturnPressed = bRetPressed;
		bDirty = true;
	}
	if (!FMath::IsNearlyEqual(ReturnBtnHoverAlpha, TargetRetHover, 0.002f))
	{
		const float Speed = (TargetRetHover > ReturnBtnHoverAlpha) ? 18.0f : 13.0f;
		ReturnBtnHoverAlpha = FMath::FInterpTo(ReturnBtnHoverAlpha, TargetRetHover, InDeltaTime, Speed);
		if (FMath::Abs(ReturnBtnHoverAlpha - TargetRetHover) < 0.004f)
		{
			ReturnBtnHoverAlpha = TargetRetHover;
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
		Border_ModalFrame->SetPadding(FMargin(28.0f, 24.0f, 28.0f, 26.0f));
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
		Border_ModalHeader->SetPadding(FMargin(26.0f, 12.0f, 26.0f, 14.0f));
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

	// 6. 底部黄铜确认键文案（先同步文案再重挂结局双按钮行，杜绝重挂时旧文本被冻结在重建后的 Slate 缓存中）
	const bool bIsEndingModal = (
		Modal.ModalType == EShiftModalType::Victory ||
		Modal.ModalType == EShiftModalType::GameOver_Dismissal ||
		Modal.ModalType == EShiftModalType::GameOver_Overwork);

	if (Txt_ModalFooter)
	{
		FString FooterClean = ShiftPixelWidgetUtils::SanitizePixelString(Modal.FooterPrompt.ToString());
		FooterClean.TrimStartAndEndInline();
		while (FooterClean.StartsWith(TEXT(">")))
		{
			FooterClean.RightChopInline(1, EAllowShrinking::No);
			FooterClean.TrimStartInline();
		}
		const FString FooterText = bIsEndingModal
			? FString(TEXT("再卷一周 [SHIFT]"))
			: (FooterClean.IsEmpty() ? FString(TEXT("按 SHIFT 或点击继续")) : FooterClean);
		Txt_ModalFooter->SetText(FText::FromString(FooterText));
		Txt_ModalFooter->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::InkDark()));
		Txt_ModalFooter->SetJustification(ETextJustify::Center);
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_ModalFooter,
			ThemeAsset ? ThemeAsset->PixelFontAsset.Get() : nullptr,
			ShiftPixelStyle::FontSizeSM,
			FVector2D::ZeroVector);
	}

	if (bIsEndingModal)
	{
		EnsureEndingReturnButtonCreated();
	}
	if (Btn_ReturnToTitle)
	{
		Btn_ReturnToTitle->SetVisibility(bIsEndingModal ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}

	ConfirmBtnHoverAlpha = 0.0f;
	bLastConfirmPressed = false;
	ReturnBtnHoverAlpha = 0.0f;
	bLastReturnPressed = false;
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

void UShiftModalOverlayWidget::OnReturnToTitleClicked()
{
	ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Cancel, 0.90f, 0.94f);
	if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		Subsystem->EnterTitleScreen();
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftModalOverlayWidget::EnsureEndingReturnButtonCreated()
{
	using namespace ShiftModalOverlayInternal;

	if (Btn_ReturnToTitle || !Btn_ModalConfirm || !WidgetTree)
	{
		return;
	}

	UPanelWidget* OrigParent = Btn_ModalConfirm->GetParent();
	if (!OrigParent)
	{
		return;
	}

	Btn_ReturnToTitle = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("Btn_ModalReturnToTitle"));
	Txt_ReturnToTitleLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_ModalReturnToTitle"));
	if (!Btn_ReturnToTitle || !Txt_ReturnToTitleLabel)
	{
		return;
	}

	Txt_ReturnToTitleLabel->SetText(FText::FromString(TEXT("返回大厅")));
	Txt_ReturnToTitleLabel->SetJustification(ETextJustify::Center);
	Txt_ReturnToTitleLabel->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PaperCream()));
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(
		Txt_ReturnToTitleLabel,
		ThemeAsset ? ThemeAsset->PixelFontAsset.Get() : nullptr,
		ShiftPixelStyle::FontSizeSM,
		FVector2D(1.0f, 1.0f));

	Btn_ReturnToTitle->SetContent(Txt_ReturnToTitleLabel);
	Btn_ReturnToTitle->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	Btn_ReturnToTitle->OnClicked.AddUniqueDynamic(this, &UShiftModalOverlayWidget::OnReturnToTitleClicked);

	const FLinearColor SteelBase = ShiftPixelStyle::PanelMid();
	UTexture2D* SteelTex = ThemeAsset ? ThemeAsset->UI_ChoiceKeep.Get() : nullptr;
	ShiftPixelWidgetUtils::ApplyNineSliceButton(
		Btn_ReturnToTitle,
		SteelTex,
		ShiftSliceMargins::ChoiceBtn,
		SteelBase,
		ScaleRGBPreserveAlpha(SteelBase, 1.25f),
		ScaleRGBPreserveAlpha(SteelBase, 0.80f),
		1.0f);
	// 与左侧 UI_BtnConfirm（11.5/15.5）视觉重心水平对齐
	ShiftPixelWidgetUtils::SetButtonContentPadding(Btn_ReturnToTitle, FMargin(26.0f, 12.0f, 26.0f, 15.0f), 2.0f);
	if (UButtonSlot* RetSlot = Cast<UButtonSlot>(Btn_ReturnToTitle->GetContentSlot()))
	{
		RetSlot->SetPadding(FMargin(0.0f));
		RetSlot->SetHorizontalAlignment(HAlign_Center);
		RetSlot->SetVerticalAlignment(VAlign_Center);
	}

	if (UHorizontalBox* ExistingHBox = Cast<UHorizontalBox>(OrigParent))
	{
		if (UHorizontalBoxSlot* HSlot = ExistingHBox->AddChildToHorizontalBox(Btn_ReturnToTitle))
		{
			HSlot->SetPadding(FMargin(16.0f, 0.0f, 0.0f, 0.0f));
			HSlot->SetHorizontalAlignment(HAlign_Center);
			HSlot->SetVerticalAlignment(VAlign_Center);
		}
		return;
	}

	if (UVerticalBox* ParentVBox = Cast<UVerticalBox>(OrigParent))
	{
		Box_EndingActionRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HBox_ModalEndingActions"));
		if (!Box_EndingActionRow)
		{
			return;
		}

		// 不保留旧 Slate 缓存（避免 RemoveFromParent 清空子控件 MyTextBlock 后复用僵尸 SButton 导致按钮文案永久冻结）
		const int32 ConfirmIdx = ParentVBox->GetChildIndex(Btn_ModalConfirm);
		FMargin ConfirmOrigPad(0.0f, 16.0f, 0.0f, 0.0f);
		if (UVerticalBoxSlot* OldVSlot = Cast<UVerticalBoxSlot>(Btn_ModalConfirm->Slot))
		{
			ConfirmOrigPad = OldVSlot->GetPadding();
			ConfirmOrigPad.Top = FMath::Max(ConfirmOrigPad.Top, 16.0f);
		}

		TArray<UWidget*> TrailingSiblings;
		if (ConfirmIdx != INDEX_NONE)
		{
			for (int32 i = ConfirmIdx + 1; i < ParentVBox->GetChildrenCount(); ++i)
			{
				if (UWidget* Sib = ParentVBox->GetChildAt(i))
				{
					TrailingSiblings.Add(Sib);
				}
			}
		}

		for (UWidget* Sib : TrailingSiblings)
		{
			Sib->RemoveFromParent();
		}
		Btn_ModalConfirm->RemoveFromParent();

		if (UHorizontalBoxSlot* S1 = Box_EndingActionRow->AddChildToHorizontalBox(Btn_ModalConfirm))
		{
			S1->SetHorizontalAlignment(HAlign_Center);
			S1->SetVerticalAlignment(VAlign_Center);
		}
		if (UHorizontalBoxSlot* S2 = Box_EndingActionRow->AddChildToHorizontalBox(Btn_ReturnToTitle))
		{
			S2->SetPadding(FMargin(18.0f, 0.0f, 0.0f, 0.0f));
			S2->SetHorizontalAlignment(HAlign_Center);
			S2->SetVerticalAlignment(VAlign_Center);
		}

		if (UVerticalBoxSlot* RowVSlot = ParentVBox->AddChildToVerticalBox(Box_EndingActionRow))
		{
			RowVSlot->SetHorizontalAlignment(HAlign_Center);
			RowVSlot->SetPadding(ConfirmOrigPad);
		}
		for (UWidget* Sib : TrailingSiblings)
		{
			ParentVBox->AddChildToVerticalBox(Sib);
		}
	}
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
		Size_ModalBox->SetWidthOverride(720.0f);
	}

	ShiftPixelWidgetUtils::ApplyBrassDivider(Border_ModalDivider, ThemeAsset.Get());
	if (Border_ModalDivider)
	{
		if (USizeBox* DivSize = Cast<USizeBox>(Border_ModalDivider->GetParent()))
		{
			DivSize->SetHeightOverride(12.0f);
		}
		if (UVerticalBoxSlot* BodySlot = Txt_ModalBody ? Cast<UVerticalBoxSlot>(Txt_ModalBody->Slot) : nullptr)
		{
			FMargin P = BodySlot->GetPadding();
			P.Top = FMath::Max(P.Top, 10.0f);
			P.Bottom = FMath::Max(P.Bottom, 16.0f);
			BodySlot->SetPadding(P);
		}
	}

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
		ShiftPixelWidgetUtils::SetButtonContentPadding(Btn_ModalConfirm, FMargin(30.0f, 11.5f, 30.0f, 15.5f), 2.0f);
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
	if (Btn_ModalConfirm)
	{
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

	if (Btn_ReturnToTitle && Btn_ReturnToTitle->IsVisible())
	{
		if (bLastReturnPressed)
		{
			Btn_ReturnToTitle->SetRenderTranslation(FVector2D(0.0, 2.0));
			Btn_ReturnToTitle->SetRenderScale(FVector2D(0.97, 0.97));
		}
		else
		{
			const float Scale = FMath::Lerp(1.0f, 1.05f, ReturnBtnHoverAlpha);
			Btn_ReturnToTitle->SetRenderTranslation(FVector2D(0.0, -3.5 * ReturnBtnHoverAlpha));
			Btn_ReturnToTitle->SetRenderScale(FVector2D(Scale, Scale));
		}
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
		PortraitFrame->SetPadding(FMargin(8.0f, 8.0f, 8.0f, 4.0f));
		PortraitFrame->SetClipping(EWidgetClipping::ClipToBounds);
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

	auto GetColleagueSprite = [this, Subsystem](EShiftColleagueId ColId, bool bForceHigh = false) -> UTexture2D*
	{
		bool bHigh = bForceHigh;
		if (!bHigh && Subsystem)
		{
			const FShiftColleagueRunTime ColState = Subsystem->GetColleagueState(ColId);
			bHigh = UShiftUIThemeDataAsset::IsColleagueHighBlame(ColState.CurrentBlame, ColState.bIsLeaves);
		}
		return ThemeAsset->GetColleagueAvatar(ColId, bHigh);
	};

	const bool bPlayerHighBlame = Subsystem && UShiftUIThemeDataAsset::IsPlayerHighBlame(Subsystem->GetBlame());
	UTexture2D* BossAngryTex = ThemeAsset->Spr_Boss_Angry ? ThemeAsset->Spr_Boss_Angry.Get() : ThemeAsset->Spr_Boss.Get();
	UTexture2D* HRAngryTex   = ThemeAsset->Spr_HR_Angry   ? ThemeAsset->Spr_HR_Angry.Get()   : ThemeAsset->Spr_HR.Get();

	UTexture2D* PortraitNormal = ThemeAsset->UI_PortraitBox_Normal.Get();
	UTexture2D* PortraitDark   = ThemeAsset->UI_PortraitBox_Dark.Get();
	UTexture2D* PortraitBoss   = ThemeAsset->UI_PortraitBox_Boss.Get();

	switch (Modal.ModalType)
	{
	case EShiftModalType::GameIntro:
		AppendModalSprite(ThemeAsset->GetPlayerAvatar(false, false), PortraitNormal, ShiftPixelStyle::SlotDarkBg());
		AppendModalSprite(ThemeAsset->GetPlayerAvatar(true, false), PortraitDark, ShiftPixelStyle::CardBackBg());
		AppendModalSprite(ThemeAsset->Spr_Boss.Get(), PortraitBoss, ShiftPixelStyle::TargetedBadgeBg());
		break;

	case EShiftModalType::ColleagueBoom:
	{
		const FString TitleStr = Modal.Title.ToString();
		bool bMatchedSingle = false;
		if (TitleStr.Contains(TEXT("小李")))
		{
			AppendModalSprite(GetColleagueSprite(EShiftColleagueId::Li, true), PortraitBoss, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Li));
			bMatchedSingle = true;
		}
		else if (TitleStr.Contains(TEXT("老张")))
		{
			AppendModalSprite(GetColleagueSprite(EShiftColleagueId::Zhang, true), PortraitBoss, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Zhang));
			bMatchedSingle = true;
		}
		else if (TitleStr.Contains(TEXT("陈哥")) || TitleStr.Contains(TEXT("王哥")))
		{
			AppendModalSprite(GetColleagueSprite(EShiftColleagueId::Chen, true), PortraitBoss, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Chen));
			bMatchedSingle = true;
		}

		if (!bMatchedSingle)
		{
			AppendModalSprite(GetColleagueSprite(EShiftColleagueId::Li), PortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Li));
			AppendModalSprite(GetColleagueSprite(EShiftColleagueId::Zhang), PortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Zhang));
			AppendModalSprite(GetColleagueSprite(EShiftColleagueId::Chen), PortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Chen));
		}
		break;
	}

	case EShiftModalType::GameOver_Overwork:
		AppendModalSprite(ThemeAsset->GetPlayerAvatar(false, true), PortraitNormal, ShiftPixelStyle::SlotDarkBg(), GraySpriteTint);
		AppendModalSprite(BossAngryTex, PortraitBoss, ShiftPixelStyle::TargetedBadgeBg());
		break;

	case EShiftModalType::GameOver_Dismissal:
		AppendModalSprite(ThemeAsset->GetPlayerAvatar(false, true), PortraitNormal, ShiftPixelStyle::SlotDarkBg(), GraySpriteTint);
		AppendModalSprite(BossAngryTex, PortraitBoss, ShiftPixelStyle::TargetedBadgeBg());
		AppendModalSprite(HRAngryTex, PortraitBoss, ShiftPixelStyle::TargetedBadgeBg());
		break;

	case EShiftModalType::Victory:
	case EShiftModalType::DaySummary:
		AppendModalSprite(ThemeAsset->GetPlayerAvatar(false, bPlayerHighBlame), PortraitNormal, ShiftPixelStyle::SlotDarkBg());
		AppendModalSprite(GetColleagueSprite(EShiftColleagueId::Li), PortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Li));
		AppendModalSprite(GetColleagueSprite(EShiftColleagueId::Zhang), PortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Zhang));
		AppendModalSprite(GetColleagueSprite(EShiftColleagueId::Chen), PortraitNormal, ShiftPixelStyle::SlotDarkBg(), GetColleagueTint(EShiftColleagueId::Chen));
		break;

	default:
		break;
	}

	Box_ModalSprites->SetVisibility(Box_ModalSprites->GetChildrenCount() > 0
		? ESlateVisibility::SelfHitTestInvisible
		: ESlateVisibility::Collapsed);
}
