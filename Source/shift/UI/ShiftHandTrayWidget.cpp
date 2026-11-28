#include "UI/ShiftHandTrayWidget.h"
#include "UI/ShiftPixelStyle.h"
#include "UI/ShiftPixelWidgetUtils.h"
#include "UI/ShiftUIThemeDataAsset.h"
#include "Core/ShiftGameSubsystem.h"
#include "Core/ShiftLocalization.h"
#include "Data/ShiftGameDataAsset.h"
#include "shift.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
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
#include "Kismet/GameplayStatics.h"
#include "Widgets/SWidget.h"

void UShiftHandTrayWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Size_EndCard)
	{
		Size_EndCard->SetWidthOverride(162.0f);
		Size_EndCard->SetHeightOverride(246.0f);
	}

	if (Btn_EndPhase)
	{
		Btn_EndPhase->OnClicked.AddUniqueDynamic(this, &UShiftHandTrayWidget::OnEndPhaseClicked);
	}
}

void UShiftHandTrayWidget::NativeDestruct()
{
	if (Btn_EndPhase)
	{
		Btn_EndPhase->OnClicked.RemoveDynamic(this, &UShiftHandTrayWidget::OnEndPhaseClicked);
	}

	ClearAllActiveCards();

	Super::NativeDestruct();
}

void UShiftHandTrayWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// [V4.2] 整手重洗旧牌 0.14s 向下收走结束后，立刻替换为新手牌并触发左到右错峰发牌
	if (bPendingFullShuffleSwap)
	{
		FullShuffleExitRemaining -= InDeltaTime;
		if (FullShuffleExitRemaining <= 0.0f)
		{
			bPendingFullShuffleSwap = false;
			FullShuffleExitRemaining = 0.0f;
			if (UGameInstance* GI = GetGameInstance())
			{
				if (const UShiftGameSubsystem* Subsystem = GI->GetSubsystem<UShiftGameSubsystem>())
				{
					const bool bPlayFullDeal = (Subsystem->GetFlowState() == EShiftFlowState::HandReady);
					SyncHandWidgetsNow(Subsystem, false, bPlayFullDeal, true);
				}
			}
		}
	}

	const bool bEndInteractable = IsVisible() && Btn_EndPhase && Btn_EndPhase->GetIsEnabled() && CurrentInspectBlurAlpha <= 0.05f;
	ShiftPixelWidgetUtils::TrackButtonHoverSFX(this, ThemeAsset.Get(), Btn_EndPhase, bEndInteractable, 1.05f);
	const float TargetEndHover = (bEndInteractable && Btn_EndPhase->IsHovered())
		? 1.0f
		: 0.0f;
	if (!FMath::IsNearlyEqual(CurrentEndCardHoverAlpha, TargetEndHover, 0.002f))
	{
		const float Speed = (TargetEndHover > CurrentEndCardHoverAlpha) ? 16.0f : 12.0f;
		CurrentEndCardHoverAlpha = FMath::FInterpTo(CurrentEndCardHoverAlpha, TargetEndHover, InDeltaTime, Speed);
		if (FMath::Abs(CurrentEndCardHoverAlpha - TargetEndHover) < 0.004f)
		{
			CurrentEndCardHoverAlpha = TargetEndHover;
		}
		UpdateEndCardAnimatedTransform();
	}
}

void UShiftHandTrayWidget::InitPanel(const UShiftUIThemeDataAsset* InTheme)
{
	ThemeAsset = InTheme;

	for (TPair<int32, TObjectPtr<UShiftCardWidget>>& Pair : ActiveCardWidgets)
	{
		if (UShiftCardWidget* Card = Pair.Value.Get())
		{
			Card->InitTheme(InTheme);
		}
	}

	if (Size_EndCard)
	{
		Size_EndCard->SetWidthOverride(162.0f);
		Size_EndCard->SetHeightOverride(246.0f);
	}
}

