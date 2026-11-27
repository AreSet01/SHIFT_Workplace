# 《Shift Happens》音效资产与触发映射文档（Audio / SFX Map）

> 本文档完整记录当前工程内全部 **21 个音效资产** 的命名、听感定位、配置方式，以及每一个界面、按钮和玩法事件分别对应播放哪一个音效，方便后续试听核对、参数微调或逐个替换为精修外部素材。

---

## 一、目录与架构总览

| 位置 | 说明 |
| :--- | :--- |
| `ArtSource/Audio/generate_shift_sfx.py` | Python 程序化合成脚本（`44.1 kHz / 16-bit PCM Mono WAV`，含 Karplus-Strong 拨弦/木击、SVF 扫频、FM 铜管/金属泛音与短混响） |
| `ArtSource/Audio/Generated/SW_SFX_*.wav` | 合成产出的 21 个原始 `.wav` 文件（可直接双击试听） |
| `ArtSource/Audio/import_shift_sfx.py` | UE5 批量导入脚本（导入 `/Game/Audio/SFX/` 并自动绑定 `DA_ShiftUITheme`） |
| `Content/Audio/SFX/SW_SFX_*.uasset` | 已导入 UE5 的 21 个 `USoundWave` 资产 |
| `Content/Blueprint/UI/DA_ShiftUITheme.uasset` | 主题资产，显式托管 17 个核心音效槽位（分类 `Shift \| Theme \| Audio`） |
| `Config/DefaultGame.ini` | 已配置 `+DirectoriesToAlwaysCook=(Path="/Game/Audio")`，确保 Shipping 打包必带全部 21 个音效 |
| 音量控制入口 | 全部播放统一乘以 `UShiftGameSubsystem::GetSFXVolume()`（对应设置页「办公室音量」0%~100%） |

---

## 二、全量 21 个音效资产总表（按资产查询）

### A. `DA_ShiftUITheme` 显式托管槽位（17 个）

> 以下 17 个槽位既可在 `DA_ShiftUITheme` 编辑器面板中直接替换，也会在 `UShiftUIThemeDataAsset::EnsureDefaultAssetsLoaded()` 中按 `/Game/Audio/SFX/SW_SFX_*` 自动兜底加载。

