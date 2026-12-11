#include "UIv3ManagerSubsystem.h"
#include "UIv3Interface.h"

#include "Blueprint/GameViewportSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "CommonActivatableWidget.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Input/CommonUIActionRouterBase.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

DEFINE_LOG_CATEGORY_STATIC(LogUIv3, Log, All);

namespace
{
constexpr const TCHAR* PageBackdropClassPath = TEXT("/LDCommonUI/BP/Backdrop/WBP_UIv3_PageBackdrop.WBP_UIv3_PageBackdrop_C");
constexpr const TCHAR* ModalBackdropClassPath = TEXT("/LDCommonUI/BP/Backdrop/WBP_UIv3_ModalBackdrop.WBP_UIv3_ModalBackdrop_C");

FString DescribeClass(const UClass* WidgetClass)
{
	return WidgetClass ? WidgetClass->GetName() : TEXT("None");
}

FString DescribeObject(const UObject* Object)
{
	return IsValid(Object) ? Object->GetName() : TEXT("None");
}

void LogUIv3Event(const UObject* Context, const FString& Message)
{
	const FDateTime Now = FDateTime::Now();
	UE_LOG(LogUIv3, Log, TEXT("[%02d-%02d-%02d-%04d][UI.Manager][%s]"),
		Now.GetHour(),
		Now.GetMinute(),
		Now.GetSecond(),
		Now.GetMillisecond(),
		*Message);
}

// 根容器各层统一铺满视口，子控件再通过自身的 Anchor/Alignment 决定具体位置与大小。
void AddFillChild(UOverlay& Overlay, UWidget& Widget)
{
	UOverlaySlot* Slot = Overlay.AddChildToOverlay(&Widget);
	Slot->SetHorizontalAlignment(HAlign_Fill);
	Slot->SetVerticalAlignment(VAlign_Fill);
}

// 过滤空类、抽象类、废弃类以及蓝图热重载/重编译产生的过期骨架类（CLASS_NewerVersionExists）。
bool IsUsableWidgetClass(const UClass* WidgetClass)
{
	return IsValid(WidgetClass) && !WidgetClass->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated | CLASS_NewerVersionExists);
}

// 空的 Overlay 统一折叠，避免无内容时仍参与布局遍历。
void SetOverlayVisibility(UOverlay* Layer, ESlateVisibility ActiveVisibility)
{
	Layer->SetVisibility(Layer->GetChildrenCount() > 0 ? ActiveVisibility : ESlateVisibility::Collapsed);
}

// 挂载通用打底控件（加载失败或类不可用时静默跳过，保证不影响主流程及无资产单元测试）。
void AddOptionalBackdrop(UOverlay& BackdropLayer, APlayerController* Controller, const TCHAR* AssetClassPath)
{
	if (UClass* BackdropClass = LoadClass<UUserWidget>(nullptr, AssetClassPath))
	{
		if (IsUsableWidgetClass(BackdropClass))
		{
			if (UUserWidget* Backdrop = CreateWidget<UUserWidget>(Controller, BackdropClass))
			{
				AddFillChild(BackdropLayer, *Backdrop);
			}
		}
	}
}

// 若页面/弹窗实现了 UIv3OpenParamInterface，在 Construct/OnActivated 前或栈顶复用时注入打开参数；不关心具体业务参数语义。
void ApplyOpenParam(UCommonActivatableWidget* Widget, const FString& OpenParam)
{
	if (Widget && Widget->GetClass()->ImplementsInterface(UUIv3OpenParamInterface::StaticClass()))
	{
		IUIv3OpenParamInterface::Execute_SetOpenParam(Widget, OpenParam);
	}
}
}

UUIv3RootWidget::UUIv3RootWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, ToastPool(*this)
{
}

bool UUIv3RootWidget::Initialize()
{
	if (!Super::Initialize())
	{
		return false;
	}
	BuildLayers();
	return true;
}

void UUIv3RootWidget::ReleaseSlateResources(bool bReleaseChildren)
{
	// 必须在释放 Slate 时重置对象池，断开 CachedSlateByWidgetObject 与 UUserWidget 的循环引用。
	ToastPool.ResetPool();
	Super::ReleaseSlateResources(bReleaseChildren);
}

void UUIv3RootWidget::BuildLayers()
{
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("RootOverlay"));
	WidgetTree->RootWidget = Root;
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	HUDLayer = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("HUDLayer"));
	PageBackdropLayer = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("PageBackdropLayer"));
	Pages = WidgetTree->ConstructWidget<UCommonActivatableWidgetStack>(UCommonActivatableWidgetStack::StaticClass(), TEXT("Pages"));
	EffectLayer = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("EffectLayer"));
	FloatingLayer = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("FloatingLayer"));
	// Modals 外再套一层 ModalLayer：有弹窗时设为 Visible 拦截空白处点击穿透，无弹窗时直接折叠。
	ModalLayer = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("ModalLayer"));
	ModalBackdropLayer = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("ModalBackdropLayer"));
	Modals = WidgetTree->ConstructWidget<UCommonActivatableWidgetStack>(UCommonActivatableWidgetStack::StaticClass(), TEXT("Modals"));
	BlockingLayer = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("BlockingLayer"));
	ToastLayer = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("ToastLayer"));

	HUDLayer->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	PageBackdropLayer->SetVisibility(ESlateVisibility::Collapsed);
	EffectLayer->SetVisibility(ESlateVisibility::Collapsed);
	FloatingLayer->SetVisibility(ESlateVisibility::Collapsed);
	ModalLayer->SetVisibility(ESlateVisibility::Collapsed);
	ModalBackdropLayer->SetVisibility(ESlateVisibility::Collapsed);
	BlockingLayer->SetVisibility(ESlateVisibility::Collapsed);
	ToastLayer->SetVisibility(ESlateVisibility::Collapsed);
	// 当前版本不启用 CommonUI 栈默认过渡动画，确保立即切换与层显隐同步。
	Pages->SetTransitionDuration(0.0f);
	Modals->SetTransitionDuration(0.0f);

	// 严格按 Z-Order 从底到顶挂载：HUD < PageBackdrop < Pages < Effect < Floating < Modal(ModalBackdrop < Modals) < Blocking < Toast。
	AddFillChild(*Root, *HUDLayer);
	AddFillChild(*Root, *PageBackdropLayer);
	AddFillChild(*Root, *Pages);
	AddFillChild(*Root, *EffectLayer);
	AddFillChild(*Root, *FloatingLayer);
	AddFillChild(*Root, *ModalLayer);
	AddFillChild(*ModalLayer, *ModalBackdropLayer);
	AddFillChild(*ModalLayer, *Modals);
	AddFillChild(*Root, *BlockingLayer);
	AddFillChild(*Root, *ToastLayer);
}

