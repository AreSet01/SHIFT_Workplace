#include "UI/ShiftWhiteboardWidget.h"
#include "UI/ShiftPixelStyle.h"
#include "UI/ShiftPixelWidgetUtils.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
#include "Core/ShiftLocalization.h"
#include "Data/ShiftGameDataAsset.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/BorderSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/RichTextBlock.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "Framework/Text/TextLayout.h"
#include "Styling/SlateBrush.h"

namespace ShiftWhiteboardInternal
{
	/** 是否含有 +N / -N 形式的数值变化 */
	static bool HasStatDelta(const FString& S)
	{
		for (int32 i = 0; i + 1 < S.Len(); ++i)
		{
			if ((S[i] == TEXT('+') || S[i] == TEXT('-')) && FChar::IsDigit(S[i + 1]))
			{
				return true;
			}
		}
		return false;
	}

	static FString StripParens(const FString& In)
	{
		FString Out = In;
		const TCHAR* Pairs[][2] = { { TEXT("("), TEXT(")") }, { TEXT("（"), TEXT("）") } };
		for (const auto& Pair : Pairs)
		{
			int32 Open = Out.Find(Pair[0]);
			while (Open != INDEX_NONE)
			{
				const int32 Close = Out.Find(Pair[1], ESearchCase::CaseSensitive, ESearchDir::FromStart, Open);
				if (Close == INDEX_NONE)
				{
					break;
				}
				Out.RemoveAt(Open, Close - Open + 1);
				Open = Out.Find(Pair[0]);
			}
		}
		return Out.TrimStartAndEnd();
	}

	/** 把「【小李怨念】精力减少翻倍(-1->-2)」压成「<warn>小李怨念</> 精力×2」这类短标签 */
	static FString CompactNote(const FString& RawNote)
	{
		FString Note = StripParens(RawNote);
		Note.RemoveFromStart(TEXT("附加"));
		Note.RemoveFromStart(TEXT("Added"), ESearchCase::IgnoreCase);
		Note.TrimStartAndEndInline();
		if (Note.IsEmpty())
		{
			return FString();
		}

		int32 L = Note.Find(TEXT("【"));
		int32 R = (L != INDEX_NONE) ? Note.Find(TEXT("】"), ESearchCase::CaseSensitive, ESearchDir::FromStart, L) : INDEX_NONE;
		if (L == INDEX_NONE || R <= L)
		{
			L = Note.Find(TEXT("["));
			R = (L != INDEX_NONE) ? Note.Find(TEXT("]"), ESearchCase::CaseSensitive, ESearchDir::FromStart, L) : INDEX_NONE;
		}
		if (L == INDEX_NONE || R <= L)
		{
			return FString::Printf(TEXT("<kw>%s</>"), *ShiftPixelWidgetUtils::EscapeRichTextMarkup(Note));
		}

		const FString Title = Note.Mid(L + 1, R - L - 1).TrimStartAndEnd();
		FString Rest = Note.Mid(R + 1);
		Rest.RemoveFromStart(TEXT("："));
		Rest.RemoveFromStart(TEXT(":"));
		if (!ShiftLoc::IsEN())
		{
			Rest.ReplaceInline(TEXT("精力减少翻倍"), TEXT("耗精翻倍"));
			Rest.ReplaceInline(TEXT("KPI收益"), TEXT("得KPI"));
			Rest.ReplaceInline(TEXT("黑锅加码"), TEXT("背锅+1"));
			Rest.ReplaceInline(TEXT("黑锅额外"), TEXT("背锅"));
			Rest.ReplaceInline(TEXT("已安抚化解"), TEXT("已化解"));
			Rest.ReplaceInline(TEXT("免除摸鱼黑锅"), TEXT("免黑锅"));
		}
		Rest.TrimStartAndEndInline();

		const bool bDebuff =
			Title == TEXT("小李怨念") ||
			Title == TEXT("老张摆烂") ||
			Title == TEXT("陈哥小报告") ||
			Title.Contains(TEXT("Leo's Grudge"), ESearchCase::IgnoreCase) ||
			Title.Contains(TEXT("Hank's Slacking"), ESearchCase::IgnoreCase) ||
			Title.Contains(TEXT("Chad's Snitch"), ESearchCase::IgnoreCase) ||
			Title.Contains(TEXT("Grudge"), ESearchCase::IgnoreCase) ||
			Title.Contains(TEXT("Slacking"), ESearchCase::IgnoreCase) ||
			Title.Contains(TEXT("Snitch"), ESearchCase::IgnoreCase);
		const bool bCleared =
			Rest.Contains(TEXT("化解")) ||
			Rest.Contains(TEXT("Cleared"), ESearchCase::IgnoreCase) ||
			Rest.Contains(TEXT("Resolved"), ESearchCase::IgnoreCase) ||
			Rest.Contains(TEXT("Defused"), ESearchCase::IgnoreCase) ||
			Rest.Contains(TEXT("Soothed"), ESearchCase::IgnoreCase);
		const bool bBad = bDebuff && !bCleared;
		return Rest.IsEmpty()
			? FString::Printf(TEXT("<%s>%s</>"), bBad ? TEXT("warn") : TEXT("kw"), *ShiftPixelWidgetUtils::EscapeRichTextMarkup(Title))
			: FString::Printf(TEXT("<%s>%s</> %s"),
				bBad ? TEXT("warn") : TEXT("kw"),
				*ShiftPixelWidgetUtils::EscapeRichTextMarkup(Title),
				*ShiftPixelWidgetUtils::EscapeRichTextMarkup(Rest));
	}