| # | 资产名（`/Game/Audio/SFX/`） | `DA_ShiftUITheme` 属性 | 时长 | 峰值 | 听感设计 | 触发时机摘要 |
| :-: | :--- | :--- | :-: | :-: | :--- | :--- |
| 1 | `SW_SFX_CardPlay` | `SFX_CardPlay` | 280 ms | -2.0 dBFS | 甩牌破风 + 木桌拍击 + 清脆三连闪 | 切题卡牌拖出成功递交（`CardPlaySnap`） |
| 2 | `SW_SFX_GlobalFlip` | `SFX_GlobalFlip` | 340 ms | -2.2 dBFS | 润轴机械大键 + 4 张 36ms 错峰翻牌 + 两面派滑音 | 按 `Shift` 或点键帽全局翻面（`GlobalFaceFlip`，切里态降调 `0.92` / 切表态升调 `1.06`） |
| 3 | `SW_SFX_CardFlipSingle` | `SFX_CardFlipSingle` | 160 ms | -3.5 dBFS | 亮面牌弹甩 + 双音切换 | 右键或双击单张手牌单独翻面（切里态 `0.92` / 切表态 `1.06`） |
| 4 | `SW_SFX_KeepReply` | `SFX_KeepReply` | 380 ms | -2.2 dBFS | 木质盖章 + 发送破风 + 明快 `Cmaj9` 爵士和弦 | 二段选择“顺着说”且未踩坑成功结算（`KeepReplyCommit` 且 `!bIsBackfire`） |
| 5 | `SW_SFX_Mismatch` | `SFX_Mismatch` | 420 ms | -2.0 dBFS | 综艺双蜂鸣“BU-BUUU!” + 空心木鱼敲头 | ① 答非所问 / 目标离场拦截（`MismatchReject`）<br>② 新手引导跑偏拦截吐槽（音量 `0.65`，音高 `1.08`） |
| 6 | `SW_SFX_ShiftObjection` | `SFX_ShiftObjection` | 820 ms | -0.9 dBFS | **核心灵魂音**：重木桌猛拍 + 漫画集中线剑鸣 `SHING!` + 16 位管弦齐奏铜管大爆发 | 二段交锋按下 `Shift` 或点击变脸按钮当场反转（`ConfrontationShift`） |
| 7 | `SW_SFX_BlameHit` | `SFX_BlameHit` | 640 ms | -1.4 dBFS | 抛物嗖声 + 重铸铁锅闷撞 + 喜剧弹簧颤音“铛-嗡!” | 任意出牌或二段选择导致同事锅槽上升（`BlameSpike`） |
| 8 | `SW_SFX_ColleagueBoom` | `SFX_ColleagueBoom` | 1050 ms | -1.0 dBFS | 水壶尖啸升温 + 急促双警报 → 32ms 蓄力停顿 → 重低音爆裂 + 锅盖翻滚 | 同事黑锅槽堆满触发爆煲事件（`ColleagueBoom`） |
| 9 | `SW_SFX_CardDeal` | `SFX_CardDeal` | 150 ms | -3.8 dBFS | 清脆单张亮面牌弹滑 + 落位轻响 | 常规推进阶段补抽新牌（`SingleDraw`，随机微变调 `0.95~1.06`） |
| 10 | `SW_SFX_HandShuffle` | `SFX_HandShuffle` | 460 ms | -2.8 dBFS | 赌场快速搓牌 + 4 张上扬扇形发牌 | 开局发牌、摸鱼整手重洗、换日整手重发（`FullRedraw`） |
| 11 | `SW_SFX_CardHover` | `SFX_CardHover` | 55 ms | -7.8 dBFS | Balatro 式清脆卡边轻触 | ① 鼠标移入底部手牌（音量 `0.72`，变调 `0.95~1.08`）<br>② 悬停每日下班锦囊 3 张备选卡（从左到右升调 `0.96 / 1.02 / 1.08`） |
| 12 | `SW_SFX_CardPickup` | `SFX_CardPickup` | 115 ms | -4.5 dBFS | 抽牌上扬轻弹感 | 左键拖起手牌进入拖拽态（`NativeOnDragDetected`） |
| 13 | `SW_SFX_IMNotify` | `SFX_IMNotify` | 350 ms | -3.2 dBFS | 气泡啵声 + 经典职场软件清脆“叮咚” | 桌面电脑职聊弹窗刷出远程领导 / HR 新事件消息 |
| 14 | `SW_SFX_Backfire` | `SFX_Backfire` | 760 ms | -2.2 dBFS | 三拍弱音器长号喜剧“Wah-Wah-Waaaaahhh~” | ① 二段“顺着说”踩坑反噬（立即播放）<br>② 二段 `Shift` 拍桌变脸踩坑反噬（拍桌 0.48s 后延迟触发，喜剧反差） |
| 15 | `SW_SFX_UIConfirm` | `SFX_UIConfirm` | 320 ms | -2.8 dBFS | 机械键 + 竖琴铃铛闪耀琶音 | ① 开场引导弹窗弹出（`GameIntro`）<br>② 离开标题界面进入游戏<br>③ 模态弹窗确认关闭 / 每日锦囊 3 选 1 拾取完成<br>④ 暂停菜单点「继续上班」 |
| 16 | `SW_SFX_DayVictory` | `SFX_DayVictory` | 1180 ms | -1.8 dBFS | 5:59 准点下班爵士 16 位 `Cmaj9` 铜管铃铛号角 | ① 单日下班结算弹窗（`DaySummary`，音量 `0.82`，音高 `0.96`）<br>② 周五通关胜利弹窗（`Victory`，音量 `1.00`，音高 `1.04`） |
| 17 | `SW_SFX_GameOver` | `SFX_GameOver` | 1250 ms | -2.0 dBFS | 小调惊吓刺音 → 泄气长号下行 → 抱纸箱砸桌闷响 | 被优化开除（`GameOver_Dismissal`）或过劳倒下（`GameOver_Overwork`）弹窗 |

---

### B. 通用 UI 按钮专用音效（4 个）

> 以下 4 个资产由 `ShiftPixelWidgetUtils::PlayUISound()` 按路径直接加载并静态缓存（缺失时自动回退到 `SFX_CardHover` / `SFX_UIConfirm`），无需在 `DA_ShiftUITheme` 重复绑定，统一由 `Config/DefaultGame.ini` 常驻烘焙。