void UUIv3ManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	FWorldDelegates::OnWorldBeginTearDown.AddUObject(this, &ThisClass::HandleWorldTearDown);
}

void UUIv3ManagerSubsystem::Deinitialize()
{
	FWorldDelegates::OnWorldBeginTearDown.RemoveAll(this);
	StopGameplayUI();
	Super::Deinitialize();
}

void UUIv3ManagerSubsystem::PlayerControllerChanged(APlayerController* NewPlayerController)
{
	// 控制器切换（如无缝切图/更换控制权）时先清理旧控制器的 UI 与移动锁，由新入口决定是否重新 Start。
	if (RootWidget && ActiveController.Get() != NewPlayerController)
	{
		LogUIv3Event(this, FString::Printf(TEXT("PlayerControllerChanged: Old=%s New=%s -> StopGameplayUI"),
			*DescribeObject(ActiveController.Get()), *DescribeObject(NewPlayerController)));
		StopGameplayUI();
	}
	Super::PlayerControllerChanged(NewPlayerController);
}

UUserWidget* UUIv3ManagerSubsystem::StartGameplayUI(TSubclassOf<UUserWidget> HUDClass)
{
	if (bMutatingUI || !IsUsableWidgetClass(HUDClass.Get()))
	{
		LogUIv3Event(this, FString::Printf(TEXT("StartGameplayUI Rejected: Mutating=%d HUDClass=%s"),
			bMutatingUI ? 1 : 0, *DescribeClass(HUDClass.Get())));
		return nullptr;
	}
	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	UWorld* World = LocalPlayer ? LocalPlayer->GetWorld() : nullptr;
	APlayerController* Controller = World ? LocalPlayer->GetPlayerController(World) : nullptr;
	UGameViewportSubsystem* Viewport = UGameViewportSubsystem::Get();
	if (!IsValid(Controller) || !Controller->IsLocalPlayerController() || !Viewport ||
		!World->IsGameWorld() || World->bIsTearingDown)
	{
		LogUIv3Event(this, FString::Printf(TEXT("StartGameplayUI Rejected: InvalidContext Controller=%s World=%s Viewport=%d"),
			*DescribeObject(Controller), *DescribeObject(World), Viewport ? 1 : 0));
		return nullptr;
	}
	if (RootWidget)
	{
		// 同世界、同控制器下仅允许存在一个 HUD；同类型幂等返回，不同类型需先 StopGameplayUI。
		if (ActiveWorld.Get() == World && ActiveController.Get() == Controller)
		{
			const bool bSameClass = GameplayHUD && GameplayHUD->GetClass() == HUDClass.Get();
			LogUIv3Event(this, FString::Printf(TEXT("StartGameplayUI %s: ExistingHUD=%s RequestedClass=%s"),
				bSameClass ? TEXT("Reused") : TEXT("Rejected(DifferentHUD)"),
				*DescribeObject(GameplayHUD.Get()), *DescribeClass(HUDClass.Get())));
			return bSameClass ? GameplayHUD.Get() : nullptr;
		}
		// 残留着旧世界或旧控制器的根控件时先彻底清理再重建。
		StopGameplayUI();
	}

	// 阻止 Construct / AddWidgetForPlayer 期间的蓝图回调重入本管理器。
	TGuardValue<bool> Guard(bMutatingUI, true);
	UUIv3RootWidget* NewRoot = CreateWidget<UUIv3RootWidget>(Controller);
	UUserWidget* NewHUD = CreateWidget<UUserWidget>(Controller, HUDClass);
	if (!NewRoot || !NewHUD)
	{
		LogUIv3Event(this, FString::Printf(TEXT("StartGameplayUI Failed: CreateWidget failed HUDClass=%s"), *DescribeClass(HUDClass.Get())));
		return nullptr;
	}
	NewRoot->ToastPool.SetDefaultPlayerController(Controller);
	AddFillChild(*NewRoot->HUDLayer, *NewHUD);
	AddOptionalBackdrop(*NewRoot->PageBackdropLayer, Controller, PageBackdropClassPath);
	AddOptionalBackdrop(*NewRoot->ModalBackdropLayer, Controller, ModalBackdropClassPath);
	// 使用 AddWidget 而非 AddWidgetForPlayer，避免挂在 SCanvas 下方被 ViewportOverlayWidget 中的虚拟摇杆（SVirtualJoystick）遮挡。
	if (!Viewport->AddWidget(NewRoot, FGameViewportWidgetSlot()))
	{
		LogUIv3Event(this, TEXT("StartGameplayUI Failed: Viewport->AddWidget returned false"));
		return nullptr;
	}
	RootWidget = NewRoot;
	GameplayHUD = NewHUD;
	ActiveController = Controller;
	ActiveWorld = World;
	RootWidget->Pages->OnDisplayedWidgetChanged().AddUObject(this, &ThisClass::HandleDisplayedWidgetChanged);
	RootWidget->Modals->OnDisplayedWidgetChanged().AddUObject(this, &ThisClass::HandleDisplayedWidgetChanged);
	LogUIv3Event(this, FString::Printf(TEXT("StartGameplayUI: HUD=%s World=%s Controller=%s"),
		*DescribeObject(NewHUD), *DescribeObject(World), *DescribeObject(Controller)));
	RefreshLayers();
	return GameplayHUD;
}

