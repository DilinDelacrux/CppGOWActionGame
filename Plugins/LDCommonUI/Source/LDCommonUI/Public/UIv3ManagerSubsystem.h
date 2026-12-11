#pragma once

#include "Blueprint/UserWidget.h"
#include "Blueprint/UserWidgetPool.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "UIv3ManagerSubsystem.generated.h"

class UCommonActivatableWidget;
class UCommonActivatableWidgetStack;
class UOverlay;

/**
 * UIv3 的原生根控件，只负责提供容器，不负责业务导航。
 *
 * 由 UUIv3ManagerSubsystem 创建并挂到对应本地玩家的视口，无需制作根控件蓝图。
 * 布局从底到顶为：
 * RootOverlay -> HUDLayer、PageBackdropLayer、Pages、EffectLayer、FloatingLayer、ModalLayer（内含 ModalBackdropLayer、Modals）、ToastLayer。
 * - HUDLayer：游玩 HUD 及允许边移动边操作的局部面板；与 Pages 互斥显示。
 * - PageBackdropLayer / ModalBackdropLayer：分别垫在 Pages 与 Modals 下方的通用半透明黑底与背景模糊打底，仅在对应栈非空时显示。
 * - Pages / Modals：CommonUI 栈（过渡时长均为 0），支持压栈叠加与出栈恢复。
 * - EffectLayer：全屏视觉特效（同时仅支持 1 个，HitTestInvisible，不锁移动）。
 * - FloatingLayer：跨 HUD/Page 常驻的可交互悬浮窗（同时仅支持 1 个，如视频通话，SelfHitTestInvisible，不锁移动，只被 Modal 阻断）。
 * - ToastLayer：全局弹字/断网警告（位于 Modal 之上，HitTestInvisible，不锁移动，内部由 ToastPool 复用实例）。
 *
 * 外部应调用管理器接口，不要直接向这些容器加控件、清栈或移除根控件，
 * 否则导航历史、背景命中测试和移动锁可能无法同步。
 */
UCLASS(NotBlueprintable, Transient)
class UUIv3RootWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UUIv3RootWidget(const FObjectInitializer& ObjectInitializer);

	/** UUserWidget 初始化成功后创建原生层级；不能依赖蓝图 Designer 提供这些容器。 */
	virtual bool Initialize() override;

	/** 释放 Slate 资源时一并重置 ToastPool，避免循环引用泄漏。 */
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

private:
	// 允许管理器操作内部层级，但不向蓝图或业务调用方开放容器。
	friend class UUIv3ManagerSubsystem;

	/** 创建并铺满各层；仅在 Initialize 成功路径调用，不用于运行中重建。 */
	void BuildLayers();

	/** 承载唯一的游玩 HUD（及边移动边操作的局部面板）：有全屏页面时折叠；有弹窗时不可点击。 */
	UPROPERTY(Transient)
	TObjectPtr<UOverlay> HUDLayer;

	/** 页面栈通用打底层（位于 Pages 下方）：Pages 非空时 HitTestInvisible 显示黑底模糊，否则折叠以跳过 Blur 开销。 */
	UPROPERTY(Transient)
	TObjectPtr<UOverlay> PageBackdropLayer;

	/** 全屏视觉特效容器（至多 1 个）：位于 Pages 之上、FloatingLayer 之下；有内容时 HitTestInvisible，否则折叠。 */
	UPROPERTY(Transient)
	TObjectPtr<UOverlay> EffectLayer;

	/** 常驻可交互悬浮层（至多 1 个，如视频通话浮窗）：跨 HUD/Page 保持显示；有弹窗时转为 HitTestInvisible 被阻断。 */
	UPROPERTY(Transient)
	TObjectPtr<UOverlay> FloatingLayer;

	/** 弹窗外层容器：无弹窗时折叠，有弹窗时可命中，防止点击穿透到下层。 */
	UPROPERTY(Transient)
	TObjectPtr<UOverlay> ModalLayer;

	/** 弹窗通用打底层（位于 ModalLayer 内部、Modals 下方）：有任意弹窗时显示，叠栈多个弹窗仍只保留 1 层打底。 */
	UPROPERTY(Transient)
	TObjectPtr<UOverlay> ModalBackdropLayer;

	/** 全局阻断等待层（至多 1 个，如转圈等待遮罩）：位于 ModalLayer 之上、ToastLayer 之下；有内容时 Visible 拦截全部点击并锁移动。 */
	UPROPERTY(Transient)
	TObjectPtr<UOverlay> BlockingLayer;

	/** 全局弹字/系统警告容器：位于 BlockingLayer 之上；有子项时 HitTestInvisible，无子项时折叠。 */
	UPROPERTY(Transient)
	TObjectPtr<UOverlay> ToastLayer;

	/** Toast 控件对象池：隐藏时归还并释放 Slate，下次 ShowToast 时复用实例并重新触发 Construct。 */
	UPROPERTY(Transient)
	FUserWidgetPool ToastPool;

	/** 全屏页历史栈；Push 保留历史，Replace 清空历史；无活动页时折叠。 */
	UPROPERTY(Transient)
	TObjectPtr<UCommonActivatableWidgetStack> Pages;

	/** 模态弹窗历史栈；支持在现有弹窗上继续叠加新弹窗，关闭顶层后恢复下层弹窗。 */
	UPROPERTY(Transient)
	TObjectPtr<UCommonActivatableWidgetStack> Modals;
};

