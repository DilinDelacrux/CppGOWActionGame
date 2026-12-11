// Copyright © 上海寅生信息科技有限公司 All Rights Reserved.

#include "UIv3OverlayScrollBox.h"

#include "Components/PanelSlot.h"
#include "Widgets/Layout/SScrollBar.h"
#include "Widgets/Layout/SScrollBox.h"

TSharedRef<SWidget> UUIv3OverlayScrollBox::RebuildWidget()
{
	// 使用外部 SScrollBar 交由 SScrollBox 驱动，再通过 SOverlay 悬浮叠加，避免滚动条出现时挤压内容区或同级布局
	// 显式关闭 HideWhenNotInUse，避免移动端 PLATFORM_UI_HAS_MOBILE_SCROLLBARS 导致空闲 0.4s 后只剩底图、滑块消失
	OverlayScrollBar = SNew(SScrollBar)
		.Style(&GetWidgetBarStyle())
		.Orientation(GetOrientation())
		.Padding(0.0f)
		.Thickness(GetScrollbarThickness())
		.HideWhenNotInUse(false)
		.AlwaysShowScrollbar(IsAlwaysShowScrollbar())
		.AlwaysShowScrollbarTrack(IsAlwaysShowScrollbarTrack());

	OverlayScrollBar->SetUserVisibility(ConvertSerializedVisibilityToRuntime(GetScrollBarVisibility()));

	MyScrollBox = SNew(SScrollBox)
		.Style(&GetWidgetStyle())
		.ScrollBarStyle(&GetWidgetBarStyle())
		.ExternalScrollbar(OverlayScrollBar)
		.Orientation(GetOrientation())
		.ConsumeMouseWheel(GetConsumeMouseWheel())
		.NavigationDestination(GetNavigationDestination())
		.NavigationScrollPadding(GetNavigationScrollPadding())
		.ScrollWhenFocusChanges(GetScrollWhenFocusChanges())
		.BackPadScrolling(IsBackPadScrolling())
		.FrontPadScrolling(IsFrontPadScrolling())
		.AnimateWheelScrolling(IsAnimateWheelScrolling())
		.ScrollAnimationInterpSpeed(GetScrollAnimationInterpolationSpeed())
		.WheelScrollMultiplier(GetWheelScrollMultiplier())
		.EnableTouchScrolling(GetIsTouchScrollingEnabled())
		.ConsumePointerInput(GetConsumePointerInput())
		.OnUserScrolled(BIND_UOBJECT_DELEGATE(FOnUserScrolled, SlateHandleUserScrolled))
		.OnScrollBarVisibilityChanged(BIND_UOBJECT_DELEGATE(FOnScrollBarVisibilityChanged, SlateHandleScrollBarVisibilityChanged))
		.OnFocusReceived(BIND_UOBJECT_DELEGATE(FOnScrollBoxFocusReceived, SlateHandleFocusReceived))
		.OnFocusLost(BIND_UOBJECT_DELEGATE(FOnScrollBoxFocusLost, SlateHandleFocusLost))
		.OnFocusChanging(BIND_UOBJECT_DELEGATE(FOnScrollBoxFocusChanging, SlateHandleFocusChanging));

	for (UPanelSlot* PanelSlot : Slots)
	{
		if (PanelSlot)
		{
			PanelSlot->Parent = this;
			OnSlotAdded(PanelSlot);
		}
	}

	OverlayScrollBarSlot = nullptr;
	MyOverlayRoot = SNew(SOverlay)
		+ SOverlay::Slot()
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		[
			MyScrollBox.ToSharedRef()
		]
		+ SOverlay::Slot()
		.Padding(TAttribute<FMargin>::CreateWeakLambda(this, [this]()
		{
			return GetScrollbarPadding();
		}))
		.Expose(OverlayScrollBarSlot)
		[
			OverlayScrollBar.ToSharedRef()
		];

	SyncOverlayScrollBarSlotAlignment();

	return MyOverlayRoot.ToSharedRef();
}

void UUIv3OverlayScrollBox::SynchronizeProperties()
{
	Super::SynchronizeProperties();

	if (OverlayScrollBar.IsValid())
	{
		// SScrollBox::SetScrollBarStyle 在 bScrollBarIsExternal 为 true 时会跳过样式同步，这里手动转发
		OverlayScrollBar->SetStyle(&GetWidgetBarStyle());
		OverlayScrollBar->InvalidateStyle();
	}

	SyncOverlayScrollBarSlotAlignment();
}

void UUIv3OverlayScrollBox::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);

	OverlayScrollBarSlot = nullptr;
	OverlayScrollBar.Reset();
	MyOverlayRoot.Reset();
}

void UUIv3OverlayScrollBox::SyncOverlayScrollBarSlotAlignment()
{
	if (!OverlayScrollBarSlot)
	{
		return;
	}

	if (GetOrientation() == Orient_Vertical)
	{
		OverlayScrollBarSlot->SetHorizontalAlignment(HAlign_Right);
		OverlayScrollBarSlot->SetVerticalAlignment(VAlign_Fill);
	}
	else
	{
		OverlayScrollBarSlot->SetHorizontalAlignment(HAlign_Fill);
		OverlayScrollBarSlot->SetVerticalAlignment(VAlign_Bottom);
	}
}