void UUIv3ManagerSubsystem::StopGameplayUI()
{
	if (!RootWidget || bMutatingUI)
	{
		return;
	}

	TGuardValue<bool> Guard(bMutatingUI, true);
	LogUIv3Event(this, FString::Printf(TEXT("StopGameplayUI: HUD=%s Pages=%d Modals=%d"),
		*DescribeObject(GameplayHUD.Get()), RootWidget->Pages->GetNumWidgets(), RootWidget->Modals->GetNumWidgets()));
	// 先解绑栈回调，避免 ClearWidgets 过程中触发 HandleDisplayedWidgetChanged 导致多余刷新。
	RootWidget->Pages->OnDisplayedWidgetChanged().RemoveAll(this);
	RootWidget->Modals->OnDisplayedWidgetChanged().RemoveAll(this);
	RootWidget->Pages->ClearWidgets();
	RootWidget->Modals->ClearWidgets();
	RootWidget->PageBackdropLayer->ClearChildren();
	RootWidget->EffectLayer->ClearChildren();
	RootWidget->FloatingLayer->ClearChildren();
	RootWidget->ModalBackdropLayer->ClearChildren();
	RootWidget->BlockingLayer->ClearChildren();
	RootWidget->ToastLayer->ClearChildren();
	RootWidget->ToastPool.ResetPool();
	HUDHideReasons.Reset();
	SetMoveInputBlocked(false);
	RootWidget->RemoveFromParent();
	RootWidget = nullptr;
	GameplayHUD = nullptr;
	ActiveController.Reset();
	ActiveWorld.Reset();
}

UCommonActivatableWidget* UUIv3ManagerSubsystem::ReplacePage(TSubclassOf<UCommonActivatableWidget> PageClass, const FString& OpenParam)
{
	return OpenPage(PageClass, true, OpenParam);
}

UCommonActivatableWidget* UUIv3ManagerSubsystem::PushPage(TSubclassOf<UCommonActivatableWidget> PageClass, const FString& OpenParam)
{
	return OpenPage(PageClass, false, OpenParam);
}

UCommonActivatableWidget* UUIv3ManagerSubsystem::OpenPage(TSubclassOf<UCommonActivatableWidget> PageClass, bool bReplace, const FString& OpenParam)
{
	const TCHAR* ActionName = bReplace ? TEXT("ReplacePage") : TEXT("PushPage");
	// 弹窗活动期间禁止切换底层 Page，防止破坏当前模态交互上下文。
	if (!RootWidget || bMutatingUI || GetActiveModal() || !IsUsableWidgetClass(PageClass.Get()))
	{
		LogUIv3Event(this, FString::Printf(TEXT("%s Rejected: Class=%s Root=%d Mutating=%d ActiveModal=%s"),
			ActionName,
			*DescribeClass(PageClass.Get()),
			RootWidget ? 1 : 0,
			bMutatingUI ? 1 : 0,
			*DescribeObject(GetActiveModal())));
		return nullptr;
	}

	UCommonActivatableWidgetStack* Pages = RootWidget->Pages;
	UCommonActivatableWidget* PrevPage = Pages->GetActiveWidget();
	if (PrevPage)
	{
		// Push 时栈顶已是同类直接复用；Replace 时仅当栈内只有这一页才免去清栈重建，否则仍需清空历史。
		if (PrevPage->GetClass() == PageClass.Get() && (!bReplace || Pages->GetNumWidgets() == 1))
		{
			ApplyOpenParam(PrevPage, OpenParam);
			LogUIv3Event(this, FString::Printf(TEXT("%s Reuse: Page=%s OpenParam=\"%s\" PageCount=%d"),
				ActionName, *DescribeObject(PrevPage), *OpenParam, Pages->GetNumWidgets()));
			return PrevPage;
		}
	}

	TGuardValue<bool> Guard(bMutatingUI, true);
	const FString PrevPageName = DescribeObject(PrevPage);
	if (bReplace)
	{
		Pages->ClearWidgets();
	}
	UCommonActivatableWidget* Page = Pages->AddWidget<UCommonActivatableWidget>(
		PageClass,
		[&OpenParam](UCommonActivatableWidget& NewPage)
		{
			ApplyOpenParam(&NewPage, OpenParam);
		});
	LogUIv3Event(this, FString::Printf(TEXT("%s: Page=%s PrevPage=%s OpenParam=\"%s\" PageCount=%d"),
		ActionName, *DescribeObject(Page), *PrevPageName, *OpenParam, Pages->GetNumWidgets()));
	RefreshLayers();
	return Page;
}

