#include "UI/ShiftPixelWidgetUtils.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/SlateFontInfo.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Styling/SlateTypes.h"

namespace ShiftPixelWidgetUtils
{
	FSlateBrush MakeNineSliceBrush(
		UTexture2D* Tex,
		const FMargin& Margin,
		const FLinearColor& Tint,
		float PixelScale)
	{
		FSlateBrush Brush;
		if (Tex)
		{
			const float EffectiveScale = FMath::Max(0.5f, PixelScale);
			Brush.SetResourceObject(Tex);
			Brush.ImageSize = FVector2D(
				static_cast<float>(FMath::Max(1, Tex->GetSizeX())) * EffectiveScale,
				static_cast<float>(FMath::Max(1, Tex->GetSizeY())) * EffectiveScale);
			Brush.DrawAs = ESlateBrushDrawType::Box;
			Brush.Margin = Margin;
			Brush.TintColor = FSlateColor(Tint);
		}
		else
		{
			Brush.DrawAs = ESlateBrushDrawType::Box;
			Brush.TintColor = FSlateColor(Tint);
		}
		return Brush;
	}

	void ApplyNineSliceBorder(
		UBorder* Border,
		UTexture2D* Tex,
		const FMargin& Margin,
		const FLinearColor& FallbackSolidColor,
		const FLinearColor& Tint,
		float PixelScale)
	{
		if (!Border)
		{
			return;
		}

		if (Tex)
		{
			Border->SetBrush(MakeNineSliceBrush(Tex, Margin, Tint, PixelScale));
			Border->SetBrushColor(FLinearColor::White);
		}
		else
		{
			FSlateBrush SolidBrush;
			SolidBrush.DrawAs = ESlateBrushDrawType::Box;
			SolidBrush.TintColor = FSlateColor(FLinearColor::White);
			Border->SetBrush(SolidBrush);
			Border->SetBrushColor(FallbackSolidColor);
		}
	}

	void ApplyNineSliceButton(
		UButton* Button,
		UTexture2D* Tex,
		const FMargin& Margin,
		const FLinearColor& FallbackNormal,
		const FLinearColor& FallbackHover,
		const FLinearColor& FallbackPress,
		float PixelScale,
		UTexture2D* HoverTex)
	{
		if (!Button)
		{
			return;
		}

		FButtonStyle Style = Button->GetStyle();
		if (Tex)
		{
			UTexture2D* EffectiveHoverTex = HoverTex ? HoverTex : Tex;
			const FLinearColor HoverTint = HoverTex
				? FLinearColor(1.06f, 1.05f, 1.02f, 1.0f)
				: FLinearColor(1.10f, 1.08f, 1.04f, 1.0f);

			Style.SetNormal(MakeNineSliceBrush(Tex, Margin, FLinearColor::White, PixelScale));
			Style.SetHovered(MakeNineSliceBrush(EffectiveHoverTex, Margin, HoverTint, PixelScale));
			Style.SetPressed(MakeNineSliceBrush(Tex, Margin, FLinearColor(0.84f, 0.84f, 0.86f, 1.0f), PixelScale));
			Style.SetDisabled(MakeNineSliceBrush(Tex, Margin, FLinearColor(0.48f, 0.48f, 0.52f, 0.72f), PixelScale));
		}
		else
		{
			auto MakeSolidBrush = [](const FLinearColor& Col)
			{
				FSlateBrush SolidBrush;
				SolidBrush.DrawAs = ESlateBrushDrawType::Box;
				SolidBrush.TintColor = FSlateColor(Col);
				return SolidBrush;
			};

			Style.SetNormal(MakeSolidBrush(FallbackNormal));
			Style.SetHovered(MakeSolidBrush(FallbackHover));
			Style.SetPressed(MakeSolidBrush(FallbackPress));
			Style.SetDisabled(MakeSolidBrush(FallbackNormal * FLinearColor(0.5f, 0.5f, 0.5f, 0.75f)));
		}

		Button->SetStyle(Style);
		Button->SetBackgroundColor(FLinearColor::White);
		Button->SetCursor(EMouseCursor::Hand);
	}

	void OverrideButtonStateTints(
		UButton* Button,
		const FLinearColor& NormalTint,
		const FLinearColor& HoverTint,
		const FLinearColor& PressTint)
	{
		if (!Button)
		{
			return;
		}

		FButtonStyle Style = Button->GetStyle();
		Style.Normal.TintColor = FSlateColor(NormalTint);
		Style.Hovered.TintColor = FSlateColor(HoverTint);
		Style.Pressed.TintColor = FSlateColor(PressTint);
		Button->SetStyle(Style);
		Button->SetCursor(EMouseCursor::Hand);
	}

