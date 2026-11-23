#include "UI/ShiftMainWidget.h"
#include "UI/ShiftBottomDockWidget.h"
#include "UI/ShiftCardDragDropOp.h"
#include "UI/ShiftCardWidget.h"
#include "UI/ShiftChoicePanelWidget.h"
#include "UI/ShiftColleagueBadgeWidget.h"
#include "UI/ShiftDesktopIMWidget.h"
#include "UI/ShiftHandTrayWidget.h"
#include "UI/ShiftModalOverlayWidget.h"
#include "UI/ShiftPixelStyle.h"
#include "UI/ShiftPixelWidgetUtils.h"
#include "UI/ShiftSpeechBubbleWidget.h"
#include "UI/ShiftStatusBarWidget.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
#include "Data/ShiftGameDataAsset.h"
#include "Stage3D/ShiftColleagueSpotActor.h"
#include "Stage3D/ShiftOfficeStageActor.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/Border.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Text/TextLayout.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Styling/SlateBrush.h"
#include "TimerManager.h"

namespace ShiftMainWidgetInternal
{
	static FVector2D ResolveWidgetCanvasSize(UWidget* Widget, const FVector2D& FallbackSize)
	{
		if (!Widget) { return FallbackSize; }
		FVector2D Size = Widget->GetCachedGeometry().GetLocalSize();
		if (Size.X < 4.0 || Size.Y < 4.0)
		{
			Widget->ForceLayoutPrepass();
			Size = Widget->GetDesiredSize();
		}
		return FVector2D(Size.X >= 4.0 ? Size.X : FallbackSize.X, Size.Y >= 4.0 ? Size.Y : FallbackSize.Y);
	}

	static void PlaceCanvasWidget(UWidget* Widget, const FVector2D& CanvasPos, const FVector2D& Alignment)
	{
		if (UCanvasPanelSlot* CanvasSlot = Widget ? Cast<UCanvasPanelSlot>(Widget->Slot) : nullptr)
		{
			CanvasSlot->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 0.0f));
			CanvasSlot->SetAutoSize(true);
			CanvasSlot->SetAlignment(Alignment);
			CanvasSlot->SetPosition(CanvasPos);
		}
	}
}

void UShiftMainWidget::NativeConstruct()
{
	Super::NativeConstruct();

	ResolveAndInjectTheme();
	CacheSceneStageActors(true);

	if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		Subsystem->OnStateChanged.AddUniqueDynamic(this, &UShiftMainWidget::HandleSubsystemStateChanged);
		Subsystem->OnFaceModeChanged.AddUniqueDynamic(this, &UShiftMainWidget::HandleSubsystemFaceModeChanged);
		Subsystem->OnFeedbackTriggered.AddUniqueDynamic(this, &UShiftMainWidget::HandleSubsystemFeedback);
		Subsystem->OnFeedbackCleared.AddUniqueDynamic(this, &UShiftMainWidget::HandleSubsystemFeedbackCleared);
	}
	if (Panel_HandTray)
	{
		Panel_HandTray->OnCardHoverTargetChanged.RemoveAll(this);
		Panel_HandTray->OnCardHoverTargetChanged.AddUObject(this, &UShiftMainWidget::HandleCardHoverTargetChanged);
		Panel_HandTray->OnBlurredCardClicked.RemoveAll(this);
		Panel_HandTray->OnBlurredCardClicked.AddUObject(this, &UShiftMainWidget::RequestResetLookAround);
	}

	RefreshAllUI();
}

void UShiftMainWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StageShakeTimerHandle);
		World->GetTimerManager().ClearTimer(MismatchClearTimerHandle);
	}
	ActiveShakeStep = 0;

	if (UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		Subsystem->OnStateChanged.RemoveDynamic(this, &UShiftMainWidget::HandleSubsystemStateChanged);
		Subsystem->OnFaceModeChanged.RemoveDynamic(this, &UShiftMainWidget::HandleSubsystemFaceModeChanged);
		Subsystem->OnFeedbackTriggered.RemoveDynamic(this, &UShiftMainWidget::HandleSubsystemFeedback);
		Subsystem->OnFeedbackCleared.RemoveDynamic(this, &UShiftMainWidget::HandleSubsystemFeedbackCleared);
	}
	if (Panel_HandTray)
	{
		Panel_HandTray->OnCardHoverTargetChanged.RemoveAll(this);
		Panel_HandTray->OnBlurredCardClicked.RemoveAll(this);
	}
	if (AShiftOfficeStageActor* StageActor = CachedStageActor.Get())
	{
		StageActor->SetEdgePanBlockedByUI(false);
		StageActor->SetDraggingCard(false);
	}

	Super::NativeDestruct();
}

void UShiftMainWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (ActorRescanCooldown > 0.0f) { ActorRescanCooldown = FMath::Max(0.0f, ActorRescanCooldown - InDeltaTime); }
	else if (!CachedStageActor.IsValid() || CachedColleagueSpots.Num() < 3)
	{
		CacheSceneStageActors(false);
		ActorRescanCooldown = 1.0f;
	}

	if (AShiftOfficeStageActor* StageActor = CachedStageActor.Get())
	{
		const bool bIsDraggingCard = FSlateApplication::IsInitialized() && FSlateApplication::Get().IsDragDropping();
		const UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
		const bool bCanDragPlay = bIsDraggingCard && Subsystem && (Subsystem->GetFlowState() == EShiftFlowState::HandReady);
		SetDragOverlayActive(bCanDragPlay);

		const bool bHoverInteractive =
			(Panel_HandTray && Panel_HandTray->IsAnyInteractiveControlHovered()) ||
			(Panel_BottomDock && Panel_BottomDock->IsShiftButtonHovered()) ||
			(Panel_ChoiceDeck && Panel_ChoiceDeck->IsVisible() && Panel_ChoiceDeck->IsPointerHoveringControls());
		StageActor->SetEdgePanBlockedByUI(bHoverInteractive);
		StageActor->SetDraggingCard(bIsDraggingCard);

		const float TargetInspectAlpha = StageActor->GetLookAroundAlpha();
		if (!FMath::IsNearlyEqual(CurrentInspectUIAlpha, TargetInspectAlpha, 0.002f))
		{
			CurrentInspectUIAlpha = TargetInspectAlpha;
			ApplyInspectUIVisuals();
		}
	}
	else
	{
		const bool bIsDraggingCard = FSlateApplication::IsInitialized() && FSlateApplication::Get().IsDragDropping();
		const UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
		SetDragOverlayActive(bIsDraggingCard && Subsystem && (Subsystem->GetFlowState() == EShiftFlowState::HandReady));
	}

	UpdateWorldProjectedWidgets();
}