UCommonActivatableWidget* UUIv3ManagerSubsystem::ShowModal(TSubclassOf<UCommonActivatableWidget> ModalClass, const FString& OpenParam)
{
	if (!RootWidget || bMutatingUI || !IsUsableWidgetClass(ModalClass.Get()))
	{
		LogUIv3Event(this, FString::Printf(TEXT("ShowModal Rejected: Class=%s Root=%d Mutating=%d"),
			*DescribeClass(ModalClass.Get()), RootWidget ? 1 : 0, bMutatingUI ? 1 : 0));
		return nullptr;
	}
	UCommonActivatableWidget* PrevModal = GetActiveModal();
	if (PrevModal)
	{
		// 允许不同类弹窗叠栈（如支付中弹出权限确认），但拦截栈顶同类的重复点击弹出。
		if (PrevModal->GetClass() == ModalClass.Get())
		{
			ApplyOpenParam(PrevModal, OpenParam);
			LogUIv3Event(this, FString::Printf(TEXT("ShowModal Reuse: Modal=%s OpenParam=\"%s\" ModalCount=%d"),
				*DescribeObject(PrevModal), *OpenParam, RootWidget->Modals->GetNumWidgets()));
			return PrevModal;
		}
	}
	TGuardValue<bool> Guard(bMutatingUI, true);
	UCommonActivatableWidget* Modal = RootWidget->Modals->AddWidget<UCommonActivatableWidget>(
		ModalClass,
		[&OpenParam](UCommonActivatableWidget& NewModal)
		{
			ApplyOpenParam(&NewModal, OpenParam);
		});
	LogUIv3Event(this, FString::Printf(TEXT("ShowModal: Modal=%s PrevModal=%s OpenParam=\"%s\" ModalCount=%d"),
		*DescribeObject(Modal), *DescribeObject(PrevModal), *OpenParam, RootWidget->Modals->GetNumWidgets()));
	RefreshLayers();
	return Modal;
}

UUserWidget* UUIv3ManagerSubsystem::AddOverlayWidget(UOverlay* Layer, TSubclassOf<UUserWidget> WidgetClass, bool bSingleInstance, bool bUseToastPool)
{
	if (!RootWidget || !Layer || bMutatingUI || !IsUsableWidgetClass(WidgetClass.Get()))
	{
		LogUIv3Event(this, FString::Printf(TEXT("ShowOverlay Rejected: Layer=%s Class=%s Root=%d Mutating=%d"),
			*DescribeObject(Layer), *DescribeClass(WidgetClass.Get()), RootWidget ? 1 : 0, bMutatingUI ? 1 : 0));
		return nullptr;
	}
	if (bSingleInstance)
	{
		if (UUserWidget* Existing = GetSingleOverlayWidget(Layer))
		{
			if (Existing->GetClass() == WidgetClass.Get())
			{
				LogUIv3Event(this, FString::Printf(TEXT("ShowOverlay Reuse: Layer=%s Widget=%s"),
					*Layer->GetName(), *DescribeObject(Existing)));
				return Existing;
			}
		}
	}
	APlayerController* Controller = ActiveController.Get();
	if (!IsValid(Controller))
	{
		LogUIv3Event(this, FString::Printf(TEXT("ShowOverlay Rejected: Layer=%s Class=%s InvalidController"),
			*Layer->GetName(), *DescribeClass(WidgetClass.Get())));
		return nullptr;
	}

	TGuardValue<bool> Guard(bMutatingUI, true);
	// 单实例层（Effect / Floating）若当前已有其他类控件，先清掉旧控件再挂载新控件。
	if (bSingleInstance && Layer->GetChildrenCount() > 0)
	{
		Layer->ClearChildren();
	}
	// Toast 走对象池复用；Effect / Floating 直接 CreateWidget 按需创建。
	UUserWidget* Widget = bUseToastPool
		? RootWidget->ToastPool.GetOrCreateInstance(WidgetClass)
		: CreateWidget<UUserWidget>(Controller, WidgetClass);
	if (!Widget)
	{
		LogUIv3Event(this, FString::Printf(TEXT("ShowOverlay Failed: Layer=%s Class=%s CreateWidget returned null"),
			*Layer->GetName(), *DescribeClass(WidgetClass.Get())));
		if (bSingleInstance)
		{
			RefreshLayers();
		}
		return nullptr;
	}
	AddFillChild(*Layer, *Widget);
	LogUIv3Event(this, FString::Printf(TEXT("ShowOverlay: Layer=%s Widget=%s ChildCount=%d"),
		*Layer->GetName(), *DescribeObject(Widget), Layer->GetChildrenCount()));
	RefreshLayers();
	return Widget;
}

UUserWidget* UUIv3ManagerSubsystem::GetSingleOverlayWidget(const UOverlay* Layer) const
{
	return (Layer && Layer->GetChildrenCount() > 0) ? Cast<UUserWidget>(Layer->GetChildAt(0)) : nullptr;
}

bool UUIv3ManagerSubsystem::RemoveOverlayWidget(UOverlay* Layer, UUserWidget* Widget, bool bUseToastPool)
{
	// 归属校验：防止调用方错调其他层的 Hide 接口或传入非本层管理的子控件。
	if (!RootWidget || !Layer || bMutatingUI || !IsValid(Widget) || Widget->GetParent() != Layer)
	{
		LogUIv3Event(this, FString::Printf(TEXT("HideOverlay Rejected: Layer=%s Widget=%s"),
			*DescribeObject(Layer), *DescribeObject(Widget)));
		return false;
	}
	TGuardValue<bool> Guard(bMutatingUI, true);
	Widget->RemoveFromParent();
	if (bUseToastPool)
	{
		// bReleaseSlate=true：释放底层 Slate 引用触发 Destruct，下次复用挂载时即可重新触发 Event Construct。
		RootWidget->ToastPool.Release(Widget, true);
	}
	LogUIv3Event(this, FString::Printf(TEXT("HideOverlay: Layer=%s Widget=%s Remaining=%d"),
		*Layer->GetName(), *DescribeObject(Widget), Layer->GetChildrenCount()));
	RefreshLayers();
	return true;
}