	/**
	 * [V4] 白板回显一眼化：
	 *  第 1 行：一句大字结论（≤16 字，去掉冗长的过程描写与数值复述）
	 *  第 2 行：数值变化 + 负面/锦囊触发的彩色短标签（最多 3 个）
	 */
	static FString BuildGlanceEchoMarkup(const FString& Raw)
	{
		TArray<FString> Segments;
		const TCHAR* Sep = Raw.Contains(TEXT("｜")) ? TEXT("｜") : TEXT("|");
		Raw.ParseIntoArray(Segments, Sep, true);
		if (Segments.IsEmpty())
		{
			return FString();
		}
		for (FString& Seg : Segments)
		{
			Seg.TrimStartAndEndInline();
		}

		// --- 第 1 行：结论 ---
		FString Head = Segments[0];
		bool bShiftFace = Head.RemoveFromStart(TEXT("当场变脸！"));
		if (!bShiftFace)
		{
			bShiftFace = Head.RemoveFromStart(TEXT("SHIFT FACE!"), ESearchCase::IgnoreCase);
		}
		if (!bShiftFace)
		{
			bShiftFace = Head.RemoveFromStart(TEXT("SHIFT!"), ESearchCase::IgnoreCase);
		}
		Head.TrimStartAndEndInline();
		TArray<FString> NoteTags;

		// 「…：精力+2，黑锅+1。」这类冒号后跟数值的，拆成数值标签
		int32 ColonIdx = Head.Find(TEXT("："));
		if (ColonIdx == INDEX_NONE)
		{
			ColonIdx = Head.Find(TEXT(":"));
		}
		if (ColonIdx != INDEX_NONE && HasStatDelta(Head.Mid(ColonIdx + 1)))
		{
			FString Stats = Head.Mid(ColonIdx + 1);
			Stats.ReplaceInline(TEXT("。"), TEXT(""));
			Stats.ReplaceInline(TEXT("，"), TEXT("  "));
			Stats.ReplaceInline(TEXT(","), TEXT("  "));
			Stats.TrimStartAndEndInline();
			NoteTags.Add(FString::Printf(TEXT("<stat>%s</>"), *ShiftPixelWidgetUtils::EscapeRichTextMarkup(Stats)));
			Head = Head.Left(ColonIdx);
		}
		else
		{
			// 只保留第一句（到第一个 ！ 或 。）
			int32 CutIdx = INDEX_NONE;
			for (int32 i = 0; i < Head.Len(); ++i)
			{
				if (Head[i] == TEXT('！') || Head[i] == TEXT('。') || Head[i] == TEXT('!'))
				{
					CutIdx = i;
					break;
				}
			}
			if (CutIdx != INDEX_NONE && CutIdx + 1 < Head.Len())
			{
				Head = Head.Left(Head[CutIdx] == TEXT('。') ? CutIdx : CutIdx + 1);
			}
		}

		// 彻底移除 ... 硬截断：15pt 结论单行可容约 16.5 全角单位，超长时按智能均衡折行完整显示为对称两行
		Head.TrimStartAndEndInline();
		const FString PrefixStr = bShiftFace ? ShiftLoc::Str(TEXT("SHIFT! "), TEXT("变脸！")) : FString();
		const FString FullHeadBalanced = ShiftPixelWidgetUtils::FormatBalancedLines(PrefixStr + Head, 16.5f);

		TArray<FString> HeadLines;
		FullHeadBalanced.ParseIntoArray(HeadLines, TEXT("\n"), false);
		FString Markup;
		for (int32 LineIdx = 0; LineIdx < HeadLines.Num(); ++LineIdx)
		{
			if (LineIdx > 0)
			{
				Markup += TEXT("\n");
			}
			FString LineText = HeadLines[LineIdx];
			const bool bMatchedPrefix = (LineIdx == 0 && bShiftFace) &&
				(LineText.RemoveFromStart(TEXT("变脸！")) ||
				 LineText.RemoveFromStart(TEXT("SHIFT! "), ESearchCase::IgnoreCase) ||
				 LineText.RemoveFromStart(TEXT("SHIFT!"), ESearchCase::IgnoreCase));
			if (bMatchedPrefix)
			{
				Markup += ShiftLoc::Pick(TEXT("<headwarn>SHIFT! </>"), TEXT("<headwarn>变脸！</>"));
			}
			if (!LineText.IsEmpty())
			{
				Markup += FString::Printf(TEXT("<head>%s</>"), *ShiftPixelWidgetUtils::EscapeRichTextMarkup(LineText));
			}
		}

		// --- 第 2 行：短标签（自动去重） ---
		for (int32 SegIdx = 1; SegIdx < Segments.Num(); ++SegIdx)
		{
			TArray<FString> Parts;
			const TCHAR* PartSep = Segments[SegIdx].Contains(TEXT("、")) ? TEXT("、") : TEXT(";");
			Segments[SegIdx].ParseIntoArray(Parts, PartSep, true);
			for (const FString& Part : Parts)
			{
				const FString Tag = CompactNote(Part);
				if (!Tag.IsEmpty() && !NoteTags.Contains(Tag))
				{
					NoteTags.Add(Tag);
				}
			}
		}

		constexpr int32 MaxTags = 3;
		if (NoteTags.Num() > MaxTags)
		{
			NoteTags.SetNum(MaxTags);
		}
		if (!NoteTags.IsEmpty())
		{
			Markup += TEXT("\n") + FString::Join(NoteTags, ShiftLoc::Pick(TEXT("  |  "), TEXT("  ·  ")));
		}
		return Markup;
	}
}