void UShiftHandTrayWidget::RefreshFromSubsystem(const UShiftGameSubsystem* Subsystem)
{
	if (!Subsystem)
	{
		return;
	}

	const UShiftGameDataAsset* GameData = Subsystem->GetGameData();
	const EShiftFlowState FlowState = Subsystem->GetFlowState();
	const bool bMismatchBeat = Subsystem->IsMismatchBeatActive();
	const bool bHandInteractive = (FlowState == EShiftFlowState::HandReady) && !bMismatchBeat;
	const bool bPhaseResolved = Subsystem->IsPhaseResolved();
	const int32 MaxPhases = FMath::Max(1, GameData ? GameData->MaxPhaseOneDay : 6);
	const bool bIsFinalPhase = (Subsystem->GetPhaseIndex() >= MaxPhases - 1);
	const int32 ExtraSlackBlame = Subsystem->GetCurrentSlackExtraBlame();

	// 1. 刷新右侧摸鱼 / 下一阶段打卡票行动卡（支持专属 Hover 贴图、4 态按压手感与高压期额外加锅预警）
	RefreshEndPhaseTicket(bPhaseResolved, bIsFinalPhase, bHandInteractive, ExtraSlackBlame);

	// 2. 刷新底部手牌区：按 CardInstanceId 差量复用 UShiftCardWidget，并编排补牌/整手重洗动效
	if (!Box_HandArea)
	{
		return;
	}

	Box_HandArea->SetRenderOpacity(bHandInteractive ? 1.0f : (bMismatchBeat ? 0.52f : 0.38f));
	Box_HandArea->SetVisibility(bHandInteractive
		? ESlateVisibility::SelfHitTestInvisible
		: ESlateVisibility::HitTestInvisible);

	const int32 CurRefreshRev = Subsystem->GetHandRefreshRevision();
	const EShiftHandRefreshKind RefreshKind = Subsystem->GetLastHandRefreshKind();
	const bool bHasNewRefresh = (LastObservedHandRefreshRevision != CurRefreshRev);
	const EShiftFlowState PrevFlowState = LastObservedFlowState;
	LastObservedFlowState = FlowState;

	if (FlowState != EShiftFlowState::HandReady)
	{
		// 非出牌态下取消进行中的收牌延迟，若发生整手重洗则预约回到 HandReady 时播错峰发牌
		bPendingFullShuffleSwap = false;
		FullShuffleExitRemaining = 0.0f;
		if (bHasNewRefresh)
		{
			LastObservedHandRefreshRevision = CurRefreshRev;
			if (RefreshKind == EShiftHandRefreshKind::FullRedraw)
			{
				bPendingOpeningDealWhenReady = true;
			}
		}
		SyncHandWidgetsNow(Subsystem, false, false, bHasNewRefresh);
		return;
	}

	// 若刚从引导弹窗 / 每日锦囊三选一进入 HandReady 且有预约的整手发牌，直接左到右错峰发牌
	if (bPendingOpeningDealWhenReady && PrevFlowState != EShiftFlowState::HandReady && !bMismatchBeat)
	{
		bPendingOpeningDealWhenReady = false;
		LastObservedHandRefreshRevision = CurRefreshRev;
		bPendingFullShuffleSwap = false;
		FullShuffleExitRemaining = 0.0f;
		SyncHandWidgetsNow(Subsystem, false, true, true);
		PlayDealAudioCue(true);
		return;
	}

	// 正在等待摸鱼旧牌 0.14s 向下收走时：若没有新一轮刷新，让收走动画播完
	if (bPendingFullShuffleSwap && !bHasNewRefresh)
	{
		return;
	}

	if (bHasNewRefresh)
	{
		LastObservedHandRefreshRevision = CurRefreshRev;

		// 摸鱼整手重洗（且当前屏幕上已有旧手牌）：先 0.14s 旧牌统一向下收走，再错峰发出新手牌
		if (RefreshKind == EShiftHandRefreshKind::FullRedraw &&
			ActiveCardWidgets.Num() > 0 &&
			!bPendingFullShuffleSwap &&
			!bMismatchBeat)
		{
			for (TPair<int32, TObjectPtr<UShiftCardWidget>>& Pair : ActiveCardWidgets)
			{
				if (UShiftCardWidget* OldCard = Pair.Value.Get())
				{
					OldCard->PlayShuffleOut(0.14f);
				}
			}
			bPendingFullShuffleSwap = true;
			FullShuffleExitRemaining = 0.14f;
			PlayDealAudioCue(true);
			return;
		}

		bPendingFullShuffleSwap = false;
		FullShuffleExitRemaining = 0.0f;
		const bool bDoFullDeal = (RefreshKind == EShiftHandRefreshKind::FullRedraw);
		const bool bDoSingleDraw = (RefreshKind == EShiftHandRefreshKind::SingleDraw);
		SyncHandWidgetsNow(Subsystem, bDoSingleDraw, bDoFullDeal, true);
		if (bDoFullDeal || bDoSingleDraw)
		{
			PlayDealAudioCue(bDoFullDeal);
		}
		return;
	}

	// 普通同阶段状态刷新（如翻面、不切题顿挫锁定、目标同事锅更新）
	SyncHandWidgetsNow(Subsystem, false, false, false);
}