bool UUIv3ManagerSubsystem::RemoveOverlayWidgetsByClass(UOverlay* Layer, TSubclassOf<UUserWidget> WidgetClass, bool bUseToastPool)
{
	if (!RootWidget || !Layer || bMutatingUI || !IsValid(WidgetClass.Get()))
	{
		return false;
	}
	// 先收集匹配控件再批量移除，避免在遍历 Layer 子项的同时修改容器。
	TArray<UUserWidget*> Matches;
	const int32 Count = Layer->GetChildrenCount();
	for (int32 Index = 0; Index < Count; ++Index)
	{
		if (UUserWidget* Child = Cast<UUserWidget>(Layer->GetChildAt(Index)))
		{
			if (Child->GetClass() == WidgetClass.Get())
			{
				Matches.Add(Child);
			}
		}
	}
	if (Matches.IsEmpty())
	{
		return false;
	}
	TGuardValue<bool> Guard(bMutatingUI, true);
	for (UUserWidget* Match : Matches)
	{
		Match->RemoveFromParent();
		if (bUseToastPool)
		{
			RootWidget->ToastPool.Release(Match, true);
		}
	}
	LogUIv3Event(this, FString::Printf(TEXT("HideOverlayByClass: Layer=%s Class=%s Removed=%d Remaining=%d"),
		*Layer->GetName(), *DescribeClass(WidgetClass.Get()), Matches.Num(), Layer->GetChildrenCount()));
	RefreshLayers();
	return true;
}

bool UUIv3ManagerSubsystem::ClearOverlayLayer(UOverlay* Layer, bool bUseToastPool)
{
	if (!RootWidget || !Layer || bMutatingUI || Layer->GetChildrenCount() == 0)
	{
		return false;
	}
	TGuardValue<bool> Guard(bMutatingUI, true);
	const int32 ClearedCount = Layer->GetChildrenCount();
	Layer->ClearChildren();
	if (bUseToastPool)
	{
		RootWidget->ToastPool.ReleaseAll(true);
	}
	LogUIv3Event(this, FString::Printf(TEXT("ClearOverlay: Layer=%s Cleared=%d"),
		*Layer->GetName(), ClearedCount));
	RefreshLayers();
	return true;
}

UUserWidget* UUIv3ManagerSubsystem::ShowEffect(TSubclassOf<UUserWidget> EffectClass)
{
	return AddOverlayWidget(RootWidget ? RootWidget->EffectLayer : nullptr, EffectClass, true, false);
}

bool UUIv3ManagerSubsystem::HideEffect()
{
	return ClearOverlayLayer(RootWidget ? RootWidget->EffectLayer : nullptr, false);
}

UUserWidget* UUIv3ManagerSubsystem::GetActiveEffect() const
{
	return RootWidget ? GetSingleOverlayWidget(RootWidget->EffectLayer) : nullptr;
}

UUserWidget* UUIv3ManagerSubsystem::ShowFloating(TSubclassOf<UUserWidget> FloatingClass)
{
	return AddOverlayWidget(RootWidget ? RootWidget->FloatingLayer : nullptr, FloatingClass, true, false);
}

bool UUIv3ManagerSubsystem::HideFloating()
{
	return ClearOverlayLayer(RootWidget ? RootWidget->FloatingLayer : nullptr, false);
}

UUserWidget* UUIv3ManagerSubsystem::GetActiveFloating() const
{
	return RootWidget ? GetSingleOverlayWidget(RootWidget->FloatingLayer) : nullptr;
}

UUserWidget* UUIv3ManagerSubsystem::ShowBlocking(TSubclassOf<UUserWidget> BlockingClass)
{
	return AddOverlayWidget(RootWidget ? RootWidget->BlockingLayer : nullptr, BlockingClass, true, false);
}

bool UUIv3ManagerSubsystem::HideBlocking()
{
	return ClearOverlayLayer(RootWidget ? RootWidget->BlockingLayer : nullptr, false);
}

UUserWidget* UUIv3ManagerSubsystem::GetActiveBlocking() const
{
	return RootWidget ? GetSingleOverlayWidget(RootWidget->BlockingLayer) : nullptr;
}

void UUIv3ManagerSubsystem::SetHUDHidden(FName Reason, bool bHidden)
{
	const FName EffectiveReason = Reason.IsNone() ? FName(TEXT("Default")) : Reason;
	if (bHidden)
	{
		HUDHideReasons.Add(EffectiveReason);
	}
	else
	{
		HUDHideReasons.Remove(EffectiveReason);
	}
	LogUIv3Event(this, FString::Printf(TEXT("SetHUDHidden: Reason=%s Hidden=%s ActiveReasonCount=%d"),
		*EffectiveReason.ToString(), bHidden ? TEXT("true") : TEXT("false"), HUDHideReasons.Num()));
	if (RootWidget && !bMutatingUI)
	{
		RefreshLayers();
	}
}

bool UUIv3ManagerSubsystem::IsHUDHidden() const
{
	return !HUDHideReasons.IsEmpty();
}

UUserWidget* UUIv3ManagerSubsystem::ShowToast(TSubclassOf<UUserWidget> ToastClass)
{
	return AddOverlayWidget(RootWidget ? RootWidget->ToastLayer : nullptr, ToastClass, false, true);
}