void UShiftWhiteboardWidget::NativeConstruct()
{
	Super::NativeConstruct();

	ApplyStaticChrome();
	ApplyTypography();
	ClearActionEcho();
}

void UShiftWhiteboardWidget::InitBoard(const UShiftUIThemeDataAsset* InTheme)
{
	ThemeAsset = InTheme;

	ApplyStaticChrome();
	ApplyTypography();
	RefreshDarkModeMagnet(false);
	ClearActionEcho();
}

void UShiftWhiteboardWidget::RefreshFromSubsystem(const UShiftGameSubsystem* Subsystem)
{
	if (!Subsystem)
	{
		return;
	}

	ApplyStaticChrome();
	ApplyTypography();

	const UShiftGameDataAsset* GameData = Subsystem->GetGameData();
	const EShiftFlowState FlowState = Subsystem->GetFlowState();
	const int32 DayIndex = Subsystem->GetDayIndex();
	const int32 CurPhase = Subsystem->GetPhaseIndex();
	const int32 MaxPhases = FMath::Max(1, GameData ? GameData->MaxPhaseOneDay : 6);
	const int32 KPI = Subsystem->GetKPI();
	const int32 MaxKPI = FMath::Max(1, Subsystem->GetCurrentDailyKPITarget());
	const bool bDarkNow = Subsystem->IsDarkFaceMode();

	// 标题大厅态：在 3D 白板实时展示入职标语，随 SHIFT 变脸即时翻面吐槽！
	if (FlowState == EShiftFlowState::TitleScreen)
	{
		if (Txt_ShiftClock)
		{
			Txt_ShiftClock->SetText(FText::FromString(
				bDarkNow
					? ShiftLoc::Pick(TEXT("Mon | 09:00 Showtime!"), TEXT("周一 · 09:00 准备开演！"))
					: ShiftLoc::Pick(TEXT("Mon | 09:00 Clock In"), TEXT("周一 · 09:00 待打卡"))));
			Txt_ShiftClock->SetColorAndOpacity(FSlateColor(
				bDarkNow ? ShiftPixelStyle::CrimsonTag() : ShiftPixelStyle::InkDark()));
		}

		if (Box_PhaseDots && WidgetTree)
		{
			UTexture2D* DotDone = ThemeAsset ? ThemeAsset->UI_PhaseDot_Done.Get() : nullptr;
			UTexture2D* DotNow  = ThemeAsset ? ThemeAsset->UI_PhaseDot_Now.Get()  : nullptr;
			UTexture2D* DotTodo = ThemeAsset ? ThemeAsset->UI_PhaseDot_Todo.Get() : nullptr;
			if (DotDone && DotNow && DotTodo)
			{
				TArray<UTexture2D*> DotSprites;
				DotSprites.Reserve(MaxPhases);
				for (int32 i = 0; i < MaxPhases; ++i)
				{
					DotSprites.Add(bDarkNow ? DotNow : (i == 0 ? DotNow : DotTodo));
				}
				ShiftPixelWidgetUtils::PopulatePixelSpriteBar(WidgetTree, Box_PhaseDots, DotSprites, FVector2D(24.0f, 18.0f), 6.0f);
			}
			else
			{
				TArray<FLinearColor> DotColors;
				DotColors.Reserve(MaxPhases);
				for (int32 i = 0; i < MaxPhases; ++i)
				{
					DotColors.Add(bDarkNow ? ShiftPixelStyle::Red() : (i == 0 ? ShiftPixelStyle::BrassGold() : ShiftPixelStyle::Dim()));
				}
				ShiftPixelWidgetUtils::PopulateSolidFallbackBar(WidgetTree, Box_PhaseDots, DotColors, FVector2D(20.0f, 14.0f), 6.0f);
			}
		}

		if (Txt_KPIProgress)
		{
			Txt_KPIProgress->SetText(FText::FromString(
				bDarkNow
					? ShiftLoc::Pick(TEXT("Shady Rule: Delegate Blame"), TEXT("暗面守则 · 科学分锅"))
					: ShiftLoc::Pick(TEXT("Goal: Survive to Friday"), TEXT("本周目标 · 活着到周五"))));
			Txt_KPIProgress->SetColorAndOpacity(FSlateColor(
				bDarkNow ? ShiftPixelStyle::CrimsonTag() : ShiftPixelStyle::InkDark()));
		}

		if (Box_KPIBar && WidgetTree)
		{
			UTexture2D* PipKPI   = ThemeAsset ? ThemeAsset->UI_Pip_KPI.Get()   : nullptr;
			UTexture2D* PipBlame = ThemeAsset ? ThemeAsset->UI_Pip_BlameCrit.Get() : nullptr;
			UTexture2D* PipEmpty = ThemeAsset ? ThemeAsset->UI_Pip_Empty.Get() : nullptr;
			if (PipKPI && PipEmpty)
			{
				TArray<UTexture2D*> Pips;
				Pips.Reserve(MaxKPI);
				for (int32 i = 0; i < MaxKPI; ++i)
				{
					Pips.Add(bDarkNow ? (PipBlame ? PipBlame : PipKPI) : PipEmpty);
				}
				ShiftPixelWidgetUtils::PopulatePixelSpriteBar(WidgetTree, Box_KPIBar, Pips, FVector2D(24.0f, 30.0f), 3.0f);
			}
			else
			{
				TArray<FLinearColor> KPIColors;
				KPIColors.Reserve(MaxKPI);
				for (int32 i = 0; i < MaxKPI; ++i)
				{
					KPIColors.Add(bDarkNow ? ShiftPixelStyle::Red() : ShiftPixelStyle::BarTrackBg());
				}
				ShiftPixelWidgetUtils::PopulateSolidFallbackBar(WidgetTree, Box_KPIBar, KPIColors, FVector2D(20.0f, 24.0f), 3.0f);
			}
		}

		ShowActionEcho(
			FText::FromString(bDarkNow
				? ShiftLoc::Pick(TEXT("Goal: Who Eats the Blame?"), TEXT("今日目标 · 这锅甩给谁？"))
				: ShiftLoc::Pick(TEXT("Welcome! Full-Stack on the Clock!"), TEXT("欢迎入职 · 超级全栈开工！"))),
			bDarkNow);
		RefreshDarkModeMagnet(bDarkNow);
		BP_OnWhiteboardUpdated(DayIndex, CurPhase, KPI, MaxKPI, bDarkNow);
		return;
	}

	// 1. 星期与打卡时段（深靛白板笔墨色，无重黑阴影；早会剧场期间显示「周几 · 09:00 早会」）
	if (Txt_ShiftClock)
	{
		const FString PhaseText = (FlowState == EShiftFlowState::MorningStory)
			? ShiftLoc::Str(TEXT("09:00 Standup"), TEXT("09:00 早会"))
			: Subsystem->GetPhaseTimeText().ToString();
		const FString ClockText = ShiftLoc::IsEN()
			? FString::Printf(TEXT("%s | %s"), *Subsystem->GetDayNameText().ToString(), *PhaseText)
			: FString::Printf(TEXT("%s · %s"), *Subsystem->GetDayNameText().ToString(), *PhaseText);
		Txt_ShiftClock->SetText(FText::FromString(ShiftPixelWidgetUtils::SanitizePixelString(ClockText)));
		Txt_ShiftClock->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::InkDark()));
	}

	// 2. 6 格班次阶段灯（8x6 严格 3x 整数倍率 = 24x18，3D 白板远观清晰无锯齿）
	if (Box_PhaseDots && WidgetTree)
	{
		UTexture2D* DotDone = ThemeAsset ? ThemeAsset->UI_PhaseDot_Done.Get() : nullptr;
		UTexture2D* DotNow  = ThemeAsset ? ThemeAsset->UI_PhaseDot_Now.Get()  : nullptr;
		UTexture2D* DotTodo = ThemeAsset ? ThemeAsset->UI_PhaseDot_Todo.Get() : nullptr;

		if (DotDone && DotNow && DotTodo)
		{
			TArray<UTexture2D*> DotSprites;
			DotSprites.Reserve(MaxPhases);
			for (int32 PhaseIdx = 0; PhaseIdx < MaxPhases; ++PhaseIdx)
			{
				DotSprites.Add(PhaseIdx < CurPhase ? DotDone : (PhaseIdx == CurPhase ? DotNow : DotTodo));
			}
			ShiftPixelWidgetUtils::PopulatePixelSpriteBar(WidgetTree, Box_PhaseDots, DotSprites, FVector2D(24.0f, 18.0f), 6.0f);
		}
		else
		{
			TArray<FLinearColor> DotColors;
			DotColors.Reserve(MaxPhases);
			for (int32 PhaseIdx = 0; PhaseIdx < MaxPhases; ++PhaseIdx)
			{
				DotColors.Add(PhaseIdx < CurPhase
					? ShiftPixelStyle::Green()
					: (PhaseIdx == CurPhase ? ShiftPixelStyle::BrassGold() : ShiftPixelStyle::Dim()));
			}
			ShiftPixelWidgetUtils::PopulateSolidFallbackBar(WidgetTree, Box_PhaseDots, DotColors, FVector2D(20.0f, 14.0f), 6.0f);
		}
	}

	// 3. 当日 KPI 目标进度行（浅底深墨字，达标切深翠绿墨迹）
	if (Txt_KPIProgress)
	{
		Txt_KPIProgress->SetText(FText::FromString(ShiftLoc::IsEN()
			? FString::Printf(TEXT("KPI %d/%d"), KPI, MaxKPI)
			: FString::Printf(TEXT("今日 KPI %d/%d"), KPI, MaxKPI)));
		Txt_KPIProgress->SetColorAndOpacity(FSlateColor(
			KPI >= MaxKPI ? ShiftPixelStyle::GreenDark() : ShiftPixelStyle::InkDark()));
	}

	if (Box_KPIBar && WidgetTree)
	{
		UTexture2D* PipKPI   = ThemeAsset ? ThemeAsset->UI_Pip_KPI.Get()   : nullptr;
		UTexture2D* PipEmpty = ThemeAsset ? ThemeAsset->UI_Pip_Empty.Get() : nullptr;

		if (PipKPI && PipEmpty)
		{
			TArray<UTexture2D*> Pips;
			Pips.Reserve(MaxKPI);
			for (int32 i = 0; i < MaxKPI; ++i)
			{
				Pips.Add(i < KPI ? PipKPI : PipEmpty);
			}
			// [4A-1] 动态自适应灯珠尺寸：6~8 格保持 24x30，9~10+ 格微缩保证 520px 3D 白板内舒展不溢出
			const FVector2D KPIPipSize = (MaxKPI >= 11)
				? FVector2D(18.0f, 26.0f)
				: ((MaxKPI >= 9) ? FVector2D(20.0f, 28.0f) : FVector2D(24.0f, 30.0f));
			const float KPIPipGap = (MaxKPI >= 11) ? 2.0f : ((MaxKPI >= 9) ? 2.5f : 3.0f);
			ShiftPixelWidgetUtils::PopulatePixelSpriteBar(WidgetTree, Box_KPIBar, Pips, KPIPipSize, KPIPipGap);
		}
		else
		{
			TArray<FLinearColor> KPIColors;
			KPIColors.Reserve(MaxKPI);
			for (int32 i = 0; i < MaxKPI; ++i)
			{
				KPIColors.Add(i < KPI ? ShiftPixelStyle::Green() : ShiftPixelStyle::BarTrackBg());
			}
			const FVector2D KPIFallbackSize = (MaxKPI >= 9) ? FVector2D(16.0f, 22.0f) : FVector2D(20.0f, 24.0f);
			ShiftPixelWidgetUtils::PopulateSolidFallbackBar(WidgetTree, Box_KPIBar, KPIColors, KPIFallbackSize, (MaxKPI >= 9) ? 2.0f : 3.0f);
		}
	}

	// 4. 表 / 里态高对比磁贴胶囊
	RefreshDarkModeMagnet(bDarkNow);

	BP_OnWhiteboardUpdated(DayIndex, CurPhase, KPI, MaxKPI, bDarkNow);
}