/**
 * 每个 ULocalPlayer 一份的游戏内 UI 管理器，统一管理 HUD / Pages / Effect / Floating / Modal / Toast 六层。
 *
 * 生命周期：
 * - Subsystem 随本地玩家建立，只注册清理回调，不自动显示 UI。
 * - 游戏世界、本地 PlayerController 和玩家视口就绪后，入口显式调用 StartGameplayUI。
 * - 同地图登出/回登录需要业务主动调用 StopGameplayUI；控制器更换、活动世界开始销毁、
 *   Subsystem 销毁时也会清理。新世界的入口仍需显式重新启动。
 * - 蓝图建议从本地 PlayerController 获取此 LocalPlayerSubsystem；关卡蓝图自身不是
 *   本地玩家，直接用缺少玩家上下文的获取节点可能返回空。
 *
 * 导航与层级约定：
 * - HUD 是 UUserWidget；可边移动边操作的局部面板（如点击其他玩家弹出的信息窗口）应放在 HUD 层内而非 Modal/Pages。
 * - Pages / Modal 必须是 UCommonActivatableWidget，关闭 Auto Activate。
 * - HUD 打开独立页面用 ReplacePage；页面打开需要返回的子页面用 PushPage。
 * - Modal 永远显示在 HUD/Pages/Effect/Floating 之上，支持在已有弹窗上叠加新弹窗（如支付时弹出权限请求）。
 * - Effect 与 Floating 各自同时只支持 1 个实例（新类替换旧类，同类直接返回），无需业务缓存指针，直接调用 HideEffect() / HideFloating() 关闭。
 * - Toast 使用对象池复用实例，允许连续叠加多条；控件状态需在 Construct 时重置。
 * - 页面和弹窗关闭统一走 CloseWidget(Self)，不直接 RemoveFromParent，也不把 OnDeactivated 当作关闭。
 *
 * 输入边界：仅 Pages 或 Modal 有活动内容时申请一份移动输入锁，全部关闭后归还；
 * Effect / Floating / Toast 均不申请移动锁。
 * 本类不设置鼠标光标、InputMode、视角输入，也不统一处理 Esc/后退或保证焦点恢复。
 *
 * 职责边界：不负责登录/选角/加载屏、HUD 内部菜单逻辑或业务数据。
 * 不复用旧 TsHUD 路由；不要让旧路由或 TsUIv3FullscreenPages 同时管理同一套 V3 页面。
 * 所有接口按游戏线程调用；内部重入保护不是线程锁，也不会缓存/排队被拒绝的请求。
 * 维护导航行为时可运行原生测试 T6.UI.V3.RootNavigation，并在 PIE 验收真实输入与移动锁。
 */