bool UUIv3ManagerSubsystem::HideToast(UUserWidget* ToastWidget)
{
	return RemoveOverlayWidget(RootWidget ? RootWidget->ToastLayer : nullptr, ToastWidget, true);
}

bool UUIv3ManagerSubsystem::HideToastByClass(TSubclassOf<UUserWidget> ToastClass)
{
	return RemoveOverlayWidgetsByClass(RootWidget ? RootWidget->ToastLayer : nullptr, ToastClass, true);
}

void UUIv3ManagerSubsystem::ClearToasts()
{
	ClearOverlayLayer(RootWidget ? RootWidget->ToastLayer : nullptr, true);
}

bool UUIv3ManagerSubsystem::CloseWidget(UCommonActivatableWidget* Widget)
{
	if (!RootWidget || bMutatingUI || !IsValid(Widget))
	{
		LogUIv3Event(this, FString::Printf(TEXT("CloseWidget Rejected: Widget=%s Root=%d Mutating=%d"),
			*DescribeObject(Widget), RootWidget ? 1 : 0, bMutatingUI ? 1 : 0));
		return false;
	}
	UCommonActivatableWidget* Modal = GetActiveModal();
	UCommonActivatableWidget* ExpectedTop = Modal ? Modal : GetActivePage();
	if (Widget != ExpectedTop || !Widget->IsActivated())
	{
		LogUIv3Event(this, FString::Printf(TEXT("CloseWidget Rejected: Widget=%s ExpectedTop=%s Activated=%d"),
			*DescribeObject(Widget), *DescribeObject(ExpectedTop), Widget->IsActivated() ? 1 : 0));
		return false;
	}
	TGuardValue<bool> Guard(bMutatingUI, true);
	// CommonActivatableWidgetStack 监听 OnDeactivated 并自动完成出栈与下层控件恢复。
	Widget->DeactivateWidget();
	LogUIv3Event(this, FString::Printf(TEXT("CloseWidget: Widget=%s Layer=%s RemainingPages=%d RemainingModals=%d"),
		*DescribeObject(Widget),
		Modal ? TEXT("Modal") : TEXT("Page"),
		RootWidget->Pages->GetNumWidgets(),
		RootWidget->Modals->GetNumWidgets()));
	RefreshLayers();
	return true;
}

// 返回上级或关闭最顶层：有弹窗先关栈顶弹窗，否则关顶层页面；复用 CloseWidget 的校验与出栈流程。
bool UUIv3ManagerSubsystem::Back()
{
	if (!RootWidget || bMutatingUI)
	{
		return false;
	}
	return CloseWidget(GetActiveModal() ? GetActiveModal() : GetActivePage());
}

void UUIv3ManagerSubsystem::ExitToHUD()
{
	if (!RootWidget || bMutatingUI)
	{
		return;
	}
	TGuardValue<bool> Guard(bMutatingUI, true);
	const int32 PrevPages = RootWidget->Pages->GetNumWidgets();
	const int32 PrevModals = RootWidget->Modals->GetNumWidgets();
	// 先清弹窗再清页面栈，回到纯 HUD 态；保留 Floating（如视频通话）、Effect 和 Toast 不受影响。
	RootWidget->Modals->ClearWidgets();
	RootWidget->Pages->ClearWidgets();
	LogUIv3Event(this, FString::Printf(TEXT("ExitToHUD: ClearedPages=%d ClearedModals=%d"), PrevPages, PrevModals));
	RefreshLayers();
}

bool UUIv3ManagerSubsystem::IsGameplayUIStarted() const
{
	return RootWidget != nullptr;
}

UUserWidget* UUIv3ManagerSubsystem::GetGameplayHUD() const
{
	return GameplayHUD.Get();
}

UCommonActivatableWidget* UUIv3ManagerSubsystem::GetActivePage() const
{
	return RootWidget ? RootWidget->Pages->GetActiveWidget() : nullptr;
}

UCommonActivatableWidget* UUIv3ManagerSubsystem::GetActiveModal() const
{
	return RootWidget ? RootWidget->Modals->GetActiveWidget() : nullptr;
}

bool UUIv3ManagerSubsystem::HasActivePage() const
{
	return GetActivePage() != nullptr;
}

bool UUIv3ManagerSubsystem::HasActiveModal() const
{
	return GetActiveModal() != nullptr;
}

bool UUIv3ManagerSubsystem::HasActiveEffect() const
{
	return GetActiveEffect() != nullptr;
}

bool UUIv3ManagerSubsystem::HasActiveFloating() const
{
	return GetActiveFloating() != nullptr;
}

bool UUIv3ManagerSubsystem::HasActiveBlocking() const
{
	return GetActiveBlocking() != nullptr;
}

int32 UUIv3ManagerSubsystem::GetPageCount() const
{
	return RootWidget ? RootWidget->Pages->GetNumWidgets() : 0;
}

int32 UUIv3ManagerSubsystem::GetModalCount() const
{
	return RootWidget ? RootWidget->Modals->GetNumWidgets() : 0;
}

void UUIv3ManagerSubsystem::HandleWorldTearDown(UWorld* World)
{
	if (World == ActiveWorld.Get())
	{
		LogUIv3Event(this, FString::Printf(TEXT("WorldTearDown: World=%s"), *DescribeObject(World)));
		StopGameplayUI();
	}
}