void UShiftHandTrayWidget::SyncHandWidgetsNow(
	const UShiftGameSubsystem* Subsystem,
	bool bAnimateSingleDraw,
	bool bAnimateFullRedraw,
	bool bClearExistingNewBadges)
{
	if (!Subsystem || !Box_HandArea)
	{
		return;
	}

	const UShiftGameDataAsset* GameData = Subsystem->GetGameData();
	const EShiftFlowState FlowState = Subsystem->GetFlowState();

	EnsureCardWidgetClassResolved();

	const TArray<FShiftHandCardInstance>& HandCards = Subsystem->GetHandCards();
	if (!CardWidgetClass)
	{
		ClearAllActiveCards();
		Box_HandArea->ClearChildren();
		if (!HandCards.IsEmpty())
		{
			UE_LOG(LogShift, Warning, TEXT("UShiftHandTrayWidget::RefreshFromSubsystem - CardWidgetClass 未配置，请在 WBP_HandTray 类默认值中指定 WBP_Card！"));
		}
		return;
	}

	if (!GameData)
	{
		ClearAllActiveCards();
		Box_HandArea->ClearChildren();
		return;
	}

	// 收集本帧合法手牌索引与存活 InstanceId 集合
	TArray<int32> ValidIndices;
	TSet<int32> CurrentIds;
	ValidIndices.Reserve(HandCards.Num());
	CurrentIds.Reserve(HandCards.Num());
	for (int32 CardIdx = 0; CardIdx < HandCards.Num(); ++CardIdx)
	{
		FShiftCardDefinition TmpDef;
		if (GameData->GetCardDefinition(HandCards[CardIdx].CardId, TmpDef))
		{
			ValidIndices.Add(CardIdx);
			CurrentIds.Add(HandCards[CardIdx].InstanceId);
		}
	}

	// 步骤 A：移除已打出/消失的手牌，解绑委托并安全通知清除可能残留的悬停目标高亮
	for (auto It = ActiveCardWidgets.CreateIterator(); It; ++It)
	{
		UShiftCardWidget* ExistingCard = It.Value().Get();
		if (!ExistingCard || !CurrentIds.Contains(It.Key()))
		{
			if (ExistingCard)
			{
				const bool bWasHovered = ExistingCard->IsCardHovered();
				const EShiftColleagueId OldTarget = ExistingCard->GetTargetColleagueId();
				ExistingCard->OnCardHoverTargetChanged.RemoveAll(this);
				ExistingCard->OnBlurredCardClicked.RemoveAll(this);
				ExistingCard->RemoveFromParent();
				if (bWasHovered && OldTarget != EShiftColleagueId::None)
				{
					OnCardHoverTargetChanged.Broadcast(OldTarget, false);
				}
			}
			It.RemoveCurrent();
		}
	}

	// 步骤 B：检测 Box_HandArea 当前子项是否已与目标手牌顺序完全一致
	const int32 TotalValidCount = ValidIndices.Num();
	bool bExactSameOrder = (Box_HandArea->GetChildrenCount() == TotalValidCount);
	if (bExactSameOrder)
	{
		for (int32 SlotIdx = 0; SlotIdx < TotalValidCount; ++SlotIdx)
		{
			const UShiftCardWidget* ChildCard = Cast<UShiftCardWidget>(Box_HandArea->GetChildAt(SlotIdx));
			if (!ChildCard || ChildCard->GetCardInstanceId() != HandCards[ValidIndices[SlotIdx]].InstanceId)
			{
				bExactSameOrder = false;
				break;
			}
		}
	}

	TArray<TSharedPtr<SWidget>> KeepAliveSlateWidgets;
	if (!bExactSameOrder)
	{
		// 在重排槽位期间保活存活手牌的底层 SWidget，防止 ClearChildren 触发 SObjectWidget 卸载与 NativeDestruct
		KeepAliveSlateWidgets.Reserve(ActiveCardWidgets.Num());
		for (const TPair<int32, TObjectPtr<UShiftCardWidget>>& Pair : ActiveCardWidgets)
		{
			if (const UShiftCardWidget* SurvivingCard = Pair.Value.Get())
			{
				TSharedPtr<SWidget> CachedSlate = SurvivingCard->GetCachedWidget();
				if (CachedSlate.IsValid())
				{
					KeepAliveSlateWidgets.Add(CachedSlate);
				}
			}
		}
		Box_HandArea->ClearChildren();
	}

	// 步骤 C：原地更新存活卡或创建新抽手牌，并叠加平滑左滑补位 / 新牌弹入+NEW / 整手错峰发牌
	APlayerController* OwningPC = GetOwningPlayer();
	const float CardPadX = (TotalValidCount >= 5) ? 4.0f : 7.0f;
	const float CardStepWidth = 184.0f + CardPadX * 2.0f;
	int32 NewCardOrdinal = 0;

	for (int32 SlotIdx = 0; SlotIdx < TotalValidCount; ++SlotIdx)
	{
		const int32 CardIdx = ValidIndices[SlotIdx];
		const FShiftHandCardInstance& Instance = HandCards[CardIdx];
		FShiftCardDefinition CardDef;
		if (!GameData->GetCardDefinition(Instance.CardId, CardDef))
		{
			continue;
		}

		FText UnusedFailReason;
		const bool bCanPlay = Subsystem->CanPlayCard(CardIdx, UnusedFailReason);
		const bool bRelevant = Subsystem->IsCardRelevantToCurrentEvent(CardIdx);

		UShiftCardWidget* CardWidget = nullptr;
		bool bNewlyCreated = false;
		if (TObjectPtr<UShiftCardWidget>* FoundPtr = ActiveCardWidgets.Find(Instance.InstanceId))
		{
			CardWidget = FoundPtr->Get();
		}

		if (!CardWidget)
		{
			CardWidget = OwningPC
				? CreateWidget<UShiftCardWidget>(OwningPC, CardWidgetClass)
				: CreateWidget<UShiftCardWidget>(GetWorld(), CardWidgetClass);
			if (!CardWidget)
			{
				continue;
			}

			CardWidget->InitTheme(ThemeAsset.Get());
			CardWidget->OnCardHoverTargetChanged.AddUObject(this, &UShiftHandTrayWidget::HandleChildCardHoverTargetChanged);
			CardWidget->OnBlurredCardClicked.AddUObject(this, &UShiftHandTrayWidget::HandleChildCardBlurredClicked);
			CardWidget->SetInspectBlurAlpha(CurrentInspectBlurAlpha);
			ActiveCardWidgets.Add(Instance.InstanceId, CardWidget);
			bNewlyCreated = true;
		}

		CardWidget->SetupCardView(CardIdx, TotalValidCount, Instance, CardDef, bCanPlay, bRelevant, false);

		if (!bExactSameOrder)
		{
			UPanelSlot* AddedSlot = Box_HandArea->AddChild(CardWidget);
			if (UHorizontalBoxSlot* HSlot = Cast<UHorizontalBoxSlot>(AddedSlot))
			{
				HSlot->SetPadding(FMargin(CardPadX, 0.0f));
				HSlot->SetVerticalAlignment(VAlign_Bottom);
			}
		}
		else if (UHorizontalBoxSlot* ExistingSlot = Cast<UHorizontalBoxSlot>(CardWidget->Slot))
		{
			ExistingSlot->SetPadding(FMargin(CardPadX, 0.0f));
		}

		if (bAnimateFullRedraw)
		{
			// 摸鱼 / 新一天整手重洗：从左到右 60ms 错峰弹入 + 全员扫光，不刷满屏 NEW
			CardWidget->PlayDealEntrance(
				static_cast<float>(SlotIdx) * 0.060f,
				FVector2D(44.0f, 108.0f),
				6.0f,
				false);
		}
		else if (bNewlyCreated)
		{
			if (bAnimateSingleDraw && FlowState == EShiftFlowState::HandReady)
			{
				// 常规阶段单补：从右下方带微倾弧线弹入 + 扫光 + 轻巧 NEW 像素角标
				CardWidget->PlayDealEntrance(
					static_cast<float>(NewCardOrdinal) * 0.065f,
					FVector2D(150.0f, 92.0f),
					9.0f,
					true);
				++NewCardOrdinal;
			}
		}
		else
		{
			// 留存旧牌：进入新一轮补牌时先清掉上一阶段的 NEW 角标，并根据槽位变化平滑左滑补位
			if (bClearExistingNewBadges)
			{
				CardWidget->SetNewBadgeVisible(false);
			}
			if (FlowState == EShiftFlowState::HandReady)
			{
				if (const int32* OldSlotPtr = PreviousSlotIndexByInstanceId.Find(Instance.InstanceId))
				{
					const int32 SlotDelta = (*OldSlotPtr) - SlotIdx;
					if (SlotDelta != 0)
					{
						CardWidget->TriggerSlotSlideFromDeltaX(static_cast<float>(SlotDelta) * CardStepWidth);
					}
				}
			}
		}
	}

	// 仅在 HandReady 可见期更新槽位历史，这样经历二段交锋（手牌隐藏）回到 HandReady 时留存牌也能平滑左移补位
	if (FlowState == EShiftFlowState::HandReady)
	{
		PreviousSlotIndexByInstanceId.Reset();
		for (int32 SlotIdx = 0; SlotIdx < TotalValidCount; ++SlotIdx)
		{
			PreviousSlotIndexByInstanceId.Add(HandCards[ValidIndices[SlotIdx]].InstanceId, SlotIdx);
		}
	}
}