	void SetButtonContentPadding(UButton* Button, const FMargin& NormalPadding, float PressOffsetY)
	{
		if (!Button)
		{
			return;
		}

		FButtonStyle Style = Button->GetStyle();
		Style.SetNormalPadding(NormalPadding);
		Style.SetPressedPadding(FMargin(
			NormalPadding.Left,
			NormalPadding.Top + PressOffsetY,
			NormalPadding.Right,
			FMath::Max(0.0f, NormalPadding.Bottom - PressOffsetY)));
		Button->SetStyle(Style);
	}

	void ApplyChipPill(
		UBorder* PillBorder,
		const UShiftUIThemeDataAsset* Theme,
		const FLinearColor& PillTint,
		const FMargin& ContentPadding)
	{
		if (!PillBorder)
		{
			return;
		}

		UTexture2D* PillTex = Theme ? Theme->UI_ChipPill.Get() : nullptr;
		if (PillTex)
		{
			ApplyNineSliceBorder(PillBorder, PillTex, ShiftSliceMargins::ChipPill, PillTint, PillTint, 1.0f);
		}
		else
		{
			ApplyNineSliceBorder(PillBorder, nullptr, FMargin(0.0f), PillTint);
		}
		PillBorder->SetPadding(ContentPadding);
	}

	void ApplyBrassDivider(UBorder* DividerBorder, const UShiftUIThemeDataAsset* Theme)
	{
		if (!DividerBorder)
		{
			return;
		}

		UTexture2D* DivTex = Theme ? Theme->UI_DividerDashed.Get() : nullptr;
		if (DivTex)
		{
			ApplyNineSliceBorder(
				DividerBorder,
				DivTex,
				ShiftSliceMargins::DividerDashed,
				ShiftPixelStyle::BrassDark(),
				FLinearColor::White,
				1.0f);
		}
		else
		{
			ApplyNineSliceBorder(DividerBorder, nullptr, FMargin(0.0f), ShiftPixelStyle::Dim());
		}
	}

	void ApplyCrispImage(
		UImage* ImgWidget,
		UTexture2D* TexAsset,
		const FVector2D& PixelSize,
		const FLinearColor& Tint)
	{
		if (!ImgWidget)
		{
			return;
		}
		if (!TexAsset)
		{
			ImgWidget->SetVisibility(ESlateVisibility::Collapsed);
			return;
		}

		ImgWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		ImgWidget->SetBrushFromTexture(TexAsset, false);
		ImgWidget->SetDesiredSizeOverride(PixelSize);
		FSlateBrush ImgBrush = ImgWidget->GetBrush();
		ImgBrush.ImageSize = PixelSize;
		ImgWidget->SetBrush(ImgBrush);
		ImgWidget->SetColorAndOpacity(Tint);
	}

	void ApplyPixelTextStyle(
		UTextBlock* TextWidget,
		const UObject* FontAsset,
		float SizePt,
		const FVector2D& ShadowOffset,
		const FLinearColor& ShadowColor)
	{
		if (!TextWidget)
		{
			return;
		}

		FSlateFontInfo FontInfo = TextWidget->GetFont();
		if (const UFont* FontObj = Cast<UFont>(FontAsset))
		{
			FontInfo.FontObject = FontObj;
			FontInfo.CompositeFont.Reset();
		}
		else if (const UFontFace* FaceObj = Cast<UFontFace>(FontAsset))
		{
			FontInfo.FontObject = nullptr;
			const bool bAlreadyBoundToFace =
				FontInfo.CompositeFont.IsValid() &&
				FontInfo.CompositeFont->DefaultTypeface.Fonts.Num() == 1 &&
				FontInfo.CompositeFont->DefaultTypeface.Fonts[0].Font.GetFontFaceAsset() == FaceObj;
			if (!bAlreadyBoundToFace)
			{
				TSharedRef<FStandaloneCompositeFont> StandaloneFont = MakeShared<FStandaloneCompositeFont>();
				FTypefaceEntry& Entry = StandaloneFont->DefaultTypeface.Fonts.AddDefaulted_GetRef();
				Entry.Name = NAME_None;
				Entry.Font = FFontData(FaceObj);
				FontInfo.CompositeFont = StandaloneFont;
			}
			FontInfo.TypefaceFontName = NAME_None;
		}

		FontInfo.Size = SizePt;
		TextWidget->SetFont(FontInfo);
		TextWidget->SetShadowOffset(ShadowOffset);
		TextWidget->SetShadowColorAndOpacity(ShadowOffset.IsNearlyZero() ? FLinearColor::Transparent : ShadowColor);
	}