FReply UShiftMainWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::MiddleMouseButton && CurrentInspectUIAlpha > 0.05f)
	{
		RequestResetLookAround();
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UShiftMainWidget::RefreshAllUI()
{
	const UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
	if (!Subsystem) { return; }
	if (!RuntimeTheme) { ResolveAndInjectTheme(); }
	CacheSceneStageActors(false);

	const EShiftFlowState FlowState = Subsystem->GetFlowState();
	const bool bShowModal = (FlowState == EShiftFlowState::ModalPopup);
	const bool bShowHandTray = (FlowState == EShiftFlowState::HandReady || FlowState == EShiftFlowState::ModalPopup);
	bLogicalChoiceDeckVisible = (FlowState == EShiftFlowState::ShiftChoosing || FlowState == EShiftFlowState::ShiftResult);

	if (Panel_StatusBar) { Panel_StatusBar->RefreshFromSubsystem(Subsystem); }
	RefreshDialogueChannel(Subsystem);

	if (FlowState != EShiftFlowState::HandReady || Subsystem->GetEventReactionText().IsEmpty())
	{
		HideMismatchPopup();
	}

	if (Panel_ChoiceDeck)
	{
		Panel_ChoiceDeck->SetVisibility(bLogicalChoiceDeckVisible ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		if (bLogicalChoiceDeckVisible) { Panel_ChoiceDeck->RefreshFromSubsystem(Subsystem); }
	}
	if (Panel_HandTray)
	{
		Panel_HandTray->RefreshFromSubsystem(Subsystem);
		Panel_HandTray->SetVisibility(bShowHandTray ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		HoveredCardTargetColleague = (FlowState == EShiftFlowState::HandReady)
			? Panel_HandTray->GetCurrentHoveredTargetColleague()
			: EShiftColleagueId::None;
	}
	else { HoveredCardTargetColleague = EShiftColleagueId::None; }

	if (!FSlateApplication::IsInitialized() || !FSlateApplication::Get().IsDragDropping())
	{
		DraggedCardTargetColleague = EShiftColleagueId::None;
	}

	RefreshAllColleagueBadges(Subsystem);
	RefreshDarkModeChrome(Subsystem);

	if (Panel_ModalOverlay)
	{
		Panel_ModalOverlay->SetVisibility(bShowModal ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (bShowModal) { Panel_ModalOverlay->RefreshFromSubsystem(Subsystem); }
	}

	ApplyInspectUIVisuals();
	UpdateWorldProjectedWidgets();
}

void UShiftMainWidget::ResolveAndInjectTheme()
{
	RuntimeTheme = ThemeAsset ? ThemeAsset.Get() : UShiftUIThemeDataAsset::LoadOrCreateDefaultTheme(this);
	if (RuntimeTheme) { RuntimeTheme->EnsureDefaultAssetsLoaded(); }

	if (Panel_StatusBar)    { Panel_StatusBar->InitPanel(RuntimeTheme); }
	if (Panel_ChoiceDeck)   { Panel_ChoiceDeck->InitPanel(RuntimeTheme); }
	if (Panel_HandTray)     { Panel_HandTray->InitPanel(RuntimeTheme); }
	if (Panel_BottomDock)   { Panel_BottomDock->InitPanel(RuntimeTheme); }
	if (Panel_ModalOverlay) { Panel_ModalOverlay->InitPanel(RuntimeTheme); }
	if (Panel_SpeechBubble) { Panel_SpeechBubble->InitPanel(RuntimeTheme); }
	if (Panel_DesktopIM)    { Panel_DesktopIM->InitPanel(RuntimeTheme); }
	if (Badge_Li)           { Badge_Li->InitBadge(EShiftColleagueId::Li, RuntimeTheme); }
	if (Badge_Zhang)        { Badge_Zhang->InitBadge(EShiftColleagueId::Zhang, RuntimeTheme); }
	if (Badge_Chen)         { Badge_Chen->InitBadge(EShiftColleagueId::Chen, RuntimeTheme); }

	if (Border_DarkModeFrame)
	{
		if (UTexture2D* VignetteTex = RuntimeTheme ? RuntimeTheme->UI_DarkVignetteCorner.Get() : nullptr)
		{
			ShiftPixelWidgetUtils::ApplyNineSliceBorder(
				Border_DarkModeFrame, VignetteTex, ShiftSliceMargins::DarkVignette, FLinearColor::Transparent, FLinearColor::White, 1.0f);
		}
		else
		{
			FSlateBrush HollowBrush;
			HollowBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
			HollowBrush.TintColor = FSlateColor(FLinearColor::Transparent);
			HollowBrush.OutlineSettings.Color = FSlateColor(ShiftPixelStyle::Red());
			HollowBrush.OutlineSettings.Width = 4.0f;
			HollowBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
			HollowBrush.OutlineSettings.bUseBrushTransparency = false;
			Border_DarkModeFrame->SetBrush(HollowBrush);
			Border_DarkModeFrame->SetBrushColor(FLinearColor::White);
		}
		Border_DarkModeFrame->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (Border_DragDropCatcher)
	{
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_DragDropCatcher, nullptr, FMargin(0.0f), FLinearColor::Transparent);
		Border_DragDropCatcher->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (Txt_DragCancelLabel)
	{
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_DragCancelLabel,
			RuntimeTheme ? RuntimeTheme->PixelFontAsset.Get() : nullptr,
			ShiftPixelStyle::FontSizeSM,
			FVector2D(1.0f, 1.0f));
	}
	if (Txt_MismatchPopup)
	{
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_MismatchPopup,
			RuntimeTheme ? RuntimeTheme->PixelFontAsset.Get() : nullptr,
			ShiftPixelStyle::FontSizeMD,
			FVector2D(1.0f, 1.0f));
		Txt_MismatchPopup->SetJustification(ETextJustify::Center);
	}
	HideMismatchPopup();
	SetCancelZoneHighlight(false, true);
	SetDragOverlayActive(false, true);
}

void UShiftMainWidget::CacheSceneStageActors(bool bForceRescan)
{
	UWorld* World = GetWorld();
	if (!World) { return; }

	if (bForceRescan || !CachedStageActor.IsValid())
	{
		CachedStageActor = Cast<AShiftOfficeStageActor>(
			UGameplayStatics::GetActorOfClass(World, AShiftOfficeStageActor::StaticClass()));
	}

	bool bNeedSpots = bForceRescan || (CachedColleagueSpots.Num() < 3);
	for (const TPair<EShiftColleagueId, TWeakObjectPtr<AShiftColleagueSpotActor>>& Pair : CachedColleagueSpots)
	{
		if (!Pair.Value.IsValid()) { bNeedSpots = true; break; }
	}
	if (bNeedSpots)
	{
		CachedColleagueSpots.Reset();
		for (TActorIterator<AShiftColleagueSpotActor> It(World); It; ++It)
		{
			if (AShiftColleagueSpotActor* Spot = *It; Spot && Spot->BoundColleagueId != EShiftColleagueId::None)
			{
				CachedColleagueSpots.Add(Spot->BoundColleagueId, Spot);
			}
		}
	}
}

AShiftColleagueSpotActor* UShiftMainWidget::FindColleagueSpot(EShiftColleagueId ColleagueId) const
{
	const TWeakObjectPtr<AShiftColleagueSpotActor>* Found = CachedColleagueSpots.Find(ColleagueId);
	return Found ? Found->Get() : nullptr;
}

UShiftGameSubsystem* UShiftMainWidget::GetShiftSubsystem() const
{
	UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetSubsystem<UShiftGameSubsystem>() : nullptr;
}

void UShiftMainWidget::RefreshDialogueChannel(const UShiftGameSubsystem* Subsystem)
{
	const EShiftFlowState FlowState = Subsystem->GetFlowState();
	if (FlowState == EShiftFlowState::ModalPopup)
	{
		ActiveBubbleSpeakerId = EShiftColleagueId::None;
		bLogicalSpeechBubbleVisible = false;
		bLogicalDesktopIMVisible = false;
		SetActiveDropHighlight(false, true);
		if (Panel_SpeechBubble) { Panel_SpeechBubble->SetVisibility(ESlateVisibility::Collapsed); }
		if (Panel_DesktopIM)    { Panel_DesktopIM->SetVisibility(ESlateVisibility::Collapsed); }
		return;
	}

	const FShiftEventDefinition& Event = Subsystem->GetCurrentEvent();
	const bool bIsInteraction = (FlowState == EShiftFlowState::ShiftChoosing || FlowState == EShiftFlowState::ShiftResult);
	const FText& EffectiveSpeaker = (bIsInteraction && !Subsystem->GetActiveInteraction().CurrentBranch.ResponderName.IsEmpty())
		? Subsystem->GetActiveInteraction().CurrentBranch.ResponderName
		: Event.SpeakerName;
	const FString SpeakerName = EffectiveSpeaker.ToString();
	const FString SpeakerRole = (!bIsInteraction || EffectiveSpeaker.EqualTo(Event.SpeakerName))
		? Event.SpeakerRole.ToString()
		: FString();

	const EShiftColleagueId SpeakerColId = RuntimeTheme
		? RuntimeTheme->ResolveSpeakerColleagueId(SpeakerName, SpeakerRole)
		: EShiftColleagueId::None;
	const AShiftColleagueSpotActor* SpeakerSpot = FindColleagueSpot(SpeakerColId);
	const bool bUseInSeatBubble =
		(SpeakerColId != EShiftColleagueId::None) &&
		!Subsystem->GetColleagueState(SpeakerColId).bIsLeaves &&
		(SpeakerSpot != nullptr) &&
		(Panel_SpeechBubble != nullptr);

	ActiveBubbleSpeakerId = bUseInSeatBubble ? SpeakerColId : EShiftColleagueId::None;
	bActiveBubbleTailLeft = bUseInSeatBubble ? SpeakerSpot->ShouldBubbleExtendRight() : true;
	bLogicalSpeechBubbleVisible = bUseInSeatBubble;
	bLogicalDesktopIMVisible = !bUseInSeatBubble && (Panel_DesktopIM != nullptr);

	if (Panel_SpeechBubble)
	{
		Panel_SpeechBubble->SetVisibility(bLogicalSpeechBubbleVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (!bLogicalSpeechBubbleVisible) { Panel_SpeechBubble->SetDropHighlight(false); }
		else if (bIsInteraction) { Panel_SpeechBubble->ShowInteractionReply(Subsystem, bActiveBubbleTailLeft); }
		else { Panel_SpeechBubble->ShowEventDialogue(Subsystem, bActiveBubbleTailLeft); }
	}
	if (Panel_DesktopIM)
	{
		Panel_DesktopIM->SetVisibility(bLogicalDesktopIMVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (!bLogicalDesktopIMVisible) { Panel_DesktopIM->SetDropHighlight(false); }
		else if (bIsInteraction) { Panel_DesktopIM->ShowInteractionMessage(Subsystem); }
		else { Panel_DesktopIM->ShowEventMessage(Subsystem); }
	}
}

void UShiftMainWidget::RefreshAllColleagueBadges(const UShiftGameSubsystem* Subsystem)
{
	if (!Subsystem) { return; }
	const EShiftColleagueId TargetId = GetActiveTargetedColleague();
	if (Badge_Li)    { Badge_Li->RefreshBadge(Subsystem, TargetId == EShiftColleagueId::Li); }
	if (Badge_Zhang) { Badge_Zhang->RefreshBadge(Subsystem, TargetId == EShiftColleagueId::Zhang); }
	if (Badge_Chen)  { Badge_Chen->RefreshBadge(Subsystem, TargetId == EShiftColleagueId::Chen); }
}

void UShiftMainWidget::RefreshDarkModeChrome(const UShiftGameSubsystem* Subsystem)
{
	const EShiftFlowState FlowState = Subsystem ? Subsystem->GetFlowState() : EShiftFlowState::HandReady;
	const bool bIsDarkMode = Subsystem && Subsystem->IsDarkFaceMode();
	const bool bIsChoosing = (FlowState == EShiftFlowState::ShiftChoosing);
	const bool bShiftedResult = (FlowState == EShiftFlowState::ShiftResult) && Subsystem->GetActiveInteraction().bChoseShiftFace;
	const bool bShowDarkVignette = bIsDarkMode || bShiftedResult;
	const bool bShiftInteractive = (FlowState == EShiftFlowState::HandReady || bIsChoosing);
	const bool bShowShiftKeycap = bShiftInteractive;

	if (Border_DarkModeFrame)
	{
		Border_DarkModeFrame->SetVisibility(bShowDarkVignette ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (Panel_BottomDock)
	{
		Panel_BottomDock->RefreshDarkMode(bIsDarkMode, bShiftInteractive, bIsChoosing, bShowShiftKeycap);
	}
}

void UShiftMainWidget::UpdateWorldProjectedWidgets()
{
	using namespace ShiftMainWidgetInternal;

	const APlayerController* PC = GetOwningPlayer();
	FVector2D ViewportLocalSize = GetCachedGeometry().GetLocalSize();
	if (ViewportLocalSize.X <= 1.0 || ViewportLocalSize.Y <= 1.0)
	{
		const float DPIScale = FMath::Max(0.01f, UWidgetLayoutLibrary::GetViewportScale(this));
		ViewportLocalSize = UWidgetLayoutLibrary::GetViewportSize(this) / static_cast<double>(DPIScale);
	}
	if (ViewportLocalSize.X <= 1.0 || ViewportLocalSize.Y <= 1.0) { return; }

	const float BottomSafeMargin = static_cast<float>(FMath::Clamp(ViewportLocalSize.Y * 0.34, 180.0, 310.0));

	// 1. 三位同事随身铭牌投影至立牌底座/胸前
	const TPair<EShiftColleagueId, UShiftColleagueBadgeWidget*> Badges[] = {
		{ EShiftColleagueId::Li, Badge_Li.Get() },
		{ EShiftColleagueId::Zhang, Badge_Zhang.Get() },
		{ EShiftColleagueId::Chen, Badge_Chen.Get() }
	};
	for (const TPair<EShiftColleagueId, UShiftColleagueBadgeWidget*>& Entry : Badges)
	{
		UShiftColleagueBadgeWidget* Badge = Entry.Value;
		if (!Badge) { continue; }
		const AShiftColleagueSpotActor* Spot = FindColleagueSpot(Entry.Key);
		FVector2D CanvasPos = FVector2D::ZeroVector;
		const bool bProjected = Spot && ShiftPixelWidgetUtils::ProjectWorldToCanvasPosition(PC, Spot->GetNameplateWorldLocation(), CanvasPos);
		const bool bInFrustum = bProjected &&
			CanvasPos.X >= -60.0 && CanvasPos.X <= ViewportLocalSize.X + 60.0 &&
			CanvasPos.Y >= -60.0 && CanvasPos.Y <= ViewportLocalSize.Y + 60.0;
		if (!bInFrustum) { Badge->SetVisibility(ESlateVisibility::Collapsed); continue; }

		Badge->SetVisibility(ESlateVisibility::HitTestInvisible);
		const FVector2D Alignment(0.5, 0.5);
		PlaceCanvasWidget(Badge, ShiftPixelWidgetUtils::ClampCanvasPositionToSafeZone(
			CanvasPos, ResolveWidgetCanvasSize(Badge, FVector2D(132.0, 56.0)), ViewportLocalSize, FMargin(12.0f), Alignment), Alignment);
	}

	// 2. 在座同事延伸漫画气泡投影至发话人嘴侧
	if (bLogicalSpeechBubbleVisible && Panel_SpeechBubble && Panel_SpeechBubble->IsVisible() &&
		ActiveBubbleSpeakerId != EShiftColleagueId::None)
	{
		const AShiftColleagueSpotActor* Spot = FindColleagueSpot(ActiveBubbleSpeakerId);
		const bool bTailLeft = Spot ? Spot->ShouldBubbleExtendRight() : bActiveBubbleTailLeft;
		const FVector2D Alignment(bTailLeft ? 0.0 : 1.0, 1.0);
		const FVector2D BubbleSize = ResolveWidgetCanvasSize(Panel_SpeechBubble, FVector2D(390.0, 210.0));
		FVector2D RawPos(bTailLeft ? ViewportLocalSize.X * 0.24 : ViewportLocalSize.X * 0.76, ViewportLocalSize.Y * 0.44);
		FVector2D ProjectedPos = FVector2D::ZeroVector;
		if (Spot && ShiftPixelWidgetUtils::ProjectWorldToCanvasPosition(PC, Spot->GetSpeechBubbleWorldLocation(), ProjectedPos))
		{
			RawPos = ProjectedPos + FVector2D(bTailLeft ? -12.0 : 12.0, -4.0);
		}
		PlaceCanvasWidget(Panel_SpeechBubble, ShiftPixelWidgetUtils::ClampCanvasPositionToSafeZone(
			RawPos, BubbleSize, ViewportLocalSize, FMargin(18.0f, 16.0f, 18.0f, BottomSafeMargin), Alignment), Alignment);
	}

	// 3. 桌面电脑职聊弹窗投影至左偏前显示器上方（缺舞台或背向相机时回退左侧视口）
	if (bLogicalDesktopIMVisible && Panel_DesktopIM && Panel_DesktopIM->IsVisible())
	{
		const FVector2D Alignment(0.5, 1.0);
		const FVector2D IMSize = ResolveWidgetCanvasSize(Panel_DesktopIM, FVector2D(380.0, 240.0));
		const AShiftOfficeStageActor* StageActor = CachedStageActor.Get();
		FVector2D RawPos(28.0 + IMSize.X * 0.5, 150.0 + IMSize.Y);
		FVector2D ProjectedPos = FVector2D::ZeroVector;
		if (StageActor && ShiftPixelWidgetUtils::ProjectWorldToCanvasPosition(PC, StageActor->GetMonitorPopupWorldLocation(), ProjectedPos))
		{
			RawPos = FVector2D(ProjectedPos.X, ProjectedPos.Y - 6.0);
		}
		PlaceCanvasWidget(Panel_DesktopIM, ShiftPixelWidgetUtils::ClampCanvasPositionToSafeZone(
			RawPos, IMSize, ViewportLocalSize, FMargin(18.0f, 24.0f, 18.0f, BottomSafeMargin), Alignment), Alignment);
	}
}

bool UShiftMainWidget::NativeOnDragOver(
	const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	const UShiftCardDragDropOp* CardOp = Cast<UShiftCardDragDropOp>(InOperation);
	if (!CardOp) { return Super::NativeOnDragOver(InGeometry, InDragDropEvent, InOperation); }

	SetDragOverlayActive(true);

	EShiftColleagueId DragTarget = EShiftColleagueId::None;
	if (CardOp->SourceCardWidget.IsValid()) { DragTarget = CardOp->SourceCardWidget->GetTargetColleagueId(); }
	else if (const UShiftGameSubsystem* Subsystem = GetShiftSubsystem())
	{
		const UShiftGameDataAsset* GameData = Subsystem->GetGameData();
		const TArray<FShiftHandCardInstance>& HandCards = Subsystem->GetHandCards();
		FShiftCardDefinition CardDef;
		if (GameData && HandCards.IsValidIndex(CardOp->HandIndex) && GameData->GetCardDefinition(HandCards[CardOp->HandIndex].CardId, CardDef))
		{
			DragTarget = HandCards[CardOp->HandIndex].bIsFlipped ? CardDef.BackSide.TargetColleagueId : CardDef.FrontSide.TargetColleagueId;
		}
	}

	if (DragTarget != DraggedCardTargetColleague)
	{
		DraggedCardTargetColleague = DragTarget;
		RefreshAllColleagueBadges(GetShiftSubsystem());
	}

	if (!bDragPlayArmed && HasPointerReachedPlayArmThreshold(InGeometry, InDragDropEvent))
	{
		SetDragPlayArmed(true);
	}

	const bool bInCancelZone = bDragPlayArmed && IsPointerInCancelZone(InDragDropEvent);
	SetCancelZoneHighlight(bInCancelZone);
	SetActiveDropHighlight(bDragPlayArmed && !bInCancelZone && IsPointerInPlayDropZone(InGeometry, InDragDropEvent));

	if (CardOp->DefaultDragVisual)
	{
		const float VisualScale = bDragPlayArmed ? (bInCancelZone ? 0.90f : 1.06f) : 0.96f;
		CardOp->DefaultDragVisual->SetRenderScale(FVector2D(VisualScale, VisualScale));
	}
	return true;
}

bool UShiftMainWidget::NativeOnDrop(
	const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	const bool bWasArmed = bDragPlayArmed || HasPointerReachedPlayArmThreshold(InGeometry, InDragDropEvent);
	const bool bDroppedInCancel = bWasArmed && IsPointerInCancelZone(InDragDropEvent);
	const bool bDroppedInPlay = bWasArmed && !bDroppedInCancel && IsPointerInPlayDropZone(InGeometry, InDragDropEvent);
	SetDragOverlayActive(false, true);

	if (DraggedCardTargetColleague != EShiftColleagueId::None || HoveredCardTargetColleague != EShiftColleagueId::None)
	{
		DraggedCardTargetColleague = EShiftColleagueId::None;
		HoveredCardTargetColleague = EShiftColleagueId::None;
		RefreshAllColleagueBadges(GetShiftSubsystem());
	}

	UShiftCardDragDropOp* CardOp = Cast<UShiftCardDragDropOp>(InOperation);
	if (!CardOp) { return Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation); }

	UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
	if (!bDroppedInPlay || !Subsystem || Subsystem->GetFlowState() != EShiftFlowState::HandReady)
	{
		if (CardOp->SourceCardWidget.IsValid()) { CardOp->SourceCardWidget->RestoreFromDrag(); }
		return false;
	}

	const TArray<FShiftHandCardInstance>& HandCards = Subsystem->GetHandCards();
	int32 ResolvedIndex = CardOp->HandIndex;
	if (!HandCards.IsValidIndex(ResolvedIndex) || HandCards[ResolvedIndex].InstanceId != CardOp->CardInstanceId)
	{
		ResolvedIndex = HandCards.IndexOfByPredicate([CardOp](const FShiftHandCardInstance& Item)
		{
			return Item.InstanceId == CardOp->CardInstanceId;
		});
	}
	if (ResolvedIndex == INDEX_NONE)
	{
		if (CardOp->SourceCardWidget.IsValid()) { CardOp->SourceCardWidget->RestoreFromDrag(); }
		return false;
	}

	if (!Subsystem->TryPlayCard(ResolvedIndex) && CardOp->SourceCardWidget.IsValid())
	{
		CardOp->SourceCardWidget->RestoreFromDrag();
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
	return true;
}

void UShiftMainWidget::NativeOnDragLeave(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDragLeave(InDragDropEvent, InOperation);
	SetCancelZoneHighlight(false);
	SetActiveDropHighlight(false);
	if (DraggedCardTargetColleague != EShiftColleagueId::None)
	{
		DraggedCardTargetColleague = EShiftColleagueId::None;
		RefreshAllColleagueBadges(GetShiftSubsystem());
	}
}

bool UShiftMainWidget::HasPointerReachedPlayArmThreshold(
	const FGeometry& InGeometry,
	const FDragDropEvent& InDragDropEvent) const
{
	const FVector2D LocalSize = InGeometry.GetLocalSize();
	if (LocalSize.Y <= 4.0)
	{
		return false;
	}

	const FVector2D LocalPos = InGeometry.AbsoluteToLocal(InDragDropEvent.GetScreenSpacePosition());
	double ArmLineY = LocalSize.Y * static_cast<double>(StageDropThresholdY);

	// 同步参考当前手牌区顶沿，确保玩家必须将卡牌明显拖出手牌区后才进入“打出状态”
	if (Panel_HandTray && Panel_HandTray->IsVisible())
	{
		const FGeometry HandGeo = Panel_HandTray->GetCachedGeometry();
		if (HandGeo.GetLocalSize().Y > 4.0)
		{
			const FVector2D HandTopLocal = InGeometry.AbsoluteToLocal(HandGeo.GetAbsolutePosition());
			ArmLineY = FMath::Min(ArmLineY, HandTopLocal.Y - 18.0);
		}
	}

	return LocalPos.Y <= ArmLineY;
}

bool UShiftMainWidget::IsPointerInCancelZone(const FDragDropEvent& InDragDropEvent) const
{
	if (!bDragPlayArmed || !Border_DragCancelZone || !Border_DragCancelZone->IsVisible())
	{
		return false;
	}
	const FGeometry CancelGeo = Border_DragCancelZone->GetCachedGeometry();
	if (CancelGeo.GetLocalSize().X < 4.0 || CancelGeo.GetLocalSize().Y < 4.0)
	{
		return false;
	}
	return CancelGeo.IsUnderLocation(InDragDropEvent.GetScreenSpacePosition());
}

bool UShiftMainWidget::IsPointerInPlayDropZone(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent) const
{
	const UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
	if (!Subsystem || Subsystem->GetFlowState() != EShiftFlowState::HandReady) { return false; }

	// 仅越过打出阈值进入“打出状态”后，松手在非红框区域才打出；未越过阈值直接松手归位
	return !IsPointerInCancelZone(InDragDropEvent);
}

void UShiftMainWidget::SetDragOverlayActive(bool bActive, bool bForceSync)
{
	if (!bForceSync && bDragOverlayActive == bActive)
	{
		return;
	}
	bDragOverlayActive = bActive;

	if (Border_DragDropCatcher)
	{
		Border_DragDropCatcher->SetVisibility(bActive ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}

	if (!bActive)
	{
		SetDragPlayArmed(false, bForceSync);
		if (DraggedCardTargetColleague != EShiftColleagueId::None)
		{
			DraggedCardTargetColleague = EShiftColleagueId::None;
			RefreshAllColleagueBadges(GetShiftSubsystem());
		}
	}
	else if (bForceSync && !bDragPlayArmed)
	{
		SetDragPlayArmed(false, true);
	}
}

void UShiftMainWidget::SetDragPlayArmed(bool bArmed, bool bForceSync)
{
	if (!bForceSync && bDragPlayArmed == bArmed)
	{
		return;
	}
	bDragPlayArmed = bArmed;

	if (Border_DragCancelZone)
	{
		Border_DragCancelZone->SetVisibility(bArmed ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	if (!bArmed)
	{
		SetCancelZoneHighlight(false, bForceSync);
		SetActiveDropHighlight(false, bForceSync);
	}
}

void UShiftMainWidget::SetCancelZoneHighlight(bool bIsHovered, bool bForceSync)
{
	if (!bForceSync && bIsCancelZoneHovered == bIsHovered)
	{
		return;
	}
	bIsCancelZoneHovered = bIsHovered;

	if (Border_DragCancelZone)
	{
		FSlateBrush CancelBrush;
		CancelBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
		CancelBrush.TintColor = FSlateColor(bIsHovered
			? FLinearColor(0.54f, 0.05f, 0.11f, 0.92f)
			: FLinearColor(0.24f, 0.03f, 0.07f, 0.80f));
		CancelBrush.OutlineSettings.CornerRadii = FVector4(0.0f, 0.0f, 0.0f, 0.0f);
		CancelBrush.OutlineSettings.Color = FSlateColor(bIsHovered
			? ShiftPixelStyle::BrassHighlight()
			: ShiftPixelStyle::Red());
		CancelBrush.OutlineSettings.Width = bIsHovered ? 4.0f : 3.0f;
		CancelBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		CancelBrush.OutlineSettings.bUseBrushTransparency = false;
		Border_DragCancelZone->SetBrush(CancelBrush);
		Border_DragCancelZone->SetBrushColor(FLinearColor::White);
		Border_DragCancelZone->SetPadding(FMargin(14.0f, 10.0f, 14.0f, 10.0f));
	}

	if (Txt_DragCancelLabel)
	{
		Txt_DragCancelLabel->SetText(FText::FromString(
			bIsHovered ? TEXT("× 松手取消出牌") : TEXT("× 拖至此取消\n取消出牌")));
		Txt_DragCancelLabel->SetColorAndOpacity(FSlateColor(
			bIsHovered ? ShiftPixelStyle::BrassHighlight() : ShiftPixelStyle::QuotePink()));
	}
}

void UShiftMainWidget::SetActiveDropHighlight(bool bIsHovered, bool bForceSync)
{
	if (!bForceSync && bIsDropZoneHovered == bIsHovered) { return; }
	const bool bChanged = (bIsDropZoneHovered != bIsHovered);
	bIsDropZoneHovered = bIsHovered;

	const bool bHighlightBubble = bIsHovered && Panel_SpeechBubble && Panel_SpeechBubble->IsVisible();
	const bool bHighlightIM = bIsHovered && !bHighlightBubble && Panel_DesktopIM && Panel_DesktopIM->IsVisible();
	if (Panel_SpeechBubble) { Panel_SpeechBubble->SetDropHighlight(bHighlightBubble); }
	if (Panel_DesktopIM)    { Panel_DesktopIM->SetDropHighlight(bHighlightIM); }
	if (bChanged)           { BP_OnDropZoneHoverChanged(bIsDropZoneHovered); }
}

void UShiftMainWidget::HandleSubsystemStateChanged()
{
	if (const UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
		Subsystem && Subsystem->GetFlowState() != EShiftFlowState::HandReady)
	{
		HoveredCardTargetColleague = EShiftColleagueId::None;
		DraggedCardTargetColleague = EShiftColleagueId::None;
		if (FSlateApplication::IsInitialized() && FSlateApplication::Get().IsDragDropping())
		{
			FSlateApplication::Get().CancelDragDrop();
		}
	}
	SetDragOverlayActive(false, true);
	RefreshAllUI();
}

void UShiftMainWidget::HandleSubsystemFaceModeChanged(bool bIsDarkMode, bool bIsInstantShift)
{
	RefreshDarkModeChrome(GetShiftSubsystem());
	BP_OnFaceModeChanged(bIsDarkMode, bIsInstantShift);
}

void UShiftMainWidget::HandleSubsystemFeedback(bool bShake, const FText& EchoText)
{
	// V3.2：ActionEcho 已迁至 3D 白板横幅，此处不再往底部 Dock 弹回显；
	// 若当前处于答非所问/离职拦截等不匹配反问态，单独弹出醒目独立漫画呼出框
	if (const UShiftGameSubsystem* Subsystem = GetShiftSubsystem();
		Subsystem &&
		Subsystem->GetFlowState() == EShiftFlowState::HandReady &&
		!Subsystem->GetEventReactionText().IsEmpty() &&
		Subsystem->GetEventReactionRevision() != LastShownMismatchRevision)
	{
		LastShownMismatchRevision = Subsystem->GetEventReactionRevision();
		ShowMismatchPopup(Subsystem);
	}

	if (bShake) { TriggerStageShake(); }
	BP_OnFeedbackTriggered(bShake, EchoText);
}

void UShiftMainWidget::HandleSubsystemFeedbackCleared()
{
	HideMismatchPopup();
}

void UShiftMainWidget::ShowMismatchPopup(const UShiftGameSubsystem* Subsystem)
{
	if (!Subsystem || !Border_MismatchPopup)
	{
		return;
	}

	const FString CleanReaction = ShiftPixelWidgetUtils::SanitizePixelString(Subsystem->GetEventReactionText().ToString());
	if (CleanReaction.IsEmpty())
	{
		HideMismatchPopup();
		return;
	}

	const FString SpeakerName = ShiftPixelWidgetUtils::SanitizePixelString(Subsystem->GetCurrentEvent().SpeakerName.ToString());
	const bool bIsSystemBlock = CleanReaction.Contains(TEXT("离职")) || CleanReaction.Contains(TEXT("无法打出"));
	const FString DisplayLine = (!bIsSystemBlock && !SpeakerName.IsEmpty())
		? FString::Printf(TEXT("%s：「%s」"), *SpeakerName, *CleanReaction)
		: FString::Printf(TEXT("! %s"), *CleanReaction);

	FSlateBrush AngryBrush;
	AngryBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
	AngryBrush.TintColor = FSlateColor(ShiftPixelStyle::TargetedBadgeBg());
	AngryBrush.OutlineSettings.CornerRadii = FVector4(0.0f, 0.0f, 0.0f, 0.0f);
	AngryBrush.OutlineSettings.Color = FSlateColor(ShiftPixelStyle::Red());
	AngryBrush.OutlineSettings.Width = 3.0f;
	AngryBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
	AngryBrush.OutlineSettings.bUseBrushTransparency = false;

	Border_MismatchPopup->SetBrush(AngryBrush);
	Border_MismatchPopup->SetBrushColor(FLinearColor::White);
	Border_MismatchPopup->SetPadding(FMargin(20.0f, 10.0f, 20.0f, 10.0f));
	Border_MismatchPopup->SetVisibility(ESlateVisibility::HitTestInvisible);
	bLogicalMismatchVisible = true;

	if (Txt_MismatchPopup)
	{
		Txt_MismatchPopup->SetText(FText::FromString(DisplayLine));
		Txt_MismatchPopup->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::BrassHighlight()));
		Txt_MismatchPopup->SetJustification(ETextJustify::Center);
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_MismatchPopup,
			RuntimeTheme ? RuntimeTheme->PixelFontAsset.Get() : nullptr,
			ShiftPixelStyle::FontSizeMD,
			FVector2D(1.0f, 1.0f));
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MismatchClearTimerHandle);
		World->GetTimerManager().SetTimer(
			MismatchClearTimerHandle,
			this,
			&UShiftMainWidget::HideMismatchPopup,
			FMath::Max(1.5f, MismatchPopupDuration),
			false);
	}
}

void UShiftMainWidget::HideMismatchPopup()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MismatchClearTimerHandle);
	}
	bLogicalMismatchVisible = false;
	if (Border_MismatchPopup)
	{
		Border_MismatchPopup->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (Txt_MismatchPopup)
	{
		Txt_MismatchPopup->SetText(FText::GetEmpty());
	}
}

void UShiftMainWidget::HandleCardHoverTargetChanged(EShiftColleagueId TargetColleague, bool bIsHovered)
{
	const EShiftColleagueId PrevEffective = GetActiveTargetedColleague();
	if (bIsHovered) { HoveredCardTargetColleague = TargetColleague; }
	else if (HoveredCardTargetColleague == TargetColleague)
	{
		HoveredCardTargetColleague = Panel_HandTray ? Panel_HandTray->GetCurrentHoveredTargetColleague() : EShiftColleagueId::None;
	}
	if (GetActiveTargetedColleague() != PrevEffective) { RefreshAllColleagueBadges(GetShiftSubsystem()); }
}

void UShiftMainWidget::RequestResetLookAround()
{
	if (!CachedStageActor.IsValid()) { CacheSceneStageActors(false); }
	if (AShiftOfficeStageActor* StageActor = CachedStageActor.Get()) { StageActor->ResetLookAround(false); }
}

void UShiftMainWidget::TriggerStageShake()
{
	if (UWorld* World = GetWorld())
	{
		ActiveShakeStep = 0;
		StepStageShake();
		World->GetTimerManager().ClearTimer(StageShakeTimerHandle);
		World->GetTimerManager().SetTimer(StageShakeTimerHandle, this, &UShiftMainWidget::StepStageShake, 0.055f, true);
	}
}

void UShiftMainWidget::StepStageShake()
{
	static const FVector2D ShakeOffsets[] = {
		FVector2D(-5.0, 2.0), FVector2D(5.0, -2.0), FVector2D(-3.0, 1.0), FVector2D(2.0, -1.0)
	};
	const bool bHasNext = (ActiveShakeStep < UE_ARRAY_COUNT(ShakeOffsets));
	const FVector2D Offset = bHasNext ? ShakeOffsets[ActiveShakeStep++] : FVector2D::ZeroVector;
	if (Panel_SpeechBubble)    { Panel_SpeechBubble->SetRenderTranslation(Offset); }
	if (Panel_DesktopIM)       { Panel_DesktopIM->SetRenderTranslation(Offset); }
	if (Panel_ChoiceDeck)      { Panel_ChoiceDeck->SetRenderTranslation(Offset); }
	if (Border_MismatchPopup)  { Border_MismatchPopup->SetRenderTranslation(Offset); }

	if (!bHasNext)
	{
		ActiveShakeStep = 0;
		if (UWorld* World = GetWorld()) { World->GetTimerManager().ClearTimer(StageShakeTimerHandle); }
		if (CurrentInspectUIAlpha > 0.01f) { ApplyInspectUIVisuals(); }
	}
}

void UShiftMainWidget::ApplyInspectUIVisuals()
{
	const float Alpha = FMath::Clamp(CurrentInspectUIAlpha, 0.0f, 1.0f);
	const float DialogOpacity = FMath::Clamp(1.0f - Alpha * 1.25f, 0.0f, 1.0f);
	const double DialogSlideY = FMath::RoundToDouble(-18.0 * static_cast<double>(Alpha));

	auto ApplyDialogInspect = [this, Alpha, DialogOpacity, DialogSlideY](UWidget* Panel, bool bLogical, ESlateVisibility NormalVis)
	{
		if (!Panel) { return; }
		if (!bLogical) { Panel->SetVisibility(ESlateVisibility::Collapsed); Panel->SetRenderOpacity(1.0f); return; }
		if (DialogOpacity <= 0.01f) { Panel->SetRenderOpacity(0.0f); Panel->SetVisibility(ESlateVisibility::Collapsed); }
		else if (Alpha > 0.05f) { Panel->SetVisibility(ESlateVisibility::HitTestInvisible); Panel->SetRenderOpacity(DialogOpacity); }
		else { Panel->SetVisibility(NormalVis); Panel->SetRenderOpacity(1.0f); }
		if (ActiveShakeStep == 0) { Panel->SetRenderTranslation(FVector2D(0.0, DialogSlideY)); }
	};

	ApplyDialogInspect(Panel_SpeechBubble, bLogicalSpeechBubbleVisible, ESlateVisibility::Visible);
	ApplyDialogInspect(Panel_DesktopIM, bLogicalDesktopIMVisible, ESlateVisibility::Visible);
	ApplyDialogInspect(Panel_ChoiceDeck, bLogicalChoiceDeckVisible, ESlateVisibility::SelfHitTestInvisible);
	ApplyDialogInspect(Border_MismatchPopup, bLogicalMismatchVisible, ESlateVisibility::HitTestInvisible);
	if (Panel_HandTray)   { Panel_HandTray->SetInspectBlurAlpha(Alpha); }
	if (Panel_BottomDock) { Panel_BottomDock->SetInspectTipActive(Alpha > 0.20f); }
}
