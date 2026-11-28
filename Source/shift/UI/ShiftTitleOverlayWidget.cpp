#include "UI/ShiftTitleOverlayWidget.h"
#include "UI/ShiftPixelStyle.h"
#include "UI/ShiftPixelWidgetUtils.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
#include "Core/ShiftLocalization.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Font.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Framework/Text/TextLayout.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateColor.h"
#include "UObject/StrongObjectPtr.h"

namespace ShiftTitleOverlayInternal
{
	static FLinearColor MakeHexAlpha(const TCHAR* Hex, float Alpha)
	{
		FLinearColor Col = ShiftPixelStyle::FromHex(Hex);
		Col.A = Alpha;
		return Col;
	}

	static FLinearColor ScaleRGB(const FLinearColor& Col, float Factor)
	{
		return FLinearColor(Col.R * Factor, Col.G * Factor, Col.B * Factor, Col.A);
	}

	/** 生成 1x64 平滑纵向 Alpha 渐隐贴图（边缘 100% -> 内侧 0%，彻底消除硬边分层色带） */
	static UTexture2D* GetOrCreateVerticalFadeTexture(bool bTopToBottom)
	{
		static TStrongObjectPtr<UTexture2D> CachedTopFade;
		static TStrongObjectPtr<UTexture2D> CachedBottomFade;
		TStrongObjectPtr<UTexture2D>& Slot = bTopToBottom ? CachedTopFade : CachedBottomFade;
		if (Slot.IsValid())
		{
			return Slot.Get();
		}

		constexpr int32 Height = 64;
		UTexture2D* Tex = UTexture2D::CreateTransient(1, Height, PF_B8G8R8A8);
		if (!Tex)
		{
			return nullptr;
		}
		Tex->SRGB = false;
		Tex->Filter = TF_Bilinear;
		Tex->AddressX = TA_Clamp;
		Tex->AddressY = TA_Clamp;
#if WITH_EDITORONLY_DATA
		Tex->MipGenSettings = TMGS_NoMipmaps;
#endif

		if (FTexturePlatformData* PlatformData = Tex->GetPlatformData())
		{
			if (PlatformData->Mips.Num() > 0)
			{
				void* MipData = PlatformData->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
				if (MipData)
				{
					uint8* Pixels = static_cast<uint8*>(MipData);
					for (int32 Y = 0; Y < Height; ++Y)
					{
						const float NormY = static_cast<float>(Y) / static_cast<float>(Height - 1);
						const float DistFromEdge = bTopToBottom ? NormY : (1.0f - NormY);
						// 平滑余弦 + 幂次柔和衰减，内侧完全归零无肉眼接缝
						const float SmoothFalloff = FMath::Pow(FMath::Clamp(1.0f - DistFromEdge, 0.0f, 1.0f), 1.85f);
						const uint8 AlphaByte = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(SmoothFalloff * 255.0f), 0, 255));
						const int32 Offset = Y * 4;
						Pixels[Offset + 0] = 255; // B
						Pixels[Offset + 1] = 255; // G
						Pixels[Offset + 2] = 255; // R
						Pixels[Offset + 3] = AlphaByte; // A
					}
					PlatformData->Mips[0].BulkData.Unlock();
				}
			}
		}
		Tex->UpdateResource();
		Slot.Reset(Tex);
		return Tex;
	}

	static void ApplySolidPanel(UBorder* Border, const FLinearColor& FillColor, const FLinearColor& OutlineColor, float OutlineWidth)
	{
		if (!Border) { return; }
		FSlateBrush Brush;
		Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
		Brush.TintColor = FSlateColor(FillColor);
		Brush.OutlineSettings.CornerRadii = FVector4(0.0f, 0.0f, 0.0f, 0.0f);
		Brush.OutlineSettings.Color = FSlateColor(OutlineColor);
		Brush.OutlineSettings.Width = OutlineWidth;
		Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		Brush.OutlineSettings.bUseBrushTransparency = (FillColor.A < 0.99f || OutlineColor.A < 0.99f);
		Border->SetBrush(Brush);
		Border->SetBrushColor(FLinearColor::White);
	}
}

TSharedRef<SWidget> UShiftTitleOverlayWidget::RebuildWidget()
{
	EnsureWidgetTreeBuilt();
	return Super::RebuildWidget();
}

void UShiftTitleOverlayWidget::NativeConstruct()
{
	Super::NativeConstruct();
	EnsureWidgetTreeBuilt();

	if (Btn_StartGame)      { Btn_StartGame->OnClicked.AddUniqueDynamic(this, &UShiftTitleOverlayWidget::OnStartClicked); }
	if (Btn_Manual)         { Btn_Manual->OnClicked.AddUniqueDynamic(this, &UShiftTitleOverlayWidget::OnManualClicked); }
	if (Btn_Settings)       { Btn_Settings->OnClicked.AddUniqueDynamic(this, &UShiftTitleOverlayWidget::OnSettingsClicked); }
	if (Btn_Quit)           { Btn_Quit->OnClicked.AddUniqueDynamic(this, &UShiftTitleOverlayWidget::OnQuitClicked); }
	if (Btn_ShiftKeycap)    { Btn_ShiftKeycap->OnClicked.AddUniqueDynamic(this, &UShiftTitleOverlayWidget::OnShiftKeycapClicked); }
	if (Btn_LanguageToggle) { Btn_LanguageToggle->OnClicked.AddUniqueDynamic(this, &UShiftTitleOverlayWidget::OnLanguageToggleClicked); }

	ApplyDualModeVisuals(bLastRenderedDarkMode);
}

void UShiftTitleOverlayWidget::NativeDestruct()
{
	if (Btn_StartGame)      { Btn_StartGame->OnClicked.RemoveDynamic(this, &UShiftTitleOverlayWidget::OnStartClicked); }
	if (Btn_Manual)         { Btn_Manual->OnClicked.RemoveDynamic(this, &UShiftTitleOverlayWidget::OnManualClicked); }
	if (Btn_Settings)       { Btn_Settings->OnClicked.RemoveDynamic(this, &UShiftTitleOverlayWidget::OnSettingsClicked); }
	if (Btn_Quit)           { Btn_Quit->OnClicked.RemoveDynamic(this, &UShiftTitleOverlayWidget::OnQuitClicked); }
	if (Btn_ShiftKeycap)    { Btn_ShiftKeycap->OnClicked.RemoveDynamic(this, &UShiftTitleOverlayWidget::OnShiftKeycapClicked); }
	if (Btn_LanguageToggle) { Btn_LanguageToggle->OnClicked.RemoveDynamic(this, &UShiftTitleOverlayWidget::OnLanguageToggleClicked); }

	Super::NativeDestruct();
}

void UShiftTitleOverlayWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!IsVisible())
	{
		return;
	}

	IdleClock += InDeltaTime;

	// 1. Logo 切换弹跳 + 轻微待机呼吸漂浮
	UWidget* LogoTarget = (Img_TitleLogo && Img_TitleLogo->IsVisible())
		? static_cast<UWidget*>(Img_TitleLogo.Get())
		: static_cast<UWidget*>(Border_LogoFallbackBox.Get());
	if (LogoTarget)
	{
		const float IdleFloatY = FMath::Sin(IdleClock * 1.9f) * 3.0f;
		if (LogoPopDuration > 0.0f)
		{
			LogoPopElapsed += InDeltaTime;
			const float T = FMath::Clamp(LogoPopElapsed / LogoPopDuration, 0.0f, 1.0f);
			if (T >= 1.0f)
			{
				LogoPopDuration = 0.0f;
				LogoTarget->SetRenderScale(FVector2D(1.0, 1.0));
				LogoTarget->SetRenderTransformAngle(0.0f);
				LogoTarget->SetRenderTranslation(FVector2D(0.0, IdleFloatY));
			}
			else
			{
				const float Scale = (T < 0.45f)
					? FMath::Lerp(0.84f, 1.08f, FMath::InterpEaseOut(0.0f, 1.0f, T / 0.45f, 2.2f))
					: FMath::Lerp(1.08f, 1.0f, (T - 0.45f) / 0.55f);
				const float Tilt = bLogoPopDark
					? FMath::Sin(T * PI * 2.0f) * -2.6f * (1.0f - T)
					: FMath::Sin(T * PI) * 1.2f * (1.0f - T);
				LogoTarget->SetRenderScale(FVector2D(Scale, Scale));
				LogoTarget->SetRenderTransformAngle(Tilt);
				LogoTarget->SetRenderTranslation(FVector2D(0.0, IdleFloatY - 6.0f * FMath::Sin(T * PI)));
			}
		}
		else
		{
			LogoTarget->SetRenderTranslation(FVector2D(0.0, IdleFloatY));
		}
	}

	// 2. 按钮平滑悬停浮起与按压回弹反馈（同步驱动全按钮悬停微触感音效）
	for (FAnimButtonEntry& Entry : AnimatedButtons)
	{
		UButton* Btn = Entry.Button.Get();
		if (!Btn || !Btn->IsVisible()) { continue; }

		float HoverPitch = 1.0f;
		if (Btn == Btn_StartGame)           { HoverPitch = 1.06f; }
		else if (Btn == Btn_Quit)           { HoverPitch = 0.92f; }
		else if (Btn == Btn_ShiftKeycap)    { HoverPitch = 1.04f; }
		else if (Btn == Btn_LanguageToggle) { HoverPitch = 1.08f; }
		ShiftPixelWidgetUtils::TrackButtonHoverSFX(this, ThemeAsset.Get(), Btn, Btn->GetIsEnabled(), HoverPitch);

		const bool bPressed = Btn->IsPressed();
		const float TargetHover = (Btn->IsHovered() && !bPressed) ? 1.0f : 0.0f;
		bool bDirty = (bPressed != Entry.bLastPressed);
		Entry.bLastPressed = bPressed;

		if (!FMath::IsNearlyEqual(Entry.HoverAlpha, TargetHover, 0.002f))
		{
			const float Speed = (TargetHover > Entry.HoverAlpha) ? 18.0f : 13.0f;
			Entry.HoverAlpha = FMath::FInterpTo(Entry.HoverAlpha, TargetHover, InDeltaTime, Speed);
			if (FMath::Abs(Entry.HoverAlpha - TargetHover) < 0.004f)
			{
				Entry.HoverAlpha = TargetHover;
			}
			bDirty = true;
		}

		if (bDirty)
		{
			if (bPressed)
			{
				Btn->SetRenderTranslation(FVector2D(0.0, 2.0));
				Btn->SetRenderScale(FVector2D(0.97, 0.97));
			}
			else
			{
				const float S = FMath::Lerp(1.0f, 1.0f + Entry.ScaleBoost, Entry.HoverAlpha);
				Btn->SetRenderTranslation(FVector2D(0.0, -static_cast<double>(Entry.LiftPx * Entry.HoverAlpha)));
				Btn->SetRenderScale(FVector2D(S, S));
			}
		}
	}
}

void UShiftTitleOverlayWidget::InitPanel(const UShiftUIThemeDataAsset* InTheme)
{
	ThemeAsset = InTheme;
	EnsureWidgetTreeBuilt();
	ApplyDualModeVisuals(bLastRenderedDarkMode);
}

void UShiftTitleOverlayWidget::RefreshFromSubsystem(const UShiftGameSubsystem* Subsystem)
{
	EnsureWidgetTreeBuilt();
	if (!Subsystem)
	{
		return;
	}
	const bool bDarkNow = Subsystem->IsDarkFaceMode();
	const bool bModeFlipped = bHasRenderedMode && (bDarkNow != bLastRenderedDarkMode);
	bHasRenderedMode = true;
	bLastRenderedDarkMode = bDarkNow;

	ApplyDualModeVisuals(bDarkNow);
	if (bModeFlipped)
	{
		TriggerModeFlipPop(bDarkNow);
	}
}

void UShiftTitleOverlayWidget::TriggerModeFlipPop(bool bIsDarkMode)
{
	bLogoPopDark = bIsDarkMode;
	LogoPopElapsed = 0.0f;
	LogoPopDuration = 0.28f;
}