	void DestroyDynamicWidgetSubtree(UWidgetTree* ActiveTree, UWidget* SubtreeRoot)
	{
		if (!ActiveTree || !SubtreeRoot)
		{
			return;
		}

		if (UPanelWidget* PanelNode = Cast<UPanelWidget>(SubtreeRoot))
		{
			for (int32 ChildIdx = PanelNode->GetChildrenCount() - 1; ChildIdx >= 0; --ChildIdx)
			{
				DestroyDynamicWidgetSubtree(ActiveTree, PanelNode->GetChildAt(ChildIdx));
			}
			PanelNode->ClearChildren();
		}

		ActiveTree->RemoveWidget(SubtreeRoot);
	}

	void ClearDynamicBoxChildren(UWidgetTree* ActiveTree, UPanelWidget* TargetBox)
	{
		if (!TargetBox)
		{
			return;
		}

		if (ActiveTree)
		{
			for (int32 ChildIdx = TargetBox->GetChildrenCount() - 1; ChildIdx >= 0; --ChildIdx)
			{
				DestroyDynamicWidgetSubtree(ActiveTree, TargetBox->GetChildAt(ChildIdx));
			}
		}
		TargetBox->ClearChildren();
	}

	void PopulatePixelSpriteBar(
		UWidgetTree* ActiveTree,
		UHorizontalBox* TargetBox,
		const TArray<UTexture2D*>& SpriteTextures,
		const FVector2D& ItemSize,
		float HorizontalGap)
	{
		if (!ActiveTree || !TargetBox)
		{
			return;
		}

		const int32 DesiredCount = SpriteTextures.Num();
		bool bCanReuse = (TargetBox->GetChildrenCount() == DesiredCount);
		if (bCanReuse)
		{
			for (int32 i = 0; i < DesiredCount; ++i)
			{
				if (!Cast<UImage>(TargetBox->GetChildAt(i)))
				{
					bCanReuse = false;
					break;
				}
			}
		}

		if (bCanReuse)
		{
			for (int32 i = 0; i < DesiredCount; ++i)
			{
				if (UImage* Img = Cast<UImage>(TargetBox->GetChildAt(i)))
				{
					ApplyCrispImage(Img, SpriteTextures[i], ItemSize);
				}
			}
			return;
		}

		ClearDynamicBoxChildren(ActiveTree, TargetBox);

		for (int32 i = 0; i < DesiredCount; ++i)
		{
			UImage* Img = ActiveTree->ConstructWidget<UImage>(UImage::StaticClass());
			if (!Img)
			{
				continue;
			}
			ApplyCrispImage(Img, SpriteTextures[i], ItemSize);
			if (UHorizontalBoxSlot* HSlot = TargetBox->AddChildToHorizontalBox(Img))
			{
				HSlot->SetPadding(FMargin(HorizontalGap * 0.5f, 0.0f));
				HSlot->SetVerticalAlignment(VAlign_Center);
			}
		}
	}

	void PopulateSolidFallbackBar(
		UWidgetTree* ActiveTree,
		UHorizontalBox* TargetBox,
		const TArray<FLinearColor>& SegmentColors,
		const FVector2D& SegmentSize,
		float HorizontalGap)
	{
		if (!ActiveTree || !TargetBox)
		{
			return;
		}

		ClearDynamicBoxChildren(ActiveTree, TargetBox);

		for (int32 SegIdx = 0; SegIdx < SegmentColors.Num(); ++SegIdx)
		{
			USizeBox* SegSizeBox = ActiveTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
			UBorder* OuterBorder = ActiveTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			UBorder* InnerBorder = ActiveTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			if (!SegSizeBox || !OuterBorder || !InnerBorder)
			{
				continue;
			}

			SegSizeBox->SetWidthOverride(static_cast<float>(SegmentSize.X));
			SegSizeBox->SetHeightOverride(static_cast<float>(SegmentSize.Y));

			OuterBorder->SetBrushColor(ShiftPixelStyle::Black());
			OuterBorder->SetPadding(FMargin(2.0f));

			InnerBorder->SetBrushColor(SegmentColors[SegIdx]);
			InnerBorder->SetPadding(FMargin(0.0f));

			OuterBorder->SetContent(InnerBorder);
			SegSizeBox->SetContent(OuterBorder);

			if (UHorizontalBoxSlot* HSlot = TargetBox->AddChildToHorizontalBox(SegSizeBox))
			{
				HSlot->SetPadding(FMargin(HorizontalGap * 0.5f, 0.0f));
				HSlot->SetVerticalAlignment(VAlign_Center);
			}
		}
	}