| # | 资产名（`/Game/Audio/SFX/`） | `EShiftUISoundKind` | 时长 | 峰值 | 听感设计 | 触发时机摘要 |
| :-: | :--- | :--- | :-: | :-: | :--- | :--- |
| 18 | `SW_SFX_UIHover` | `Hover` | 44 ms | -8.5 dBFS | 极轻脆木质/键帽微哒（含 38ms 防连发冷却） | 全游戏所有普通按钮悬停进入边沿（菜单/暂停/设置/弹窗/二段交锋/SHIFT 键帽/打卡票/引导跳过） |
| 19 | `SW_SFX_UIClick` | `Click` | 110 ms | -3.5 dBFS | 润轴机械键帽 `THOCK-CLACK` 按压感 | 全游戏导航按钮、所有设置项切换、音量加减实时试听、打开暂停、揭晓继续、引导推进、气泡展开原文 |
| 20 | `SW_SFX_UICancel` | `Cancel` | 145 ms | -4.2 dBFS | 下行柔木机械退回音 | 关闭/返回弹窗、退出游戏、返回大厅、ESC 取消暂停、跳过引导、气泡收起原文 |
| 21 | `SW_SFX_ClockPunch` | `ClockPunch` | 380 ms | -2.2 dBFS | 复古办公室机械打卡机“咔嚓—叮！” | 标题页「打卡上班 / 开演摸鱼！」、局内右侧「硬扛摸鱼 / 下一阶段 / 准点下班」打卡票、暂停菜单「重开本周」 |

---

## 三、按界面与玩法场景反向速查表

> 想知道**游戏里某一个具体按钮或事件**现在播的是什么音效，直接查下面这张表即可。

### 1. 标题界面（`ShiftTitleOverlayWidget.cpp`）

| 控件 / 操作 | 悬停音效（Pitch） | 点击 / 触发音效（Vol / Pitch） |
| :--- | :--- | :--- |
| `Btn_StartGame`（打卡上班 / 开演摸鱼！） | `SW_SFX_UIHover` (`1.06`) | `SW_SFX_ClockPunch` (`0.95 / 1.02`) + 进场确认 `SW_SFX_UIConfirm` (`0.88 / 1.04`) |
| `Btn_Manual`（职场手册 / 甩锅秘籍） | `SW_SFX_UIHover` (`1.00`) | `SW_SFX_UIClick` (`0.90 / 1.00`) |
| `Btn_Settings`（工位配置 / 摸鱼参数） | `SW_SFX_UIHover` (`1.00`) | `SW_SFX_UIClick` (`0.90 / 1.00`) |
| `Btn_Quit`（提桶跑路 / 光速润了） | `SW_SFX_UIHover` (`0.92`) | `SW_SFX_UICancel` (`0.90 / 0.92`) |
| `Btn_ShiftKeycap` / 键盘 `Shift`（标题双面切换） | `SW_SFX_UIHover` (`1.04`) | `SW_SFX_GlobalFlip` (`0.90`，里态 `0.92` / 表态 `1.06`) |

### 2. 局内手牌、底部控制台与打卡票（`ShiftCardWidget.cpp` / `ShiftHandTrayWidget.cpp` / `ShiftBottomDockWidget.cpp`）

| 控件 / 操作 | 悬停音效（Pitch） | 点击 / 触发音效（Vol / Pitch） |
| :--- | :--- | :--- |
| 单张手牌（`WBP_Card`） | `SW_SFX_CardHover` (`0.72`, `0.95~1.08`) | 左键拖起：`SW_SFX_CardPickup` (`0.82`, `0.96~1.05`)<br>右键 / 双击单翻：`SW_SFX_CardFlipSingle` (`0.85`, 里 `0.92` / 表 `1.06`)<br>切题拖出打出：`SW_SFX_CardPlay` (`0.92`, `0.96~1.05`)<br>答非所问 / 离场拦截：`SW_SFX_Mismatch` (`0.95`, 真实错牌 `0.96` / 轻拦截 `1.04`) |
| 底部中央 `Btn_ShiftToggle` / 键盘 `Shift` | `SW_SFX_UIHover` (`1.04`) | 手牌准备态：`SW_SFX_GlobalFlip` (`0.90`, 里 `0.92` / 表 `1.06`)<br>二段交锋态：`SW_SFX_ShiftObjection` (`1.00 / 1.00`) |
| 右侧 `Btn_EndPhase`（硬扛摸鱼 / 下一阶段 / 准点下班） | `SW_SFX_UIHover` (`1.05`) | 点击：`SW_SFX_ClockPunch` (`0.82 / 1.00`) |
| 单张补牌 / 摸鱼与新一天整手重洗 | — | 补单牌：`SW_SFX_CardDeal` (`0.82`, `0.95~1.06`)<br>整手重洗：`SW_SFX_HandShuffle` (`0.88 / 1.00`) |
| 甩锅给同事 / 同事满锅爆煲 | — | 锅槽 +1：`SW_SFX_BlameHit` (`0.82`, `0.95~1.06`)<br>满锅爆煲：`SW_SFX_ColleagueBoom` (`1.00 / 1.00`) |