void UShiftHandTrayWidget::PlayDealAudioCue(bool bIsFullShuffle)
{
	if (ThemeAsset)
	{
		if (USoundBase* DealSFX = ThemeAsset->ResolveCardDealSFX(bIsFullShuffle))
		{
			float MasterVol = 1.0f;
			if (UGameInstance* GI = GetGameInstance())
			{
				if (const UShiftGameSubsystem* GS = GI->GetSubsystem<UShiftGameSubsystem>())
				{
					MasterVol = GS->GetSFXVolume();
				}
			}
			if (MasterVol > KINDA_SMALL_NUMBER)
			{
				const float Pitch = bIsFullShuffle ? 1.0f : FMath::FRandRange(0.95f, 1.06f);
				UGameplayStatics::PlaySound2D(this, DealSFX, (bIsFullShuffle ? 0.88f : 0.82f) * MasterVol, Pitch);
			}
		}
	}
}

void UShiftHandTrayWidget::TriggerWaveFlipRipple()
{
	if (!Box_HandArea)
	{
		return;
	}
	const int32 ChildCount = Box_HandArea->GetChildrenCount();
	for (int32 ChildIdx = 0; ChildIdx < ChildCount; ++ChildIdx)
	{
		if (UShiftCardWidget* Card = Cast<UShiftCardWidget>(Box_HandArea->GetChildAt(ChildIdx)))
		{
			Card->ApplyWaveFlipDelay(static_cast<float>(ChildIdx) * 0.036f);
		}
	}
}

