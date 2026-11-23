#include "UI/ShiftCardWidget.h"
#include "UI/ShiftCardDragDropOp.h"
#include "UI/ShiftPixelStyle.h"
#include "UI/ShiftPixelWidgetUtils.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
#include "Data/ShiftGameDataAsset.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/SizeBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Framework/Text/TextLayout.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

void UShiftCardWidget::InitTheme(const UShiftUIThemeDataAsset* InTheme)
{
	ThemeAsset = InTheme;

	RefreshHoverArrowAsset();
	RefreshCardFrameVisuals(!bIsDragVisual && bIsCardHovered && !bIsDraggingCard && CurrentInspectBlurAlpha <= 0.05f);
	RefreshCardAvatarVisual();
	if (bHasInitializedOnce)
	{
		if (Border_FitChip && CachedFitChipColor.A > 0.0f)
		{
			ShiftPixelWidgetUtils::ApplyChipPill(
				Border_FitChip,
				ThemeAsset.Get(),
				CachedFitChipColor,
				FMargin(6.0f, 1.0f, 6.0f, 1.0f));
		}
		if (Border_SideChip)
		{
			ShiftPixelWidgetUtils::ApplyChipPill(
				Border_SideChip,
				ThemeAsset.Get(),
				bIsFlipped ? ShiftPixelStyle::CrimsonTag() : ShiftPixelStyle::OceanBlue(),
				FMargin(6.0f, 1.0f, 6.0f, 1.0f));
		}
	}
	ApplyCardTypography();
}