### 3. 二段交锋与揭晓面板（`ShiftChoicePanelWidget.cpp` / `ShiftMainWidget.cpp`）

| 控件 / 操作 | 悬停音效（Pitch） | 点击 / 触发音效（Vol / Pitch） |
| :--- | :--- | :--- |
| `Btn_KeepOption`（顺着发送 / `Space`） | `SW_SFX_UIHover` (`1.02`) | 未踩坑：`SW_SFX_KeepReply` (`0.92`, 大成功 `1.05` / 常规 `1.00`)<br>踩坑反噬：`SW_SFX_Backfire` (`0.92 / 1.00`) |
| `Btn_ShiftOption`（当场变脸 / `Shift`） | `SW_SFX_UIHover` (`1.08`) | 立刻触发：`SW_SFX_ShiftObjection` (`1.00 / 1.00`)<br>若变脸反噬：0.48s 后在 `TriggerBackfireWobble()` 补播 `SW_SFX_Backfire` (`0.95 / 1.00`) |
| `Btn_ConfirmResult`（结果揭晓点击继续） | `SW_SFX_UIHover` (`1.04`) | `SW_SFX_UIClick` (`0.90 / 1.06`) |

### 4. 对话气泡与桌面电脑职聊（`ShiftSpeechBubbleWidget.cpp` / `ShiftDesktopIMWidget.cpp` / `ShiftMainWidget.cpp`）

| 控件 / 操作 | 触发音效（Vol / Pitch） |
| :--- | :--- |
| 桌面电脑职聊弹出远程老板 / HR 新事件 | `SW_SFX_IMNotify` (`0.76`, `0.97~1.04`) |
| 点击在座气泡或职聊气泡「展开原文 ▼」 | `SW_SFX_UIClick` (`0.76 / 1.12`) |
| 点击在座气泡或职聊气泡「收起 ▲」 | `SW_SFX_UICancel` (`0.76 / 0.98`) |

### 5. 模态弹窗与每日下班锦囊 3 选 1（`ShiftModalOverlayWidget.cpp` / `ShiftDailyDraftWidget.cpp` / `ShiftMainWidget.cpp`）

| 控件 / 事件 | 悬停音效（Pitch） | 弹出 / 点击音效（Vol / Pitch） |
| :--- | :--- | :--- |
| 弹出开场引导（`GameIntro`） | — | `SW_SFX_UIConfirm` (`0.72 / 0.98`) |
| 弹出单日结算（`DaySummary`） | — | `SW_SFX_DayVictory` (`0.82 / 0.96`) |
| 弹出周五胜利（`Victory`） | — | `SW_SFX_DayVictory` (`1.00 / 1.04`) |
| 弹出过劳 / 开除结局（`GameOver_*`） | — | `SW_SFX_GameOver` (`0.95 / 1.00`) |
| 弹出同事爆煲（`ColleagueBoom`） | — | 弹窗层静默（避免与 `EShiftFeedbackCue::ColleagueBoom` 重复叠播） |
| `Btn_ModalConfirm`（确认继续 / 再卷一周） | `SW_SFX_UIHover` (`1.06`) | 弹窗关闭统一播 `SW_SFX_UIConfirm` (`0.78 / 1.00`，覆盖鼠标与快捷键) |
| `Btn_ReturnToTitle`（结局弹窗返回大厅） | `SW_SFX_UIHover` (`0.92`) | `SW_SFX_UICancel` (`0.90 / 0.94`) |
| 每日锦囊 3 张卡（`CardSlots[0..2]`） | `SW_SFX_CardHover` (`0.96 / 1.02 / 1.08` 逐张升调) | 选定锦囊（鼠标或 `1/2/3` 键）统一播 `SW_SFX_UIConfirm` (`0.90 / 1.08`) |

### 6. 系统 / 暂停 / 设置 / 职场手册面板（`ShiftSystemOverlayWidget.cpp` / `ShiftMainWidget.cpp`）