void UShiftWhiteboardWidget::RefreshDarkModeMagnet(bool bIsDarkMode)
{
	// V3.1 精简：去除白板上的“表·老实认怂 / 里·腹黑甩锅”冗余磁贴（由中央 SHIFT 键帽与全室红光表达姿态）
	if (Border_AttitudeMagnet)
	{
		Border_AttitudeMagnet->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (Txt_AttitudeState)
	{
		Txt_AttitudeState->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UShiftWhiteboardWidget::ShowActionEcho(const FText& EchoText, bool bIsWarning)
{
	const FString CleanStr = ShiftPixelWidgetUtils::SanitizePixelString(EchoText.ToString());
	if (CleanStr.IsEmpty())
	{
		ClearActionEcho();
		return;
	}

	if (Border_EchoBanner)
	{
		FSlateBrush BannerBrush;
		BannerBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
		BannerBrush.TintColor = FSlateColor(bIsWarning
			? ShiftPixelStyle::FromHex(TEXT("#6E1022"))
			: ShiftPixelStyle::PanelBg());
		BannerBrush.OutlineSettings.CornerRadii = FVector4(0.0f, 0.0f, 0.0f, 0.0f);
		BannerBrush.OutlineSettings.Color = FSlateColor(bIsWarning
			? ShiftPixelStyle::Red()
			: ShiftPixelStyle::Green());
		BannerBrush.OutlineSettings.Width = 3.0f;
		BannerBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		BannerBrush.OutlineSettings.bUseBrushTransparency = false;

		Border_EchoBanner->SetBrush(BannerBrush);
		Border_EchoBanner->SetBrushColor(FLinearColor::White);
		Border_EchoBanner->SetPadding(FMargin(14.0f, 10.0f, 14.0f, 10.0f));
		if (UVerticalBoxSlot* BannerVSlot = Cast<UVerticalBoxSlot>(Border_EchoBanner->Slot))
		{
			BannerVSlot->SetHorizontalAlignment(HAlign_Fill);
			BannerVSlot->SetPadding(FMargin(10.0f, 10.0f, 10.0f, 0.0f));
		}
		Border_EchoBanner->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	if (Txt_EchoBanner)
	{
		Txt_EchoBanner->SetText(FText::FromString(CleanStr));
		Txt_EchoBanner->SetColorAndOpacity(FSlateColor(
			bIsWarning ? ShiftPixelStyle::BrassHighlight() : ShiftPixelStyle::Lime()));
		Txt_EchoBanner->SetJustification(ETextJustify::Center);
		Txt_EchoBanner->SetAutoWrapText(true);
		Txt_EchoBanner->SetLineHeightPercentage(1.28f);
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_EchoBanner,
			ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr,
			ShiftPixelStyle::FontSizeMD,
			FVector2D(1.0f, 1.0f));
		Txt_EchoBanner->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	// [V4] 优先用富文本一眼化排版（大字结论 + 彩色短标签），失败时回退到上面的纯文本
	EnsureRichEchoWidget();
	if (Rich_EchoBanner)
	{
		const FString Markup = ShiftWhiteboardInternal::BuildGlanceEchoMarkup(CleanStr);
		if (!Markup.IsEmpty())
		{
			if (UDataTable* Style = GetEchoStyle(bIsWarning))
			{
				Rich_EchoBanner->SetTextStyleSet(Style);
			}
			Rich_EchoBanner->SetText(FText::FromString(Markup));
			Rich_EchoBanner->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			if (Txt_EchoBanner)
			{
				Txt_EchoBanner->SetVisibility(ESlateVisibility::Collapsed);
			}
		}
	}
}

void UShiftWhiteboardWidget::EnsureRichEchoWidget()
{
	if (Rich_EchoBanner || !WidgetTree || !Border_EchoBanner)
	{
		return;
	}

	Rich_EchoBanner = WidgetTree->ConstructWidget<URichTextBlock>(URichTextBlock::StaticClass(), TEXT("Rich_EchoBanner"));
	if (!Rich_EchoBanner)
	{
		return;
	}
	Rich_EchoBanner->SetAutoWrapText(true);
	Rich_EchoBanner->SetWrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping);
	Rich_EchoBanner->SetJustification(ETextJustify::Center);
	Rich_EchoBanner->SetLineHeightPercentage(1.22f);
	Rich_EchoBanner->SetVisibility(ESlateVisibility::Collapsed);

	// 原 Txt_EchoBanner 直接作为 Border 内容：换成「富文本 + 隐藏的旧文本」垂直盒
	// 注意：开启自动换行的文本及其父 Slot 必须横向 Fill，居中对齐会让 Slate 按最小宽度逐字折行
	if (UVerticalBox* EchoVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass()))
	{
		if (UVerticalBoxSlot* RichSlot = EchoVBox->AddChildToVerticalBox(Rich_EchoBanner))
		{
			RichSlot->SetHorizontalAlignment(HAlign_Fill);
		}
		if (Txt_EchoBanner)
		{
			Txt_EchoBanner->RemoveFromParent();
			if (UVerticalBoxSlot* TxtSlot = EchoVBox->AddChildToVerticalBox(Txt_EchoBanner))
			{
				TxtSlot->SetHorizontalAlignment(HAlign_Fill);
			}
		}
		Border_EchoBanner->SetHorizontalAlignment(HAlign_Fill);
		Border_EchoBanner->SetVerticalAlignment(VAlign_Center);
		Border_EchoBanner->SetContent(EchoVBox);
		if (UBorderSlot* BSlot = Cast<UBorderSlot>(EchoVBox->Slot))
		{
			BSlot->SetHorizontalAlignment(HAlign_Fill);
			BSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
}

UDataTable* UShiftWhiteboardWidget::GetEchoStyle(bool bIsWarning)
{
	const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;
	if (CachedEchoFontAsset.Get() != FontAsset)
	{
		EchoStyleNormal = nullptr;
		EchoStyleWarning = nullptr;
		CachedEchoFontAsset = FontAsset;
	}

	TObjectPtr<UDataTable>& StyleRef = bIsWarning ? EchoStyleWarning : EchoStyleNormal;
	if (StyleRef)
	{
		return StyleRef;
	}

	UDataTable* Table = NewObject<UDataTable>(this);
	Table->RowStruct = FRichTextStyleRow::StaticStruct();
	const FSlateFontInfo HeadFont = ShiftPixelWidgetUtils::MakePixelFontInfo(FontAsset, ShiftPixelStyle::FontSizeMD);
	const FSlateFontInfo TagFont = ShiftPixelWidgetUtils::MakePixelFontInfo(FontAsset, ShiftPixelStyle::FontSizeSM);
	const FLinearColor ShadowCol(0.0f, 0.0f, 0.0f, 0.9f);

	auto AddRow = [Table, &ShadowCol](const TCHAR* Name, const FSlateFontInfo& Font, const FLinearColor& Col)
	{
		FRichTextStyleRow Row;
		Row.TextStyle = FTextBlockStyle::GetDefault();
		Row.TextStyle.SetFont(Font);
		Row.TextStyle.SetColorAndOpacity(FSlateColor(Col));
		Row.TextStyle.SetShadowOffset(FVector2D(1.0f, 1.0f));
		Row.TextStyle.SetShadowColorAndOpacity(ShadowCol);
		Table->AddRow(FName(Name), Row);
	};

	// 深底（暗蓝 / 暗红）上拉开字号与色相层次：第 1 行 18pt 大字结论，第 2 行 12pt 彩色短标签
	AddRow(TEXT("Default"), TagFont, ShiftPixelStyle::PureWhite());
	AddRow(TEXT("head"), HeadFont, bIsWarning ? ShiftPixelStyle::PureWhite() : ShiftPixelStyle::Lime());
	AddRow(TEXT("headwarn"), HeadFont, ShiftPixelStyle::BrassGold());
	AddRow(TEXT("stat"), TagFont, ShiftPixelStyle::SkyLight());
	AddRow(TEXT("kw"), TagFont, ShiftPixelStyle::Lime());
	AddRow(TEXT("warn"), TagFont, ShiftPixelStyle::BrassGold());

	StyleRef = Table;
	return Table;
}

void UShiftWhiteboardWidget::ClearActionEcho()
{
	if (Txt_EchoBanner)
	{
		Txt_EchoBanner->SetText(FText::GetEmpty());
	}
	if (Rich_EchoBanner)
	{
		Rich_EchoBanner->SetText(FText::GetEmpty());
		Rich_EchoBanner->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (Border_EchoBanner)
	{
		Border_EchoBanner->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UShiftWhiteboardWidget::ApplyStaticChrome()
{
	ShiftPixelWidgetUtils::ApplyCrispImage(
		Img_IconKPI,
		ThemeAsset ? ThemeAsset->Icon_KPI.Get() : nullptr,
		FVector2D(32.0f, 32.0f));

	if (Border_KPITrack)
	{
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_KPITrack,
			ThemeAsset ? ThemeAsset->UI_GaugeTrack.Get() : nullptr,
			ShiftSliceMargins::GaugeTrack,
			ShiftPixelStyle::BarTrackBg(),
			FLinearColor::White,
			1.0f);
		Border_KPITrack->SetPadding(FMargin(4.0f, 3.0f, 4.0f, 3.0f));
	}
}

void UShiftWhiteboardWidget::ApplyTypography()
{
	const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;

	// [4A-1] 白板为浅白/暖米底面：使用深靛墨色 InkDark 且放大字号（ShiftClock 20pt / KPIProgress 15pt）提升远景可读性
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(
		Txt_ShiftClock,
		FontAsset,
		20.0f,
		FVector2D::ZeroVector);
	if (Txt_ShiftClock)
	{
		Txt_ShiftClock->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::InkDark()));
	}

	ShiftPixelWidgetUtils::ApplyPixelTextStyle(
		Txt_KPIProgress,
		FontAsset,
		ShiftPixelStyle::FontSizeMD,
		FVector2D::ZeroVector);
	if (Txt_KPIProgress)
	{
		Txt_KPIProgress->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::InkDark()));
	}

	ShiftPixelWidgetUtils::ApplyPixelTextStyle(
		Txt_AttitudeState,
		FontAsset,
		ShiftPixelStyle::FontSizeSM,
		FVector2D(1.0f, 1.0f));
	if (Txt_AttitudeState)
	{
		Txt_AttitudeState->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PureWhite()));
	}
}