void UShiftHandTrayWidget::SetInspectBlurAlpha(float InAlpha)
{
	const float ClampedAlpha = FMath::Clamp(InAlpha, 0.0f, 1.0f);
	if (FMath::IsNearlyEqual(CurrentInspectBlurAlpha, ClampedAlpha, 0.002f))
	{
		return;
	}

	CurrentInspectBlurAlpha = ClampedAlpha;

	for (TPair<int32, TObjectPtr<UShiftCardWidget>>& Pair : ActiveCardWidgets)
	{
		if (UShiftCardWidget* Card = Pair.Value.Get())
		{
			Card->SetInspectBlurAlpha(CurrentInspectBlurAlpha);
		}
	}

	UpdateEndCardAnimatedTransform();
}

bool UShiftHandTrayWidget::IsAnyInteractiveControlHovered() const
{
	if (Btn_EndPhase && Btn_EndPhase->IsHovered())
	{
		return true;
	}

	for (const TPair<int32, TObjectPtr<UShiftCardWidget>>& Pair : ActiveCardWidgets)
	{
		if (const UShiftCardWidget* Card = Pair.Value.Get())
		{
			if (Card->IsHovered() || Card->IsCardHovered())
			{
				return true;
			}
		}
	}

	return false;
}

EShiftColleagueId UShiftHandTrayWidget::GetCurrentHoveredTargetColleague() const
{
	if (!Box_HandArea)
	{
		return EShiftColleagueId::None;
	}

	for (int32 ChildIdx = 0; ChildIdx < Box_HandArea->GetChildrenCount(); ++ChildIdx)
	{
		if (const UShiftCardWidget* CardWidget = Cast<UShiftCardWidget>(Box_HandArea->GetChildAt(ChildIdx)))
		{
			if (CardWidget->IsCardHovered())
			{
				return CardWidget->GetTargetColleagueId();
			}
		}
	}

	return EShiftColleagueId::None;
}

