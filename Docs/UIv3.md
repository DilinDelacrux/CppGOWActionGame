# UIv3 插件文档

`UIv3` 是位于 [Plugins/UIv3](file:///E:/_UE_Ref/CppGOWActionGame/Plugins/UIv3/UIv3.uplugin) 的运行时 UI 插件，提供基于 UE `CommonUI` 的 **UIv3 根层级导航管理**、**编辑器平台预览适配**、**常用自定义 Slate/UMG 控件**，以及配套的 **UIv3 蓝图控件库、样式集与示例关卡**。

---

## 1. 模块概览与依赖

- **插件描述文件**：[UIv3.uplugin](file:///E:/_UE_Ref/CppGOWActionGame/Plugins/UIv3/UIv3.uplugin)（版本 `1.0.0`，模块类型 `Runtime`，`LoadingPhase: Default`，`CanContainContent: true`）
- **插件依赖**：`CommonUI`
- **构建配置**：[UIv3.Build.cs](file:///E:/_UE_Ref/CppGOWActionGame/Plugins/UIv3/Source/UIv3/UIv3.Build.cs)
  - **Public 依赖**：`Core`、`CoreUObject`、`Engine`、`Slate`、`SlateCore`、`InputCore`、`UMG`、`CommonUI`、`DeveloperSettings`
  - **Editor 私有依赖**（`Target.bBuildEditor`）：`UnrealEd`、`ToolMenus`、`Settings`、`Projects`

### 目录结构

```text
Plugins/UIv3/
├── UIv3.uplugin
├── Resources/
│   └── T_Editor_SwitchPlatform.png        # 编辑器工具栏平台预览图标
├── Source/UIv3/
│   ├── UIv3.Build.cs
│   ├── Public/
│   │   ├── UIv3Module.h                   # 模块入口与编辑器工具栏扩展
│   │   ├── PlatformAdaption.h             # 平台预览设置与平台判断蓝图库
│   │   ├── UIv3Interface.h                # 红点接口与页面传参接口
│   │   ├── UIv3ManagerSubsystem.h         # 根控件 UUIv3RootWidget 与管理器 UUIv3ManagerSubsystem
│   │   ├── UIv3TextBlock.h                # 支持平台字号/颜色/字距/行高覆盖的文本控件
│   │   ├── UIv3CurveScrollBox.h           # 沿圆弧/抛物线轨迹排布的滚动框
│   │   ├── UIv3OverlayScrollBox.h         # 悬浮滚动条（不挤压内容布局）滚动框
│   │   ├── UIv3Dropdown.h                 # 基于 UComboBoxString 的轻量下拉框
│   │   └── UIv3ScrollDropdown.h           # 带惯性拖拽、可定制贴图与滚动条的下拉菜单
│   └── Private/                           # 对应实现文件
└── Content/
    ├── BP/                                # UIv3 通用蓝图控件、样式与页面模板
    ├── Examples/                          # 管理器示例与控件 Showcase 关卡/蓝图
    ├── HUD/UIv3Common/                    # Showcase 展示页
    └── Resource/                          # 字体（MiSans）、纹理与 UIv3 专用资源
```

---

## 2. 编辑器平台预览与平台适配

对应源码：[UIv3Module.h](file:///E:/_UE_Ref/CppGOWActionGame/Plugins/UIv3/Source/UIv3/Public/UIv3Module.h)、[UIv3Module.cpp](file:///E:/_UE_Ref/CppGOWActionGame/Plugins/UIv3/Source/UIv3/Private/UIv3Module.cpp)、[PlatformAdaption.h](file:///E:/_UE_Ref/CppGOWActionGame/Plugins/UIv3/Source/UIv3/Public/PlatformAdaption.h)、[PlatformAdaption.cpp](file:///E:/_UE_Ref/CppGOWActionGame/Plugins/UIv3/Source/UIv3/Private/PlatformAdaption.cpp)

### 2.1 编辑器工具栏扩展（`FUIv3Module`）

- 在 `LevelEditor.LevelEditorToolBar.PlayToolBar` 的 `PluginTools` 分区注册下拉按钮 `UIv3PlatformAdaptionCombo`（标题：**平台预览**）。
- 支持在编辑器中一键切换预览平台：`PC`、`iOS`、`Android`、`VR`，并保存至 `UUIv3PlatformAdaptionSettings`，同时触发静态多播委托 `UUIv3PlatformAdaptionSettings::OnPlatformOverrideChanged`。
- 提供菜单项直接跳转到 **Project Settings → Plugins → Platform Adaption**（Section: `UIv3PlatformAdaption`）。

### 2.2 `EUIv3PlatformType` 与 `UUIv3PlatformAdaptionSettings`

- `EUIv3PlatformType` 枚举值：`PC`、`IOS`、`Android`、`VR`、`Unknown`。
- `UUIv3PlatformAdaptionSettings`（继承自 `UDeveloperSettings`，配置保存在 `EditorPerProjectUserSettings`）：
  - `CurrentOverridePlatform`：当前编辑器预览覆盖平台，默认 `EUIv3PlatformType::PC`。

### 2.3 `UUIv3PlatformAdaptionLibrary`（蓝图函数库）

| 函数 | 说明 |
| --- | --- |
| `GetCurrentPlatform()` | 编辑器下（`WITH_EDITOR`）读取 `UUIv3PlatformAdaptionSettings::CurrentOverridePlatform`；打包运行期按编译宏返回 `IOS` / `Android` / `PC`（Windows/Mac/Linux）/ `Unknown` |
| `IsPCPlatform()` | 等价于 `GetCurrentPlatform() == EUIv3PlatformType::PC` |
| `IsMobilePlatform()` | 仅 `IOS` 或 `Android` 时返回 `true` |

---

## 3. UIv3 层级管理与导航系统

对应源码：[UIv3ManagerSubsystem.h](file:///E:/_UE_Ref/CppGOWActionGame/Plugins/UIv3/Source/UIv3/Public/UIv3ManagerSubsystem.h)、[UIv3ManagerSubsystem.cpp](file:///E:/_UE_Ref/CppGOWActionGame/Plugins/UIv3/Source/UIv3/Private/UIv3ManagerSubsystem.cpp)、[UIv3Interface.h](file:///E:/_UE_Ref/CppGOWActionGame/Plugins/UIv3/Source/UIv3/Public/UIv3Interface.h)

### 3.1 公共接口（`UIv3Interface.h`）

1. **`IUIv3RedDotInterface`**（红点宿主接口）
   - `SetRedDotCount(int32 Count)`：`Count > 0` 显示红点，`<= 0` 隐藏红点。由按钮、页签等宿主控件实现，驱动方无需关心具体控件类型。
2. **`IUIv3OpenParamInterface`**（页面/弹窗启动参数接口）
   - `SetOpenParam(const FString& OpenParam)`：在页面或弹窗实例化后、`Construct` / `OnActivated` 之前调用；当栈顶已是同类并被复用时也会再次调用透传新参数。

### 3.2 原生根控件层级（`UUIv3RootWidget`）

`UUIv3RootWidget` 为 `NotBlueprintable`、`Transient` 原生 `UUserWidget`，由 `UUIv3ManagerSubsystem::StartGameplayUI` 创建并挂载到 `UGameViewportSubsystem`（使用 `AddWidget` 而非 `AddWidgetForPlayer`，避免被 `SVirtualJoystick` 遮挡），无需单独制作根控件蓝图。

内部 `RootOverlay` 从底到顶的 Z-Order 层级如下：

| 层级（从底到顶） | 容器类型 | 职责与显隐规则 | 是否锁移动 |
| --- | --- | --- | --- |
| `HUDLayer` | `UOverlay` | 承载唯一的游玩 HUD 及可边移动边操作的局部面板；存在活动 Page 或 `HUDHideReasons` 非空时 `Collapsed`；存在 Modal 时切为 `HitTestInvisible` | 否 |
| `PageBackdropLayer` | `UOverlay` | 加载可选资产 `/UIv3/BP/Backdrop/WBP_UIv3_PageBackdrop.WBP_UIv3_PageBackdrop_C`；仅在 `Pages` 非空时设为 `HitTestInvisible`，否则 `Collapsed` 以跳过背景模糊开销 | 否 |
| `Pages` | `UCommonActivatableWidgetStack` | 全屏页历史栈（过渡时长 `0.0f`）；有 Modal 时切为 `HitTestInvisible`，无 Page 时 `Collapsed` | **是**（栈非空时） |
| `EffectLayer` | `UOverlay` | 全屏视觉特效，至多 1 个实例；始终 `HitTestInvisible` | 否 |
| `FloatingLayer` | `UOverlay` | 跨 HUD/Page 常驻的可交互悬浮窗（如视频通话），至多 1 个实例；有 Modal 时切为 `HitTestInvisible` | 否 |
| `ModalLayer`（内含 `ModalBackdropLayer` + `Modals`） | `UOverlay` + `UCommonActivatableWidgetStack` | 模态弹窗外层容器及堆栈（过渡时长 `0.0f`）；`ModalBackdropLayer` 加载可选资产 `/UIv3/BP/Backdrop/WBP_UIv3_ModalBackdrop.WBP_UIv3_ModalBackdrop_C`；有弹窗时 `ModalLayer` 为 `Visible` 拦截背景点击 | **是**（栈非空时） |
| `BlockingLayer` | `UOverlay` | 全局阻断等待遮罩（如联网转圈），至多 1 个实例；有内容时 `Visible` 拦截全部点击 | **是**（有内容时） |
| `ToastLayer` | `UOverlay` | 全局弹字/系统警告，位于所有层之上；支持多条叠加，`HitTestInvisible`，内部通过 `FUserWidgetPool ToastPool` 复用实例 | 否 |

> [!NOTE]
> `ToastPool` 在归还控件时使用 `Release(..., true)` 释放 Slate 资源，确保下次出池挂载时重新触发 `Event Construct`；因此 Toast 控件应在 `Construct` 中重置自身动画或倒计时状态。

### 3.3 管理器生命周期与 API（`UUIv3ManagerSubsystem`）

继承自 `ULocalPlayerSubsystem`（每个本地玩家一份实例，所有接口均应在游戏线程调用）：

- **生命周期管理**
  - `StartGameplayUI(TSubclassOf<UUserWidget> HUDClass)`：创建 `UUIv3RootWidget` 与 `HUDClass` 并挂载到视口。同世界、同控制器、同 HUD 类重复调用幂等返回原 HUD；同世界同控制器传入不同 HUD 类会被拒绝；若当前持有旧世界或旧控制器的 UI，会先清理再重建。
  - `StopGameplayUI()`：解绑栈回调、清空各层与 `ToastPool`、归还移动锁、移除根控件。在 `Deinitialize`、`PlayerControllerChanged` 及绑定世界触发 `FWorldDelegates::OnWorldBeginTearDown` 时也会自动执行。
  - 状态查询：`IsGameplayUIStarted()`、`GetGameplayHUD()`。
- **全屏页面栈（`Pages`，元素须继承 `UCommonActivatableWidget` 且关闭 `Auto Activate`）**
  - `ReplacePage(PageClass, OpenParam)`：清空页面历史并打开新页（关闭后直接回到 HUD）。若当前栈仅此 1 页且同类，直接复用并透传 `OpenParam`。
  - `PushPage(PageClass, OpenParam)`：压栈保留下层页面历史（关闭后恢复上一页）。若栈顶已是同类则直接复用并透传 `OpenParam`。
  - *注意*：当前存在活动 Modal、处于 `bMutatingUI` 同步变更中、或目标类无效/抽象/过期（`CLASS_NewerVersionExists`）时，打开请求会被拒绝并返回 `nullptr`。
  - 查询：`GetActivePage()`、`HasActivePage()`、`GetPageCount()`。
- **模态弹窗栈（`Modals`）**
  - `ShowModal(ModalClass, OpenParam)`：在最上方显示弹窗，支持不同类弹窗连续叠栈；若栈顶已是同类弹窗则直接复用并透传 `OpenParam`。
  - 查询：`GetActiveModal()`、`HasActiveModal()`、`GetModalCount()`。
- **关闭与返回**
  - `CloseWidget(UCommonActivatableWidget* Widget)`：只允许关闭当前顶层（有弹窗时仅接受栈顶弹窗，否则仅接受顶层页面），内部通过 `Widget->DeactivateWidget()` 让 `CommonActivatableWidgetStack` 自动出栈并恢复下层控件。
  - `Back()`：优先关闭栈顶弹窗，无弹窗时关闭顶层页面（适用于 Esc / 返回按钮 / Android 返回键）。
  - `ExitToHUD()`：清空 `Modals` 与 `Pages` 一键回到 HUD，同时保留 `Effect`、`Floating` 与 `Toast`。
- **单实例叠加层**
  - 特效层：`ShowEffect(EffectClass)`、`HideEffect()`、`GetActiveEffect()`、`HasActiveEffect()`
  - 悬浮层：`ShowFloating(FloatingClass)`、`HideFloating()`、`GetActiveFloating()`、`HasActiveFloating()`
  - 阻断层：`ShowBlocking(BlockingClass)`、`HideBlocking()`、`GetActiveBlocking()`、`HasActiveBlocking()`
  - 规则：同层传入同类直接复用原实例，传入不同类先清空旧控件再挂载新控件。
- **多模块协同隐藏 HUD**
  - `SetHUDHidden(FName Reason, bool bHidden)` / `IsHUDHidden()`：通过 `TSet<FName> HUDHideReasons` 记录隐藏原因，所有原因均取消且无 Page 时才恢复 HUD 显示，避免多个业务系统互相覆盖状态。
- **Toast 对象池层**
  - `ShowToast(ToastClass)`、`HideToast(ToastWidget)`、`HideToastByClass(ToastClass)`、`ClearToasts()`
- **输入与移动锁边界**
  - `SetMoveInputBlocked` 仅在状态翻转时对 `ActiveController` 成对调用 `SetIgnoreMoveInput(bBlocked)`，防止叠加计数失衡，也不会清除其他系统申请的锁。
  - 当无 Page 且无 Modal 时，通过 `UCommonUIActionRouterBase::SetActiveUIInputConfig` 恢复默认输入配置：`BlockingLayer` 有内容时设为 `ECommonInputMode::Menu` + `EMouseCaptureMode::NoCapture`；否则恢复 `ECommonInputMode::All` + `EMouseCaptureMode::CaptureDuringMouseDown`。
- **内置自动化测试**
  - `UIv3.RootNavigation`（`FUIv3RootNavigationTest`，位于 [UIv3ManagerSubsystem.cpp](file:///E:/_UE_Ref/CppGOWActionGame/Plugins/UIv3/Source/UIv3/Private/UIv3ManagerSubsystem.cpp#L793-L862)）：验证层顺序、初始 `Collapsed` 状态、页面/弹窗叠栈与出栈恢复、清栈行为。

---

## 4. 自定义 UI 控件组件

### 4.1 `UUIv3TextBlock`（继承 `UCommonTextBlock`）

源码：[UIv3TextBlock.h](file:///E:/_UE_Ref/CppGOWActionGame/Plugins/UIv3/Source/UIv3/Public/UIv3TextBlock.h)、[UIv3TextBlock.cpp](file:///E:/_UE_Ref/CppGOWActionGame/Plugins/UIv3/Source/UIv3/Private/UIv3TextBlock.cpp)

- **字号覆盖**：
  - `PCOverrideTextSize` / `SetPCOverrideTextSize(float)`：当 `UUIv3PlatformAdaptionLibrary::IsPCPlatform()` 为 `true` 且值 `> 0` 时，直接使用该绝对字号（优先级高于 `FontSizeOverride`）。
  - `FontSizeOverride` / `SetFontSizeOverride(float)`：按设计稿像素转换为 Slate 字号（`FontSizeOverride * 3.0f * 72.0f / 96.0f`）。
- **颜色覆盖**：
  - `bOverrideColorAndOpacity` + `ColorAndOpacityOverride` / `SetColorAndOpacityOverride(FLinearColor)`：直接作用于底层 `STextBlock`，推荐替代 `RenderOpacity` 以避免多层透明度连乘问题。
- **字距与行高覆盖**：
  - `bOverrideLetterSpacing` + `LetterSpacingOverride` / `SetLetterSpacingOverride(int32)`
  - `bOverrideLineHeightPercentage` + `LineHeightPercentageOverride` / `SetLineHeightPercentageOverride(float)`（在 `SynchronizeProperties()` 中重新应用，防止被 `UCommonTextBlock` 样式覆盖）。

### 4.2 `UUIv3CurveScrollBox`（继承 `UScrollBox`）

源码：[UIv3CurveScrollBox.h](file:///E:/_UE_Ref/CppGOWActionGame/Plugins/UIv3/Source/UIv3/Public/UIv3CurveScrollBox.h)、[UIv3CurveScrollBox.cpp](file:///E:/_UE_Ref/CppGOWActionGame/Plugins/UIv3/Source/UIv3/Private/UIv3CurveScrollBox.cpp)

- **曲线排布**：支持垂直滚动时将子项沿指定轨迹偏移（`EUIv3ScrollCurve::Straight` / `CircularArc` / `Parabola`），通过 `BendRadius`（最小 `1.0f`，默认 `600.0f`）与 `bBendLeft` 控制弯曲程度与方向。
- **命中区域同步**：使用自定义 `SCurveScrollSlot` 在 `OnArrangeChildren` 中对实际子控件应用变换（超过 `MaxTangentAngle = PI / 6` 后沿切线延伸保持单调），使点击命中区域随视觉位置同步移动。
- **鼠标左键拖拽与滚轮状态**：内置 `SCurveScrollBox` 支持超过 Slate 拖拽阈值后由左键接管滚动（保留子按钮点击），并提供 `IsHandlingMouseWheel()` 查询当前 `OnUserScrolled` 是否由鼠标滚轮触发。

### 4.3 `UUIv3OverlayScrollBox`（继承 `UScrollBox`）

源码：[UIv3OverlayScrollBox.h](file:///E:/_UE_Ref/CppGOWActionGame/Plugins/UIv3/Source/UIv3/Public/UIv3OverlayScrollBox.h)、[UIv3OverlayScrollBox.cpp](file:///E:/_UE_Ref/CppGOWActionGame/Plugins/UIv3/Source/UIv3/Private/UIv3OverlayScrollBox.cpp)

- 使用外部 `SScrollBar` 与 `SOverlay` 将滚动条悬浮叠加在内容区右侧（垂直）或底部（水平），避免滚动条出现时挤压内容区或同级布局。
- 显式设置 `HideWhenNotInUse(false)`，避免移动端空闲后滑块自动隐藏仅留底图；并在 `SynchronizeProperties()` 中手动同步 `GetWidgetBarStyle()` 与滚动条槽对齐。

### 4.4 `UUIv3Dropdown`（继承 `UComboBoxString`）

源码：[UIv3Dropdown.h](file:///E:/_UE_Ref/CppGOWActionGame/Plugins/UIv3/Source/UIv3/Public/UIv3Dropdown.h)、[UIv3Dropdown.cpp](file:///E:/_UE_Ref/CppGOWActionGame/Plugins/UIv3/Source/UIv3/Private/UIv3Dropdown.cpp)

- 对原生 `UComboBoxString` 进行轻量扩展，提供 `TextPadding`、`Alignment`（`EUIv3DropdownAlignment::UseCenterText` / `Left` / `Center` / `Right`）与 `bCenterText`。
- 固定最大展示行数为 `4` 行（最小行高 `28.0f`，自动结合字体高度计算），超长文本启用 `Ellipsis` 省略截断。

### 4.5 `UUIv3ScrollDropdown`（继承 `UUserWidget`，`Blueprintable`）

源码：[UIv3ScrollDropdown.h](file:///E:/_UE_Ref/CppGOWActionGame/Plugins/UIv3/Source/UIv3/Public/UIv3ScrollDropdown.h)、[UIv3ScrollDropdown.cpp](file:///E:/_UE_Ref/CppGOWActionGame/Plugins/UIv3/Source/UIv3/Private/UIv3ScrollDropdown.cpp)

纯 Slate 组合的定制下拉选择框，自带默认 UIv3 贴图资源（位于 `/UIv3/Resource/UIv3/Dropdowns/...` 与 `/UIv3/Resource/UIv3/Scrollbar/Track/T_UI3_ScrollBar_Track_A`）：

- **交互特性**：使用 `SMenuAnchor`（`UseCurrentWindow`）挂载无阴影滚动列表（最多同时显示 4 行），内部 `SUIv3DropdownScrollBox` 支持触控、鼠标滚轮以及 **鼠标左键拖拽与惯性滚动**。
- **蓝图接口**：
  - 属性：`Options`、`SelectedIndex`
  - 委托：`OnSelectionChanged(int32 Index, FText Label)`
  - 方法：`SetOptions`、`AddOption`、`ClearOptions`、`SetOptionAtIndex`、`SetSelectedIndex`、`SetSelectedOption`、`GetSelectedOption`、`FindOptionIndex`、`GetOptionCount`、`GetOptionAtIndex`、`IsMenuOpen`
- **视觉定制分类**：`Dropdown|Text`、`Dropdown|Item Text`（含 `ItemFontSize`、`ItemTextClipWidth`）、`Dropdown|Arrow`（常规/悬浮/展开三态及留边）、`Dropdown|Layout`、`Dropdown|Scrollbar`、`Dropdown|Brush`。

---

## 5. 蓝图资产、样式与示例

在 `/UIv3/` 虚拟路径下提供完整的 UIv3 预制控件与示例：

- **通用控件（`/UIv3/BP/`）**
  - **打底背景**：`Backdrop/WBP_UIv3_PageBackdrop`、`Backdrop/WBP_UIv3_ModalBackdrop`
  - **按钮**：
    - `Buttons/CommomButtonBase`
    - `Buttons/WBP_UIv3_Button`：通用带文本按钮（封装冷却防连点 `bEnableClickEventCD`、红点接口 `IUIv3RedDotInterface`、PC 字号覆盖、竖排文字、尺寸覆盖），配合 `_Styles/Buttons/` 下的通用尺寸样式（如 `CBS_UIv3_BTN_100x28`、`84x24`、`148x28`、`Reward`、`Discount` 等）使用。**注意**：运行时禁用请调用其 `SetButtonEnabled(false)`（仅禁用内部 `WBP_UIv3_CommonButton` 以触发 `DisabledTextStyle` 切换，同时避免兄弟节点 `Text` 被 Slate 额外叠加 `DisabledEffect` 变灰），不要对外层或父容器直接调用 `SetIsEnabled(false)`。
    - `Buttons/WB_UIv3_IconButton`：纯图标点击按钮（直接配置 `Normal Base` / `Normal Hovered` / `Normal Pressed` 与可选尺寸覆盖）。**约定**：关闭（`Dialog_Shell` / `Template_Page`）、教程（`Template_Page`）、加减步进（`Plus`/`Minus`）等纯图标功能按钮不再单独制作 `CommonButtonStyle`，统一使用 `WB_UIv3_IconButton`。
  - **页签**：`Tabs/CommonTabListWidgetBase`、`Tabs/WBP_UIv3_Tab`、`Tabs/WBP_UIv3_TabEntry`、`Tabs/WBP_UIv3_TabEntry_HUD`
  - **弹窗与容器**：`Dialog/E_UIv3_DialogSize`、`Dialog/WBP_UIv3_Dialog_Shell`、`Dialog/WBP_UIv3_Dialog_Small`
  - **选择与滑块**：`Selection/WBP_UIv3_Selection`（可切换选中态 + 红点接口）、`Selection/WBP_UIv3_OptionGroup`（基于 `UCommonButtonGroupBase` 的单选组）、`Slider/WBP_UIv3_Slider`
  - **输入与杂项**：`Misc/WBP_UIv3_InputBox`（带搜索态切换与焦点样式）、`Misc/WBP_UIv3_ScrollDropdown`、`Misc/WBP_UIv3_RoundedBoxBackground`
  - **样式与页面模板**：`_Styles/Buttons/`、`_Styles/Tabs/`、`_Styles/Text/`、`_Template/WBP_UIv3_Template_Page` 等
- **示例与测试关卡（`/UIv3/Examples/`）**
  - `Maps/L_UIv3_ManagerExample`：配合 `BP_UIv3_ExampleLauncher` 与 `Examples/UIv3Manager/`（`WBP_UIv3_Example_HUD`、`PageA`、`PageB`、`Modal`、`Modal_Sub`、`Effect`、`Floating`、`Blocking`、`Toast`）演示完整的六层管理流程。
  - `Maps/L_UIv3_Showcase` 与 `Examples/Showcase/`、`HUD/UIv3Common/`：集中展示 Buttons、Dialogs、Inputs、Tabs 等基础控件效果。
- **资源（`/UIv3/Resource/`）**
  - `Font/`：`MiSansRegular`、`MiSansMedium`、`MiSansDemibold`、`MiSansSemibold`
  - `Texture/` 与 `UIv3/`：按钮、页签、弹窗、下拉框、输入框、滑块、滚动条轨道等全套 UIv3 纹理资源。

---

## 6. 项目接入与重定向配置

1. 在项目 `.uproject`（[CppGOWActionGame.uproject](file:///E:/_UE_Ref/CppGOWActionGame/CppGOWActionGame.uproject)）中启用 `CommonUI` 与 `UIv3` 插件。
2. 在 [Config/DefaultEngine.ini](file:///E:/_UE_Ref/CppGOWActionGame/Config/DefaultEngine.ini#L97-L131) 的 `[CoreRedirects]` 中已配置从原 `/Script/t6.*`、`/Script/LDCommonUI.*` 以及 `/Game/...`、`/LDCommonUI/...` 到 `/Script/UIv3.*` 与 `/UIv3/...` 的完整类、枚举、结构体与包路径重定向，确保既有蓝图资产可直接加载。
3. 如业务 C++ 模块需要直接继承或引用插件中的类，请在对应 `.Build.cs` 中添加 `"UIv3"` 依赖；蓝图和 Puerts 脚本可直接通过反射访问已标记 `UIV3_API` / `UCLASS` 的接口与控件。

---

## 7. 待办事项（缺失高频组件与补全项）

### P0 — 框架配套“有壳无肉”高频核心

- [ ] **通用二次确认弹窗（`WBP_UIv3_ConfirmDialog`）**：目前仅有 `WBP_UIv3_Dialog_Shell`（底图 + 关闭按钮 + 空 `NamedSlot_Layout`）与 `WBP_UIv3_Dialog_Small`（外壳 + 未使用变量 `ConfirmController`），需补充标题、正文、单/双按钮（确认/取消）及回调 / 自动 `CloseWidget` 封装。
- [ ] **正式全局 Toast 与 Blocking 等待遮罩**：`UUIv3ManagerSubsystem` 已提供 `ShowToast`（带 `ToastPool` 对象池复用）和 `ShowBlocking`，但 `/UIv3/BP/` 下暂无正式控件，仅 `/UIv3/Examples/UIv3Manager/` 有 `WBP_UIv3_Example_Toast` 与 `WBP_UIv3_Example_Blocking`；需补齐带 `Construct` 状态重置、淡入淡出及自动 `HideToast(Self)` 回收的通用 Toast，以及带旋转动画、提示文案与超时保护的通用 Blocking 遮罩。

### P1 — 高频表单与通用交互组件

- [ ] **数字步进器（Stepper：`[-] 数值 [+]`）**：`Plus`/`Minus` 已拆成 `WB_UIv3_IconButton`，需组合成支持 `Min`/`Max`/`Step`、边界自动禁用的数量步进控件。
- [ ] **开关切换（Toggle Switch）与带文案选择框**：`WBP_UIv3_Selection` 目前仅纯勾选图标，需补充设置页常用的 On/Off 滑动开关及带标题/描述文本的 Checkbox/Radio 封装。
- [ ] **虚拟化列表容器（`CommonListView` / `CommonTileView` 封装）**：当前仅有全量实例化的 `UUIv3OverlayScrollBox` / `UUIv3CurveScrollBox`，需补充大列表（背包/任务/邮件/好友）虚拟化列表容器与基础 Item 模板。
- [ ] **独立通用进度条（ProgressBar）**：当前仅 `WBP_UIv3_Slider` 内嵌滑轨条，需补充独立进度条组件（平滑插值、缓冲条、数值/百分比文本）。

### P2 — 游戏业务高频功能组件

- [ ] **通用物品/奖励格子（Item Slot）**：支持图标、品质框、数量角标、选中态、已领取/锁定遮罩、红点（接入 `IUIv3RedDotInterface`）。
- [ ] **通用悬浮提示（Tooltip）**：悬停/点击信息气泡，支持视口边缘防裁切定位。
- [ ] **独立红点角标（`WBP_UIv3_RedDot`）**：目前各控件各自用纯色 `Image`（`I_RedDot`）仅支持亮/灭，需补充数字角标（`9`/`99+`）与 `New` 标记封装。
- [ ] **底部按键提示栏（`CommonBoundActionBar` / Key Prompt）**：动作游戏键鼠/手柄提示与输入图标表封装（`WBP_UIv3_TabEntry` 编译日志亦提示可选绑定 `InputActionWidget`）。
- [ ] **页面顶栏资源栏 / 数值滚动（Resource Bar / Numeric Text）**：货币/体力展示与跳转 `+` 号（可结合 `WBP_UIv3_Template_Page` 预留右侧插槽）。

### 现有组件小补全

- [ ] **`WBP_UIv3_InputBox`**：补充一键清空按钮（`×`）、字数上限计数与密文模式。
- [ ] **`WBP_UIv3_Slider`**：补充右侧当前数值文本显示。