void UShiftTitleOverlayWidget::EnsureWidgetTreeBuilt()
{
	if (bTreeBuilt || !WidgetTree)
	{
		return;
	}
	bTreeBuilt = true;

	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Canvas_TitleRoot"));
	WidgetTree->RootWidget = RootCanvas;

	// 1. 顶部与底部极轻量暗影托底条（完全不遮挡中景 3D 办公室、白板与同事立牌）
	Border_TopVignette = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_TitleTopVignette"));
	if (Border_TopVignette)
	{
		Border_TopVignette->SetVisibility(ESlateVisibility::HitTestInvisible);
		if (UCanvasPanelSlot* TopSlot = RootCanvas->AddChildToCanvas(Border_TopVignette))
		{
			TopSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 0.0f));
			TopSlot->SetOffsets(FMargin(0.0f, 0.0f, 0.0f, 286.0f));
			TopSlot->SetZOrder(0);
		}
	}

	Border_BottomVignette = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_TitleBottomVignette"));
	if (Border_BottomVignette)
	{
		Border_BottomVignette->SetVisibility(ESlateVisibility::HitTestInvisible);
		if (UCanvasPanelSlot* BotSlot = RootCanvas->AddChildToCanvas(Border_BottomVignette))
		{
			BotSlot->SetAnchors(FAnchors(0.0f, 1.0f, 1.0f, 1.0f));
			BotSlot->SetAlignment(FVector2D(0.0f, 1.0f));
			BotSlot->SetOffsets(FMargin(0.0f, 0.0f, 0.0f, 340.0f));
			BotSlot->SetZOrder(0);
		}
	}

	// 2. 顶部居中：手绘 Aseprite 双面像素 Logo（严格 640x240 原生 2x 像素，缺贴图时自动降级为像素标题牌）
	UOverlay* LogoHolder = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Overlay_TitleLogo"));
	Img_TitleLogo = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Img_TitleLogo"));
	Border_LogoFallbackBox = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_LogoFallback"));
	UVerticalBox* FallbackVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Txt_LogoFallbackTitle = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_LogoFallbackTitle"));
	Txt_LogoFallbackSub = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_LogoFallbackSub"));

	if (LogoHolder && Img_TitleLogo && Border_LogoFallbackBox && FallbackVBox && Txt_LogoFallbackTitle && Txt_LogoFallbackSub)
	{
		Img_TitleLogo->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		if (UOverlaySlot* S = LogoHolder->AddChildToOverlay(Img_TitleLogo))
		{
			S->SetHorizontalAlignment(HAlign_Center);
			S->SetVerticalAlignment(VAlign_Center);
		}

		Txt_LogoFallbackTitle->SetJustification(ETextJustify::Center);
		Txt_LogoFallbackSub->SetJustification(ETextJustify::Center);
		if (UVerticalBoxSlot* S = FallbackVBox->AddChildToVerticalBox(Txt_LogoFallbackTitle))
		{
			S->SetHorizontalAlignment(HAlign_Center);
			S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));
		}
		if (UVerticalBoxSlot* S = FallbackVBox->AddChildToVerticalBox(Txt_LogoFallbackSub))
		{
			S->SetHorizontalAlignment(HAlign_Center);
		}
		Border_LogoFallbackBox->SetContent(FallbackVBox);
		Border_LogoFallbackBox->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		Border_LogoFallbackBox->SetVisibility(ESlateVisibility::Collapsed);
		if (UOverlaySlot* S = LogoHolder->AddChildToOverlay(Border_LogoFallbackBox))
		{
			S->SetHorizontalAlignment(HAlign_Center);
			S->SetVerticalAlignment(VAlign_Center);
		}

		if (UCanvasPanelSlot* LogoSlot = RootCanvas->AddChildToCanvas(LogoHolder))
		{
			LogoSlot->SetAnchors(FAnchors(0.5f, 0.0f, 0.5f, 0.0f));
			LogoSlot->SetAlignment(FVector2D(0.5f, 0.0f));
			LogoSlot->SetAutoSize(true);
			LogoSlot->SetPosition(FVector2D(0.0, 26.0));
			LogoSlot->SetZOrder(2);
		}
	}

	// 2B. Top-right crisp pixel language pill [EN | 中文]
	Btn_LanguageToggle = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("Btn_TitleLanguageToggle"));
	Txt_LanguageToggleLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_TitleLanguageToggleLabel"));
	if (Btn_LanguageToggle && Txt_LanguageToggleLabel)
	{
		Txt_LanguageToggleLabel->SetJustification(ETextJustify::Center);
		Btn_LanguageToggle->SetContent(Txt_LanguageToggleLabel);
		if (UCanvasPanelSlot* LangSlot = RootCanvas->AddChildToCanvas(Btn_LanguageToggle))
		{
			LangSlot->SetAnchors(FAnchors(1.0f, 0.0f, 1.0f, 0.0f));
			LangSlot->SetAlignment(FVector2D(1.0f, 0.0f));
			LangSlot->SetAutoSize(true);
			LangSlot->SetPosition(FVector2D(-28.0, 24.0));
			LangSlot->SetZOrder(5);
		}
	}

	// 3. 底部居中交互坞（保留中景 3D 白板与三位同事完全透出！）
	UVerticalBox* BottomDockVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VBox_TitleBottomDock"));
	if (BottomDockVBox)
	{
		if (UCanvasPanelSlot* DockSlot = RootCanvas->AddChildToCanvas(BottomDockVBox))
		{
			DockSlot->SetAnchors(FAnchors(0.5f, 1.0f, 0.5f, 1.0f));
			DockSlot->SetAlignment(FVector2D(0.5f, 1.0f));
			DockSlot->SetAutoSize(true);
			DockSlot->SetPosition(FVector2D(0.0, -18.0));
			DockSlot->SetZOrder(3);
		}

		// 3A. 变脸互动玩具条：主角像素头像 + 双面吐槽气泡 + 可点击机械 SHIFT 键帽
		Border_ShiftStrip = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_TitleShiftStrip"));
		UHorizontalBox* ShiftStripRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		Border_AvatarFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_TitleAvatarFrame"));
		USizeBox* AvatarSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Img_ProtagonistAvatar = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Img_TitleAvatar"));
		Border_SpeechTag = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_TitleMoodTag"));
		Txt_ProtagonistMood = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_TitleMood"));
		Btn_ShiftKeycap = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("Btn_TitleShiftKeycap"));
		Txt_ShiftKeycapLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_TitleShiftKeycapLabel"));

		if (Border_ShiftStrip && ShiftStripRow && Border_AvatarFrame && AvatarSizeBox && Img_ProtagonistAvatar &&
			Border_SpeechTag && Txt_ProtagonistMood && Btn_ShiftKeycap && Txt_ShiftKeycapLabel)
		{
			AvatarSizeBox->SetWidthOverride(56.0f);
			AvatarSizeBox->SetHeightOverride(56.0f);
			AvatarSizeBox->SetContent(Img_ProtagonistAvatar);
			Border_AvatarFrame->SetPadding(FMargin(5.0f, 6.0f, 5.0f, 4.0f));
			Border_AvatarFrame->SetClipping(EWidgetClipping::ClipToBounds);
			Border_AvatarFrame->SetContent(AvatarSizeBox);
			if (UHorizontalBoxSlot* S = ShiftStripRow->AddChildToHorizontalBox(Border_AvatarFrame))
			{
				S->SetVerticalAlignment(VAlign_Center);
				S->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 0.0f));
			}

			Border_SpeechTag->SetPadding(FMargin(16.0f, 11.0f, 16.0f, 11.0f));
			Border_SpeechTag->SetContent(Txt_ProtagonistMood);
			if (UHorizontalBoxSlot* S = ShiftStripRow->AddChildToHorizontalBox(Border_SpeechTag))
			{
				S->SetVerticalAlignment(VAlign_Center);
				S->SetPadding(FMargin(0.0f, 0.0f, 14.0f, 0.0f));
			}

			Txt_ShiftKeycapLabel->SetJustification(ETextJustify::Center);
			UHorizontalBox* KeycapInnerRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HBox_TitleShiftKeycap"));
			UImage* ImgKeycapArrow = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Img_TitleShiftArrow"));
			if (KeycapInnerRow && ImgKeycapArrow)
			{
				ImgKeycapArrow->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
				if (UHorizontalBoxSlot* ArrowSlot = KeycapInnerRow->AddChildToHorizontalBox(ImgKeycapArrow))
				{
					ArrowSlot->SetVerticalAlignment(VAlign_Center);
					ArrowSlot->SetPadding(FMargin(0.0f, 0.5f, 0.0f, 0.0f));
				}
				if (UHorizontalBoxSlot* LabelSlot = KeycapInnerRow->AddChildToHorizontalBox(Txt_ShiftKeycapLabel))
				{
					LabelSlot->SetVerticalAlignment(VAlign_Center);
					LabelSlot->SetPadding(FMargin(6.0f, 0.0f, 0.0f, 0.0f));
				}
				Btn_ShiftKeycap->SetContent(KeycapInnerRow);
			}
			else
			{
				Btn_ShiftKeycap->SetContent(Txt_ShiftKeycapLabel);
			}
			Btn_ShiftKeycap->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
			if (UButtonSlot* BSlot = Cast<UButtonSlot>(Btn_ShiftKeycap->GetContentSlot()))
			{
				BSlot->SetHorizontalAlignment(HAlign_Center);
				BSlot->SetVerticalAlignment(VAlign_Center);
				BSlot->SetPadding(FMargin(0.0f));
			}
			USizeBox* KeycapSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("Size_TitleShiftKeycap"));
			if (KeycapSizeBox)
			{
				KeycapSizeBox->SetWidthOverride(140.0f);
				KeycapSizeBox->SetHeightOverride(46.0f);
				KeycapSizeBox->SetContent(Btn_ShiftKeycap);
				if (UHorizontalBoxSlot* S = ShiftStripRow->AddChildToHorizontalBox(KeycapSizeBox))
				{
					S->SetVerticalAlignment(VAlign_Center);
				}
			}
			else if (UHorizontalBoxSlot* S = ShiftStripRow->AddChildToHorizontalBox(Btn_ShiftKeycap))
			{
				S->SetVerticalAlignment(VAlign_Center);
			}

			Border_ShiftStrip->SetPadding(FMargin(16.0f, 12.0f, 16.0f, 12.0f));
			Border_ShiftStrip->SetContent(ShiftStripRow);
			if (UVerticalBoxSlot* S = BottomDockVBox->AddChildToVerticalBox(Border_ShiftStrip))
			{
				S->SetHorizontalAlignment(HAlign_Center);
				S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 18.0f));
			}
		}

		// 3B. 主视觉大按钮：「打卡上班」 / 「开演摸鱼！」
		USizeBox* StartSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Btn_StartGame = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("Btn_TitleStart"));
		Txt_StartGameLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_TitleStart"));
		if (StartSizeBox && Btn_StartGame && Txt_StartGameLabel)
		{
			StartSizeBox->SetWidthOverride(360.0f);
			StartSizeBox->SetHeightOverride(64.0f);
			Txt_StartGameLabel->SetJustification(ETextJustify::Center);
			Btn_StartGame->SetContent(Txt_StartGameLabel);
			Btn_StartGame->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
			if (UButtonSlot* BSlot = Cast<UButtonSlot>(Btn_StartGame->GetContentSlot()))
			{
				BSlot->SetHorizontalAlignment(HAlign_Center);
				BSlot->SetVerticalAlignment(VAlign_Center);
				BSlot->SetPadding(FMargin(0.0f));
			}
			StartSizeBox->SetContent(Btn_StartGame);
			if (UVerticalBoxSlot* S = BottomDockVBox->AddChildToVerticalBox(StartSizeBox))
			{
				S->SetHorizontalAlignment(HAlign_Center);
				S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 14.0f));
			}
		}

		// 3C. 三个横向辅助像素键：职场手册 / 工位配置 / 提桶跑路
		UHorizontalBox* SecondaryRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HBox_TitleSecondary"));
		auto BuildSecondaryBtn = [this, SecondaryRow](
			const TCHAR* BtnName,
			const TCHAR* TxtName,
			TObjectPtr<UButton>& OutBtn,
			TObjectPtr<UTextBlock>& OutTxt,
			bool bAddRightGap)
		{
			USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
			OutBtn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), BtnName);
			OutTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TxtName);
			if (!Box || !OutBtn || !OutTxt || !SecondaryRow) { return; }

			Box->SetWidthOverride(172.0f);
			Box->SetHeightOverride(48.0f);
			OutTxt->SetJustification(ETextJustify::Center);
			OutBtn->SetContent(OutTxt);
			OutBtn->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
			if (UButtonSlot* BSlot = Cast<UButtonSlot>(OutBtn->GetContentSlot()))
			{
				BSlot->SetHorizontalAlignment(HAlign_Center);
				BSlot->SetVerticalAlignment(VAlign_Center);
				BSlot->SetPadding(FMargin(0.0f));
			}
			Box->SetContent(OutBtn);
			if (UHorizontalBoxSlot* S = SecondaryRow->AddChildToHorizontalBox(Box))
			{
				S->SetVerticalAlignment(VAlign_Center);
				S->SetPadding(FMargin(0.0f, 0.0f, bAddRightGap ? 14.0f : 0.0f, 0.0f));
			}
		};

		BuildSecondaryBtn(TEXT("Btn_TitleManual"),   TEXT("Txt_TitleManual"),   Btn_Manual,   Txt_ManualLabel,   true);
		BuildSecondaryBtn(TEXT("Btn_TitleSettings"), TEXT("Txt_TitleSettings"), Btn_Settings, Txt_SettingsLabel, true);
		BuildSecondaryBtn(TEXT("Btn_TitleQuit"),     TEXT("Txt_TitleQuit"),     Btn_Quit,     Txt_QuitLabel,     false);

		if (SecondaryRow)
		{
			if (UVerticalBoxSlot* S = BottomDockVBox->AddChildToVerticalBox(SecondaryRow))
			{
				S->SetHorizontalAlignment(HAlign_Center);
				S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 14.0f));
			}
		}

		// 3D. 底部极简提示条（轻透深底衬垫，防止小字叠在 3D 像素键盘上发灰难辨）
		UBorder* FooterCreditPill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_TitleFooterCredit"));
		Txt_FooterCredit = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_TitleFooterCredit"));
		if (FooterCreditPill && Txt_FooterCredit)
		{
			ShiftTitleOverlayInternal::ApplySolidPanel(
				FooterCreditPill,
				ShiftTitleOverlayInternal::MakeHexAlpha(TEXT("#0B0E1A"), 0.72f),
				ShiftTitleOverlayInternal::MakeHexAlpha(TEXT("#344269"), 0.45f),
				1.0f);
			FooterCreditPill->SetPadding(FMargin(16.0f, 5.0f, 16.0f, 5.0f));
			Txt_FooterCredit->SetJustification(ETextJustify::Center);
			FooterCreditPill->SetContent(Txt_FooterCredit);
			if (UVerticalBoxSlot* S = BottomDockVBox->AddChildToVerticalBox(FooterCreditPill))
			{
				S->SetHorizontalAlignment(HAlign_Center);
			}
		}
	}

	AnimatedButtons.Reset();
	if (Btn_ShiftKeycap)    { AnimatedButtons.Add({ Btn_ShiftKeycap,    0.0f, false, 3.0f, 0.04f }); }
	if (Btn_StartGame)      { AnimatedButtons.Add({ Btn_StartGame,      0.0f, false, 5.0f, 0.055f }); }
	if (Btn_Manual)         { AnimatedButtons.Add({ Btn_Manual,         0.0f, false, 4.0f, 0.045f }); }
	if (Btn_Settings)       { AnimatedButtons.Add({ Btn_Settings,       0.0f, false, 4.0f, 0.045f }); }
	if (Btn_Quit)           { AnimatedButtons.Add({ Btn_Quit,           0.0f, false, 4.0f, 0.045f }); }
	if (Btn_LanguageToggle) { AnimatedButtons.Add({ Btn_LanguageToggle, 0.0f, false, 3.0f, 0.045f }); }
}