void UUIv3ManagerSubsystem::HandleDisplayedWidgetChanged(UCommonActivatableWidget* Widget)
{
	// 若由本类内部操作引发栈变化，外层会在操作末尾统一调用 RefreshLayers，此处跳过避免重复刷新。
	if (!bMutatingUI)
	{
		LogUIv3Event(this, FString::Printf(TEXT("StackChangedExternal: Displayed=%s Pages=%d Modals=%d"),
			*DescribeObject(Widget),
			RootWidget ? RootWidget->Pages->GetNumWidgets() : 0,
			RootWidget ? RootWidget->Modals->GetNumWidgets() : 0));
		RefreshLayers();
	}
}

void UUIv3ManagerSubsystem::RefreshLayers()
{
	// 若有 Toast 自行调用 RemoveFromParent 脱离 ToastLayer，一并归还池中避免占用 ActiveWidgets。
	TArray<UUserWidget*> DetachedToasts;
	for (UUserWidget* ActiveToast : RootWidget->ToastPool.GetActiveWidgets())
	{
		if (!IsValid(ActiveToast) || ActiveToast->GetParent() != RootWidget->ToastLayer)
		{
			DetachedToasts.Add(ActiveToast);
		}
	}
	if (!DetachedToasts.IsEmpty())
	{
		RootWidget->ToastPool.Release(DetachedToasts, true);
	}

	const bool bHasPage = GetActivePage() != nullptr;
	const bool bHasModal = GetActiveModal() != nullptr;
	const bool bHasBlocking = GetActiveBlocking() != nullptr;
	const bool bHideHUD = bHasPage || !HUDHideReasons.IsEmpty();
	// 有 Modal 时下层可交互容器统一切为 HitTestInvisible 阻断点击；无 Modal 时恢复 SelfHitTestInvisible（仅自身穿透、子控件可点）。
	const ESlateVisibility BackgroundVisibility = bHasModal ? ESlateVisibility::HitTestInvisible : ESlateVisibility::SelfHitTestInvisible;
	RootWidget->HUDLayer->SetVisibility(bHideHUD ? ESlateVisibility::Collapsed : BackgroundVisibility);
	// 打底层仅在对应栈非空时设为 HitTestInvisible；平时保持 Collapsed 以跳过 BackgroundBlur 的 GPU 模糊开销。
	SetOverlayVisibility(RootWidget->PageBackdropLayer, bHasPage ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	RootWidget->Pages->SetVisibility(bHasPage ? BackgroundVisibility : ESlateVisibility::Collapsed);
	SetOverlayVisibility(RootWidget->EffectLayer, ESlateVisibility::HitTestInvisible);
	SetOverlayVisibility(RootWidget->FloatingLayer, BackgroundVisibility);
	SetOverlayVisibility(RootWidget->ModalBackdropLayer, bHasModal ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	RootWidget->ModalLayer->SetVisibility(bHasModal ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	SetOverlayVisibility(RootWidget->BlockingLayer, ESlateVisibility::Visible);
	SetOverlayVisibility(RootWidget->ToastLayer, ESlateVisibility::HitTestInvisible);
	SetMoveInputBlocked(bHasPage || bHasModal || bHasBlocking);

	// Page/Modal 激活期间由 CommonUI 根据各自的 GetDesiredInputConfig 自动切换输入；回到 HUD 态时恢复默认游玩输入。
	if (!bHasPage && !bHasModal)
	{
		if (UCommonUIActionRouterBase* ActionRouter = UCommonUIActionRouterBase::Get(*RootWidget))
		{
			const FUIInputConfig DefaultConfig = bHasBlocking
				? FUIInputConfig(ECommonInputMode::Menu, EMouseCaptureMode::NoCapture, false)
				: FUIInputConfig(ECommonInputMode::All, EMouseCaptureMode::CaptureDuringMouseDown, true);
			ActionRouter->SetActiveUIInputConfig(DefaultConfig, this);
		}
	}
}

void UUIv3ManagerSubsystem::SetMoveInputBlocked(bool bBlocked)
{
	// SetIgnoreMoveInput 内部按引用计数叠加，因此必须仅在状态翻转时成对调用，且不可用 ResetIgnoreMoveInput 清掉其他系统的锁。
	if (bMoveInputBlocked != bBlocked)
	{
		if (APlayerController* Controller = ActiveController.Get())
		{
			Controller->SetIgnoreMoveInput(bBlocked);
		}
		bMoveInputBlocked = bBlocked;
		LogUIv3Event(this, FString::Printf(TEXT("MoveInputLock: Blocked=%s (Pages=%d Modals=%d Blocking=%s)"),
			bBlocked ? TEXT("true") : TEXT("false"),
			GetPageCount(),
			GetModalCount(),
			HasActiveBlocking() ? TEXT("true") : TEXT("false")));
	}
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUIv3RootNavigationTest, "LDCommonUI.UIv3.RootNavigation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FUIv3RootNavigationTest::RunTest(const FString& Parameters)
{
	UUIv3RootWidget* Root = NewObject<UUIv3RootWidget>();
	if (!TestTrue(TEXT("Native root initializes"), Root->Initialize()))
	{
		return false;
	}
	const TSharedRef<SWidget> SlateRoot = Root->TakeWidget();
	UOverlay* RootOverlay = Cast<UOverlay>(Root->GetWidgetFromName(TEXT("RootOverlay")));
	UOverlay* HUDLayer = Cast<UOverlay>(Root->GetWidgetFromName(TEXT("HUDLayer")));
	UOverlay* PageBackdropLayer = Cast<UOverlay>(Root->GetWidgetFromName(TEXT("PageBackdropLayer")));
	UCommonActivatableWidgetStack* Pages = Cast<UCommonActivatableWidgetStack>(Root->GetWidgetFromName(TEXT("Pages")));
	UOverlay* EffectLayer = Cast<UOverlay>(Root->GetWidgetFromName(TEXT("EffectLayer")));
	UOverlay* FloatingLayer = Cast<UOverlay>(Root->GetWidgetFromName(TEXT("FloatingLayer")));
	UOverlay* ModalLayer = Cast<UOverlay>(Root->GetWidgetFromName(TEXT("ModalLayer")));
	UOverlay* ModalBackdropLayer = Cast<UOverlay>(Root->GetWidgetFromName(TEXT("ModalBackdropLayer")));
	UCommonActivatableWidgetStack* Modals = Cast<UCommonActivatableWidgetStack>(Root->GetWidgetFromName(TEXT("Modals")));
	UOverlay* BlockingLayer = Cast<UOverlay>(Root->GetWidgetFromName(TEXT("BlockingLayer")));
	UOverlay* ToastLayer = Cast<UOverlay>(Root->GetWidgetFromName(TEXT("ToastLayer")));
	if (!TestNotNull(TEXT("RootOverlay exists"), RootOverlay) || !TestNotNull(TEXT("HUDLayer exists"), HUDLayer) ||
		!TestNotNull(TEXT("PageBackdropLayer exists"), PageBackdropLayer) || !TestNotNull(TEXT("Pages stack exists"), Pages) ||
		!TestNotNull(TEXT("EffectLayer exists"), EffectLayer) || !TestNotNull(TEXT("FloatingLayer exists"), FloatingLayer) ||
		!TestNotNull(TEXT("ModalLayer exists"), ModalLayer) || !TestNotNull(TEXT("ModalBackdropLayer exists"), ModalBackdropLayer) ||
		!TestNotNull(TEXT("Modal stack exists"), Modals) || !TestNotNull(TEXT("BlockingLayer exists"), BlockingLayer) ||
		!TestNotNull(TEXT("ToastLayer exists"), ToastLayer))
	{
		return false;
	}
	TestTrue(TEXT("Layer order is HUD < PageBackdrop < Pages < Effect < Floating < Modal < Blocking < Toast"),
		RootOverlay->GetChildIndex(HUDLayer) == 0 &&
		RootOverlay->GetChildIndex(PageBackdropLayer) == 1 &&
		RootOverlay->GetChildIndex(Pages) == 2 &&
		RootOverlay->GetChildIndex(EffectLayer) == 3 &&
		RootOverlay->GetChildIndex(FloatingLayer) == 4 &&
		RootOverlay->GetChildIndex(ModalLayer) == 5 &&
		RootOverlay->GetChildIndex(BlockingLayer) == 6 &&
		RootOverlay->GetChildIndex(ToastLayer) == 7 &&
		ModalLayer->GetChildIndex(ModalBackdropLayer) == 0 &&
		ModalLayer->GetChildIndex(Modals) == 1);
	TestEqual(TEXT("PageBackdropLayer starts collapsed"), PageBackdropLayer->GetVisibility(), ESlateVisibility::Collapsed);
	TestEqual(TEXT("EffectLayer starts collapsed"), EffectLayer->GetVisibility(), ESlateVisibility::Collapsed);
	TestEqual(TEXT("FloatingLayer starts collapsed"), FloatingLayer->GetVisibility(), ESlateVisibility::Collapsed);
	TestEqual(TEXT("ModalBackdropLayer starts collapsed"), ModalBackdropLayer->GetVisibility(), ESlateVisibility::Collapsed);
	TestEqual(TEXT("BlockingLayer starts collapsed"), BlockingLayer->GetVisibility(), ESlateVisibility::Collapsed);
	TestEqual(TEXT("ToastLayer starts collapsed"), ToastLayer->GetVisibility(), ESlateVisibility::Collapsed);

	UCommonActivatableWidget* FirstPage = Pages->AddWidget(UCommonActivatableWidget::StaticClass());
	UCommonActivatableWidget* CoverPage = Pages->AddWidget(UCommonActivatableWidget::StaticClass());
	UCommonActivatableWidget* FirstModal = Modals->AddWidget(UCommonActivatableWidget::StaticClass());
	UCommonActivatableWidget* SecondModal = Modals->AddWidget(UCommonActivatableWidget::StaticClass());
	if (!TestNotNull(TEXT("First page exists"), FirstPage) || !TestNotNull(TEXT("Cover page exists"), CoverPage) ||
		!TestNotNull(TEXT("First modal exists"), FirstModal) || !TestNotNull(TEXT("Second modal exists"), SecondModal))
	{
		return false;
	}
	TestTrue(TEXT("Cover page hides but retains the original page"), Pages->GetActiveWidget() == CoverPage && !FirstPage->IsActivated());
	TestTrue(TEXT("Stacked modal hides but retains the underlying modal"), Modals->GetActiveWidget() == SecondModal && !FirstModal->IsActivated());
	SecondModal->DeactivateWidget();
	TestTrue(TEXT("Closing top modal restores the underlying modal"), Modals->GetActiveWidget() == FirstModal && FirstModal->IsActivated());
	FirstModal->DeactivateWidget();
	TestTrue(TEXT("Closing all modals leaves page history unchanged"), !Modals->GetActiveWidget() && Pages->GetActiveWidget() == CoverPage);
	CoverPage->DeactivateWidget();
	TestTrue(TEXT("Closing cover reactivates the same page instance"), Pages->GetActiveWidget() == FirstPage && FirstPage->IsActivated());
	Pages->ClearWidgets();
	TestTrue(TEXT("Clearing pages removes return history"), !Pages->GetActiveWidget() && Pages->GetNumWidgets() == 0);
	return true;
}
#endif