void UShiftCardWidget::SetupCardView(
	int32 InHandIndex,
	int32 InTotalHandCount,
	const FShiftHandCardInstance& InInstance,
	const FShiftCardDefinition& InDef,
	bool bInCanPlay,
	bool bInIsRelevant,
	bool bInIsDragVisual)
{
	const bool bWasInitialized = bHasInitializedOnce;
	const bool bWasHovered = bIsCardHovered;
	const bool bWasTargetActive = bTargetHighlightActive;
	const EShiftColleagueId OldTargetColleague = ActiveTargetColleagueId;
	const bool bFlippedThisCall = (!bInIsDragVisual && bWasInitialized && (InInstance.bIsFlipped != bIsFlipped));

	HandIndex = InHandIndex;
	TotalHandCount = FMath::Max(1, InTotalHandCount);
	CardInstanceId = InInstance.InstanceId;
	CachedCardId = InInstance.CardId;
	bIsFlipped = InInstance.bIsFlipped;
	bCanPlay = bInCanPlay;
	bCardRelevant = bInIsRelevant;
	bIsDragVisual = bInIsDragVisual;

	const FShiftCardSide& Side = bIsFlipped ? InDef.BackSide : InDef.FrontSide;
	ActiveTargetColleagueId = Side.TargetColleagueId;

	// 解析目标同事短名
	FString TargetShortName;
	if (Side.TargetColleagueId != EShiftColleagueId::None)
	{
		if (const UGameInstance* GI = GetGameInstance())
		{
			if (const UShiftGameSubsystem* Subsystem = GI->GetSubsystem<UShiftGameSubsystem>())
			{
				if (const UShiftGameDataAsset* GameData = Subsystem->GetGameData())
				{
					FShiftColleagueDefinition ColDef;
					if (GameData->GetColleagueDefinition(Side.TargetColleagueId, ColDef) && !ColDef.ShortName.IsEmpty())
					{
						TargetShortName = ColDef.ShortName.ToString();
					}
				}
			}
		}
		if (TargetShortName.IsEmpty())
		{
			TargetShortName = ShiftPixelWidgetUtils::GetColleagueFallbackShortName(Side.TargetColleagueId);
		}
	}

	const FString EffectPreview = ShiftPixelWidgetUtils::FormatSideEffectPreview(Side, TargetShortName);

	// 1. 顶部深色标题带：剥离括号前缀并避开左侧黄铜竖条与右侧三颗窗口灯
	if (Txt_CardTitle)
	{
		const FString DisplayTitle = ShiftPixelWidgetUtils::StripLeadingBracketPrefix(
			ShiftPixelWidgetUtils::SanitizePixelString(InDef.CardTitle.ToString()));
		Txt_CardTitle->SetText(FText::FromString(DisplayTitle));
		Txt_CardTitle->SetColorAndOpacity(FSlateColor(
			bIsFlipped ? ShiftPixelStyle::QuotePink() : ShiftPixelStyle::TitleCream()));
		Txt_CardTitle->SetClipping(EWidgetClipping::Inherit);
		Txt_CardTitle->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
		if (USizeBoxSlot* TitleSlot = Cast<USizeBoxSlot>(Txt_CardTitle->Slot))
		{
			TitleSlot->SetPadding(FMargin(8.0f, 0.0f, 22.0f, 0.0f));
			TitleSlot->SetVerticalAlignment(VAlign_Center);
		}
	}

	// 2. V3.1 精简：隐藏顶部切题标签胶囊（不切题!/通用/推进·翻车），让玩家直接读台词判断切题
	if (Border_FitChip)
	{
		Border_FitChip->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (Txt_FitTag)
	{
		Txt_FitTag->SetVisibility(ESlateVisibility::Collapsed);
	}

	// 3. 聊天气泡台词正文 + 动态彩色像素数值胶囊
	if (Txt_Quote)
	{
		const FString CleanDesc = ShiftPixelWidgetUtils::SanitizePixelString(Side.CardDesc.ToString());
		if (Box_EffectChips)
		{
			Txt_Quote->SetText(FText::FromString(CleanDesc));
		}
		else
		{
			Txt_Quote->SetText(FText::FromString(FString::Printf(TEXT("「%s」\n[%s]"), *CleanDesc, *EffectPreview)));
		}
		Txt_Quote->SetColorAndOpacity(FSlateColor(
			bIsFlipped ? ShiftPixelStyle::QuotePink() : ShiftPixelStyle::BubbleInk()));
	}

	if (Box_EffectChips)
	{
		const bool bNeedRebuildChips =
			!bEffectChipsBuilt ||
			(CachedChipsCardId != InInstance.CardId) ||
			(bCachedChipsFlipped != bIsFlipped) ||
			(CachedChipsTheme.Get() != ThemeAsset.Get());
		if (bNeedRebuildChips)
		{
			RebuildEffectChipPills(Side, TargetShortName);
			bEffectChipsBuilt = true;
			CachedChipsCardId = InInstance.CardId;
			bCachedChipsFlipped = bIsFlipped;
			CachedChipsTheme = ThemeAsset.Get();
		}
		Box_EffectChips->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	// 4. V3.1 精简：隐藏左下角态度标签胶囊（认怂/甩锅/自扛），保留卡面配色与头像直观区隔
	if (Border_SideChip)
	{
		Border_SideChip->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (Txt_SideTag)
	{
		Txt_SideTag->SetVisibility(ESlateVisibility::Collapsed);
	}

	// 5. 目标同事离场警告（或无数值胶囊时的目标提示）
	if (Txt_TargetWarning)
	{
		if (Side.TargetColleagueId != EShiftColleagueId::None && !TargetShortName.IsEmpty())
		{
			if (!bCanPlay)
			{
				Txt_TargetWarning->SetText(FText::FromString(FString::Printf(TEXT("@%s·离场"), *TargetShortName)));
				Txt_TargetWarning->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::Red()));
				Txt_TargetWarning->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			}
			else if (!Box_EffectChips)
			{
				const FString Suffix = Side.ColleagueBlame != 0
					? FString::Printf(TEXT(" 锅%+d"), Side.ColleagueBlame)
					: TEXT("");
				Txt_TargetWarning->SetText(FText::FromString(FString::Printf(TEXT("@%s%s"), *TargetShortName, *Suffix)));
				Txt_TargetWarning->SetColorAndOpacity(FSlateColor(
					bIsFlipped ? ShiftPixelStyle::TitlePink() : ShiftPixelStyle::TitleNavy()));
				Txt_TargetWarning->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			}
			else
			{
				Txt_TargetWarning->SetText(FText::GetEmpty());
				Txt_TargetWarning->SetVisibility(ESlateVisibility::Collapsed);
			}
			Txt_TargetWarning->SetClipping(EWidgetClipping::ClipToBounds);
		}
		else
		{
			Txt_TargetWarning->SetText(FText::GetEmpty());
			Txt_TargetWarning->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	// 6. 单层 9-Slice 边框、头像、悬停箭头与 Zpix 字体
	RefreshHoverArrowAsset();
	RefreshCardAvatarVisual();
	ApplyCardTypography();

	// 7. 姿态、透明度与悬停/翻面状态同步
	SetRenderTransformPivot(FVector2D(0.5f, 0.85f));
	if (bIsDragVisual)
	{
		ApplyHoverVisuals(false);
	}
	else
	{
		// V3.2 精简：去除悬停默认教学提示框，后续由独立新手教程承接
		SetToolTipText(FText::GetEmpty());

		if (!bWasInitialized)
		{
			RestoreFromDrag();
		}
		else
		{
			// 原地差量刷新：保留当前悬停与拖拽态，不因翻面或重排强行打断鼠标交互
			bIsCardHovered = bWasHovered && (CurrentInspectBlurAlpha <= 0.05f);
			if (!bIsDraggingCard)
			{
				const float BaseOpacity = bCanPlay ? 1.0f : 0.45f;
				SetRenderOpacity(FMath::Lerp(BaseOpacity, 0.16f, CurrentInspectBlurAlpha));
			}

			if (bFlippedThisCall)
			{
				bIsFlipAnimating = true;
				FlipElapsed = 0.0f;
				bColorFlashToDark = bIsFlipped;
				ColorFlashRemaining = ColorFlashDuration;
			}

			ApplyHoverVisuals(bIsCardHovered && !bIsDraggingCard && CurrentInspectBlurAlpha <= 0.05f);

			if (bWasTargetActive && (bIsCardHovered || bIsDraggingCard) && OldTargetColleague != ActiveTargetColleagueId)
			{
				if (OldTargetColleague != EShiftColleagueId::None)
				{
					OnCardHoverTargetChanged.Broadcast(OldTargetColleague, false);
				}
				if (ActiveTargetColleagueId != EShiftColleagueId::None)
				{
					OnCardHoverTargetChanged.Broadcast(ActiveTargetColleagueId, true);
				}
			}
		}

		bHasInitializedOnce = true;
	}

	BP_OnCardRefreshed(bIsFlipped, bCanPlay, bCardRelevant);

	if (bFlippedThisCall)
	{
		BP_OnCardFlipped(bIsFlipped);
	}
}

void UShiftCardWidget::RestoreFromDrag()
{
	bIsDraggingCard = false;
	bIsCardHovered = false;
	const float BaseOpacity = bCanPlay ? 1.0f : 0.45f;
	SetRenderOpacity(FMath::Lerp(BaseOpacity, 0.16f, CurrentInspectBlurAlpha));
	ApplyHoverVisuals(false);
	SetTargetHighlightActive(false);
}

void UShiftCardWidget::SetInspectBlurAlpha(float InAlpha)
{
	if (bIsDragVisual)
	{
		return;
	}

	const float ClampedAlpha = FMath::Clamp(InAlpha, 0.0f, 1.0f);
	if (FMath::IsNearlyEqual(CurrentInspectBlurAlpha, ClampedAlpha, 0.002f))
	{
		return;
	}

	CurrentInspectBlurAlpha = ClampedAlpha;

	if (CurrentInspectBlurAlpha > 0.05f && bIsCardHovered)
	{
		bIsCardHovered = false;
		SetTargetHighlightActive(false);
	}

	if (!bIsDraggingCard)
	{
		const float BaseOpacity = bCanPlay ? 1.0f : 0.45f;
		SetRenderOpacity(FMath::Lerp(BaseOpacity, 0.16f, CurrentInspectBlurAlpha));
	}

	ApplyHoverVisuals(bIsCardHovered && !bIsDraggingCard && CurrentInspectBlurAlpha <= 0.05f);
}

void UShiftCardWidget::NativeDestruct()
{
	bIsDraggingCard = false;
	bIsCardHovered = false;
	SetTargetHighlightActive(false);

	Super::NativeDestruct();
}

void UShiftCardWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (bIsDragVisual)
	{
		return;
	}

	bool bVisualDirty = false;

	// 1. 平滑悬停上浮 / 回落插值
	const float TargetHover = (bIsCardHovered && !bIsDraggingCard && CurrentInspectBlurAlpha <= 0.05f) ? 1.0f : 0.0f;
	if (!FMath::IsNearlyEqual(CurrentHoverAlpha, TargetHover, 0.002f))
	{
		const float HoverSpeed = (TargetHover > CurrentHoverAlpha) ? 16.0f : 12.0f;
		CurrentHoverAlpha = FMath::FInterpTo(CurrentHoverAlpha, TargetHover, InDeltaTime, HoverSpeed);
		if (FMath::Abs(CurrentHoverAlpha - TargetHover) < 0.004f)
		{
			CurrentHoverAlpha = TargetHover;
		}
		bVisualDirty = true;
	}

	if (CurrentHoverAlpha > 0.02f)
	{
		HoverArrowBobTime += InDeltaTime;
		bVisualDirty = true;
	}

	// 2. 2D 原地翻面展开弹跳动效
	if (bIsFlipAnimating)
	{
		bVisualDirty = true;
		FlipElapsed += InDeltaTime;
		if (FlipElapsed >= FMath::Max(0.08f, FlipDuration))
		{
			bIsFlipAnimating = false;
			FlipElapsed = 0.0f;
		}
	}

	// 3. 翻面流光衰减
	if (ColorFlashRemaining > 0.0f)
	{
		ColorFlashRemaining = FMath::Max(0.0f, ColorFlashRemaining - InDeltaTime);
		bVisualDirty = true;
	}

	if (bVisualDirty)
	{
		UpdateAnimatedTransformAndTint();
	}
}

void UShiftCardWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);

	if (bIsDragVisual || CurrentInspectBlurAlpha > 0.08f)
	{
		return;
	}

	bIsCardHovered = true;
	if (!bIsDraggingCard)
	{
		ApplyHoverVisuals(true);
	}
	SetTargetHighlightActive(true);
}

void UShiftCardWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);

	if (bIsDragVisual)
	{
		return;
	}

	bIsCardHovered = false;
	ApplyHoverVisuals(false);
	if (!bIsDraggingCard)
	{
		SetTargetHighlightActive(false);
	}
}

FReply UShiftCardWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bIsDragVisual)
	{
		return FReply::Unhandled();
	}

	if (CurrentInspectBlurAlpha > 0.20f)
	{
		OnBlurredCardClicked.Broadcast();
		ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
		return FReply::Handled();
	}

	UGameInstance* GI = GetGameInstance();
	UShiftGameSubsystem* Subsystem = GI ? GI->GetSubsystem<UShiftGameSubsystem>() : nullptr;
	if (!Subsystem || Subsystem->GetFlowState() != EShiftFlowState::HandReady)
	{
		return FReply::Unhandled();
	}

	if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		Subsystem->FlipSingleHandCard(HandIndex);
		ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
		return FReply::Handled();
	}

	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		return UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton).NativeReply;
	}

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UShiftCardWidget::NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bIsDragVisual)
	{
		return FReply::Unhandled();
	}

	if (CurrentInspectBlurAlpha > 0.20f)
	{
		OnBlurredCardClicked.Broadcast();
		ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
		return FReply::Handled();
	}

	UGameInstance* GI = GetGameInstance();
	UShiftGameSubsystem* Subsystem = GI ? GI->GetSubsystem<UShiftGameSubsystem>() : nullptr;
	if (!Subsystem || Subsystem->GetFlowState() != EShiftFlowState::HandReady)
	{
		return FReply::Unhandled();
	}

	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton ||
		InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		Subsystem->FlipSingleHandCard(HandIndex);
		ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
		return FReply::Handled();
	}

	return Super::NativeOnMouseButtonDoubleClick(InGeometry, InMouseEvent);
}