void UShiftTitleOverlayWidget::ApplyDualModeVisuals(bool bIsDarkMode)
{
	using namespace ShiftTitleOverlayInternal;

	const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;
	const UObject* CjkCapableFont = ThemeAsset ? ThemeAsset->PixelFontAsset.Get() : FontAsset;

	// 1. 平滑上下纵向渐隐暗影托底（1x64 渐隐贴图，边缘柔和过渡至 0% 透明，杜绝硬边色带分层）
	if (Border_TopVignette)
	{
		FSlateBrush TopBrush;
		TopBrush.DrawAs = ESlateBrushDrawType::Image;
		TopBrush.SetResourceObject(GetOrCreateVerticalFadeTexture(true));
		TopBrush.TintColor = FSlateColor(FLinearColor::White);
		Border_TopVignette->SetBrush(TopBrush);
		Border_TopVignette->SetBrushColor(bIsDarkMode
			? MakeHexAlpha(TEXT("#14071F"), 0.36f)
			: MakeHexAlpha(TEXT("#0B0E1A"), 0.28f));
	}
	if (Border_BottomVignette)
	{
		FSlateBrush BotBrush;
		BotBrush.DrawAs = ESlateBrushDrawType::Image;
		BotBrush.SetResourceObject(GetOrCreateVerticalFadeTexture(false));
		BotBrush.TintColor = FSlateColor(FLinearColor::White);
		Border_BottomVignette->SetBrush(BotBrush);
		Border_BottomVignette->SetBrushColor(bIsDarkMode
			? MakeHexAlpha(TEXT("#14071F"), 0.50f)
			: MakeHexAlpha(TEXT("#0B0E1A"), 0.44f));
	}

	// 2. 双面像素 Logo（优先使用 Aseprite 导出的 640x240 原生像素图，缺贴图时降级为像素标题框）
	UTexture2D* LogoTex = ThemeAsset ? ThemeAsset->GetActiveTitleLogo(bIsDarkMode) : nullptr;
	if (Img_TitleLogo && Border_LogoFallbackBox)
	{
		if (LogoTex)
		{
			ShiftPixelWidgetUtils::ApplyCrispImage(Img_TitleLogo, LogoTex, FVector2D(640.0f, 240.0f));
			Img_TitleLogo->SetVisibility(ESlateVisibility::HitTestInvisible);
			Border_LogoFallbackBox->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			Img_TitleLogo->SetVisibility(ESlateVisibility::Collapsed);
			Border_LogoFallbackBox->SetVisibility(ESlateVisibility::HitTestInvisible);
			ApplySolidPanel(
				Border_LogoFallbackBox,
				bIsDarkMode ? ShiftPixelStyle::BubbleBackBg() : ShiftPixelStyle::PaperCream(),
				bIsDarkMode ? ShiftPixelStyle::Red() : ShiftPixelStyle::BrassGold(),
				4.0f);
			Border_LogoFallbackBox->SetPadding(FMargin(36.0f, 18.0f, 36.0f, 18.0f));
			if (Txt_LogoFallbackTitle)
			{
				const TCHAR* TitleFallback = ShiftLoc::IsEN()
					? (bIsDarkMode ? TEXT("NOT MY JOB!") : TEXT("LIVE TO WORK"))
					: (bIsDarkMode ? TEXT("谁爱上谁上！") : TEXT("我爱上班"));
				Txt_LogoFallbackTitle->SetText(FText::FromString(TitleFallback));
				Txt_LogoFallbackTitle->SetColorAndOpacity(FSlateColor(bIsDarkMode ? ShiftPixelStyle::BrassGold() : ShiftPixelStyle::InkDark()));
				ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_LogoFallbackTitle, FontAsset, ShiftPixelStyle::FontSizeLG, FVector2D(2.0f, 2.0f));
			}
			if (Txt_LogoFallbackSub)
			{
				Txt_LogoFallbackSub->SetText(FText::FromString(TEXT("SHIFT HAPPENS")));
				Txt_LogoFallbackSub->SetColorAndOpacity(FSlateColor(bIsDarkMode ? ShiftPixelStyle::TitlePink() : ShiftPixelStyle::OceanBlue()));
				ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_LogoFallbackSub, FontAsset, ShiftPixelStyle::FontSizeSM, FVector2D(1.0f, 1.0f));
			}
		}
	}

	// 2B. Top-right crisp language pill [EN | 中文]
	if (Btn_LanguageToggle)
	{
		UTexture2D* LangTex = ThemeAsset ? ThemeAsset->UI_ChoiceKeep.Get() : nullptr;
		const FLinearColor LangCol = bIsDarkMode ? ShiftPixelStyle::BubbleBackBg() : ShiftPixelStyle::PanelMid();
		ShiftPixelWidgetUtils::ApplyNineSliceButton(
			Btn_LanguageToggle,
			LangTex,
			ShiftSliceMargins::ChoiceBtn,
			LangCol,
			ScaleRGB(LangCol, 1.25f),
			ScaleRGB(LangCol, 0.82f),
			1.0f);
		if (LangTex)
		{
			ShiftPixelWidgetUtils::OverrideButtonStateTints(
				Btn_LanguageToggle,
				bIsDarkMode ? FLinearColor(1.06f, 0.90f, 0.96f, 1.0f) : FLinearColor::White,
				FLinearColor(1.24f, 1.30f, 1.46f, 1.0f),
				FLinearColor(0.76f, 0.76f, 0.80f, 1.0f));
		}
		ShiftPixelWidgetUtils::SetButtonContentPadding(Btn_LanguageToggle, FMargin(14.0f, 7.0f, 14.0f, 9.0f), 1.5f);
	}
	if (Txt_LanguageToggleLabel)
	{
		Txt_LanguageToggleLabel->SetText(FText::FromString(
			ShiftLoc::IsEN() ? TEXT("[EN] | 中文") : TEXT("EN | [中文]")));
		Txt_LanguageToggleLabel->SetColorAndOpacity(FSlateColor(
			bIsDarkMode ? ShiftPixelStyle::BrassHighlight() : ShiftPixelStyle::PaperCream()));
		// Keep CJK-capable font face so "中文" renders cleanly while EN mode is active.
		if (CjkCapableFont)
		{
			FSlateFontInfo LangFont = Txt_LanguageToggleLabel->GetFont();
			if (const UFont* FontObj = Cast<UFont>(CjkCapableFont))
			{
				LangFont.FontObject = FontObj;
				LangFont.CompositeFont.Reset();
			}
			else
			{
				LangFont = ShiftPixelWidgetUtils::MakePixelFontInfo(CjkCapableFont, ShiftPixelStyle::FontSizeSM);
			}
			LangFont.Size = ShiftPixelStyle::FontSizeSM;
			Txt_LanguageToggleLabel->SetFont(LangFont);
			Txt_LanguageToggleLabel->SetShadowOffset(FVector2D(1.0f, 1.0f));
			Txt_LanguageToggleLabel->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.85f));
		}
		else
		{
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_LanguageToggleLabel, FontAsset, ShiftPixelStyle::FontSizeSM, FVector2D(1.0f, 1.0f));
		}
	}

	// 3. 互动变脸玩具条（主角双面立绘 + 心声条 + 机械 SHIFT 键帽）
	ApplySolidPanel(
		Border_ShiftStrip,
		bIsDarkMode ? MakeHexAlpha(TEXT("#241034"), 0.88f) : MakeHexAlpha(TEXT("#161B2E"), 0.84f),
		bIsDarkMode ? ShiftPixelStyle::Red() : ShiftPixelStyle::SteelLight(),
		2.5f);

	if (Border_AvatarFrame)
	{
		UTexture2D* FrameTex = ThemeAsset
			? (bIsDarkMode ? ThemeAsset->UI_PortraitBox_Dark.Get() : ThemeAsset->UI_PortraitBox_Normal.Get())
			: nullptr;
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_AvatarFrame,
			FrameTex,
			ShiftSliceMargins::PortraitBox,
			bIsDarkMode ? ShiftPixelStyle::CardBackBg() : ShiftPixelStyle::SlotDarkBg());
	}
	if (Img_ProtagonistAvatar)
	{
		UTexture2D* AvatarTex = ThemeAsset
			? (bIsDarkMode ? ThemeAsset->Spr_MeDark.Get() : ThemeAsset->Spr_Me.Get())
			: nullptr;
		ShiftPixelWidgetUtils::ApplyCrispImage(Img_ProtagonistAvatar, AvatarTex, FVector2D(56.0f, 56.0f));
	}

	if (Border_SpeechTag)
	{
		UTexture2D* BubbleTex = ThemeAsset
			? (bIsDarkMode ? ThemeAsset->UI_BubbleBoxDark.Get() : ThemeAsset->UI_BubbleBoxLight.Get())
			: nullptr;
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_SpeechTag,
			BubbleTex,
			ShiftSliceMargins::BubbleBox,
			bIsDarkMode ? ShiftPixelStyle::BubbleBackBg() : ShiftPixelStyle::PaperCream());
		Border_SpeechTag->SetPadding(FMargin(16.0f, 11.0f, 16.0f, 11.0f));
	}
	if (Txt_ProtagonistMood)
	{
		Txt_ProtagonistMood->SetText(FText::FromString(
			bIsDarkMode
				? ShiftLoc::Pick(TEXT("\"Grind away -- let's see who takes the blame!\""), TEXT("「谁爱卷谁卷，先看这锅甩给谁！」"))
				: ShiftLoc::Pick(TEXT("\"Morning! Ready to grind at full KPI today!\""), TEXT("「早安！今天也要元气满满搬砖~」"))));
		Txt_ProtagonistMood->SetColorAndOpacity(FSlateColor(
			bIsDarkMode ? ShiftPixelStyle::BrassHighlight() : ShiftPixelStyle::InkDark()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_ProtagonistMood,
			FontAsset,
			ShiftPixelStyle::FontSizeSM,
			bIsDarkMode ? FVector2D(1.0f, 1.0f) : FVector2D::ZeroVector);
	}

	if (Btn_ShiftKeycap)
	{
		UTexture2D* KeycapTex = ThemeAsset
			? (bIsDarkMode ? ThemeAsset->UI_KeycapDark.Get() : ThemeAsset->UI_KeycapNormal.Get())
			: nullptr;
		const FLinearColor BaseCol = bIsDarkMode ? ShiftPixelStyle::BrassGold() : ShiftPixelStyle::PaperCream();
		ShiftPixelWidgetUtils::ApplyNineSliceButton(
			Btn_ShiftKeycap,
			KeycapTex,
			ShiftSliceMargins::Keycap,
			BaseCol,
			ScaleRGB(BaseCol, 1.18f),
			ScaleRGB(BaseCol, 0.82f),
			1.0f);
		if (KeycapTex)
		{
			ShiftPixelWidgetUtils::OverrideButtonStateTints(
				Btn_ShiftKeycap,
				FLinearColor::White,
				bIsDarkMode
					? FLinearColor(1.24f, 1.32f, 1.48f, 1.0f)
					: ShiftPixelStyle::FromHex(TEXT("#FFE07A")),
				FLinearColor(0.76f, 0.72f, 0.68f, 1.0f));
		}
		// 右侧留足 34px 避开键帽右侧 LED 灯珠，上下对齐键帽凸面中心（与局内 SHIFT 键帽一致）
		ShiftPixelWidgetUtils::SetButtonContentPadding(
			Btn_ShiftKeycap,
			FMargin(16.0f, bIsDarkMode ? 9.5f : 7.0f, 34.0f, bIsDarkMode ? 10.5f : 13.0f),
			2.0f);

		if (UHorizontalBox* KeycapRow = Cast<UHorizontalBox>(Btn_ShiftKeycap->GetContent()))
		{
			if (UImage* ImgKeycapArrow = Cast<UImage>(KeycapRow->GetChildAt(0)))
			{
				ShiftPixelWidgetUtils::ApplyCrispImage(
					ImgKeycapArrow,
					ThemeAsset ? ThemeAsset->Icon_ShiftArrow.Get() : nullptr,
					FVector2D(16.0f, 16.0f));
			}
		}
	}
	if (Txt_ShiftKeycapLabel)
	{
		Txt_ShiftKeycapLabel->SetText(FText::FromString(TEXT("SHIFT")));
		// 键帽底面为奶白 / 明亮黄铜金，统一采用高对比深墨字 InkDark + 无重黑阴影（与局内键帽一致）
		Txt_ShiftKeycapLabel->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::InkDark()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_ShiftKeycapLabel,
			FontAsset,
			ShiftPixelStyle::FontSizeSM,
			FVector2D::ZeroVector);
	}

	// 4. 主视觉大按钮（Normal: 黄铜金「打卡上班」 <-> Dark: 绯红逆转「开演摸鱼！」）
	if (Btn_StartGame)
	{
		UTexture2D* StartTex = ThemeAsset
			? (bIsDarkMode ? ThemeAsset->UI_ChoiceShift.Get() : ThemeAsset->UI_BtnConfirm.Get())
			: nullptr;
		const FLinearColor BaseCol = bIsDarkMode ? ShiftPixelStyle::CrimsonTag() : ShiftPixelStyle::BrassGold();
		ShiftPixelWidgetUtils::ApplyNineSliceButton(
			Btn_StartGame,
			StartTex,
			bIsDarkMode ? ShiftSliceMargins::ChoiceBtn : ShiftSliceMargins::ConfirmBtn,
			BaseCol,
			ScaleRGB(BaseCol, 1.22f),
			ScaleRGB(BaseCol, 0.80f),
			1.0f);
		if (StartTex)
		{
			ShiftPixelWidgetUtils::OverrideButtonStateTints(
				Btn_StartGame,
				FLinearColor::White,
				bIsDarkMode ? FLinearColor(1.28f, 1.15f, 1.15f, 1.0f) : FLinearColor(1.25f, 1.35f, 1.55f, 1.0f),
				FLinearColor(0.78f, 0.74f, 0.72f, 1.0f));
		}
		ShiftPixelWidgetUtils::SetButtonContentPadding(Btn_StartGame, FMargin(28.0f, bIsDarkMode ? 11.0f : 10.5f, 28.0f, bIsDarkMode ? 14.0f : 14.5f), 2.0f);
	}
	if (Txt_StartGameLabel)
	{
		Txt_StartGameLabel->SetText(FText::FromString(
			bIsDarkMode
				? ShiftLoc::Pick(TEXT("SLACK OFF!"), TEXT("开演摸鱼！"))
				: ShiftLoc::Pick(TEXT("CLOCK IN"), TEXT("打卡上班"))));
		Txt_StartGameLabel->SetColorAndOpacity(FSlateColor(
			bIsDarkMode ? ShiftPixelStyle::BrassHighlight() : ShiftPixelStyle::InkDark()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_StartGameLabel,
			FontAsset,
			ShiftPixelStyle::FontSizeLG,
			bIsDarkMode ? FVector2D(2.0f, 2.0f) : FVector2D::ZeroVector);
	}

	// 5. 三个辅助功能键（双面讽刺文案实时同步翻面）
	auto StyleSecondary = [this, FontAsset, bIsDarkMode](UButton* Btn, UTextBlock* Txt, const TCHAR* NormalLabel, const TCHAR* DarkLabel, bool bIsQuit)
	{
		if (Btn)
		{
			UTexture2D* BtnTex = ThemeAsset
				? ((bIsDarkMode && bIsQuit) ? ThemeAsset->UI_ChoiceShift.Get() : ThemeAsset->UI_ChoiceKeep.Get())
				: nullptr;
			const FLinearColor BaseCol = (bIsDarkMode && bIsQuit) ? ShiftPixelStyle::CrimsonDark() : ShiftPixelStyle::PanelMid();
			ShiftPixelWidgetUtils::ApplyNineSliceButton(
				Btn,
				BtnTex,
				ShiftSliceMargins::ChoiceBtn,
				BaseCol,
				ScaleRGB(BaseCol, 1.25f),
				ScaleRGB(BaseCol, 0.82f),
				1.0f);
			if (BtnTex)
			{
				ShiftPixelWidgetUtils::OverrideButtonStateTints(
					Btn,
					bIsDarkMode ? FLinearColor(1.06f, 0.90f, 0.96f, 1.0f) : FLinearColor::White,
					FLinearColor(1.24f, 1.30f, 1.46f, 1.0f),
					FLinearColor(0.76f, 0.76f, 0.80f, 1.0f));
			}
			ShiftPixelWidgetUtils::SetButtonContentPadding(Btn, FMargin(16.0f, 10.0f, 16.0f, 13.0f), 2.0f);
		}
		if (Txt)
		{
			Txt->SetText(FText::FromString(bIsDarkMode ? DarkLabel : NormalLabel));
			Txt->SetColorAndOpacity(FSlateColor(
				bIsDarkMode
					? (bIsQuit ? ShiftPixelStyle::TitlePink() : ShiftPixelStyle::BrassHighlight())
					: ShiftPixelStyle::PaperCream()));
			ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt, FontAsset, ShiftPixelStyle::FontSizeMD, FVector2D(1.0f, 1.0f));
		}
	};

	StyleSecondary(
		Btn_Manual,
		Txt_ManualLabel,
		ShiftLoc::Pick(TEXT("HANDBOOK"), TEXT("职场手册")),
		ShiftLoc::Pick(TEXT("BLAME GUIDE"), TEXT("甩锅秘籍")),
		false);
	StyleSecondary(
		Btn_Settings,
		Txt_SettingsLabel,
		ShiftLoc::Pick(TEXT("SETTINGS"), TEXT("工位配置")),
		ShiftLoc::Pick(TEXT("SLACK SPECS"), TEXT("摸鱼参数")),
		false);
	StyleSecondary(
		Btn_Quit,
		Txt_QuitLabel,
		ShiftLoc::Pick(TEXT("QUIT JOB"), TEXT("提桶跑路")),
		ShiftLoc::Pick(TEXT("BAIL OUT!"), TEXT("光速润了")),
		true);

	if (Txt_FooterCredit)
	{
		Txt_FooterCredit->SetText(FText::FromString(
			bIsDarkMode
				? ShiftLoc::Pick(TEXT("SHIFT HAPPENS  |  Two faces are better than one"), TEXT("SHIFT HAPPENS  ·  表里不一，才是打工人最高境界"))
				: ShiftLoc::Pick(TEXT("SHIFT HAPPENS  |  Press [SHIFT] to flip your office face"), TEXT("SHIFT HAPPENS  ·  按键盘 [SHIFT] 体验办公室双面变脸"))));
		Txt_FooterCredit->SetColorAndOpacity(FSlateColor(
			bIsDarkMode ? ShiftPixelStyle::TitlePink() : ShiftPixelStyle::SlateLight()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_FooterCredit, FontAsset, ShiftPixelStyle::FontSizeXS, FVector2D(1.0f, 1.0f));
	}
}