UShiftCardWidget* UShiftHandTrayWidget::FindCardWidgetByInstanceId(int32 InstanceId) const
{
	if (const TObjectPtr<UShiftCardWidget>* FoundPtr = ActiveCardWidgets.Find(InstanceId))
	{
		return FoundPtr->Get();
	}
	return nullptr;
}

UShiftCardWidget* UShiftHandTrayWidget::FindCardWidgetByCardId(FName CardId) const
{
	if (CardId.IsNone() || !Box_HandArea)
	{
		return nullptr;
	}
	const int32 ChildCount = Box_HandArea->GetChildrenCount();
	for (int32 i = 0; i < ChildCount; ++i)
	{
		if (UShiftCardWidget* Card = Cast<UShiftCardWidget>(Box_HandArea->GetChildAt(i)))
		{
			if (Card->GetCardId() == CardId)
			{
				return Card;
			}
		}
	}
	return nullptr;
}

void UShiftHandTrayWidget::OnEndPhaseClicked()
{
	if (CurrentInspectBlurAlpha > 0.20f)
	{
		OnBlurredCardClicked.Broadcast();
		ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
		return;
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UShiftGameSubsystem* Subsystem = GI->GetSubsystem<UShiftGameSubsystem>())
		{
			if (Subsystem->GetFlowState() == EShiftFlowState::HandReady && !Subsystem->IsMismatchBeatActive())
			{
				ShiftPixelWidgetUtils::PlayUISound(this, ThemeAsset.Get(), ShiftPixelWidgetUtils::EShiftUISoundKind::ClockPunch, 0.82f, 1.0f);
			}
			Subsystem->EndCurrentPhase();
		}
	}
	ShiftPixelWidgetUtils::ReturnFocusToGameViewport();
}

void UShiftHandTrayWidget::EnsureCardWidgetClassResolved()
{
	if (CardWidgetClass || bTriedResolveCardClass)
	{
		return;
	}
	bTriedResolveCardClass = true;

	CardWidgetClass = LoadClass<UShiftCardWidget>(
		nullptr,
		TEXT("/Game/Blueprint/UI/WBP_Card.WBP_Card_C"),
		nullptr,
		LOAD_NoWarn | LOAD_Quiet);
}

