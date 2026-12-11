// Copyright © 上海寅生信息科技有限公司 All Rights Reserved.

#pragma once

#include "Components/ScrollBox.h"
#include "Widgets/SOverlay.h"
#include "UIv3OverlayScrollBox.generated.h"

class SScrollBar;

/** ScrollBox whose scrollbar floats inside an overlay without pushing sibling or child layout. */
UCLASS(meta = (DisplayName = "UIv3 Overlay Scroll Box"))
class LDCOMMONUI_API UUIv3OverlayScrollBox : public UScrollBox
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

private:
	void SyncOverlayScrollBarSlotAlignment();

	TSharedPtr<SOverlay> MyOverlayRoot;
	TSharedPtr<SScrollBar> OverlayScrollBar;
	SOverlay::FOverlaySlot* OverlayScrollBarSlot = nullptr;
};