void UShiftTitleOverlayWidget::OnStartClicked()
{
	ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::ClockPunch, 0.95f, 1.02f);
	if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		Subsystem->StartGameFromTitle();
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftTitleOverlayWidget::OnManualClicked()
{
	ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Click, 0.90f, 1.0f);
	OnOpenManualRequested.Broadcast();
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftTitleOverlayWidget::OnSettingsClicked()
{
	ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Click, 0.90f, 1.0f);
	OnOpenSettingsRequested.Broadcast();
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftTitleOverlayWidget::OnQuitClicked()
{
	ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Cancel, 0.90f, 0.92f);
	UKismetSystemLibrary::QuitGame(GetWorld(), GetOwningPlayer(), EQuitPreference::Quit, false);
}

void UShiftTitleOverlayWidget::OnShiftKeycapClicked()
{
	if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		Subsystem->ToggleGlobalFaceMode();
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftTitleOverlayWidget::OnLanguageToggleClicked()
{
	ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::Click, 0.90f, 1.06f);
	if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		Subsystem->ToggleLanguage();
		RefreshFromSubsystem(Subsystem);
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

UShiftGameSubsystem* UShiftTitleOverlayWidget::GetShiftSubsystem() const
{
	if (UGameInstance* GI = GetGameInstance())
	{
		return GI->GetSubsystem<UShiftGameSubsystem>();
	}
	return nullptr;
}