void UShiftHandTrayWidget::RefreshEndPhaseTicket(bool bPhaseResolved, bool bIsFinalPhase, bool bHandInteractive, int32 ExtraSlackBlame)
{
	const UObject* FontAsset = ThemeAsset ? ThemeAsset->GetActivePixelFont() : nullptr;

	if (Size_EndCard)
	{
		Size_EndCard->SetWidthOverride(162.0f);
		Size_EndCard->SetHeightOverride(246.0f);
	}

	UTexture2D* EndBaseTex = ThemeAsset ? ThemeAsset->UI_EndCard.Get() : nullptr;
	UTexture2D* EndHoverTex = ThemeAsset ? ThemeAsset->UI_EndCard_Hover.Get() : nullptr;
	const FLinearColor FallbackNormal = ShiftPixelStyle::EndCardBg();
	const FLinearColor FallbackHover = ShiftPixelStyle::BrassMid();
	const FLinearColor FallbackPress = ShiftPixelStyle::BrassDark();

	// 1. Btn_EndPhase 直接承载单层 4 态 9-Slice（含 UI_EndCard_Hover / UI_EndCardSafe_Hover 悬停高光）
	if (Btn_EndPhase)
	{
		Btn_EndPhase->SetIsEnabled(bHandInteractive);

		ShiftPixelWidgetUtils::ApplyNineSliceButton(
			Btn_EndPhase,
			EndBaseTex,
			ShiftSliceMargins::CardFrame,
			FallbackNormal,
			FallbackHover,
			FallbackPress,
			1.0f,
			EndHoverTex);

		// T_UI_EndCard 顶部橙色票头带位于 2x y=2..26px（左右铆钉中心 y=13..14px）
		const FMargin TicketPadding = EndBaseTex
			? FMargin(8.0f, 2.0f, 12.0f, 16.0f)
			: FMargin(8.0f, 6.0f, 8.0f, 8.0f);
		ShiftPixelWidgetUtils::SetButtonContentPadding(Btn_EndPhase, TicketPadding, 2.0f);

		// 确保内部 VBox 填满整张打卡票高度，使顶部 Txt_EndPhaseHeader 精准居中落在橙/绿票头带内
		if (UButtonSlot* EndBtnSlot = Cast<UButtonSlot>(Btn_EndPhase->GetContentSlot()))
		{
			EndBtnSlot->SetHorizontalAlignment(HAlign_Fill);
			EndBtnSlot->SetVerticalAlignment(VAlign_Fill);
			EndBtnSlot->SetPadding(FMargin(0.0f));
		}

		if (Border_EndCardBg)
		{
			ShiftPixelWidgetUtils::ApplyNineSliceBorder(Border_EndCardBg, nullptr, FMargin(0.0f), FLinearColor::Transparent);
			Border_EndCardBg->SetPadding(FMargin(0.0f));
			Border_EndCardBg->SetRenderOpacity(bHandInteractive ? 1.0f : 0.45f);
		}
	}
	else if (Border_EndCardBg)
	{
		ShiftPixelWidgetUtils::ApplyNineSliceBorder(
			Border_EndCardBg,
			EndBaseTex,
			ShiftSliceMargins::CardFrame,
			FallbackNormal,
			FLinearColor::White,
			1.0f);
		Border_EndCardBg->SetPadding(EndBaseTex
			? FMargin(8.0f, 2.0f, 12.0f, 16.0f)
			: FMargin(8.0f, 6.0f, 8.0f, 8.0f));
		Border_EndCardBg->SetRenderOpacity(bHandInteractive ? 1.0f : 0.45f);
	}

	// 2. 顶部打卡票类别条（12pt 纯白字 + 硬边阴影，精确垂直居中于 24px 橙色票头带中轴 y=14px）
	if (Txt_EndPhaseHeader)
	{
		Txt_EndPhaseHeader->SetText(FText::FromString(ShiftLoc::Pick(TEXT("SLACK PASS"), TEXT("摸鱼通道"))));
		Txt_EndPhaseHeader->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::PureWhite()));
		Txt_EndPhaseHeader->SetJustification(ETextJustify::Center);
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_EndPhaseHeader,
			FontAsset,
			ShiftPixelStyle::FontSizeSM,
			FVector2D(1.0f, 1.0f));
		if (USizeBox* HeaderSizeBox = Cast<USizeBox>(Txt_EndPhaseHeader->GetParent()))
		{
			HeaderSizeBox->SetHeightOverride(24.0f);
		}
		if (USizeBoxSlot* HeaderSizeSlot = Cast<USizeBoxSlot>(Txt_EndPhaseHeader->Slot))
		{
			HeaderSizeSlot->SetHorizontalAlignment(HAlign_Center);
			HeaderSizeSlot->SetVerticalAlignment(VAlign_Center);
			HeaderSizeSlot->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 0.0f));
		}
		else if (UVerticalBoxSlot* HeaderVSlot = Cast<UVerticalBoxSlot>(Txt_EndPhaseHeader->Slot))
		{
			HeaderVSlot->SetHorizontalAlignment(HAlign_Center);
			HeaderVSlot->SetVerticalAlignment(VAlign_Center);
			HeaderVSlot->SetPadding(FMargin(0.0f, 5.0f, 0.0f, 4.0f));
		}
	}

	// 3. 中央 64x64（32x32 严格 2x 整数倍率）奶茶图标
	if (Img_EndPhaseIcon)
	{
		UTexture2D* EndSprite = ThemeAsset ? ThemeAsset->Icon_Slacking.Get() : nullptr;
		ShiftPixelWidgetUtils::ApplyCrispImage(Img_EndPhaseIcon, EndSprite, FVector2D(64.0f, 64.0f));
	}

	// 4. 打卡票主副文案（单卡单阶段下固定为「摸鱼」二字 + 快捷键提示）
	if (Txt_EndPhaseLabel)
	{
		Txt_EndPhaseLabel->SetText(FText::FromString(ShiftLoc::Pick(TEXT("SLACK OFF"), TEXT("摸鱼"))));
		Txt_EndPhaseLabel->SetColorAndOpacity(FSlateColor(ShiftPixelStyle::InkDark()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_EndPhaseLabel,
			FontAsset,
			ShiftPixelStyle::FontSizeMD,
			FVector2D::ZeroVector);
	}

	if (Txt_EndPhaseSub)
	{
		const FString SubStr = (ExtraSlackBlame > 0)
			? (ShiftLoc::IsEN()
				? FString::Printf(TEXT("[Space]\nCRUNCH +%d"), ExtraSlackBlame)
				: FString::Printf(TEXT("[Space]\n高压锅+%d"), ExtraSlackBlame))
			: FString(TEXT("[Space]"));
		Txt_EndPhaseSub->SetText(FText::FromString(SubStr));
		Txt_EndPhaseSub->SetColorAndOpacity(FSlateColor(
			(ExtraSlackBlame > 0) ? ShiftPixelStyle::CrimsonTag() : ShiftPixelStyle::CoffeeDark()));
		ShiftPixelWidgetUtils::ApplyPixelTextStyle(
			Txt_EndPhaseSub,
			FontAsset,
			(ExtraSlackBlame > 0) ? ShiftPixelStyle::FontSizeXS : ShiftPixelStyle::FontSizeSM,
			FVector2D::ZeroVector);
		Txt_EndPhaseSub->SetLineHeightPercentage(1.22f);
	}

	UpdateEndCardAnimatedTransform();
	BP_OnEndPhaseCardRefreshed(bPhaseResolved, bIsFinalPhase, bHandInteractive);
}