void UShiftCardWidget::NativeOnDragDetected(
	const FGeometry& InGeometry,
	const FPointerEvent& InMouseEvent,
	UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);

	if (bIsDragVisual || CurrentInspectBlurAlpha > 0.20f)
	{
		return;
	}

	UGameInstance* GI = GetGameInstance();
	UShiftGameSubsystem* Subsystem = GI ? GI->GetSubsystem<UShiftGameSubsystem>() : nullptr;
	if (!Subsystem || Subsystem->GetFlowState() != EShiftFlowState::HandReady)
	{
		return;
	}

	const TArray<FShiftHandCardInstance>& HandCards = Subsystem->GetHandCards();
	const UShiftGameDataAsset* GameData = Subsystem->GetGameData();
	if (!GameData || !HandCards.IsValidIndex(HandIndex))
	{
		return;
	}

	const FShiftHandCardInstance& Instance = HandCards[HandIndex];
	FShiftCardDefinition CardDef;
	if (!GameData->GetCardDefinition(Instance.CardId, CardDef))
	{
		return;
	}

	UShiftCardDragDropOp* DragOp = NewObject<UShiftCardDragDropOp>(this);
	DragOp->HandIndex = HandIndex;
	DragOp->CardInstanceId = CardInstanceId;
	DragOp->SourceCardWidget = this;
	DragOp->Pivot = EDragPivot::MouseDown;

	APlayerController* PC = GetOwningPlayer();
	UShiftCardWidget* DragVisual = PC
		? CreateWidget<UShiftCardWidget>(PC, GetClass())
		: CreateWidget<UShiftCardWidget>(GetWorld(), GetClass());
	if (DragVisual)
	{
		DragVisual->InitTheme(ThemeAsset.Get());
		DragVisual->SetupCardView(HandIndex, TotalHandCount, Instance, CardDef, bCanPlay, bCardRelevant, true);
		DragVisual->SetVisibility(ESlateVisibility::HitTestInvisible);
		DragVisual->SetRenderOpacity(0.94f);
		DragOp->DefaultDragVisual = DragVisual;
	}

	bIsDraggingCard = true;
	ApplyHoverVisuals(false);
	SetTargetHighlightActive(true);
	SetRenderOpacity(0.25f);
	OutOperation = DragOp;
}

