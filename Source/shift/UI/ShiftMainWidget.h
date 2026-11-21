#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/ShiftTypes.h"
#include "ShiftMainWidget.generated.h"

class UShiftCardWidget;
class UShiftGameSubsystem;
class UWidget;
class UPanelWidget;
class UHorizontalBox;
class UBorder;
class UImage;
class USizeBox;
class UTextBlock;
class UButton;
class UTexture2D;
class UDragDropOperation;

/**
 * 2D 全屏透明主界面基类（Pixel Neo-Brutalist 像素新粗野主义风格）：
 * 订阅 UShiftGameSubsystem 委托刷新界面、动态构建离散像素格与标签芯片、接收手牌拖拽投放并自动绑定全部交互按钮。
 * 中央画布背景保持透明，便于 Day 6 透出后方 3D 工位舞台与同事头顶锅块。
 */
UCLASS(Abstract, Blueprintable)
class SHIFT_API UShiftMainWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// =========================================================================
	// 1. Properties：卡牌类与像素美术/字体资产配置（支持蓝图指定或自动回退加载）
	// =========================================================================

	/** 手牌子控件蓝图类（在 WBP_MainHUD 类默认值中指定 WBP_Card） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI")
	TSubclassOf<UShiftCardWidget> CardWidgetClass;

	/** 像素字体资产（UFont 或 UFontFace，为空时自动回退加载 /Game/UI/Fonts/F_ShiftPixel） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|PixelArt")
	TObjectPtr<UObject> PixelFontAsset;

	/** 玩家表态（老实认怂）像素头像 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|PixelArt")
	TObjectPtr<UTexture2D> Tex_SprMe;

	/** 玩家里态（红眼甩锅/变脸）像素头像 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|PixelArt")
	TObjectPtr<UTexture2D> Tex_SprMeDark;

	/** 实习生·小李像素头像 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|PixelArt")
	TObjectPtr<UTexture2D> Tex_SprLi;

	/** 驻场外包·老张像素头像 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|PixelArt")
	TObjectPtr<UTexture2D> Tex_SprZhang;

	/** 甩手产品·陈哥像素头像 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|PixelArt")
	TObjectPtr<UTexture2D> Tex_SprChen;

	/** 老板/主管像素头像 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|PixelArt")
	TObjectPtr<UTexture2D> Tex_SprBoss;

	/** HR/行政像素头像 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|PixelArt")
	TObjectPtr<UTexture2D> Tex_SprHR;

	/** 精力像素图标 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|PixelArt")
	TObjectPtr<UTexture2D> Tex_IconSan;

	/** 黑锅像素图标 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|PixelArt")
	TObjectPtr<UTexture2D> Tex_IconBlame;

	/** KPI 进度像素图标 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|PixelArt")
	TObjectPtr<UTexture2D> Tex_IconKPI;

	// --- Aseprite GBA 漫画像素 9-Slice UI 套件（14 张九宫格贴图，支持蓝图指定或自动回退加载） ---
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|Assets")
	TObjectPtr<UTexture2D> Tex_UIDialogFrame;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|Assets")
	TObjectPtr<UTexture2D> Tex_UIPortraitNormal;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|Assets")
	TObjectPtr<UTexture2D> Tex_UIPortraitBoss;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|Assets")
	TObjectPtr<UTexture2D> Tex_UIPortraitDark;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|Assets")
	TObjectPtr<UTexture2D> Tex_UICardFront;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|Assets")
	TObjectPtr<UTexture2D> Tex_UICardBack;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|Assets")
	TObjectPtr<UTexture2D> Tex_UIBubbleLight;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|Assets")
	TObjectPtr<UTexture2D> Tex_UIBubbleDark;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|Assets")
	TObjectPtr<UTexture2D> Tex_UIKeycapNormal;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|Assets")
	TObjectPtr<UTexture2D> Tex_UIKeycapDark;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|Assets")
	TObjectPtr<UTexture2D> Tex_UIBadgeNormal;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|Assets")
	TObjectPtr<UTexture2D> Tex_UIBadgeTarget;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|Assets")
	TObjectPtr<UTexture2D> Tex_UIEndCard;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shift|UI|Assets")
	TObjectPtr<UTexture2D> Tex_UIEndCardSafe;

	// =========================================================================
	// 2. BindWidgetOptional 槽位：保留全部白盒兼容槽位并扩展像素 HUD 专属槽位
	// =========================================================================

	// --- 顶栏：三维分段像素条、班次钟与三位同事像素徽章 ---
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UTextBlock> Txt_Energy;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UTextBlock> Txt_Blame;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UTextBlock> Txt_KPI;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UImage> Img_IconSan;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UImage> Img_IconEnergy;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UImage> Img_IconBlame;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UImage> Img_IconKPI;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UHorizontalBox> Box_EnergyBar;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UHorizontalBox> Box_BlameBar;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UHorizontalBox> Box_KPIBar;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UTextBlock> Txt_ShiftClock;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UTextBlock> Txt_ShiftPhase;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UHorizontalBox> Box_PhaseDots;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UBorder> Border_BadgeLi;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UBorder> Border_BadgeZhang;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UBorder> Border_BadgeChen;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UBorder> Border_BadgeBgLi;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UBorder> Border_BadgeBgZhang;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UBorder> Border_BadgeBgChen;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UImage> Img_ColleagueLi;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UImage> Img_ColleagueZhang;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UImage> Img_ColleagueChen;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UTextBlock> Txt_ColleagueLi;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UTextBlock> Txt_ColleagueZhang;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UTextBlock> Txt_ColleagueChen;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UHorizontalBox> Box_PotsLi;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UHorizontalBox> Box_PotsZhang;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UHorizontalBox> Box_PotsChen;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UBorder> Border_TargetTagLi;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UBorder> Border_TargetTagZhang;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UBorder> Border_TargetTagChen;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UTextBlock> Txt_TargetTagLi;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UTextBlock> Txt_TargetTagZhang;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|TopBar")
	TObjectPtr<UTextBlock> Txt_TargetTagChen;

	// --- 中央舞台：常态事件框 (兼拖拽投放热区) ---
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Stage")
	TObjectPtr<UWidget> Panel_EventBox;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Stage")
	TObjectPtr<UBorder> Border_EventShadow;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Stage")
	TObjectPtr<UBorder> Border_EventFrame;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Stage")
	TObjectPtr<UBorder> Border_EventBg;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Stage")
	TObjectPtr<UBorder> Border_EventTypeTag;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Stage")
	TObjectPtr<UTextBlock> Txt_EventType;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Stage")
	TObjectPtr<UTextBlock> Txt_EventSpeaker;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Stage")
	TObjectPtr<UTextBlock> Txt_EventSpeakerRole;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Stage")
	TObjectPtr<UBorder> Border_EventAvatarFrame;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Stage")
	TObjectPtr<UBorder> Border_EventAvatarBg;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Stage")
	TObjectPtr<UImage> Img_EventAvatar;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Stage")
	TObjectPtr<UTextBlock> Txt_EventDialogue;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Stage")
	TObjectPtr<UTextBlock> Txt_EventReaction;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Stage")
	TObjectPtr<UTextBlock> Txt_EventStatus;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Stage")
	TObjectPtr<UTextBlock> Txt_EventPhaseInfo;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Stage")
	TObjectPtr<UWidget> Panel_DropBadge;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Stage")
	TObjectPtr<UTextBlock> Txt_DropBadge;

	// --- 中央舞台：二段交锋抉择与揭晓面板 ---
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UWidget> Panel_InteractionBox;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UBorder> Border_InterShadow;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UBorder> Border_InterFrame;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UBorder> Border_InterBg;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UBorder> Border_RespAvatarFrame;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UBorder> Border_RespAvatarBg;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UImage> Img_ResponderAvatar;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UBorder> Border_NpcBubbleFrame;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UBorder> Border_NpcBubble;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UTextBlock> Txt_ResponderName;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UTextBlock> Txt_NpcReply;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UTextBlock> Txt_ChoiceHint;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UWidget> Panel_ChoiceButtons;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UButton> Btn_KeepOption;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UBorder> Border_KeepOptionBg;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UBorder> Border_KeepKeyChip;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UTextBlock> Txt_KeepKeyTag;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UTextBlock> Txt_KeepOptionSay;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UButton> Btn_ShiftOption;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UBorder> Border_ShiftOptionBg;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UBorder> Border_ShiftKeyChip;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UTextBlock> Txt_ShiftKeyTag;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UTextBlock> Txt_ShiftOptionSay;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UWidget> Panel_ResultReveal;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UBorder> Border_PlayerAvatarFrame;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UBorder> Border_PlayerAvatarBg;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UImage> Img_PlayerAvatar;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UBorder> Border_RevealBubbleFrame;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UBorder> Border_RevealBubble;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UButton> Btn_ConfirmResult;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UTextBlock> Txt_ResultDetail;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UHorizontalBox> Box_ResultChips;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Interaction")
	TObjectPtr<UTextBlock> Txt_ResultContinueHint;

	// --- 底部手牌区与右侧阶段结束行动卡 ---
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Hand")
	TObjectPtr<UPanelWidget> Box_HandArea;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Hand")
	TObjectPtr<UButton> Btn_EndPhase;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Hand")
	TObjectPtr<UBorder> Border_EndCardShadow;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Hand")
	TObjectPtr<UBorder> Border_EndCardFrame;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Hand")
	TObjectPtr<UBorder> Border_EndCardBg;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Hand")
	TObjectPtr<UTextBlock> Txt_EndPhaseIcon;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Hand")
	TObjectPtr<UTextBlock> Txt_EndPhaseLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Hand")
	TObjectPtr<UTextBlock> Txt_EndPhaseSub;

	// --- 底栏操作条与腹黑模式全屏红框 ---
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|BotBar")
	TObjectPtr<USizeBox> Size_ShiftKeycap;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|BotBar")
	TObjectPtr<UBorder> Border_ShiftKeyBevel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|BotBar")
	TObjectPtr<UButton> Btn_ShiftToggle;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|BotBar")
	TObjectPtr<UBorder> Border_ShiftKeycap;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|BotBar")
	TObjectPtr<UTextBlock> Txt_ShiftKeycap;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|BotBar")
	TObjectPtr<UTextBlock> Txt_BotTips;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|BotBar")
	TObjectPtr<UTextBlock> Txt_ActionEcho;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|BotBar")
	TObjectPtr<UBorder> Border_DarkModeFrame;

	// --- 模态弹窗遮罩层 ---
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Modal")
	TObjectPtr<UWidget> Panel_ModalOverlay;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Modal")
	TObjectPtr<USizeBox> Size_ModalBox;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Modal")
	TObjectPtr<UBorder> Border_ModalShadow;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Modal")
	TObjectPtr<UBorder> Border_ModalFrame;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Modal")
	TObjectPtr<UBorder> Border_ModalBg;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Modal")
	TObjectPtr<UTextBlock> Txt_ModalTitle;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Modal")
	TObjectPtr<UHorizontalBox> Box_ModalSprites;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Modal")
	TObjectPtr<UTextBlock> Txt_ModalBody;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Modal")
	TObjectPtr<UTextBlock> Txt_ModalFooter;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Shift|UI|Modal")
	TObjectPtr<UButton> Btn_ModalConfirm;

	// =========================================================================
	// 3. Functions：资产加载、界面刷新、拖拽投放与按钮回调
	// =========================================================================

	/** 若类默认值未指定像素贴图/字体，自动回退加载 /Game/UI/PixelArt/* 与 /Game/UI/Fonts/F_ShiftPixel */
	UFUNCTION(BlueprintCallable, Category = "Shift|UI")
	void EnsurePixelAssetsLoaded();

	/** 从 Subsystem 拉取最新状态并全量刷新 UI */
	UFUNCTION(BlueprintCallable, Category = "Shift|UI")
	void RefreshAllUI();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	virtual bool NativeOnDragOver(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual void NativeOnDragLeave(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

	UFUNCTION() void OnKeepOptionClicked();
	UFUNCTION() void OnShiftOptionClicked();
	UFUNCTION() void OnConfirmResultClicked();
	UFUNCTION() void OnEndPhaseClicked();
	UFUNCTION() void OnShiftButtonClicked();
	UFUNCTION() void OnModalConfirmClicked();

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI")
	void BP_OnDropZoneHoverChanged(bool bIsHovered);

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI")
	void BP_OnFaceModeChanged(bool bIsDarkMode, bool bIsInstantShift);

	UFUNCTION(BlueprintImplementableEvent, Category = "Shift|UI")
	void BP_OnFeedbackTriggered(bool bShake, const FText& EchoText);

private:
	bool bIsDropZoneHovered = false;
	EShiftColleagueId HoveredCardTargetColleague = EShiftColleagueId::None;
	EShiftColleagueId DraggedCardTargetColleague = EShiftColleagueId::None;
	int32 ActiveShakeStep = 0;

	FTimerHandle EchoClearTimerHandle;
	FTimerHandle StageShakeTimerHandle;

	UFUNCTION() void HandleSubsystemStateChanged();
	UFUNCTION() void HandleSubsystemFaceModeChanged(bool bIsDarkMode, bool bIsInstantShift);
	UFUNCTION() void HandleSubsystemFeedback(bool bShake, const FText& EchoText);

	void HandleCardHoverTargetChanged(EShiftColleagueId TargetColleague, bool bIsHovered);
	void ApplyHUDTextStyles();
	void RefreshDarkModeVisuals();
	void RefreshAllColleagueBadges();
	void RefreshSingleColleagueBadge(
		EShiftColleagueId ColleagueId,
		UBorder* BadgeBorder,
		UBorder* ExplicitFillBorder,
		UImage* AvatarImg,
		UTextBlock* NameText,
		UHorizontalBox* PotsBox,
		UBorder* ExplicitTagBorder,
		UTextBlock* TagText);

	void PopulatePixelBar(UHorizontalBox* TargetBox, const TArray<FLinearColor>& SegmentColors, const FVector2D& SegmentSize);
	void RebuildResultDeltaChips(const FShiftReplyChoice& Chosen);
	void RebuildModalSprites(const FShiftModalData& Modal);
	void ClearDynamicBoxChildren(UHorizontalBox* TargetBox);

	UTexture2D* GetColleagueAvatarTexture(EShiftColleagueId ColleagueId) const;
	UTexture2D* ResolveSpeakerAvatarTexture(const FString& SpeakerName, const FString& SpeakerRole, EShiftEventType FallbackType) const;
	UTexture2D* ResolveSpeakerPortraitFrameTexture(const FString& SpeakerName, const FString& SpeakerRole, EShiftEventType FallbackType, const UTexture2D* AvatarTex) const;
	EShiftColleagueId GetActiveTargetedColleague() const;

	void TriggerStageShake();
	void StepStageShake();
	void ResetStageShake();

	UShiftGameSubsystem* GetShiftSubsystem() const;
	bool IsPointerOverEventBox(const FDragDropEvent& InDragDropEvent) const;
	void UpdateEventBoxDropHighlight(bool bIsHovered);
	void ClearActionEchoText();
	void ReturnFocusToGameViewport() const;
};