	UBorder* AppendPixelChipPill(
		UWidgetTree* ActiveTree,
		UHorizontalBox* TargetBox,
		const UShiftUIThemeDataAsset* Theme,
		const FString& Label,
		const FLinearColor& FillColor,
		const FMargin& PillPadding,
		float RightGap,
		float FontSizePt,
		const FLinearColor& TextColor)
	{
		if (!ActiveTree || !TargetBox)
		{
			return nullptr;
		}

		UBorder* PillBorder = ActiveTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		UTextBlock* ChipText = ActiveTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		if (!PillBorder || !ChipText)
		{
			return nullptr;
		}

		ApplyChipPill(PillBorder, Theme, FillColor, PillPadding);

		ChipText->SetText(FText::FromString(SanitizePixelString(Label)));
		ChipText->SetColorAndOpacity(FSlateColor(TextColor));
		ApplyPixelTextStyle(
			ChipText,
			Theme ? Theme->PixelFontAsset.Get() : nullptr,
			FontSizePt,
			FVector2D(1.0f, 1.0f));
		PillBorder->SetContent(ChipText);

		if (UHorizontalBoxSlot* HSlot = TargetBox->AddChildToHorizontalBox(PillBorder))
		{
			HSlot->SetPadding(FMargin(0.0f, 0.0f, RightGap, 0.0f));
			HSlot->SetVerticalAlignment(VAlign_Center);
		}
		return PillBorder;
	}