void UShiftCardWidget::NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDragCancelled(InDragDropEvent, InOperation);
	RestoreFromDrag();
}

void UShiftCardWidget::RefreshCardFrameVisuals(bool bShowHoverVisual)
{
	if (Size_CardFooter)
	{
		Size_CardFooter->SetHeightOverride(42.0f);
	}

	const bool bHighlightFace = bIsDragVisual || bShowHoverVisual;

	// 1. 单层 9-Slice 卡面外壳（T_UI_CardFront / _Hover / T_UI_CardBack / _Hover）
	if (Border_CardFace)
	{
		UTexture2D* BaseCardTex = ThemeAsset
			? (bIsFlipped ? ThemeAsset->UI_CardBack.Get() : ThemeAsset->UI_CardFront.Get())
			: nullptr;
		UTexture2D* HoverCardTex = ThemeAsset
			? (bIsFlipped ? ThemeAsset->UI_CardBack_Hover.Get() : ThemeAsset->UI_CardFront_Hover.Get())
			: nullptr;
		UTexture2D* ActiveCardTex = (bHighlightFace && HoverCardTex) ? HoverCardTex : BaseCardTex;
		const FLinearColor FallbackCardCol = bIsFlipped ? ShiftPixelStyle::CardBackBg() : ShiftPixelStyle::CardFrontBg();

		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_CardFace,
			ActiveCardTex,
			ShiftSliceMargins::CardFrame,
			FallbackCardCol,
			FLinearColor::White,
			1.0f);
		Border_CardFace->SetPadding(ActiveCardTex
			? FMargin(8.0f, 3.0f, 12.0f, 10.0f)
			: FMargin(8.0f, 6.0f, 8.0f, 8.0f));
	}

	// 2. 单层 9-Slice 漫画对白气泡（T_UI_BubbleLight / T_UI_BubbleDark）
	if (Border_Bubble)
	{
		UTexture2D* ActiveBubbleTex = ThemeAsset
			? (bIsFlipped ? ThemeAsset->UI_BubbleDark.Get() : ThemeAsset->UI_BubbleLight.Get())
			: nullptr;
		const FLinearColor FallbackBubbleCol = bIsFlipped ? ShiftPixelStyle::BubbleBackBg() : ShiftPixelStyle::BubbleFrontBg();

		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_Bubble,
			ActiveBubbleTex,
			ShiftSliceMargins::SpeechBubble,
			FallbackBubbleCol,
			FLinearColor::White,
			1.0f);
		Border_Bubble->SetPadding(ActiveBubbleTex
			? FMargin(8.0f, 6.0f, 8.0f, 16.0f)
			: FMargin(6.0f, 5.0f, 6.0f, 6.0f));
	}

	// 3. 单层 9-Slice 右下角头像凹槽框（V4 减薄为 4px 精致细框 + 32x32 头像 = 40px 严丝合缝）
	if (Border_AvatarFrame)
	{
		UTexture2D* ActivePortraitTex = ThemeAsset
			? (bIsFlipped ? ThemeAsset->UI_PortraitBox_Dark.Get() : ThemeAsset->UI_PortraitBox_Normal.Get())
			: nullptr;

		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_AvatarFrame,
			ActivePortraitTex,
			ShiftSliceMargins::PortraitBox,
			ShiftPixelStyle::SlotDarkBg(),
			FLinearColor::White,
			1.0f);
		Border_AvatarFrame->SetPadding(ActivePortraitTex ? FMargin(4.0f) : FMargin(3.0f));
	}
}