UCLASS(BlueprintType)
class LDCOMMONUI_API UUIv3ManagerSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	/** 注册世界销毁监听；此时不创建根控件或 HUD。 */
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** 移除世界监听，并通过 StopGameplayUI 清理界面、栈事件绑定及本管理器的移动锁。 */
	virtual void Deinitialize() override;

	/** 本地玩家换到不同控制器时停止旧 UI；不会为新控制器自动重启。 */
	virtual void PlayerControllerChanged(APlayerController* NewPlayerController) override;

	/**
	 * 创建一个原生根控件和指定 HUD，并把根控件挂到本地玩家视口。
	 * HUD 已由根控件承载，调用方不要再对返回值 AddToViewport / AddToPlayerScreen。
	 *
	 * 同世界、同控制器、同 HUD 类重复调用返回原 HUD，不重复创建。
	 * 同世界和控制器下传入不同 HUD 类会被拒绝，需先 StopGameplayUI 再切换 HUD。
	 * 若已存在的 UI 属于另一世界/控制器，则先清理旧 UI，再尝试创建。
	 *
	 * @param HUDClass 具体可实例化的 UUserWidget 类；不可为空、抽象、废弃或被新版本替换。
	 * @return 成功时为 HUD 实例；玩家/世界/视口未就绪、创建/挂载失败或操作重入时返回空。
	 */
	UFUNCTION(BlueprintCallable, Category = "UIv3", meta = (DeterminesOutputType = "HUDClass"))
	UUserWidget* StartGameplayUI(TSubclassOf<UUserWidget> HUDClass);

	/**
	 * 停止当前 UI：先解绑栈回调，再清空全部层级与 Toast 对象池、归还移动锁、移除根控件并释放引用。
	 * 允许停止后重新 Start；未启动时重复调用无副作用。内部变更期间的重入调用会直接忽略。
	 */
	UFUNCTION(BlueprintCallable, Category = "UIv3")
	void StopGameplayUI();

	/**
	 * 打开一个全屏页并清空原页面历史；关闭该页后回到 HUD。
	 * 当前已是同类活动页且栈中只有这一页时直接返回原实例，但仍会透传本次 OpenParam；若仍有历史则仍执行替换。
	 * @param OpenParam 可选启动参数（如目标子页签 ID）；若页面实现了 UIv3OpenParamInterface，会在 Construct/OnActivated 前收到 SetOpenParam 回调。
	 * @return 活动页实例；未启动、有弹窗、类不可用或操作重入时返回空。
	 */
	UFUNCTION(BlueprintCallable, Category = "UIv3", meta = (DeterminesOutputType = "PageClass"))
	UCommonActivatableWidget* ReplacePage(TSubclassOf<UCommonActivatableWidget> PageClass, const FString& OpenParam = TEXT(""));

	/**
	 * 将全屏页压到当前页面上方，保留下层实例；关闭顶页后由 CommonUI 恢复上一页。
	 * 当前顶页已是同类时直接返回它（仍透传 OpenParam），不再重复压栈；同类页面不保证在整栈中全局唯一。
	 * @param OpenParam 可选启动参数；若页面实现了 UIv3OpenParamInterface，会在 Construct/OnActivated 前收到 SetOpenParam 回调。
	 * @return 活动页实例；拒绝条件与 ReplacePage 相同。
	 */
	UFUNCTION(BlueprintCallable, Category = "UIv3", meta = (DeterminesOutputType = "PageClass"))
	UCommonActivatableWidget* PushPage(TSubclassOf<UCommonActivatableWidget> PageClass, const FString& OpenParam = TEXT(""));

	/**
	 * 在当前最上方显示一个模态弹窗（位于 HUD/Pages/Effect/Floating 之上），不清空页面历史。
	 * 支持在已有弹窗上继续叠加新的不同类弹窗（如支付弹窗上弹出权限请求）；
	 * 若当前栈顶已是同类弹窗则直接返回原实例，不重复压栈（仍透传 OpenParam）。
	 * @param OpenParam 可选启动参数；若弹窗实现了 UIv3OpenParamInterface，会在 Construct/OnActivated 前收到 SetOpenParam 回调。
	 * @return 弹窗实例；未启动、类不可用或操作重入时返回空。ModalClass 的继承/激活约定与页面相同。
	 */
	UFUNCTION(BlueprintCallable, Category = "UIv3", meta = (DeterminesOutputType = "ModalClass"))
	UCommonActivatableWidget* ShowModal(TSubclassOf<UCommonActivatableWidget> ModalClass, const FString& OpenParam = TEXT(""));

	/**
	 * 在 EffectLayer（Pages 之上、Floating/Modal 之下）显示全屏视觉特效控件。
	 * EffectLayer 同时只保留 1 个特效：已是同类时直接返回原实例，传入不同类时先清掉旧特效再挂载新特效。
	 * HitTestInvisible，不抢焦点、不拦截点击、不锁移动，无需外部缓存指针。
	 */
	UFUNCTION(BlueprintCallable, Category = "UIv3", meta = (DeterminesOutputType = "EffectClass"))
	UUserWidget* ShowEffect(TSubclassOf<UUserWidget> EffectClass);

	/** 关闭当前 EffectLayer 上的唯一特效控件；无参即可直接关闭。@return 原本存在并已关闭返回 true。 */
	UFUNCTION(BlueprintCallable, Category = "UIv3")
	bool HideEffect();

	/** 返回当前 EffectLayer 上的活动特效控件；未启动或无特效时为空。 */
	UFUNCTION(BlueprintPure, Category = "UIv3")
	UUserWidget* GetActiveEffect() const;

	/**
	 * 在 FloatingLayer（Pages 之上、Modal 之下）显示跨 HUD/Page 常驻的可交互悬浮窗（如视频通话浮窗）。
	 * FloatingLayer 同时只保留 1 个悬浮窗：已是同类时直接返回原实例，传入不同类时先清掉旧悬浮窗再挂载新悬浮窗。
	 * 自身可交互但不锁移动，切换 Page 时不会隐藏，仅在有 Modal 弹出时被阻断点击。
	 */
	UFUNCTION(BlueprintCallable, Category = "UIv3", meta = (DeterminesOutputType = "FloatingClass"))
	UUserWidget* ShowFloating(TSubclassOf<UUserWidget> FloatingClass);

	/** 关闭当前 FloatingLayer 上的唯一悬浮窗；无参即可在悬浮窗内部或任意外部模块直接调用。@return 原本存在并已关闭返回 true。 */
	UFUNCTION(BlueprintCallable, Category = "UIv3")
	bool HideFloating();

	/** 返回当前 FloatingLayer 上的活动悬浮窗；未启动或无悬浮窗时为空。 */
	UFUNCTION(BlueprintPure, Category = "UIv3")
	UUserWidget* GetActiveFloating() const;

	/**
	 * 在 BlockingLayer（Modal 之上、Toast 之下）显示全局阻断等待遮罩（如联网转圈）。
	 * 同时只保留 1 个实例：同类直接返回原实例，不同类先清旧控件再挂载；显示期间拦截点击并锁移动。
	 */
	UFUNCTION(BlueprintCallable, Category = "UIv3", meta = (DeterminesOutputType = "BlockingClass"))
	UUserWidget* ShowBlocking(TSubclassOf<UUserWidget> BlockingClass);

	/** 关闭当前 BlockingLayer 上的等待遮罩。@return 原本存在并已关闭返回 true。 */
	UFUNCTION(BlueprintCallable, Category = "UIv3")
	bool HideBlocking();

	/** 返回当前 BlockingLayer 上的活动遮罩控件；未启动或无遮罩时为空。 */
	UFUNCTION(BlueprintPure, Category = "UIv3")
	UUserWidget* GetActiveBlocking() const;

	/**
	 * 按原因隐藏或恢复 HUDLayer（用于无 Page 但需要隐藏 HUD 的场景，如 MV、土地编辑、GM 隐藏）。
	 * 多个模块各自传不同 Reason，只有所有原因都取消且无 Page 时才恢复显示，避免互相覆盖。
	 */
	UFUNCTION(BlueprintCallable, Category = "UIv3")
	void SetHUDHidden(FName Reason, bool bHidden);

	/** 是否存在外部隐藏 HUD 的原因（不含因打开 Page 引起的自动折叠）。 */
	UFUNCTION(BlueprintPure, Category = "UIv3")
	bool IsHUDHidden() const;

	/**
	 * 在 ToastLayer（位于 BlockingLayer 之上）挂载全局弹字或系统警告（如断网提示）。
	 * 从 ToastPool 复用/创建实例并支持叠加多个；HitTestInvisible，不抢焦点、不拦截点击、不锁移动。
	 * 复用出池时会重新触发 Event Construct，控件内需在 Construct 时重置状态或倒计时。
	 */
	UFUNCTION(BlueprintCallable, Category = "UIv3", meta = (DeterminesOutputType = "ToastClass"))
	UUserWidget* ShowToast(TSubclassOf<UUserWidget> ToastClass);

	/** 移除指定的 Toast 控件并归还 ToastPool 复用。 */
	UFUNCTION(BlueprintCallable, Category = "UIv3")
	bool HideToast(UUserWidget* ToastWidget);

	/** 按类移除 ToastLayer 上所有匹配的弹字控件并归还 ToastPool。 */
	UFUNCTION(BlueprintCallable, Category = "UIv3")
	bool HideToastByClass(TSubclassOf<UUserWidget> ToastClass);

	/** 清空 ToastLayer 上的所有弹字/警告控件并全部归还 ToastPool。 */
	UFUNCTION(BlueprintCallable, Category = "UIv3")
	void ClearToasts();

	/**
	 * 关闭指定的当前顶层内容；有弹窗时只接受栈顶弹窗（关闭后恢复下层弹窗或背景），没有弹窗时只接受活动页。
	 * 通过 DeactivateWidget 让 CommonUI 完成出栈/恢复，不直接销毁控件。
	 * 页面模板的关闭事件应由外层 CommonActivatableWidget 调用 CloseWidget(Self)，
	 * 不能把模板子控件、HUD、被覆盖的历史页或另一管理器的控件传进来。
	 *
	 * 返回上级 vs 关闭全部：
	 * - PushPage 打开的页保留历史，调用 CloseWidget(Self) 会出栈并返回上一页。
	 * - ReplacePage 打开的页已清掉历史，调用 CloseWidget(Self) 会直接回到 HUD。
	 * - 本接口只关闭当前顶层；若需从多层页面/弹窗栈直接回到 HUD，请调用 ExitToHUD()。
	 *
	 * 失败条件（返回 false）：
	 * 1. 管理器未启动（RootWidget 为空）；2. 同步重入中（bMutatingUI 为 true）；
	 * 3. Widget 无效；4. 有弹窗时传入了页面/下层弹窗，或传入的不是当前栈顶实例；5. Widget 未处于激活状态。
	 *
	 * @return 已对匹配且激活的顶层实例发出关闭操作时返回 true，否则返回 false。
	 */
	UFUNCTION(BlueprintCallable, Category = "UIv3")
	bool CloseWidget(UCommonActivatableWidget* Widget);

	/**
	 * 返回页面栈顶层内容（若有弹窗则优先关闭栈顶弹窗，否则关闭顶层页面）。
	 * 适合统一返回按钮、Esc 或 Android 返回键调用，无需业务侧自己区分当前在 Modal 还是 Page。
	 * @return 成功对当前顶层实例发出关闭操作时返回 true，无活动页面/弹窗或拒绝重入时返回 false。
	 */
	UFUNCTION(BlueprintCallable, Category = "UIv3")
	bool Back();

	/**
	 * 一键返回主界面：清空当前所有弹窗和全屏页面栈，恢复 HUD 显示并归还移动锁。
	 * 与 StopGameplayUI 的区别：不会销毁根控件与 HUD，且会保留常驻的 Floating（如视频通话）、Effect 和 Toast。
	 */
	UFUNCTION(BlueprintCallable, Category = "UIv3")
	void ExitToHUD();

	/** 是否已通过 StartGameplayUI 成功启动游戏内 UI。 */
	UFUNCTION(BlueprintPure, Category = "UIv3")
	bool IsGameplayUIStarted() const;

	/** 返回当前正在承载的游玩 HUD 实例；未启动时为空。跨模块向 HUD 挂载局部面板时可直接通过此接口获取。 */
	UFUNCTION(BlueprintPure, Category = "UIv3")
	UUserWidget* GetGameplayHUD() const;

	/** 返回页面栈的活动页；未启动/无页时为空。弹窗存在时仍可返回其下方的页面。 */
	UFUNCTION(BlueprintPure, Category = "UIv3")
	UCommonActivatableWidget* GetActivePage() const;

	/** 返回当前栈顶活动弹窗；未启动/无弹窗时为空。不要跨 Stop/切图长期缓存返回的控件。 */
	UFUNCTION(BlueprintPure, Category = "UIv3")
	UCommonActivatableWidget* GetActiveModal() const;

	/** 当前是否存在活动全屏页。 */
	UFUNCTION(BlueprintPure, Category = "UIv3")
	bool HasActivePage() const;

	/** 当前是否存在活动模态弹窗。 */
	UFUNCTION(BlueprintPure, Category = "UIv3")
	bool HasActiveModal() const;

	/** 当前 EffectLayer 上是否存在活动特效控件。 */
	UFUNCTION(BlueprintPure, Category = "UIv3")
	bool HasActiveEffect() const;

	/** 当前 FloatingLayer 上是否存在活动悬浮窗（如视频通话浮窗）。 */
	UFUNCTION(BlueprintPure, Category = "UIv3")
	bool HasActiveFloating() const;

	/** 当前 BlockingLayer 上是否存在活动等待遮罩。 */
	UFUNCTION(BlueprintPure, Category = "UIv3")
	bool HasActiveBlocking() const;

	/** 返回页面栈中当前页面数量（含被下层覆盖的历史页）；可用于判断顶栏应显示“返回上一页”还是“关闭回主页”。 */
	UFUNCTION(BlueprintPure, Category = "UIv3")
	int32 GetPageCount() const;

	/** 返回弹窗栈中当前弹窗数量（含被下层覆盖的历史弹窗）。 */
	UFUNCTION(BlueprintPure, Category = "UIv3")
	int32 GetModalCount() const;