	FString SanitizePixelString(const FString& InRaw)
	{
		if (InRaw.IsEmpty())
		{
			return InRaw;
		}

		FString Work = InRaw;
		Work.ReplaceInline(TEXT("▶"), TEXT(">>"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("⏭"), TEXT(">>"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("✓"), TEXT("已应对"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("✅"), TEXT("已应对"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("⇄"), TEXT("<->"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("⚡"), TEXT("变脸!"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("💬"), TEXT(">>"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("☕"), TEXT(""), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("🎯"), TEXT(""), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("💣"), TEXT(""), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("😇"), TEXT(""), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("🎭"), TEXT(""), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("⌨"), TEXT(""), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("⏰"), TEXT(""), ESearchCase::CaseSensitive);

		FString OutClean;
		OutClean.Reserve(Work.Len());
		for (int32 CharIdx = 0; CharIdx < Work.Len(); ++CharIdx)
		{
			const uint16 CodeUnit = static_cast<uint16>(Work[CharIdx]);
			if ((CodeUnit >= 0xD800 && CodeUnit <= 0xDFFF) || CodeUnit == 0xFE0F || CodeUnit == 0xFE0E || CodeUnit == 0x200D)
			{
				continue;
			}
			OutClean.AppendChar(Work[CharIdx]);
		}
		OutClean.TrimStartAndEndInline();
		return OutClean;
	}

	FString StripLeadingBracketPrefix(const FString& RawTitle)
	{
		FString Cleaned = RawTitle;
		Cleaned.TrimStartAndEndInline();

		bool bStripped = true;
		while (bStripped)
		{
			bStripped = false;
			if (Cleaned.StartsWith(TEXT("[")))
			{
				int32 CloseIdx = INDEX_NONE;
				if (Cleaned.FindChar(TEXT(']'), CloseIdx) && CloseIdx > 0)
				{
					Cleaned.RightChopInline(CloseIdx + 1, EAllowShrinking::No);
					Cleaned.TrimStartInline();
					bStripped = true;
				}
			}
			else if (Cleaned.StartsWith(TEXT("【")))
			{
				int32 CloseIdx = INDEX_NONE;
				if (Cleaned.FindChar(TEXT('】'), CloseIdx) && CloseIdx > 0)
				{
					Cleaned.RightChopInline(CloseIdx + 1, EAllowShrinking::No);
					Cleaned.TrimStartInline();
					bStripped = true;
				}
			}
		}

		return Cleaned.IsEmpty() ? RawTitle : Cleaned;
	}

	FString GetEventTypeShortTag(EShiftEventType Type)
	{
		switch (Type)
		{
		case EShiftEventType::TypeA: return TEXT("稳步推进");
		case EShiftEventType::TypeB: return TEXT("翻车倒后");
		case EShiftEventType::TypeC: return TEXT("飞来横事");
		default: return TEXT("职场事件");
		}
	}

	FString GetEventTypeCompactTag(EShiftEventType Type)
	{
		switch (Type)
		{
		case EShiftEventType::TypeA: return TEXT("推进");
		case EShiftEventType::TypeB: return TEXT("翻车");
		case EShiftEventType::TypeC: return TEXT("横事");
		default: return TEXT("事件");
		}
	}

	FString GetColleagueFallbackShortName(EShiftColleagueId Id)
	{
		switch (Id)
		{
		case EShiftColleagueId::Li:    return TEXT("小李");
		case EShiftColleagueId::Zhang: return TEXT("老张");
		case EShiftColleagueId::Chen:  return TEXT("陈哥");
		default: return FString();
		}
	}

	FString FormatSideEffectPreview(const FShiftCardSide& Side, const FString& TargetShortName)
	{
		TArray<FString> Parts;
		if (Side.CardAttribute.KPI != 0)
		{
			Parts.Add(FString::Printf(TEXT("KPI%+d"), Side.CardAttribute.KPI));
		}
		if (Side.CardAttribute.Energy != 0)
		{
			Parts.Add(FString::Printf(TEXT("精力%+d"), Side.CardAttribute.Energy));
		}
		if (Side.CardAttribute.Blame != 0)
		{
			Parts.Add(FString::Printf(TEXT("黑锅%+d"), Side.CardAttribute.Blame));
		}
		if (Side.TargetColleagueId != EShiftColleagueId::None && Side.ColleagueBlame != 0 && !TargetShortName.IsEmpty())
		{
			Parts.Add(FString::Printf(TEXT("%s锅%+d"), *TargetShortName, Side.ColleagueBlame));
		}
		return Parts.IsEmpty() ? TEXT("平稳过渡") : FString::Join(Parts, TEXT(" "));
	}

	FVector2D ComputeCardFanPose(int32 HandIdx, int32 TotalCount)
	{
		if (TotalCount <= 1 || HandIdx < 0)
		{
			return FVector2D::ZeroVector;
		}
		const float Center = static_cast<float>(TotalCount - 1) * 0.5f;
		const float Rel = static_cast<float>(HandIdx) - Center;
		const float AngleDeg = 0.0f;
		const float ArcYOffset = FMath::RoundToFloat(Rel * Rel * 2.5f);
		return FVector2D(AngleDeg, ArcYOffset);
	}

	bool ProjectWorldToCanvasPosition(
		const APlayerController* PC,
		const FVector& WorldPos,
		FVector2D& OutCanvasPos)
	{
		OutCanvasPos = FVector2D::ZeroVector;
		if (!PC)
		{
			return false;
		}
		return UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(PC, WorldPos, OutCanvasPos, true);
	}

	FVector2D ClampCanvasPositionToSafeZone(
		const FVector2D& RawPos,
		const FVector2D& WidgetSize,
		const FVector2D& ViewportLocalSize,
		const FMargin& SafeMargin,
		const FVector2D& Alignment)
	{
		if (ViewportLocalSize.X <= 1.0 || ViewportLocalSize.Y <= 1.0)
		{
			return RawPos;
		}

		const double SafeSizeX = FMath::Max(0.0, WidgetSize.X);
		const double SafeSizeY = FMath::Max(0.0, WidgetSize.Y);
		const double SafeAlignX = FMath::Clamp(Alignment.X, 0.0, 1.0);
		const double SafeAlignY = FMath::Clamp(Alignment.Y, 0.0, 1.0);

		const double MinX = static_cast<double>(SafeMargin.Left) + SafeAlignX * SafeSizeX;
		const double MaxX = ViewportLocalSize.X - static_cast<double>(SafeMargin.Right) - (1.0 - SafeAlignX) * SafeSizeX;
		const double MinY = static_cast<double>(SafeMargin.Top) + SafeAlignY * SafeSizeY;
		const double MaxY = ViewportLocalSize.Y - static_cast<double>(SafeMargin.Bottom) - (1.0 - SafeAlignY) * SafeSizeY;

		const double ClampedX = (MinX <= MaxX)
			? FMath::Clamp(RawPos.X, MinX, MaxX)
			: 0.5 * (MinX + MaxX);
		const double ClampedY = (MinY <= MaxY)
			? FMath::Clamp(RawPos.Y, MinY, MaxY)
			: 0.5 * (MinY + MaxY);

		return FVector2D(FMath::RoundToDouble(ClampedX), FMath::RoundToDouble(ClampedY));
	}

	void ReturnFocusToGameViewport()
	{
		if (FSlateApplication::IsInitialized())
		{
			FSlateApplication::Get().SetAllUserFocusToGameViewport();
		}
	}
}