void UShiftCardWidget::RefreshCardAvatarVisual()
{
	if (!Img_CardAvatar)
	{
		return;
	}

	UTexture2D* AvatarTex = nullptr;
	if (ThemeAsset)
	{
		AvatarTex = ThemeAsset->GetColleagueAvatar(ActiveTargetColleagueId);
		if (!AvatarTex)
		{
			AvatarTex = bIsFlipped ? ThemeAsset->Spr_MeDark.Get() : ThemeAsset->Spr_Me.Get();
		}
	}

	const FLinearColor AvatarTint = bCanPlay
		? FLinearColor::White
		: FLinearColor(0.45f, 0.45f, 0.48f, 0.85f);
	ShiftPixelWidgetUtils::ApplyCrispImage(Img_CardAvatar, AvatarTex, FVector2D(32.0f, 32.0f), AvatarTint);
}

void UShiftCardWidget::RefreshHoverArrowAsset()
{
	if (!Img_HoverArrow)
	{
		return;
	}

	UTexture2D* CursorTex = ThemeAsset ? ThemeAsset->Icon_CursorDown.Get() : nullptr;
	if (CursorTex)
	{
		ShiftPixelWidgetUtils::ApplyCrispImage(Img_HoverArrow, CursorTex, FVector2D(28.0f, 24.0f));
	}
	if (bIsDragVisual || CurrentHoverAlpha <= 0.04f || !CursorTex)
	{
		Img_HoverArrow->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UShiftCardWidget::RebuildEffectChipPills(const FShiftCardSide& Side, const FString& TargetShortName)
{
	if (!WidgetTree || !Box_EffectChips)
	{
		return;
	}

	ShiftPixelWidgetUtils::ClearDynamicBoxChildren(WidgetTree, Box_EffectChips);

	const FMargin ChipPad(4.0f, 1.0f, 4.0f, 1.0f);
	const float RightGap = 3.0f;
	int32 Count = 0;

	if (Side.CardAttribute.KPI != 0)
	{
		ShiftPixelWidgetUtils::AppendPixelChipPill(
			WidgetTree,
			Box_EffectChips,
			ThemeAsset.Get(),
			FString::Printf(TEXT("KPI%+d"), Side.CardAttribute.KPI),
			Side.CardAttribute.KPI > 0 ? ShiftPixelStyle::PillGreen() : ShiftPixelStyle::PillRed(),
			ChipPad,
			RightGap,
			ShiftPixelStyle::FontSizeXS,
			ShiftPixelStyle::PureWhite());
		++Count;
	}
	if (Side.CardAttribute.Energy != 0)
	{
		ShiftPixelWidgetUtils::AppendPixelChipPill(
			WidgetTree,
			Box_EffectChips,
			ThemeAsset.Get(),
			FString::Printf(TEXT("精%+d"), Side.CardAttribute.Energy),
			Side.CardAttribute.Energy > 0 ? ShiftPixelStyle::PillSky() : ShiftPixelStyle::PillOrange(),
			ChipPad,
			RightGap,
			ShiftPixelStyle::FontSizeXS,
			ShiftPixelStyle::PureWhite());
		++Count;
	}
	if (Side.CardAttribute.Blame != 0)
	{
		ShiftPixelWidgetUtils::AppendPixelChipPill(
			WidgetTree,
			Box_EffectChips,
			ThemeAsset.Get(),
			FString::Printf(TEXT("锅%+d"), Side.CardAttribute.Blame),
			Side.CardAttribute.Blame < 0 ? ShiftPixelStyle::PillGreen() : ShiftPixelStyle::PillRed(),
			ChipPad,
			RightGap,
			ShiftPixelStyle::FontSizeXS,
			ShiftPixelStyle::PureWhite());
		++Count;
	}
	if (Side.TargetColleagueId != EShiftColleagueId::None && Side.ColleagueBlame != 0 && !TargetShortName.IsEmpty())
	{
		ShiftPixelWidgetUtils::AppendPixelChipPill(
			WidgetTree,
			Box_EffectChips,
			ThemeAsset.Get(),
			FString::Printf(TEXT("%s%+d"), *TargetShortName, Side.ColleagueBlame),
			ShiftPixelStyle::PillPurple(),
			ChipPad,
			RightGap,
			ShiftPixelStyle::FontSizeXS,
			ShiftPixelStyle::PureWhite());
		++Count;
	}
	if (Count == 0)
	{
		ShiftPixelWidgetUtils::AppendPixelChipPill(
			WidgetTree,
			Box_EffectChips,
			ThemeAsset.Get(),
			TEXT("平稳"),
			ShiftPixelStyle::PillSlate(),
			ChipPad,
			RightGap,
			ShiftPixelStyle::FontSizeXS,
			ShiftPixelStyle::PureWhite());
	}
}

void UShiftCardWidget::ApplyHoverVisuals(bool bShowHoverVisual)
{
	RefreshCardFrameVisuals(bShowHoverVisual);

	if (bIsDragVisual)
	{
		SetRenderTransformAngle(0.0f);
		SetRenderTranslation(FVector2D::ZeroVector);
		SetRenderScale(FVector2D(1.0f, 1.0f));
		SetColorAndOpacity(FLinearColor::White);
		if (Img_HoverArrow)
		{
			Img_HoverArrow->SetVisibility(ESlateVisibility::Collapsed);
		}
		return;
	}

	UpdateAnimatedTransformAndTint();
}

void UShiftCardWidget::UpdateAnimatedTransformAndTint()
{
	if (bIsDragVisual)
	{
		return;
	}

	const FVector2D FanPose = ShiftPixelWidgetUtils::ComputeCardFanPose(HandIndex, FMath::Max(1, TotalHandCount));
	const float InspectSinkY = CurrentInspectBlurAlpha * 30.0f;
	const float RestY = static_cast<float>(FanPose.Y) + InspectSinkY;
	const float HoverTargetY = -22.0f;

	const float HoverEase = 1.0f - FMath::Pow(1.0f - FMath::Clamp(CurrentHoverAlpha, 0.0f, 1.0f), 2.2f);
	float FinalY = FMath::Lerp(RestY, HoverTargetY, HoverEase);

	// 原地翻面快速展开 + 轻微腾空
	float ScaleX = 1.0f;
	float FlipPopY = 0.0f;
	float FlipTintAlpha = 0.0f;
	if (bIsFlipAnimating)
	{
		const float NormT = FMath::Clamp(FlipElapsed / FMath::Max(0.08f, FlipDuration), 0.0f, 1.0f);
		const float EaseOut = 1.0f - FMath::Pow(1.0f - NormT, 3.0f);
		ScaleX = FMath::Lerp(0.14f, 1.0f, EaseOut);
		FlipPopY = -10.0f * FMath::Sin(NormT * PI);
		FlipTintAlpha = (1.0f - EaseOut) * 0.85f;
	}

	FinalY += FlipPopY;
	const bool bAtRestEndpoint = (!bIsFlipAnimating && (CurrentHoverAlpha <= 0.005f || CurrentHoverAlpha >= 0.995f));
	if (bAtRestEndpoint)
	{
		FinalY = FMath::RoundToFloat(FinalY);
		ScaleX = 1.0f;
	}

	SetRenderTransformAngle(0.0f);
	SetRenderTranslation(FVector2D(0.0f, FinalY));
	SetRenderScale(FVector2D(ScaleX, 1.0f));

	const float TrailAlpha = (ColorFlashDuration > KINDA_SMALL_NUMBER)
		? FMath::Clamp(ColorFlashRemaining / ColorFlashDuration, 0.0f, 1.0f)
		: 0.0f;
	const float ActiveFlashAlpha = FMath::Max(FlipTintAlpha, TrailAlpha * TrailAlpha);

	const FLinearColor HoverTint = FMath::Lerp(
		FLinearColor::White,
		FLinearColor(1.05f, 1.04f, 1.01f, 1.0f),
		CurrentHoverAlpha);

	FLinearColor FinalTint = HoverTint;
	if (ActiveFlashAlpha > 0.005f)
	{
		const FLinearColor FlashPeakColor = bColorFlashToDark
			? FLinearColor(1.52f, 0.62f, 0.86f, 1.0f)
			: FLinearColor(1.30f, 1.24f, 1.02f, 1.0f);
		FinalTint = FMath::Lerp(HoverTint, FlashPeakColor, ActiveFlashAlpha);
	}
	FinalTint.A = 1.0f;
	SetColorAndOpacity(FinalTint);

	if (Img_HoverArrow)
	{
		const bool bHasCursorTex = (ThemeAsset && ThemeAsset->Icon_CursorDown != nullptr);
		const bool bArrowVisible = (bHasCursorTex && CurrentHoverAlpha > 0.04f);
		Img_HoverArrow->SetVisibility(bArrowVisible
			? ESlateVisibility::SelfHitTestInvisible
			: ESlateVisibility::Collapsed);
		if (bArrowVisible)
		{
			const float ArrowBobY = FMath::Sin(HoverArrowBobTime * 6.0f) * 2.5f;
			Img_HoverArrow->SetRenderOpacity(CurrentHoverAlpha);
			Img_HoverArrow->SetRenderTranslation(FVector2D(0.0f, ArrowBobY));
		}
	}
}

void UShiftCardWidget::SetTargetHighlightActive(bool bActive)
{
	if (bIsDragVisual || bTargetHighlightActive == bActive)
	{
		return;
	}

	bTargetHighlightActive = bActive;
	OnCardHoverTargetChanged.Broadcast(ActiveTargetColleagueId, bActive);
}

void UShiftCardWidget::ApplyCardTypography()
{
	const UObject* FontAsset = ThemeAsset ? ThemeAsset->PixelFontAsset.Get() : nullptr;
	const FVector2D SmShadow(1.0f, 1.0f);
	const FLinearColor ShadowCol(0.0f, 0.0f, 0.0f, 0.88f);
	const FVector2D BodyShadow = bIsFlipped ? SmShadow : FVector2D::ZeroVector;

	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_CardTitle, FontAsset, ShiftPixelStyle::FontSizeSM, SmShadow, ShadowCol);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_Quote, FontAsset, ShiftPixelStyle::FontSizeSM, BodyShadow, ShadowCol);
	if (Txt_Quote)
	{
		Txt_Quote->SetJustification(ETextJustify::Center);
		Txt_Quote->SetLineHeightPercentage(1.28f);
		if (UVerticalBoxSlot* QuoteVSlot = Cast<UVerticalBoxSlot>(Txt_Quote->Slot))
		{
			QuoteVSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			QuoteVSlot->SetHorizontalAlignment(HAlign_Fill);
			QuoteVSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_TargetWarning, FontAsset, ShiftPixelStyle::FontSizeXS, BodyShadow, ShadowCol);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_SideTag, FontAsset, ShiftPixelStyle::FontSizeXS, SmShadow, ShadowCol);
	ShiftPixelWidgetUtils::ApplyPixelTextStyle(Txt_FitTag, FontAsset, ShiftPixelStyle::FontSizeXS, SmShadow, ShadowCol);
}