void UShiftHandTrayWidget::UpdateEndCardAnimatedTransform()
{
	UWidget* TargetTicketWidget = Size_EndCard ? static_cast<UWidget*>(Size_EndCard.Get()) : static_cast<UWidget*>(Btn_EndPhase.Get());
	if (!TargetTicketWidget)
	{
		return;
	}

	const float HoverEase = 1.0f - FMath::Pow(1.0f - FMath::Clamp(CurrentEndCardHoverAlpha, 0.0f, 1.0f), 2.2f);
	float EndY = CurrentInspectBlurAlpha * 30.0f - HoverEase * 12.0f;
	if (CurrentEndCardHoverAlpha <= 0.005f || CurrentEndCardHoverAlpha >= 0.995f)
	{
		EndY = FMath::RoundToFloat(EndY);
	}

	TargetTicketWidget->SetRenderTranslation(FVector2D(0.0f, EndY));
	TargetTicketWidget->SetRenderOpacity(FMath::Lerp(1.0f, 0.16f, CurrentInspectBlurAlpha));
}

void UShiftHandTrayWidget::HandleChildCardHoverTargetChanged(EShiftColleagueId TargetColleague, bool bIsHovered)
{
	OnCardHoverTargetChanged.Broadcast(TargetColleague, bIsHovered);
}

void UShiftHandTrayWidget::HandleChildCardBlurredClicked()
{
	OnBlurredCardClicked.Broadcast();
}

void UShiftHandTrayWidget::ClearAllActiveCards()
{
	for (TPair<int32, TObjectPtr<UShiftCardWidget>>& Pair : ActiveCardWidgets)
	{
		if (UShiftCardWidget* Card = Pair.Value.Get())
		{
			Card->OnCardHoverTargetChanged.RemoveAll(this);
			Card->OnBlurredCardClicked.RemoveAll(this);
			Card->RemoveFromParent();
		}
	}
	ActiveCardWidgets.Empty();
	PreviousSlotIndexByInstanceId.Empty();
	bPendingFullShuffleSwap = false;
	FullShuffleExitRemaining = 0.0f;
}
