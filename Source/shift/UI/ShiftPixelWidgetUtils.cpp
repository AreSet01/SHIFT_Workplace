#include "UI/ShiftPixelWidgetUtils.h"
#include "Algo/Reverse.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
#include "Core/ShiftLocalization.h"
#include "Core/ShiftPlayerController.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/RichTextBlock.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/SlateFontInfo.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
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

	namespace PixelFontRoutingInternal
	{
		static const UObject* ResolveActivePixelFontAsset(const UObject* FontAsset)
		{
			if (!ShiftLoc::IsEN())
			{
				return FontAsset;
			}

			bool bShouldRouteToEN = (FontAsset == nullptr);
			if (!bShouldRouteToEN && IsValid(FontAsset))
			{
				const FString AssetName = FontAsset->GetName();
				bShouldRouteToEN =
					AssetName.Equals(TEXT("Font_ShiftPixel"), ESearchCase::IgnoreCase) ||
					AssetName.Equals(TEXT("F_ShiftPixel"), ESearchCase::IgnoreCase);
			}
			if (!bShouldRouteToEN)
			{
				return FontAsset;
			}

			static TWeakObjectPtr<const UObject> CachedENFont;
			static bool bAttemptedLoad = false;
			if (CachedENFont.IsValid())
			{
				return CachedENFont.Get();
			}
			if (!bAttemptedLoad)
			{
				bAttemptedLoad = true;
				const UObject* Loaded = LoadObject<UObject>(
					nullptr,
					TEXT("/Game/UI/Fonts/Font_ShiftPixel_EN"),
					nullptr,
					LOAD_Quiet | LOAD_NoWarn);
				if (!Loaded)
				{
					Loaded = LoadObject<UObject>(
						nullptr,
						TEXT("/Game/UI/Fonts/F_ShiftPixel_EN"),
						nullptr,
						LOAD_Quiet | LOAD_NoWarn);
				}
				CachedENFont = Loaded;
			}
			return CachedENFont.IsValid() ? CachedENFont.Get() : FontAsset;
		}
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

		FontAsset = PixelFontRoutingInternal::ResolveActivePixelFontAsset(FontAsset);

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

	FSlateFontInfo MakePixelFontInfo(const UObject* FontAsset, float SizePt)
	{
		FontAsset = PixelFontRoutingInternal::ResolveActivePixelFontAsset(FontAsset);

		FSlateFontInfo FontInfo;
		if (const UFont* FontObj = Cast<UFont>(FontAsset))
		{
			FontInfo.FontObject = FontObj;
			FontInfo.CompositeFont.Reset();
		}
		else if (const UFontFace* FaceObj = Cast<UFontFace>(FontAsset))
		{
			FontInfo.FontObject = nullptr;
			TSharedRef<FStandaloneCompositeFont> StandaloneFont = MakeShared<FStandaloneCompositeFont>();
			FTypefaceEntry& Entry = StandaloneFont->DefaultTypeface.Fonts.AddDefaulted_GetRef();
			Entry.Name = NAME_None;
			Entry.Font = FFontData(FaceObj);
			FontInfo.CompositeFont = StandaloneFont;
			FontInfo.TypefaceFontName = NAME_None;
		}
		FontInfo.Size = SizePt;
		return FontInfo;
	}

	UDataTable* CreatePixelRichTextStyleSet(
		UObject* Outer,
		const UObject* FontAsset,
		float SizePt,
		const FLinearColor& DefaultColor,
		bool bDarkSurface,
		const FVector2D& ShadowOffset,
		const FLinearColor& ShadowColor)
	{
		FontAsset = PixelFontRoutingInternal::ResolveActivePixelFontAsset(FontAsset);

		UDataTable* StyleTable = NewObject<UDataTable>(Outer ? Outer : GetTransientPackage());
		if (!StyleTable)
		{
			return nullptr;
		}
		StyleTable->RowStruct = FRichTextStyleRow::StaticStruct();

		const FSlateFontInfo BaseFont = MakePixelFontInfo(FontAsset, SizePt);
		const FLinearColor EffShadowCol = ShadowOffset.IsNearlyZero() ? FLinearColor::Transparent : ShadowColor;

		auto AddRowStyle = [StyleTable, &BaseFont](
			const FName RowName,
			const FLinearColor& TextCol,
			const FVector2D& InShadowOffset,
			const FLinearColor& InShadowColor)
		{
			FRichTextStyleRow Row;
			Row.TextStyle = FTextBlockStyle::GetDefault();
			Row.TextStyle.SetFont(BaseFont);
			Row.TextStyle.SetColorAndOpacity(FSlateColor(TextCol));
			Row.TextStyle.SetShadowOffset(InShadowOffset);
			Row.TextStyle.SetShadowColorAndOpacity(InShadowColor);
			StyleTable->AddRow(RowName, Row);
		};

		// Default: 主正文
		AddRowStyle(FName(TEXT("Default")), DefaultColor, ShadowOffset, EffShadowCol);

		// kw: 行动/业务/危机关键词（浅米纸上用高对比炽绯红，深紫底上用亮黄铜金 + 硬阴影）
		const FLinearColor KwColor = bDarkSurface
			? ShiftPixelStyle::BrassGold()
			: ShiftPixelStyle::CrimsonTag();
		const FVector2D KwShadow = bDarkSurface
			? FVector2D(1.0f, 1.0f)
			: FVector2D(0.0f, 0.0f);
		const FLinearColor KwShadowCol = bDarkSurface
			? FLinearColor(0.0f, 0.0f, 0.0f, 0.92f)
			: FLinearColor::Transparent;
		AddRowStyle(FName(TEXT("kw")), KwColor, KwShadow, KwShadowCol);

		// warn: 警示/扣分/反噬关键词
		const FLinearColor WarnColor = bDarkSurface
			? ShiftPixelStyle::Red()
			: ShiftPixelStyle::CrimsonDark();
		AddRowStyle(FName(TEXT("warn")), WarnColor, KwShadow, KwShadowCol);

		// col: 同事姓名提示（浅底深紫蓝，深底冰青蓝，一眼定位涉事同事）
		const FLinearColor ColColor = bDarkSurface
			? ShiftPixelStyle::SkyLight()
			: ShiftPixelStyle::PillPurple();
		AddRowStyle(FName(TEXT("col")), ColColor, KwShadow, KwShadowCol);

		// dim: 次要弱化文案（如风味副句或展开提示）
		const FLinearColor DimColor = bDarkSurface
			? ShiftPixelStyle::Muted()
			: ShiftPixelStyle::Dim();
		AddRowStyle(FName(TEXT("dim")), DimColor, FVector2D::ZeroVector, FLinearColor::Transparent);

		return StyleTable;
	}

	FString EscapeRichTextMarkup(const FString& RawText)
	{
		FString Escaped = RawText;
		Escaped.ReplaceInline(TEXT("&"), TEXT("&amp;"), ESearchCase::CaseSensitive);
		Escaped.ReplaceInline(TEXT("<"), TEXT("&lt;"), ESearchCase::CaseSensitive);
		Escaped.ReplaceInline(TEXT(">"), TEXT("&gt;"), ESearchCase::CaseSensitive);
		return Escaped;
	}

	namespace RichKeywordInternal
	{
		static TArray<FShiftRichKeywordRule>& GetRulesStorage()
		{
			static TArray<FShiftRichKeywordRule> Rules;
			return Rules;
		}

		static bool IsSupportedInlineRichTag(const FString& TagName)
		{
			return TagName == TEXT("kw") || TagName == TEXT("warn") || TagName == TEXT("col") || TagName == TEXT("dim");
		}

		/** 若配表文案中已手写 <kw>...</> / <warn>...</> / <col>...</> / <dim>...</>，保留合法标签并对外部尖括号安全转义 */
		static bool TryFormatPreservingInlineTags(const FString& Clean, FString& OutMarkup)
		{
			if (!Clean.Contains(TEXT("<")) || !Clean.Contains(TEXT("</>")))
			{
				return false;
			}

			FString Result;
			Result.Reserve(Clean.Len() + 16);
			int32 Cursor = 0;
			int32 ValidTagCount = 0;

			while (Cursor < Clean.Len())
			{
				const int32 OpenLt = Clean.Find(TEXT("<"), ESearchCase::CaseSensitive, ESearchDir::FromStart, Cursor);
				if (OpenLt == INDEX_NONE)
				{
					Result += EscapeRichTextMarkup(Clean.Mid(Cursor));
					break;
				}

				const int32 OpenGt = Clean.Find(TEXT(">"), ESearchCase::CaseSensitive, ESearchDir::FromStart, OpenLt + 1);
				if (OpenGt == INDEX_NONE)
				{
					Result += EscapeRichTextMarkup(Clean.Mid(Cursor));
					break;
				}

				const FString TagName = Clean.Mid(OpenLt + 1, OpenGt - OpenLt - 1);
				if (IsSupportedInlineRichTag(TagName))
				{
					const int32 ClosePos = Clean.Find(TEXT("</>"), ESearchCase::CaseSensitive, ESearchDir::FromStart, OpenGt + 1);
					if (ClosePos != INDEX_NONE)
					{
						if (OpenLt > Cursor)
						{
							Result += EscapeRichTextMarkup(Clean.Mid(Cursor, OpenLt - Cursor));
						}
						const FString Inner = Clean.Mid(OpenGt + 1, ClosePos - OpenGt - 1);
						Result += FString::Printf(TEXT("<%s>%s</>"), *TagName, *EscapeRichTextMarkup(Inner));
						Cursor = ClosePos + 3;
						++ValidTagCount;
						continue;
					}
				}

				Result += EscapeRichTextMarkup(Clean.Mid(Cursor, OpenLt - Cursor + 1));
				Cursor = OpenLt + 1;
			}

			if (ValidTagCount > 0)
			{
				OutMarkup = MoveTemp(Result);
				return true;
			}
			return false;
		}
	}

	void SetRichKeywordRules(const TArray<FShiftRichKeywordRule>& InRules)
	{
		RichKeywordInternal::GetRulesStorage() = InRules;
	}

	FString FormatRichKeywords(const FString& RawText, int32 MaxHighlights)
	{
		const FString Clean = SanitizePixelString(RawText);
		if (Clean.IsEmpty())
		{
			return FString();
		}

		FString ManualMarkup;
		if (RichKeywordInternal::TryFormatPreservingInlineTags(Clean, ManualMarkup))
		{
			return ManualMarkup;
		}

		const TArray<FShiftRichKeywordRule>& Rules = RichKeywordInternal::GetRulesStorage();
		if (MaxHighlights <= 0 || Rules.IsEmpty())
		{
			return EscapeRichTextMarkup(Clean);
		}

		struct FSpan
		{
			int32 Start = 0;
			int32 End = 0;
			FString Tag;
		};

		TArray<FSpan> Chosen;
		Chosen.Reserve(MaxHighlights);

		auto IsAsciiIdentChar = [](TCHAR Ch) -> bool
		{
			return (Ch >= TEXT('A') && Ch <= TEXT('Z'))
				|| (Ch >= TEXT('a') && Ch <= TEXT('z'))
				|| (Ch >= TEXT('0') && Ch <= TEXT('9'))
				|| Ch == TEXT('_');
		};
		auto IsPureAsciiKeyword = [](const FString& Keyword) -> bool
		{
			for (int32 Idx = 0; Idx < Keyword.Len(); ++Idx)
			{
				if (static_cast<uint32>(Keyword[Idx]) > 0x7Fu)
				{
					return false;
				}
			}
			return true;
		};

		for (const FShiftRichKeywordRule& Rule : Rules)
		{
			if (Chosen.Num() >= MaxHighlights)
			{
				break;
			}
			const int32 TermLen = Rule.Keyword.Len();
			if (TermLen <= 0 || Rule.StyleTag.IsNone())
			{
				continue;
			}
			const bool bAsciiRule = IsPureAsciiKeyword(Rule.Keyword);
			const ESearchCase::Type SearchCase = bAsciiRule ? ESearchCase::IgnoreCase : ESearchCase::CaseSensitive;
			int32 SearchFrom = 0;
			while (SearchFrom < Clean.Len())
			{
				const int32 FoundIdx = Clean.Find(Rule.Keyword, SearchCase, ESearchDir::FromStart, SearchFrom);
				if (FoundIdx == INDEX_NONE)
				{
					break;
				}
				const int32 FoundEnd = FoundIdx + TermLen;
				bool bValidBoundary = true;
				if (bAsciiRule)
				{
					const bool bPrevIdent = (FoundIdx > 0) && IsAsciiIdentChar(Clean[FoundIdx - 1]);
					const bool bNextIdent = (FoundEnd < Clean.Len()) && IsAsciiIdentChar(Clean[FoundEnd]);
					if (bPrevIdent || bNextIdent)
					{
						bValidBoundary = false;
					}
				}
				bool bOverlaps = false;
				if (bValidBoundary)
				{
					for (const FSpan& Existing : Chosen)
					{
						if (!(FoundEnd <= Existing.Start || FoundIdx >= Existing.End))
						{
							bOverlaps = true;
							break;
						}
					}
				}
				if (bValidBoundary && !bOverlaps)
				{
					Chosen.Add({ FoundIdx, FoundEnd, Rule.StyleTag.ToString() });
					break; // 同一个关键词本句最多高亮 1 次，保持画面克制干净
				}
				SearchFrom = FoundIdx + 1;
			}
		}

		if (Chosen.IsEmpty())
		{
			return EscapeRichTextMarkup(Clean);
		}

		Chosen.Sort([](const FSpan& A, const FSpan& B) { return A.Start < B.Start; });

		FString Out;
		Out.Reserve(Clean.Len() + Chosen.Num() * 12);
		int32 Cursor = 0;
		for (const FSpan& S : Chosen)
		{
			if (S.Start > Cursor)
			{
				Out += EscapeRichTextMarkup(Clean.Mid(Cursor, S.Start - Cursor));
			}
			Out += FString::Printf(TEXT("<%s>%s</>"), *S.Tag, *EscapeRichTextMarkup(Clean.Mid(S.Start, S.End - S.Start)));
			Cursor = S.End;
		}
		if (Cursor < Clean.Len())
		{
			Out += EscapeRichTextMarkup(Clean.Mid(Cursor));
		}
		return Out;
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
			Theme ? Theme->GetActivePixelFont() : nullptr,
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

	UBorder* AppendPixelIconChipPill(
		UWidgetTree* ActiveTree,
		UHorizontalBox* TargetBox,
		const UShiftUIThemeDataAsset* Theme,
		UTexture2D* IconTex,
		const FVector2D& IconSize,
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
		UHorizontalBox* InnerRow = ActiveTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		UTextBlock* ChipText = ActiveTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		if (!PillBorder || !InnerRow || !ChipText)
		{
			return nullptr;
		}

		ApplyChipPill(PillBorder, Theme, FillColor, PillPadding);
		PillBorder->SetVisibility(ESlateVisibility::HitTestInvisible);
		InnerRow->SetVisibility(ESlateVisibility::HitTestInvisible);

		if (IconTex && IconSize.X > 0.0 && IconSize.Y > 0.0)
		{
			if (UImage* IconImg = ActiveTree->ConstructWidget<UImage>(UImage::StaticClass()))
			{
				ApplyCrispImage(IconImg, IconTex, IconSize);
				IconImg->SetVisibility(ESlateVisibility::HitTestInvisible);
				if (UHorizontalBoxSlot* IconSlot = InnerRow->AddChildToHorizontalBox(IconImg))
				{
					IconSlot->SetVerticalAlignment(VAlign_Center);
					IconSlot->SetPadding(FMargin(0.0f, 0.0f, 3.0f, 0.0f));
				}
			}
		}

		ChipText->SetText(FText::FromString(SanitizePixelString(Label)));
		ChipText->SetColorAndOpacity(FSlateColor(TextColor));
		ChipText->SetVisibility(ESlateVisibility::HitTestInvisible);
		ApplyPixelTextStyle(
			ChipText,
			Theme ? Theme->GetActivePixelFont() : nullptr,
			FontSizePt,
			FVector2D(1.0f, 1.0f));
		if (UHorizontalBoxSlot* TextSlot = InnerRow->AddChildToHorizontalBox(ChipText))
		{
			TextSlot->SetVerticalAlignment(VAlign_Center);
		}

		PillBorder->SetContent(InnerRow);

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
		Work.ReplaceInline(TEXT("\u2018"), TEXT("'"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("\u2019"), TEXT("'"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("\u201C"), TEXT("\""), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("\u201D"), TEXT("\""), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("\u2014"), TEXT("--"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("▶"), TEXT(">>"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("⏭"), TEXT(">>"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("✓"), ShiftLoc::Pick(TEXT("DONE"), TEXT("已应对")), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("✅"), ShiftLoc::Pick(TEXT("DONE"), TEXT("已应对")), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("⇄"), TEXT("<->"), ESearchCase::CaseSensitive);
		Work.ReplaceInline(TEXT("⚡"), ShiftLoc::Pick(TEXT("SHIFT!"), TEXT("变脸!")), ESearchCase::CaseSensitive);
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

	namespace BalancedWrapInternal
	{
		static bool IsNoLineStartPunct(TCHAR Ch)
		{
			switch (Ch)
			{
			case TEXT('，'): case TEXT('。'): case TEXT('！'): case TEXT('？'):
			case TEXT('：'): case TEXT('；'): case TEXT('、'): case TEXT('）'):
			case TEXT('】'): case TEXT('》'): case TEXT('」'): case TEXT('』'):
			case TEXT('.'): case TEXT(','): case TEXT('!'): case TEXT('?'):
			case TEXT(':'): case TEXT(';'): case TEXT(')'): case TEXT(']'):
				return true;
			default:
				return false;
			}
		}

		static bool IsNoLineEndPunct(TCHAR Ch)
		{
			switch (Ch)
			{
			case TEXT('（'): case TEXT('【'): case TEXT('《'):
			case TEXT('「'): case TEXT('『'): case TEXT('('): case TEXT('['):
				return true;
			default:
				return false;
			}
		}

		static float GetCharVisualUnits(TCHAR Ch)
		{
			if (ShiftLoc::IsEN())
			{
				if (Ch == TEXT(' '))
				{
					return 0.36f;
				}
				switch (Ch)
				{
				case TEXT('i'): case TEXT('l'): case TEXT('!'):
				case TEXT('.'): case TEXT('\''): case TEXT(':'):
					return 0.30f;
				case TEXT('m'): case TEXT('w'): case TEXT('M'): case TEXT('W'):
					return 0.62f;
				default:
					break;
				}
				if (Ch >= TEXT('A') && Ch <= TEXT('Z'))
				{
					return 0.54f;
				}
				if (static_cast<uint32>(Ch) <= 0x7Fu)
				{
					return 0.46f;
				}
				return 1.0f;
			}

			if (Ch == TEXT(' '))
			{
				return 0.45f;
			}
			if (static_cast<uint32>(Ch) <= 0x7Fu)
			{
				return 0.55f;
			}
			return 1.0f;
		}

		static bool IsAsciiWordChar(TCHAR Ch)
		{
			return static_cast<uint32>(Ch) <= 0x7Fu
				&& Ch != TEXT(' ')
				&& !IsNoLineStartPunct(Ch)
				&& !IsNoLineEndPunct(Ch);
		}

		static bool IsPreferredBreakPunct(TCHAR Ch)
		{
			switch (Ch)
			{
			case TEXT('，'): case TEXT('。'): case TEXT('！'): case TEXT('？'):
			case TEXT('：'): case TEXT('；'): case TEXT('、'): case TEXT(':'):
				return true;
			default:
				return false;
			}
		}

		static bool IsMeasureWordChar(TCHAR Ch)
		{
			switch (Ch)
			{
			case TEXT('位'): case TEXT('张'): case TEXT('点'): case TEXT('格'):
			case TEXT('次'): case TEXT('个'): case TEXT('天'):
				return true;
			default:
				return false;
			}
		}

		struct FBalancedToken
		{
			FString Text;
			float Width = 0.0f;
			bool bFollowedBySpace = false;
		};

		static float ComputeStrUnits(const FString& Str)
		{
			float Sum = 0.0f;
			for (int32 Idx = 0; Idx < Str.Len(); ++Idx)
			{
				Sum += GetCharVisualUnits(Str[Idx]);
			}
			return Sum;
		}

		static FString BalanceSingleParagraph(const FString& Paragraph, float MaxUnits)
		{
			FString Trimmed = Paragraph;
			Trimmed.TrimStartAndEndInline();
			if (Trimmed.IsEmpty() || MaxUnits < 2.0f)
			{
				return Trimmed;
			}

			// 1. 拆分为原子词块（ASCII 词/数值保持完整，避头标点附前，避尾标点附后）
			TArray<FBalancedToken> Tokens;
			const int32 Len = Trimmed.Len();
			int32 Pos = 0;
			while (Pos < Len)
			{
				if (Trimmed[Pos] == TEXT(' '))
				{
					if (Tokens.Num() > 0)
					{
						Tokens.Last().bFollowedBySpace = true;
					}
					++Pos;
					continue;
				}

				FString TokStr;
				if (IsAsciiWordChar(Trimmed[Pos]))
				{
					const int32 Start = Pos;
					while (Pos < Len && IsAsciiWordChar(Trimmed[Pos]))
					{
						++Pos;
					}
					TokStr = Trimmed.Mid(Start, Pos - Start);
				}
				else
				{
					TokStr.AppendChar(Trimmed[Pos]);
					++Pos;
				}

				// 避头标点直接粘附到当前词块尾部
				while (Pos < Len && IsNoLineStartPunct(Trimmed[Pos]))
				{
					TokStr.AppendChar(Trimmed[Pos]);
					++Pos;
				}

				// 若上一词块以避尾左括号结尾且中间无空格，将当前词块合并到其后
				if (Tokens.Num() > 0 &&
					!Tokens.Last().bFollowedBySpace &&
					!Tokens.Last().Text.IsEmpty() &&
					IsNoLineEndPunct(Tokens.Last().Text[Tokens.Last().Text.Len() - 1]))
				{
					Tokens.Last().Text += TokStr;
					Tokens.Last().Width += ComputeStrUnits(TokStr);
				}
				else
				{
					FBalancedToken NewTok;
					NewTok.Text = MoveTemp(TokStr);
					NewTok.Width = ComputeStrUnits(NewTok.Text);
					NewTok.bFollowedBySpace = false;
					Tokens.Add(MoveTemp(NewTok));
				}
			}

			const int32 N = Tokens.Num();
			if (N <= 1)
			{
				return Trimmed;
			}

			// 统计每个词块结束后的中文/英文圆方括号嵌套深度，避免强拆短括号组（如 （4 -> 5 格）、【濒死摸鱼锁血】）
			TArray<int32> BracketDepthAfter;
			BracketDepthAfter.SetNumZeroed(N);
			int32 CurDepth = 0;
			for (int32 Idx = 0; Idx < N; ++Idx)
			{
				const FString& TStr = Tokens[Idx].Text;
				for (int32 CIdx = 0; CIdx < TStr.Len(); ++CIdx)
				{
					const TCHAR C = TStr[CIdx];
					if (C == TEXT('（') || C == TEXT('【') || C == TEXT('('))
					{
						++CurDepth;
					}
					else if (C == TEXT('）') || C == TEXT('】') || C == TEXT(')'))
					{
						CurDepth = FMath::Max(0, CurDepth - 1);
					}
				}
				BracketDepthAfter[Idx] = CurDepth;
			}

			const float SpaceUnit = GetCharVisualUnits(TEXT(' '));
			auto MeasureLine = [&Tokens, SpaceUnit](int32 StartIdx, int32 EndExclusive) -> float
			{
				float Width = 0.0f;
				for (int32 Idx = StartIdx; Idx < EndExclusive; ++Idx)
				{
					Width += Tokens[Idx].Width;
					if (Idx + 1 < EndExclusive && Tokens[Idx].bFollowedBySpace)
					{
						Width += SpaceUnit;
					}
				}
				return Width;
			};

			const float TotalWidth = MeasureLine(0, N);
			if (TotalWidth <= MaxUnits)
			{
				return Trimmed;
			}

			// 2. 贪心计算最少所需行数 MinLines，防止把 2 行内容拉成 3 行
			int32 MinLines = 1;
			float CurLineW = 0.0f;
			for (int32 Idx = 0; Idx < N; ++Idx)
			{
				if (Tokens[Idx].Width > MaxUnits)
				{
					// 单个不可拆词块即超宽时回退原文本交由 Slate 兜底
					return Trimmed;
				}
				const float SpaceAdd = (CurLineW > 0.0f && Idx > 0 && Tokens[Idx - 1].bFollowedBySpace) ? SpaceUnit : 0.0f;
				if (CurLineW > 0.0f && (CurLineW + SpaceAdd + Tokens[Idx].Width) > MaxUnits)
				{
					++MinLines;
					CurLineW = Tokens[Idx].Width;
				}
				else
				{
					CurLineW += SpaceAdd + Tokens[Idx].Width;
				}
			}

			// 3. 动态规划求 MinLines 行下的最优均衡折行
			const float TargetWidth = TotalWidth / static_cast<float>(MinLines);
			constexpr float InfCost = 1e18f;
			const int32 Stride = N + 1;
			TArray<float> DP;
			TArray<int32> Prev;
			DP.Init(InfCost, (MinLines + 1) * Stride);
			Prev.Init(INDEX_NONE, (MinLines + 1) * Stride);
			DP[0] = 0.0f;

			for (int32 LineIdx = 1; LineIdx <= MinLines; ++LineIdx)
			{
				for (int32 EndIdx = LineIdx; EndIdx <= N; ++EndIdx)
				{
					float BestCost = InfCost;
					int32 BestStart = INDEX_NONE;

					for (int32 StartIdx = LineIdx - 1; StartIdx < EndIdx; ++StartIdx)
					{
						const float PrevCost = DP[(LineIdx - 1) * Stride + StartIdx];
						if (PrevCost >= InfCost * 0.5f)
						{
							continue;
						}

						const float LineW = MeasureLine(StartIdx, EndIdx);
						if (LineW > MaxUnits)
						{
							continue;
						}

						const float Diff = LineW - TargetWidth;
						float StepCost = Diff * Diff;

						// 上宽下窄倒金字塔平局偏好：避免 4字+5字 或 5字+5.5字 造成“第一行偏右缩进一格”的观感
						if (LineIdx < MinLines && LineW < TargetWidth)
						{
							StepCost += (TargetWidth - LineW) * 2.2f;
						}
						else if (LineIdx == MinLines && LineW > TargetWidth)
						{
							StepCost += (LineW - TargetWidth) * 2.2f;
						}

						// 强惩罚 2~3 字极短孤行
						if (LineW < 3.6f)
						{
							StepCost += (3.6f - LineW) * 40.0f;
						}

						if (EndIdx < N)
						{
							const FString& LastTokStr = Tokens[EndIdx - 1].Text;
							const FString& NextTokStr = Tokens[EndIdx].Text;
							const TCHAR LastCh = LastTokStr[LastTokStr.Len() - 1];
							const TCHAR NextCh = NextTokStr[0];

							if (IsPreferredBreakPunct(LastCh))
							{
								StepCost -= 10.0f;
							}
							else if (LastCh == TEXT('）') || LastCh == TEXT('】') || NextCh == TEXT('（') || NextCh == TEXT('【'))
							{
								StepCost -= 4.0f;
							}
							else if (Tokens[EndIdx - 1].bFollowedBySpace)
							{
								StepCost -= 1.5f;
							}

							if (BracketDepthAfter[EndIdx - 1] > 0)
							{
								StepCost += 12.0f;
							}

							if (FChar::IsDigit(LastCh) && IsMeasureWordChar(NextCh))
							{
								StepCost += 8.0f;
							}
						}

						const float TotalCost = PrevCost + StepCost;
						if (TotalCost < BestCost)
						{
							BestCost = TotalCost;
							BestStart = StartIdx;
						}
					}

					DP[LineIdx * Stride + EndIdx] = BestCost;
					Prev[LineIdx * Stride + EndIdx] = BestStart;
				}
			}

			if (DP[MinLines * Stride + N] >= InfCost * 0.5f)
			{
				return Trimmed;
			}

			TArray<FString> OutLines;
			OutLines.Reserve(MinLines);
			int32 Cursor = N;
			for (int32 LineIdx = MinLines; LineIdx >= 1; --LineIdx)
			{
				const int32 StartIdx = Prev[LineIdx * Stride + Cursor];
				if (StartIdx == INDEX_NONE)
				{
					return Trimmed;
				}
				FString LineStr;
				for (int32 Idx = StartIdx; Idx < Cursor; ++Idx)
				{
					LineStr += Tokens[Idx].Text;
					if (Idx + 1 < Cursor && Tokens[Idx].bFollowedBySpace)
					{
						LineStr.AppendChar(TEXT(' '));
					}
				}
				OutLines.Add(MoveTemp(LineStr));
				Cursor = StartIdx;
			}

			Algo::Reverse(OutLines);
			return FString::Join(OutLines, TEXT("\n"));
		}
	}

	FString FormatBalancedLines(const FString& InText, float MaxVisualUnitsPerLine)
	{
		if (InText.IsEmpty() || MaxVisualUnitsPerLine < 2.0f)
		{
			return InText;
		}

		FString Normalized = InText;
		Normalized.ReplaceInline(TEXT("\r\n"), TEXT("\n"), ESearchCase::CaseSensitive);
		Normalized.ReplaceInline(TEXT("\r"), TEXT("\n"), ESearchCase::CaseSensitive);

		TArray<FString> Paragraphs;
		Normalized.ParseIntoArray(Paragraphs, TEXT("\n"), false);
		for (FString& Para : Paragraphs)
		{
			Para = BalancedWrapInternal::BalanceSingleParagraph(Para, MaxVisualUnitsPerLine);
		}
		return FString::Join(Paragraphs, TEXT("\n"));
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

	FString StripColleagueSuffix(const FString& RawName)
	{
		FString Cleaned = RawName;
		Cleaned.TrimStartAndEndInline();
		static const TCHAR* Suffixes[] = {
			TEXT(" · 小李"), TEXT(" · 老张"), TEXT(" · 陈哥"), TEXT(" · 陈总"), TEXT(" · 陈"), TEXT(" · 王哥"),
			TEXT("·小李"),   TEXT("·老张"),   TEXT("·陈哥"),   TEXT("·陈总"),   TEXT("·陈"),   TEXT("·王哥"),
			TEXT(" · Leo"),  TEXT(" · Hank"), TEXT(" · Chad"),
			TEXT("·Leo"),    TEXT("·Hank"),   TEXT("·Chad")
		};
		for (const TCHAR* Suffix : Suffixes)
		{
			if (Cleaned.RemoveFromEnd(Suffix, ESearchCase::IgnoreCase))
			{
				break;
			}
		}
		Cleaned.TrimEndInline();
		return Cleaned;
	}

	FString GetEventTypeShortTag(EShiftEventType Type)
	{
		switch (Type)
		{
		case EShiftEventType::TypeA: return ShiftLoc::Str(TEXT("STEADY PUSH"), TEXT("稳步推进"));
		case EShiftEventType::TypeB: return ShiftLoc::Str(TEXT("DUMPSTER FIRE"), TEXT("翻车倒后"));
		case EShiftEventType::TypeC: return ShiftLoc::Str(TEXT("RANDOM NOISE"), TEXT("飞来横事"));
		default: return ShiftLoc::Str(TEXT("WORK EVENT"), TEXT("职场事件"));
		}
	}

	FString GetEventTypeCompactTag(EShiftEventType Type)
	{
		switch (Type)
		{
		case EShiftEventType::TypeA: return ShiftLoc::Str(TEXT("PUSH"), TEXT("推进"));
		case EShiftEventType::TypeB: return ShiftLoc::Str(TEXT("FIRE"), TEXT("翻车"));
		case EShiftEventType::TypeC: return ShiftLoc::Str(TEXT("NOISE"), TEXT("横事"));
		default: return ShiftLoc::Str(TEXT("EVENT"), TEXT("事件"));
		}
	}

	FString GetColleagueFallbackShortName(EShiftColleagueId Id)
	{
		switch (Id)
		{
		case EShiftColleagueId::Li:    return ShiftLoc::Str(TEXT("Leo"), TEXT("小李"));
		case EShiftColleagueId::Zhang: return ShiftLoc::Str(TEXT("Hank"), TEXT("老张"));
		case EShiftColleagueId::Chen:  return ShiftLoc::Str(TEXT("Chad"), TEXT("陈哥"));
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
			Parts.Add(ShiftLoc::IsEN()
				? FString::Printf(TEXT("SAN%+d"), Side.CardAttribute.Energy)
				: FString::Printf(TEXT("精力%+d"), Side.CardAttribute.Energy));
		}
		if (Side.CardAttribute.Blame != 0)
		{
			Parts.Add(ShiftLoc::IsEN()
				? FString::Printf(TEXT("BLAME%+d"), Side.CardAttribute.Blame)
				: FString::Printf(TEXT("黑锅%+d"), Side.CardAttribute.Blame));
		}
		if (Side.TargetColleagueId != EShiftColleagueId::None && Side.ColleagueBlame != 0 && !TargetShortName.IsEmpty())
		{
			Parts.Add(ShiftLoc::IsEN()
				? FString::Printf(TEXT("%s Blame%+d"), *TargetShortName, Side.ColleagueBlame)
				: FString::Printf(TEXT("%s锅%+d"), *TargetShortName, Side.ColleagueBlame));
		}
		return Parts.IsEmpty() ? ShiftLoc::Str(TEXT("Steady"), TEXT("平稳过渡")) : FString::Join(Parts, TEXT(" "));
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
			if (GEngine && GEngine->GameViewport)
			{
				if (UWorld* World = GEngine->GameViewport->GetWorld())
				{
					if (AShiftPlayerController* ShiftPC = Cast<AShiftPlayerController>(World->GetFirstPlayerController()))
					{
						ShiftPC->ApplyViewportMouseLock();
					}
				}
			}
		}
	}

	namespace UIAudioInternal
	{
		struct FTrackedButtonEntry
		{
			TWeakObjectPtr<UButton> Button;
			float PitchBias = 1.0f;
		};

		static TMap<TWeakObjectPtr<UButton>, bool> GPrevHoverStates;
		static TMap<TWeakObjectPtr<const UObject>, TArray<FTrackedButtonEntry>> GOwnerTrackedButtons;
		static double GLastHoverSFXRealTime = -10.0;

		static TWeakObjectPtr<USoundBase> GCachedUIHover;
		static TWeakObjectPtr<USoundBase> GCachedUIClick;
		static TWeakObjectPtr<USoundBase> GCachedUICancel;
		static TWeakObjectPtr<USoundBase> GCachedClockPunch;

		static USoundBase* LoadCachedUISound(TWeakObjectPtr<USoundBase>& CacheSlot, const TCHAR* AssetPath)
		{
			if (USoundBase* Existing = CacheSlot.Get())
			{
				return Existing;
			}
			if (USoundBase* Loaded = LoadObject<USoundBase>(nullptr, AssetPath, nullptr, LOAD_NoWarn | LOAD_Quiet))
			{
				CacheSlot = Loaded;
				return Loaded;
			}
			return nullptr;
		}

		static float ResolveMasterSFXVolume(const UObject* WorldContextObject)
		{
			if (GEngine && WorldContextObject)
			{
				if (const UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull))
				{
					if (const UGameInstance* GI = World->GetGameInstance())
					{
						if (const UShiftGameSubsystem* GS = GI->GetSubsystem<UShiftGameSubsystem>())
						{
							return GS->GetSFXVolume();
						}
					}
				}
			}
			return 1.0f;
		}

		static void PruneStaleHoverEntries()
		{
			if (GPrevHoverStates.Num() > 96)
			{
				for (auto It = GPrevHoverStates.CreateIterator(); It; ++It)
				{
					if (!It.Key().IsValid())
					{
						It.RemoveCurrent();
					}
				}
			}
		}
	}

	void PlayUISound(
		const UObject* WorldContextObject,
		const UShiftUIThemeDataAsset* Theme,
		EShiftUISoundKind Kind,
		float VolumeMultiplier,
		float PitchBias)
	{
		if (!WorldContextObject)
		{
			return;
		}

		const float MasterVolume = UIAudioInternal::ResolveMasterSFXVolume(WorldContextObject);
		const float EffectiveVolume = VolumeMultiplier * MasterVolume;
		if (EffectiveVolume <= KINDA_SMALL_NUMBER)
		{
			return;
		}

		USoundBase* SoundToPlay = nullptr;
		float FinalPitch = PitchBias;

		switch (Kind)
		{
		case EShiftUISoundKind::Hover:
		{
			const double NowSec = FPlatformTime::Seconds();
			if ((NowSec - UIAudioInternal::GLastHoverSFXRealTime) < 0.038)
			{
				return;
			}
			UIAudioInternal::GLastHoverSFXRealTime = NowSec;
			SoundToPlay = UIAudioInternal::LoadCachedUISound(
				UIAudioInternal::GCachedUIHover,
				TEXT("/Game/Audio/SFX/SW_SFX_UIHover.SW_SFX_UIHover"));
			if (!SoundToPlay && Theme && !Theme->SFX_CardHover.IsNull())
			{
				SoundToPlay = Theme->SFX_CardHover.LoadSynchronous();
			}
			FinalPitch *= FMath::FRandRange(0.97f, 1.05f);
			break;
		}
		case EShiftUISoundKind::CardHover:
		{
			const double NowSec = FPlatformTime::Seconds();
			if ((NowSec - UIAudioInternal::GLastHoverSFXRealTime) < 0.035)
			{
				return;
			}
			UIAudioInternal::GLastHoverSFXRealTime = NowSec;
			if (Theme && !Theme->SFX_CardHover.IsNull())
			{
				SoundToPlay = Theme->SFX_CardHover.LoadSynchronous();
			}
			if (!SoundToPlay)
			{
				SoundToPlay = UIAudioInternal::LoadCachedUISound(
					UIAudioInternal::GCachedUIHover,
					TEXT("/Game/Audio/SFX/SW_SFX_UIHover.SW_SFX_UIHover"));
			}
			FinalPitch *= FMath::FRandRange(0.97f, 1.04f);
			break;
		}
		case EShiftUISoundKind::Click:
			SoundToPlay = UIAudioInternal::LoadCachedUISound(
				UIAudioInternal::GCachedUIClick,
				TEXT("/Game/Audio/SFX/SW_SFX_UIClick.SW_SFX_UIClick"));
			if (!SoundToPlay && Theme && !Theme->SFX_UIConfirm.IsNull())
			{
				SoundToPlay = Theme->SFX_UIConfirm.LoadSynchronous();
			}
			FinalPitch *= FMath::FRandRange(0.97f, 1.04f);
			break;

		case EShiftUISoundKind::Confirm:
			if (Theme && !Theme->SFX_UIConfirm.IsNull())
			{
				SoundToPlay = Theme->SFX_UIConfirm.LoadSynchronous();
			}
			if (!SoundToPlay)
			{
				SoundToPlay = UIAudioInternal::LoadCachedUISound(
					UIAudioInternal::GCachedUIClick,
					TEXT("/Game/Audio/SFX/SW_SFX_UIClick.SW_SFX_UIClick"));
			}
			break;

		case EShiftUISoundKind::Cancel:
			SoundToPlay = UIAudioInternal::LoadCachedUISound(
				UIAudioInternal::GCachedUICancel,
				TEXT("/Game/Audio/SFX/SW_SFX_UICancel.SW_SFX_UICancel"));
			if (!SoundToPlay && Theme && !Theme->SFX_UIConfirm.IsNull())
			{
				SoundToPlay = Theme->SFX_UIConfirm.LoadSynchronous();
				FinalPitch *= 0.84f;
			}
			FinalPitch *= FMath::FRandRange(0.97f, 1.03f);
			break;

		case EShiftUISoundKind::ClockPunch:
			SoundToPlay = UIAudioInternal::LoadCachedUISound(
				UIAudioInternal::GCachedClockPunch,
				TEXT("/Game/Audio/SFX/SW_SFX_ClockPunch.SW_SFX_ClockPunch"));
			if (!SoundToPlay && Theme && !Theme->SFX_UIConfirm.IsNull())
			{
				SoundToPlay = Theme->SFX_UIConfirm.LoadSynchronous();
			}
			FinalPitch *= FMath::FRandRange(0.98f, 1.03f);
			break;

		default:
			break;
		}

		if (SoundToPlay)
		{
			UGameplayStatics::PlaySound2D(WorldContextObject, SoundToPlay, EffectiveVolume, FinalPitch);
		}
	}

	void TrackButtonHoverSFX(
		const UObject* WorldContextObject,
		const UShiftUIThemeDataAsset* Theme,
		UButton* Button,
		bool bCanInteract,
		float PitchBias,
		bool bUseCardHoverSound)
	{
		if (!Button)
		{
			return;
		}

		UIAudioInternal::PruneStaleHoverEntries();
		const bool bNowHovered = bCanInteract && Button->IsVisible() && Button->GetIsEnabled() && Button->IsHovered() && !Button->IsPressed();
		bool& bPrevHovered = UIAudioInternal::GPrevHoverStates.FindOrAdd(Button);
		if (bNowHovered && !bPrevHovered)
		{
			PlayUISound(
				WorldContextObject,
				Theme,
				bUseCardHoverSound ? EShiftUISoundKind::CardHover : EShiftUISoundKind::Hover,
				bUseCardHoverSound ? 0.78f : 0.82f,
				PitchBias);
		}
		bPrevHovered = bNowHovered;
	}

	void RegisterTrackedHoverButton(
		const UObject* Owner,
		UButton* Button,
		float PitchBias)
	{
		if (!Owner || !Button)
		{
			return;
		}
		TArray<UIAudioInternal::FTrackedButtonEntry>& List = UIAudioInternal::GOwnerTrackedButtons.FindOrAdd(Owner);
		for (UIAudioInternal::FTrackedButtonEntry& Existing : List)
		{
			if (Existing.Button.Get() == Button)
			{
				Existing.PitchBias = PitchBias;
				return;
			}
		}
		List.Add({ Button, PitchBias });
	}

	void ClearTrackedHoverButtons(const UObject* Owner)
	{
		if (!Owner)
		{
			return;
		}
		if (TArray<UIAudioInternal::FTrackedButtonEntry>* List = UIAudioInternal::GOwnerTrackedButtons.Find(Owner))
		{
			for (const UIAudioInternal::FTrackedButtonEntry& Entry : *List)
			{
				UIAudioInternal::GPrevHoverStates.Remove(Entry.Button);
			}
		}
		UIAudioInternal::GOwnerTrackedButtons.Remove(Owner);
	}

	void TickTrackedHoverButtons(
		const UObject* WorldContextObject,
		const UShiftUIThemeDataAsset* Theme,
		const UObject* Owner,
		bool bOwnerInteractive)
	{
		if (!Owner)
		{
			return;
		}
		if (TArray<UIAudioInternal::FTrackedButtonEntry>* List = UIAudioInternal::GOwnerTrackedButtons.Find(Owner))
		{
			for (int32 i = List->Num() - 1; i >= 0; --i)
			{
				UButton* Btn = (*List)[i].Button.Get();
				if (!Btn)
				{
					List->RemoveAtSwap(i);
					continue;
				}
				TrackButtonHoverSFX(WorldContextObject, Theme, Btn, bOwnerInteractive, (*List)[i].PitchBias, false);
			}
		}
	}

	namespace SmoothReplyUnfoldInternal
	{
		struct FReplyUnfoldState
		{
			TWeakObjectPtr<USizeBox> Wrapper;
			TWeakObjectPtr<UWidget> InnerBubble;
			float Elapsed = 0.0f;
			float Duration = 0.30f;
			float TargetHeight = 96.0f;
		};

		static TArray<FReplyUnfoldState>& GetActiveAnims()
		{
			static TArray<FReplyUnfoldState> ActiveAnims;
			return ActiveAnims;
		}

		static USizeBox* EnsureUnfoldWrapper(UWidgetTree* ActiveTree, UWidget* ReplyBubbleWidget)
		{
			if (!ReplyBubbleWidget)
			{
				return nullptr;
			}
			if (USizeBox* Existing = Cast<USizeBox>(ReplyBubbleWidget->GetParent()))
			{
				if (Existing->GetName().Contains(TEXT("Size_SmoothReplyRevealWrap")))
				{
					return Existing;
				}
			}
			if (!ActiveTree)
			{
				return nullptr;
			}
			UPanelWidget* ParentPanel = ReplyBubbleWidget->GetParent();
			if (!ParentPanel)
			{
				return nullptr;
			}

			const int32 ChildIdx = ParentPanel->GetChildIndex(ReplyBubbleWidget);
			FMargin SavedPadding(0.0f);
			EHorizontalAlignment SavedHAlign = HAlign_Fill;
			EVerticalAlignment SavedVAlign = VAlign_Top;
			bool bWasVBoxSlot = false;
			if (const UVerticalBoxSlot* VSlot = Cast<UVerticalBoxSlot>(ReplyBubbleWidget->Slot))
			{
				SavedPadding = VSlot->GetPadding();
				SavedHAlign = VSlot->GetHorizontalAlignment();
				SavedVAlign = VSlot->GetVerticalAlignment();
				bWasVBoxSlot = true;
			}

			USizeBox* Wrapper = ActiveTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("Size_SmoothReplyRevealWrap"));
			if (!Wrapper)
			{
				return nullptr;
			}

			ReplyBubbleWidget->RemoveFromParent();
			Wrapper->SetContent(ReplyBubbleWidget);

			UPanelSlot* NewSlot = (ChildIdx >= 0)
				? ParentPanel->InsertChildAt(ChildIdx, Wrapper)
				: ParentPanel->AddChild(Wrapper);
			if (bWasVBoxSlot)
			{
				if (UVerticalBoxSlot* NewVSlot = Cast<UVerticalBoxSlot>(NewSlot))
				{
					NewVSlot->SetPadding(SavedPadding);
					NewVSlot->SetHorizontalAlignment(SavedHAlign);
					NewVSlot->SetVerticalAlignment(SavedVAlign);
				}
			}
			return Wrapper;
		}
	}

	void TriggerSmoothReplyUnfold(
		UWidgetTree* ActiveTree,
		UWidget* ReplyBubbleWidget,
		bool bShow,
		bool bAnimate)
	{
		using namespace SmoothReplyUnfoldInternal;
		if (!ReplyBubbleWidget)
		{
			return;
		}

		USizeBox* Wrapper = EnsureUnfoldWrapper(ActiveTree, ReplyBubbleWidget);
		TArray<FReplyUnfoldState>& ActiveAnims = GetActiveAnims();
		ActiveAnims.RemoveAll([Wrapper, ReplyBubbleWidget](const FReplyUnfoldState& Entry)
		{
			return !Entry.Wrapper.IsValid() || !Entry.InnerBubble.IsValid()
				|| Entry.Wrapper.Get() == Wrapper || Entry.InnerBubble.Get() == ReplyBubbleWidget;
		});

		if (!bShow)
		{
			if (Wrapper)
			{
				Wrapper->ClearMaxDesiredHeight();
				Wrapper->SetClipping(EWidgetClipping::Inherit);
				Wrapper->SetVisibility(ESlateVisibility::Collapsed);
			}
			ReplyBubbleWidget->SetVisibility(ESlateVisibility::Collapsed);
			ReplyBubbleWidget->SetRenderOpacity(1.0f);
			ReplyBubbleWidget->SetRenderTranslation(FVector2D::ZeroVector);
			ReplyBubbleWidget->SetRenderScale(FVector2D(1.0, 1.0));
			return;
		}

		if (!bAnimate || !Wrapper)
		{
			if (Wrapper)
			{
				Wrapper->ClearMaxDesiredHeight();
				Wrapper->SetClipping(EWidgetClipping::Inherit);
				Wrapper->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			}
			ReplyBubbleWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			ReplyBubbleWidget->SetRenderOpacity(1.0f);
			ReplyBubbleWidget->SetRenderTranslation(FVector2D::ZeroVector);
			ReplyBubbleWidget->SetRenderScale(FVector2D(1.0, 1.0));
			return;
		}

		// 先完整预量一次自然高度，随后从 1px 丝滑手风琴展开至满高，杜绝外窗瞬间跳位
		Wrapper->ClearMaxDesiredHeight();
		Wrapper->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		ReplyBubbleWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		ReplyBubbleWidget->ForceLayoutPrepass();
		const float MeasuredH = static_cast<float>(ReplyBubbleWidget->GetDesiredSize().Y);
		const float TargetH = FMath::Clamp(MeasuredH > 8.0f ? MeasuredH : 104.0f, 44.0f, 360.0f);

		Wrapper->SetClipping(EWidgetClipping::ClipToBounds);
		Wrapper->SetMaxDesiredHeight(1.0f);
		ReplyBubbleWidget->SetRenderTransformPivot(FVector2D(0.5f, 0.0f));
		ReplyBubbleWidget->SetRenderOpacity(0.0f);
		ReplyBubbleWidget->SetRenderTranslation(FVector2D(0.0, 12.0));
		ReplyBubbleWidget->SetRenderScale(FVector2D(0.95, 0.90));

		FReplyUnfoldState State;
		State.Wrapper = Wrapper;
		State.InnerBubble = ReplyBubbleWidget;
		State.Elapsed = 0.0f;
		State.Duration = 0.30f;
		State.TargetHeight = TargetH;
		ActiveAnims.Add(State);
	}

	bool TickSmoothReplyUnfoldAnims(float InDeltaTime)
	{
		using namespace SmoothReplyUnfoldInternal;
		TArray<FReplyUnfoldState>& ActiveAnims = GetActiveAnims();
		if (ActiveAnims.IsEmpty())
		{
			return false;
		}

		for (int32 Idx = ActiveAnims.Num() - 1; Idx >= 0; --Idx)
		{
			FReplyUnfoldState& State = ActiveAnims[Idx];
			USizeBox* Wrapper = State.Wrapper.Get();
			UWidget* Inner = State.InnerBubble.Get();
			if (!Wrapper || !Inner || !Wrapper->IsVisible())
			{
				ActiveAnims.RemoveAtSwap(Idx);
				continue;
			}

			State.Elapsed += InDeltaTime;
			const float T = FMath::Clamp(State.Elapsed / FMath::Max(0.05f, State.Duration), 0.0f, 1.0f);

			const float LiveH = static_cast<float>(Inner->GetDesiredSize().Y);
			if (LiveH > State.TargetHeight && LiveH <= 420.0f)
			{
				State.TargetHeight = LiveH;
			}

			if (T >= 1.0f)
			{
				Wrapper->ClearMaxDesiredHeight();
				Wrapper->SetClipping(EWidgetClipping::Inherit);
				Inner->SetRenderOpacity(1.0f);
				Inner->SetRenderTranslation(FVector2D::ZeroVector);
				Inner->SetRenderScale(FVector2D(1.0, 1.0));
				ActiveAnims.RemoveAtSwap(Idx);
				continue;
			}

			// 丝滑四次方缓出展开高度 + 前 58% 柔和淡入 + 轻盈上滑缓冲定格
			const float HeightEase = 1.0f - FMath::Pow(1.0f - T, 4.0f);
			Wrapper->SetMaxDesiredHeight(FMath::Max(1.0f, State.TargetHeight * HeightEase));

			const float FadeT = FMath::Clamp(T / 0.58f, 0.0f, 1.0f);
			Inner->SetRenderOpacity(FMath::InterpEaseOut(0.0f, 1.0f, FadeT, 1.8f));

			const double SlideY = 12.0 * static_cast<double>(FMath::Pow(1.0f - T, 3.0f));
			Inner->SetRenderTranslation(FVector2D(0.0, SlideY));

			float ScaleX = 1.0f;
			float ScaleY = 1.0f;
			if (T < 0.68f)
			{
				const float SubT = FMath::InterpEaseOut(0.0f, 1.0f, T / 0.68f, 2.2f);
				ScaleX = FMath::Lerp(0.95f, 1.012f, SubT);
				ScaleY = FMath::Lerp(0.90f, 1.015f, SubT);
			}
			else
			{
				const float SubT = FMath::InterpEaseInOut(0.0f, 1.0f, (T - 0.68f) / 0.32f, 2.0f);
				ScaleX = FMath::Lerp(1.012f, 1.0f, SubT);
				ScaleY = FMath::Lerp(1.015f, 1.0f, SubT);
			}
			Inner->SetRenderScale(FVector2D(ScaleX, ScaleY));
		}

		return !ActiveAnims.IsEmpty();
	}

	namespace SmoothDialogueExpandInternal
	{
		struct FDialogueExpandState
		{
			TWeakObjectPtr<USizeBox> SizeClip;
			TWeakObjectPtr<URichTextBlock> RichActive;
			TWeakObjectPtr<URichTextBlock> RichOutgoing;
			TWeakObjectPtr<UWidget> OuterElasticWidget;
			float Elapsed = 0.0f;
			float Duration = 0.24f;
			float StartHeight = 44.0f;
			float CurrentHeight = 44.0f;
			float TargetHeight = 96.0f;
			bool bExpanding = true;
		};

		static TArray<FDialogueExpandState>& GetActiveExpandAnims()
		{
			static TArray<FDialogueExpandState> ActiveAnims;
			return ActiveAnims;
		}
	}

	void TriggerSmoothDialogueExpand(
		USizeBox* SizeClip,
		URichTextBlock* RichActive,
		URichTextBlock* RichOutgoing,
		UWidget* OuterElasticWidget,
		const FString& PreviousMarkup,
		const FString& TargetMarkup,
		bool bExpanding,
		const FVector2D& OuterBouncePivot)
	{
		using namespace SmoothDialogueExpandInternal;
		if (!SizeClip || !RichActive)
		{
			if (RichActive)
			{
				RichActive->SetText(FText::FromString(TargetMarkup));
				RichActive->SetRenderOpacity(1.0f);
				RichActive->SetRenderTranslation(FVector2D::ZeroVector);
			}
			return;
		}

		TArray<FDialogueExpandState>& ActiveAnims = GetActiveExpandAnims();

		// 1. 捕获起始高度：若正在半途动画中，直接接管当前实时像素高，实现连点无缝反向过渡
		float StartHeight = 0.0f;
		bool bHadActive = false;
		for (int32 i = ActiveAnims.Num() - 1; i >= 0; --i)
		{
			if (!ActiveAnims[i].SizeClip.IsValid() || !ActiveAnims[i].RichActive.IsValid())
			{
				ActiveAnims.RemoveAtSwap(i);
				continue;
			}
			if (ActiveAnims[i].SizeClip.Get() == SizeClip || ActiveAnims[i].RichActive.Get() == RichActive)
			{
				StartHeight = ActiveAnims[i].CurrentHeight;
				bHadActive = true;
				ActiveAnims.RemoveAtSwap(i);
			}
		}

		if (!bHadActive)
		{
			const float ClipGeoH = static_cast<float>(SizeClip->GetCachedGeometry().GetLocalSize().Y);
			const float ActiveGeoH = static_cast<float>(RichActive->GetCachedGeometry().GetLocalSize().Y);
			const float ActiveDesH = static_cast<float>(RichActive->GetDesiredSize().Y);
			StartHeight = (ClipGeoH > 8.0f) ? ClipGeoH : ((ActiveGeoH > 8.0f) ? ActiveGeoH : ActiveDesH);
			StartHeight = FMath::Max(16.0f, StartHeight);
		}

		// 2. 准备退场旧文本层（在 0.10s 内快速柔和淡出并轻微错位，避免非前缀摘要首行闪切）
		if (RichOutgoing)
		{
			if (!PreviousMarkup.IsEmpty() && PreviousMarkup != TargetMarkup)
			{
				RichOutgoing->SetText(FText::FromString(PreviousMarkup));
				RichOutgoing->SetRenderOpacity(1.0f);
				RichOutgoing->SetRenderTranslation(FVector2D::ZeroVector);
				RichOutgoing->SetVisibility(ESlateVisibility::HitTestInvisible);
			}
			else
			{
				RichOutgoing->SetVisibility(ESlateVisibility::Collapsed);
				RichOutgoing->SetRenderOpacity(0.0f);
				RichOutgoing->SetRenderTranslation(FVector2D::ZeroVector);
			}
		}

		// 3. 写入目标文本并预量自然高度（后续 Tick 中亦会实时对齐 Slate 折行后的精确高度，收尾零跳变）
		SizeClip->ClearHeightOverride();
		SizeClip->SetClipping(EWidgetClipping::Inherit);
		RichActive->SetText(FText::FromString(TargetMarkup));
		RichActive->SetVisibility(ESlateVisibility::HitTestInvisible);
		RichActive->ForceLayoutPrepass();
		const float MeasuredTargetH = static_cast<float>(RichActive->GetDesiredSize().Y);
		const float TargetHeight = FMath::Max(16.0f, MeasuredTargetH > 8.0f ? MeasuredTargetH : StartHeight);

		// 4. 设定第 0 帧裁剪容器与新文本进场初态
		SizeClip->SetClipping(EWidgetClipping::ClipToBounds);
		SizeClip->SetHeightOverride(StartHeight);
		RichActive->SetRenderOpacity(0.0f);
		RichActive->SetRenderTranslation(FVector2D(0.0, bExpanding ? 6.0 : -5.0));

		if (OuterElasticWidget)
		{
			OuterElasticWidget->SetRenderTransformPivot(OuterBouncePivot);
			OuterElasticWidget->SetRenderScale(FVector2D(1.0, 1.0));
		}

		FDialogueExpandState State;
		State.SizeClip = SizeClip;
		State.RichActive = RichActive;
		State.RichOutgoing = RichOutgoing;
		State.OuterElasticWidget = OuterElasticWidget;
		State.Elapsed = 0.0f;
		State.Duration = 0.24f;
		State.StartHeight = StartHeight;
		State.CurrentHeight = StartHeight;
		State.TargetHeight = TargetHeight;
		State.bExpanding = bExpanding;
		ActiveAnims.Add(State);
	}

	void CancelSmoothDialogueExpand(
		USizeBox* SizeClip,
		URichTextBlock* RichActive,
		URichTextBlock* RichOutgoing,
		UWidget* OuterElasticWidget)
	{
		using namespace SmoothDialogueExpandInternal;
		TArray<FDialogueExpandState>& ActiveAnims = GetActiveExpandAnims();
		ActiveAnims.RemoveAll([SizeClip, RichActive](const FDialogueExpandState& Entry)
		{
			return !Entry.SizeClip.IsValid() || !Entry.RichActive.IsValid()
				|| (SizeClip && Entry.SizeClip.Get() == SizeClip)
				|| (RichActive && Entry.RichActive.Get() == RichActive);
		});

		if (SizeClip)
		{
			SizeClip->ClearHeightOverride();
			SizeClip->SetClipping(EWidgetClipping::Inherit);
		}
		if (RichActive)
		{
			RichActive->SetRenderOpacity(1.0f);
			RichActive->SetRenderTranslation(FVector2D::ZeroVector);
		}
		if (RichOutgoing)
		{
			RichOutgoing->SetVisibility(ESlateVisibility::Collapsed);
			RichOutgoing->SetRenderOpacity(0.0f);
			RichOutgoing->SetRenderTranslation(FVector2D::ZeroVector);
		}
		if (OuterElasticWidget)
		{
			OuterElasticWidget->SetRenderScale(FVector2D(1.0, 1.0));
		}
	}

	bool TickSmoothDialogueExpandAnims(float InDeltaTime)
	{
		using namespace SmoothDialogueExpandInternal;
		TArray<FDialogueExpandState>& ActiveAnims = GetActiveExpandAnims();
		if (ActiveAnims.IsEmpty())
		{
			return false;
		}

		for (int32 Idx = ActiveAnims.Num() - 1; Idx >= 0; --Idx)
		{
			FDialogueExpandState& State = ActiveAnims[Idx];
			USizeBox* SizeClip = State.SizeClip.Get();
			URichTextBlock* RichActive = State.RichActive.Get();
			URichTextBlock* RichOutgoing = State.RichOutgoing.Get();
			UWidget* OuterElastic = State.OuterElasticWidget.Get();

			if (!SizeClip || !RichActive || !SizeClip->IsVisible())
			{
				if (SizeClip)
				{
					SizeClip->ClearHeightOverride();
					SizeClip->SetClipping(EWidgetClipping::Inherit);
				}
				if (RichActive)
				{
					RichActive->SetRenderOpacity(1.0f);
					RichActive->SetRenderTranslation(FVector2D::ZeroVector);
				}
				if (RichOutgoing)
				{
					RichOutgoing->SetVisibility(ESlateVisibility::Collapsed);
					RichOutgoing->SetRenderOpacity(0.0f);
					RichOutgoing->SetRenderTranslation(FVector2D::ZeroVector);
				}
				if (OuterElastic)
				{
					OuterElastic->SetRenderScale(FVector2D(1.0, 1.0));
				}
				ActiveAnims.RemoveAtSwap(Idx);
				continue;
			}

			// Slate 完成本帧宽度折行后实时校准目标自然高度，保证动画结束解除 HeightOverride 时像素严丝合缝零跳变
			const float LiveDesiredH = static_cast<float>(RichActive->GetDesiredSize().Y);
			if (LiveDesiredH >= 16.0f && LiveDesiredH <= 640.0f && FMath::Abs(LiveDesiredH - State.TargetHeight) > 0.5f)
			{
				State.TargetHeight = LiveDesiredH;
			}

			State.Elapsed += InDeltaTime;
			const float T = FMath::Clamp(State.Elapsed / FMath::Max(0.05f, State.Duration), 0.0f, 1.0f);

			if (T >= 1.0f)
			{
				SizeClip->ClearHeightOverride();
				SizeClip->SetClipping(EWidgetClipping::Inherit);
				RichActive->SetRenderOpacity(1.0f);
				RichActive->SetRenderTranslation(FVector2D::ZeroVector);
				if (RichOutgoing)
				{
					RichOutgoing->SetVisibility(ESlateVisibility::Collapsed);
					RichOutgoing->SetRenderOpacity(0.0f);
					RichOutgoing->SetRenderTranslation(FVector2D::ZeroVector);
				}
				if (OuterElastic)
				{
					OuterElastic->SetRenderScale(FVector2D(1.0, 1.0));
				}
				ActiveAnims.RemoveAtSwap(Idx);
				continue;
			}

			// 1. 手风琴高度过渡：展开带 1.8% 极轻弹性呼吸再回落，收起走纯粹四次方缓出避免底行被裁
			float HeightAlpha = 0.0f;
			if (State.bExpanding)
			{
				if (T < 0.76f)
				{
					const float SubT = T / 0.76f;
					HeightAlpha = 1.018f * (1.0f - FMath::Pow(1.0f - SubT, 4.0f));
				}
				else
				{
					const float SubT = (T - 0.76f) / 0.24f;
					HeightAlpha = FMath::Lerp(1.018f, 1.0f, FMath::InterpEaseInOut(0.0f, 1.0f, SubT, 2.0f));
				}
			}
			else
			{
				HeightAlpha = 1.0f - FMath::Pow(1.0f - T, 4.0f);
			}
			State.CurrentHeight = FMath::Max(16.0f, FMath::Lerp(State.StartHeight, State.TargetHeight, HeightAlpha));
			SizeClip->SetHeightOverride(State.CurrentHeight);

			// 2. 旧文本层快速柔隐（0.00s ~ 0.10s）
			if (RichOutgoing && RichOutgoing->IsVisible())
			{
				const float OutT = FMath::Clamp(State.Elapsed / 0.10f, 0.0f, 1.0f);
				if (OutT >= 1.0f)
				{
					RichOutgoing->SetVisibility(ESlateVisibility::Collapsed);
					RichOutgoing->SetRenderOpacity(0.0f);
					RichOutgoing->SetRenderTranslation(FVector2D::ZeroVector);
				}
				else
				{
					RichOutgoing->SetRenderOpacity(FMath::Pow(1.0f - OutT, 1.6f));
					const double OutShiftY = (State.bExpanding ? -4.0 : 4.0) * static_cast<double>(OutT);
					RichOutgoing->SetRenderTranslation(FVector2D(0.0, OutShiftY));
				}
			}

			// 3. 新文本层错峰柔显 + 轻上浮落位（0.03s ~ 0.22s）
			const float InT = FMath::Clamp((State.Elapsed - 0.03f) / 0.19f, 0.0f, 1.0f);
			const float InEase = 1.0f - FMath::Pow(1.0f - InT, 3.0f);
			RichActive->SetRenderOpacity(InEase);
			const double InStartY = State.bExpanding ? 6.0 : -5.0;
			RichActive->SetRenderTranslation(FVector2D(0.0, InStartY * static_cast<double>(1.0f - InEase)));

			// 4. 气泡外框极轻弹性张力（0.00s ~ 0.22s，避免呆板机械伸缩）
			if (OuterElastic)
			{
				const float BounceT = FMath::Clamp(State.Elapsed / 0.22f, 0.0f, 1.0f);
				const float Wave = FMath::Sin(BounceT * PI) * (1.0f - BounceT * 0.35f);
				const float ScaleY = State.bExpanding ? (1.0f + Wave * 0.015f) : (1.0f - Wave * 0.012f);
				const float ScaleX = State.bExpanding ? (1.0f - Wave * 0.005f) : (1.0f + Wave * 0.005f);
				OuterElastic->SetRenderScale(FVector2D(ScaleX, ScaleY));
			}
		}

		return !ActiveAnims.IsEmpty();
	}
}