private:
	/** Replace/Push 的共同入口：集中校验、同类顶页复用、可选清栈、入栈并注入 OpenParam 和层状态同步。 */
	UCommonActivatableWidget* OpenPage(TSubclassOf<UCommonActivatableWidget> PageClass, bool bReplace, const FString& OpenParam);

	/** Overlay 辅助层的统一挂载、单实例查询、移除、按类关闭与清空实现。 */
	UUserWidget* AddOverlayWidget(UOverlay* Layer, TSubclassOf<UUserWidget> WidgetClass, bool bSingleInstance, bool bUseToastPool);
	UUserWidget* GetSingleOverlayWidget(const UOverlay* Layer) const;
	bool RemoveOverlayWidget(UOverlay* Layer, UUserWidget* Widget, bool bUseToastPool);
	bool RemoveOverlayWidgetsByClass(UOverlay* Layer, TSubclassOf<UUserWidget> WidgetClass, bool bUseToastPool);
	bool ClearOverlayLayer(UOverlay* Layer, bool bUseToastPool);

	/** 世界开始销毁时，仅清理 ActiveWorld 对应的 UI，避免其他世界的回调误停本玩家界面。 */
	void HandleWorldTearDown(UWorld* World);

	/** 两个栈共用的显示项变化回调；参数不作关闭判断，只在非内部变更时重新汇总各层状态。 */
	void HandleDisplayedWidgetChanged(UCommonActivatableWidget* Widget);

	/** 根据各层活动内容设置 HUD/Pages/Effect/Floating/Modal/Toast 显隐、命中测试和移动锁；要求 RootWidget 已建立。 */
	void RefreshLayers();

	/**
	 * 仅在所需状态变化时对 ActiveController 调用一次 SetIgnoreMoveInput。
	 * 该接口按次数叠加锁，因此不能每次刷新重复加锁，也不能用 ResetIgnoreMoveInput 清除别人的锁。
	 */
	void SetMoveInputBlocked(bool bBlocked);

	/** 本次启动持有的原生根控件；强引用防止被 GC，Transient 表示不保存到资产/存档。 */
	UPROPERTY(Transient)
	TObjectPtr<UUIv3RootWidget> RootWidget;

	/** 根控件 HUDLayer 内唯一的 HUD；用于重复启动时检查类与返回原实例，停止时清空。 */
	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> GameplayHUD;

	/** 本次启动时的控制器；使用弱引用，不因 UI 管理器额外延长控制器生命周期。移动锁也归它。 */
	TWeakObjectPtr<APlayerController> ActiveController;

	/** 本次启动绑定的世界；用于重复启动校验和筛选世界销毁回调，不以强引用阻止旧世界回收。 */
	TWeakObjectPtr<UWorld> ActiveWorld;

	/** 外部显式隐藏 HUD 的原因集合；非空时折叠 HUDLayer，StopGameplayUI 时清空。 */
	TSet<FName> HUDHideReasons;

	/** 仅记录本管理器是否已经申请一份移动锁，不表示控制器是否还被其他系统锁定。 */
	bool bMoveInputBlocked = false;

	/**
	 * TGuardValue 管理的同步重入标记：Construct/激活/停用和栈回调可能在导航过程中立即触发。
	 * 变更中拒绝再次导航；栈回调暂不刷新，由外层操作在完成变更后统一 RefreshLayers。
	 * 此标记不支持多线程互斥，也没有延迟执行队列。
	 */
	bool bMutatingUI = false;
};
