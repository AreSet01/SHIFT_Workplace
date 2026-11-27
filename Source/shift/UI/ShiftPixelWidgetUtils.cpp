#include "UI/ShiftPixelWidgetUtils.h"
#include "Algo/Reverse.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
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

	FSlateFontInfo MakePixelFontInfo(const UObject* FontAsset, float SizePt)
	{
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

	FString FormatRichKeywords(const FString& RawText, int32 MaxHighlights)
	{
		const FString Clean = SanitizePixelString(RawText);
		if (Clean.IsEmpty() || MaxHighlights <= 0)
		{
			return EscapeRichTextMarkup(Clean);
		}

		struct FKeywordRule
		{
			const TCHAR* Term;
			const TCHAR* Tag;
		};

		// 高信号关键词词典（按语义优先级排列：先定位涉事同事，再抓取事件危机/行动/态度线索）
		static const FKeywordRule Rules[] = {
			// 同事姓名
			{ TEXT("小李"), TEXT("col") },
			{ TEXT("老张"), TEXT("col") },
			{ TEXT("陈哥"), TEXT("col") },
			{ TEXT("张哥"), TEXT("col") },
			// 业务/事件/追问核心词（长词优先）
			{ TEXT("360 绩效互评"), TEXT("kw") },
			{ TEXT("绩效互评"), TEXT("kw") },
			{ TEXT("考勤工时突击核查"), TEXT("kw") },
			{ TEXT("考勤与工时"), TEXT("kw") },
			{ TEXT("突击核查"), TEXT("kw") },
			{ TEXT("人事核查"), TEXT("kw") },
			{ TEXT("考勤自查表"), TEXT("kw") },
			{ TEXT("超级全栈"), TEXT("kw") },
			{ TEXT("排期看板"), TEXT("kw") },
			{ TEXT("漏打卡"), TEXT("warn") },
			{ TEXT("工单号"), TEXT("kw") },
			{ TEXT("SQL 注入"), TEXT("kw") },
			{ TEXT("SQL注入"), TEXT("kw") },
			{ TEXT("压测提三成"), TEXT("kw") },
			{ TEXT("冒烟测试"), TEXT("kw") },
			{ TEXT("飞书文档"), TEXT("kw") },
			{ TEXT("飞书记录"), TEXT("kw") },
			{ TEXT("审计日志"), TEXT("kw") },
			{ TEXT("祖传接口"), TEXT("kw") },
			{ TEXT("锁他权限"), TEXT("kw") },
			{ TEXT("签字验收"), TEXT("kw") },
			{ TEXT("按期交付"), TEXT("kw") },
			{ TEXT("分表迁移"), TEXT("kw") },
			{ TEXT("通报扣分"), TEXT("warn") },
			{ TEXT("绩效扣分"), TEXT("warn") },
			{ TEXT("出尔反尔"), TEXT("warn") },
			{ TEXT("专项调研群"), TEXT("kw") },
			{ TEXT("赋能 PPT"), TEXT("kw") },
			{ TEXT("赋能PPT"), TEXT("kw") },
			{ TEXT("方法论"), TEXT("kw") },
			{ TEXT("洗手间"), TEXT("kw") },
			{ TEXT("冰美式"), TEXT("kw") },
			{ TEXT("备份库"), TEXT("kw") },
			{ TEXT("最讨厌"), TEXT("warn") },
			{ TEXT("血口喷人"), TEXT("warn") },
			{ TEXT("大面积 502"), TEXT("warn") },
			{ TEXT("蓝屏报错"), TEXT("warn") },
			{ TEXT("手势舞"), TEXT("kw") },
			{ TEXT("OKR"), TEXT("kw") },
			{ TEXT("Demo"), TEXT("kw") },
			{ TEXT("PPT"), TEXT("kw") },
			{ TEXT("Git"), TEXT("kw") },
			{ TEXT("502"), TEXT("warn") },
			{ TEXT("考勤"), TEXT("kw") },
			{ TEXT("P0"), TEXT("warn") },
			{ TEXT("压测"), TEXT("kw") },
			{ TEXT("回滚"), TEXT("kw") },
			{ TEXT("重做"), TEXT("kw") },
			{ TEXT("清空"), TEXT("warn") },
			{ TEXT("强推"), TEXT("warn") },
			{ TEXT("暴跌"), TEXT("warn") },
			{ TEXT("蓝屏"), TEXT("warn") },
			{ TEXT("联调"), TEXT("kw") },
			{ TEXT("发版"), TEXT("kw") },
			{ TEXT("上线"), TEXT("kw") },
			{ TEXT("提测"), TEXT("kw") },
			{ TEXT("封堵"), TEXT("kw") },
			{ TEXT("汇报"), TEXT("kw") },
			{ TEXT("整改"), TEXT("kw") },
			{ TEXT("周报"), TEXT("kw") },
			{ TEXT("简报"), TEXT("kw") },
			{ TEXT("重构"), TEXT("kw") },
			{ TEXT("热修"), TEXT("kw") },
			{ TEXT("排查"), TEXT("kw") },
			{ TEXT("核对"), TEXT("kw") },
			{ TEXT("团建"), TEXT("kw") },
			{ TEXT("心得"), TEXT("kw") },
			{ TEXT("建单"), TEXT("kw") },
			{ TEXT("竞品"), TEXT("kw") },
			{ TEXT("截图"), TEXT("kw") },
			{ TEXT("录屏"), TEXT("warn") },
			{ TEXT("录音"), TEXT("warn") },
			{ TEXT("打C"), TEXT("warn") },
			{ TEXT("扣分"), TEXT("warn") },
			{ TEXT("检讨"), TEXT("warn") },
			{ TEXT("加班"), TEXT("kw") },
			{ TEXT("三成"), TEXT("kw") },
			{ TEXT("写反"), TEXT("warn") },
			{ TEXT("心虚"), TEXT("kw") },
			{ TEXT("赏识"), TEXT("kw") },
			{ TEXT("漂亮"), TEXT("kw") },
			{ TEXT("扎实"), TEXT("kw") },
			{ TEXT("不错"), TEXT("kw") },
			{ TEXT("最烦"), TEXT("warn") },
			{ TEXT("看不惯"), TEXT("warn") },
		};

		struct FSpan
		{
			int32 Start = 0;
			int32 End = 0;
			const TCHAR* Tag = nullptr;
		};

		TArray<FSpan> Chosen;
		Chosen.Reserve(MaxHighlights);

		for (const FKeywordRule& Rule : Rules)
		{
			if (Chosen.Num() >= MaxHighlights)
			{
				break;
			}
			const int32 TermLen = FCString::Strlen(Rule.Term);
			if (TermLen <= 0)
			{
				continue;
			}
			int32 SearchFrom = 0;
			while (SearchFrom < Clean.Len())
			{
				const int32 FoundIdx = Clean.Find(Rule.Term, ESearchCase::CaseSensitive, ESearchDir::FromStart, SearchFrom);
				if (FoundIdx == INDEX_NONE)
				{
					break;
				}
				const int32 FoundEnd = FoundIdx + TermLen;
				bool bOverlaps = false;
				for (const FSpan& Existing : Chosen)
				{
					if (!(FoundEnd <= Existing.Start || FoundIdx >= Existing.End))
					{
						bOverlaps = true;
						break;
					}
				}
				if (!bOverlaps)
				{
					Chosen.Add({ FoundIdx, FoundEnd, Rule.Tag });
					break; // 同一个关键词本句最多高亮 1 次，保持画面克制干净
				}
				SearchFrom = FoundEnd;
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
			Out += FString::Printf(TEXT("<%s>%s</>"), S.Tag, *EscapeRichTextMarkup(Clean.Mid(S.Start, S.End - S.Start)));
			Cursor = S.End;
		}
		if (Cursor < Clean.Len())
		{
			Out += EscapeRichTextMarkup(Clean.Mid(Cursor));
		}
		return Out;
	}

	FString GetConciseEventDialogue(FName EventId, const FString& FullDialogue)
	{
		static const TMap<FName, FString> ConciseMap = {
			{ FName(TEXT("ev_a_01")), TEXT("支付模块今天必须上线，盯紧发版！") },
			{ FName(TEXT("ev_a_02")), TEXT("下午核心网关接口联调，我来亲自督战！") },
			{ FName(TEXT("ev_a_03")), TEXT("明早大客户演示，今晚跑通主流程 Demo！") },
			{ FName(TEXT("ev_a_04")), TEXT("OKR 不闭环，底层吞吐再压测提三成！") },
			{ FName(TEXT("ev_a_05")), TEXT("大促压测今晚开跑，六点前切完分表迁移！") },
			{ FName(TEXT("ev_a_06")), TEXT("新版本看板还卡在提测前？抓紧推进！") },
			{ FName(TEXT("ev_a_07")), TEXT("今天封堵所有高危 SQL 注入，立刻提合并！") },
			{ FName(TEXT("ev_a_08")), TEXT("周五向集团汇报，今天先交新架构产出！") },
			{ FName(TEXT("ev_b_01")), TEXT("总监不满交互方案，代码回滚按新原型重做~") },
			{ FName(TEXT("ev_b_02")), TEXT("哥…我不小心把测试库清空了，数据全没了…") },
			{ FName(TEXT("ev_b_03")), TEXT("手滑强推了分支，把你上午代码全覆盖了。") },
			{ FName(TEXT("ev_b_04")), TEXT("线上登录接口大面积 502！快查谁改的！") },
			{ FName(TEXT("ev_b_05")), TEXT("灰度后转化率暴跌一半，全栈大佬埋点写反了吧？") },
			{ FName(TEXT("ev_b_06")), TEXT("给副总裁演示蓝屏报错！你们做冒烟测试没？") },
			{ FName(TEXT("ev_b_07")), TEXT("文档公式打架？按我昨晚口头新版为准！") },
			{ FName(TEXT("ev_c_01")), TEXT("你全栈啥都会，顺手帮隔壁组赶份三十页 PPT！") },
			{ FName(TEXT("ev_c_02")), TEXT("两点 360 绩效互评说明会，全员开麦自我反思~") },
			{ FName(TEXT("ev_c_03")), TEXT("你全栈会写脚本，顺手把三百条报销单发票核了。") },
			{ FName(TEXT("ev_c_04")), TEXT("全员考勤工时突击核查！漏打卡异常通报扣分哦~") },
			{ FName(TEXT("ev_c_05")), TEXT("周六徒步团建必修，先交两千字心得~") },
			{ FName(TEXT("ev_c_06")), TEXT("集团周年庆，全组工位跳手势舞拍完再走~") },
		};

		if (const FString* Found = ConciseMap.Find(EventId))
		{
			return *Found;
		}
		return SanitizePixelString(FullDialogue);
	}

	FString GetConciseCardQuote(FName CardId, bool bBackSide, const FString& FullQuote)
	{
		static const TMap<FName, TPair<FString, FString>> ConciseQuotes = {
			{ FName(TEXT("card_01")), { TEXT("今晚熬夜排查修好！"), TEXT("老张祖传接口埋的雷！") } },
			{ FName(TEXT("card_02")), { TEXT("马上加班推倒重写。"), TEXT("按陈哥飞书文档写的！") } },
			{ FName(TEXT("card_03")), { TEXT("这活我顺手一起做了。"), TEXT("派给小李锻炼新人！") } },
			{ FName(TEXT("card_04")), { TEXT("肚子痛，去洗手间缓一缓…"), TEXT("快让陈哥汇报竞品动向！") } },
			{ FName(TEXT("card_05")), { TEXT("顺手重构底层，稳如老狗。"), TEXT("底层收尾交接给老张！") } },
			{ FName(TEXT("card_06")), { TEXT("请大家喝冰美式提神~"), TEXT("小李拿咖啡顺便写纪要！") } },
			{ FName(TEXT("card_07")), { TEXT("睡行军床也按期交付！"), TEXT("卡在陈哥没签字验收！") } },
			{ FName(TEXT("card_08")), { TEXT("盯监控跑满三轮压测。"), TEXT("小李配错脚本，让他重跑！") } },
			{ FName(TEXT("card_09")), { TEXT("导备份库把环境拉起来。"), TEXT("老张改坏配置，让他修！") } },
			{ FName(TEXT("card_10")), { TEXT("切回稳定镜像发热修！"), TEXT("老张强推报错，快锁他权限！") } },
			{ FName(TEXT("card_11")), { TEXT("马上配合把考勤材料补齐！"), TEXT("人事对接找小李就行！") } },
			{ FName(TEXT("card_12")), { TEXT("汇总一页周报准时发群。"), TEXT("汇报麦交给陈哥来开！") } },
			{ FName(TEXT("card_13")), { TEXT("紧跟战略保质落实到位！"), TEXT("沉淀AI方法论，下周闭环！") } },
			{ FName(TEXT("card_14")), { TEXT("收到！已后台建单排期~"), TEXT("先拉个专项调研群！") } },
		};

		if (const TPair<FString, FString>* Found = ConciseQuotes.Find(CardId))
		{
			return bBackSide ? Found->Value : Found->Key;
		}
		return SanitizePixelString(FullQuote);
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
			Theme ? Theme->PixelFontAsset.Get() : nullptr,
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

			auto MeasureLine = [&Tokens](int32 StartIdx, int32 EndExclusive) -> float
			{
				float Width = 0.0f;
				for (int32 Idx = StartIdx; Idx < EndExclusive; ++Idx)
				{
					Width += Tokens[Idx].Width;
					if (Idx + 1 < EndExclusive && Tokens[Idx].bFollowedBySpace)
					{
						Width += 0.45f;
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
				const float SpaceAdd = (CurLineW > 0.0f && Idx > 0 && Tokens[Idx - 1].bFollowedBySpace) ? 0.45f : 0.0f;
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
}