| 控件 / 操作 | 悬停音效（Pitch） | 点击 / 触发音效（Vol / Pitch） |
| :--- | :--- | :--- |
| 右上角 `Btn_TopMenuToggle`（菜单） / `ESC` 打开暂停 | `SW_SFX_UIHover` (`1.02`) | 打开暂停：`SW_SFX_UIClick` (`0.88 / 1.02`)<br>`ESC` 关闭暂停：`SW_SFX_UICancel` (`0.85 / 1.00`) |
| 暂停菜单「继续上班」 | `SW_SFX_UIHover` (`1.06`) | `SW_SFX_UIConfirm` (`0.85 / 1.04`) |
| 暂停菜单「工位配置」/「职场手册」 | `SW_SFX_UIHover` (`1.00`) | `SW_SFX_UIClick` (`0.88 / 1.00`) |
| 暂停菜单「重开本周」 | `SW_SFX_UIHover` (`1.00`) | `SW_SFX_ClockPunch` (`0.90 / 1.00`) |
| 暂停菜单「返回大厅」 | `SW_SFX_UIHover` (`0.92`) | `SW_SFX_UICancel` (`0.90 / 0.94`) |
| 设置页 6 项切换（窗口/分辨率/锁鼠/边缘转头/帧率/新手引导） | `SW_SFX_UIHover` (`1.00`) | `SW_SFX_UIClick` (`0.88`, `0.98~1.04`) |
| 设置页音量 `-` / `+` | `SW_SFX_UIHover` (`1.00`) | 按新音量实时试听 `SW_SFX_UIClick` (`0.95`, 减 `0.90` / 加 `1.08`) |
| 底部 `Btn_CloseFooter`（返回 / 关闭） | `SW_SFX_UIHover` (`0.94`) | `SW_SFX_UICancel` (`0.88 / 1.00`) |

### 7. 新手引导浮层（`ShiftTutorialOverlayWidget.cpp`）

| 控件 / 操作 | 悬停音效（Pitch） | 点击 / 触发音效（Vol / Pitch） |
| :--- | :--- | :--- |
| `Btn_CognitiveContinue`（点击任意处推进引导拍） | — | `SW_SFX_UIClick` (`0.86 / 1.06`) |
| `Btn_SkipTutorial`（跳过培新）/ `Btn_DraftDismiss` | `SW_SFX_UIHover` (`0.94`) | `SW_SFX_UICancel` (`0.88 / 0.96`) |
| 跑偏操作被 HR 拦截吐槽（`TriggerNudgeFeedback`） | — | `SW_SFX_Mismatch` (`0.65 / 1.08`) |

---

## 四、防吵耳与防重复机制

1. **悬停防连发冷却**：`ShiftPixelWidgetUtils::PlayUISound()` 对 `Hover` / `CardHover` 内置 **38ms / 35ms** 全局最小间隔，鼠标快速扫过一排按钮或手牌时不会叠出刺耳嗡声。
2. **自然随机微变调**：发牌、悬停、点击、出牌、甩锅均自带 ±3%~±6% 的轻微 `PitchMultiplier` 随机抖动，高频操作不易听腻。
3. **语义去重**：
   - `ColleagueBoom` 只在 `EShiftFeedbackCue::ColleagueBoom` 播放，弹窗弹出时显式跳过。
   - 弹窗关闭与每日锦囊拾取挂在 `UShiftMainWidget::RefreshAllUI()` 状态切换边沿，鼠标点击与 `Shift` / `Space` / `1~3` 键盘快捷键共用同一处发声，绝不双响。

---

## 五、后续替换或微调单个音效的流程

### 方式 1：改 Python 参数重生成并热同步
1. 编辑 `ArtSource/Audio/generate_shift_sfx.py` 中对应 `gen_*()` 函数。
2. 运行合成并重新导入：
   ```powershell
   python E:\SHIFT\ArtSource\Audio\generate_shift_sfx.py
   & "E:\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "E:\SHIFT\shift.uproject" -run=pythonscript -script="E:/SHIFT/ArtSource/Audio/import_shift_sfx.py" -nop4 -nosplash -unattended
   ```

### 方式 2：直接用外部精品素材替换单个资产（无需改代码）
1. 将外部音频裁剪头部空白、统一导出为 `44.1 kHz / 16-bit PCM Mono .wav`。
2. 直接在 UE5 内容浏览器 `Content/Audio/SFX/` 中对同名资产（如 `SW_SFX_ShiftObjection`）右键 **Reimport With New File**，或在 `Content/Blueprint/UI/DA_ShiftUITheme` 的 `Shift | Theme | Audio` 分类下拖入新的 `SoundWave` / `SoundCue` 保存即可立即生效。
